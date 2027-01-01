#!/usr/bin/env python3
"""tdu2-nx 1.1.0: convert a disc's retail TestDrive2_DLL.xex (2010, v0x3) to Mandatory 04 (2012, v0x100) at load.

The NRO is recompiled from Mandatory 04's TestDrive2_DLL.xex (app/assets/TestDrive2_DLL.xex, media 501C78C7,
version 0x100, image_size 0x1500000). A disc-only dump has the 2010 retail TestDrive2_DLL.xex (media 354638BE,
version 0x3, image_size 0x1490000). This tool builds a compact zstd delta patch (using the disc's raw image as a
raw-content dictionary) plus Mandatory 04's XEX header so the NRO can upgrade the disc's TestDrive2_DLL.xex in memory
at load time (app/src/tdu2_m04_convert.cpp, modeled on F3NX's f3_tu3_convert).

Nothing from the game is committed to the repository: both inputs are your own executables, and the patch alone
cannot reconstruct Mandatory 04 without the user's matching disc TestDrive2_DLL.xex.

Usage:
    python tools/tdu2_make_m04_patch.py [--m04 app/assets/TestDrive2_DLL.xex]
                                        [--disc out/base_2010_backup/TestDrive2_DLL.xex]
                                        [--out out/tdu2_m04_patch.bin]
"""
import argparse
import os
import shutil
import struct
import subprocess
import sys

import xxhash
import zstandard

RETAIL_KEY = bytes.fromhex("20B185A59D28FDC340583FBB0896BF91")
MAGIC = b"TD2M"
FORMAT = 1
TITLE_ID = 0x49470804
DISC_MEDIA_ID = 0x354638BE
DISC_VERSION = 0x00000003
M04_MEDIA_ID = 0x501C78C7
M04_VERSION = 0x00000100


def aes_decrypt(mode: str, key: bytes, data: bytes, iv=None) -> bytes:
    if shutil.which("openssl"):
        cmd = ["openssl", "enc", "-d", "-aes-128-" + mode, "-K", key.hex(), "-nopad"]
    else:
        cmd = ["wsl", "openssl", "enc", "-d", "-aes-128-" + mode, "-K", key.hex(), "-nopad"]
    if iv is not None:
        cmd += ["-iv", iv.hex()]
    return subprocess.run(cmd, input=data, capture_output=True, check=True).stdout


def read_xex(path: str):
    """Return (header bytes, raw image bytes, execution info tuple) for an XEX2 with basic compression."""
    with open(path, "rb") as f:
        d = f.read()
    if d[:4] != b"XEX2":
        sys.exit(f"{path}: not an XEX2 file")
    (header_size,) = struct.unpack(">I", d[8:12])
    (security,) = struct.unpack(">I", d[16:20])
    (count,) = struct.unpack(">I", d[20:24])
    file_format = execution = None
    for i in range(count):
        key, value = struct.unpack(">II", d[24 + i * 8 : 32 + i * 8])
        if key == 0x000003FF:
            file_format = value
        elif key == 0x00040006:
            execution = struct.unpack(">IIII", d[value : value + 16])
    if file_format is None or execution is None:
        sys.exit(f"{path}: missing file format or execution info optional header")
    info_size, encryption, compression = struct.unpack(">IHH", d[file_format : file_format + 8])
    if compression != 1:
        sys.exit(f"{path}: compression {compression}, only basic (1) is supported")
    blocks = [
        struct.unpack(">II", d[file_format + 8 + i * 8 : file_format + 16 + i * 8])
        for i in range((info_size - 8) // 8)
    ]
    (image_size,) = struct.unpack(">I", d[security + 4 : security + 8])
    payload = d[header_size:]
    if encryption == 1:
        session_key = aes_decrypt("ecb", RETAIL_KEY, d[security + 0x150 : security + 0x160])
        payload = aes_decrypt("cbc", session_key, payload[: len(payload) // 16 * 16], b"\0" * 16)
    elif encryption != 0:
        sys.exit(f"{path}: unsupported encryption {encryption}")
    image = bytearray()
    at = 0
    for data_size, zero_size in blocks:
        image += payload[at : at + data_size]
        at += data_size
        image += b"\0" * zero_size
    image += b"\0" * max(0, image_size - len(image))
    return d[:header_size], bytes(image[:image_size]), execution


def main() -> None:
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--m04", default=os.path.join(root, "app", "assets", "TestDrive2_DLL.xex"))
    ap.add_argument("--disc", default=os.path.join(root, "out", "base_2010_backup", "TestDrive2_DLL.xex"))
    ap.add_argument("--out", default=os.path.join(root, "out", "tdu2_m04_patch.bin"))
    ap.add_argument("--level", type=int, default=22)
    a = ap.parse_args()

    m04_header, m04_image, m04_exec = read_xex(a.m04)
    disc_header, disc_image, disc_exec = read_xex(a.disc)
    checks = (
        ("m04", m04_exec, TITLE_ID, M04_MEDIA_ID, M04_VERSION),
        ("disc", disc_exec, TITLE_ID, DISC_MEDIA_ID, DISC_VERSION),
    )
    for name, (media, version, _, title), want_title, want_media, want_ver in checks:
        if title != want_title or media != want_media or version != want_ver:
            sys.exit(
                f"--{name}: title {title:08X}, media {media:08X}, version {version:X}; "
                f"expected title {want_title:08X}, media {want_media:08X}, version {want_ver:X}"
            )

    dictionary = zstandard.ZstdCompressionDict(disc_image, dict_type=zstandard.DICT_TYPE_RAWCONTENT)
    params = zstandard.ZstdCompressionParameters.from_level(
        a.level,
        window_log=26,
        enable_ldm=True,
        ldm_hash_log=20,
        write_checksum=True,
        write_content_size=True,
    )
    image_patch = zstandard.ZstdCompressor(dict_data=dictionary, compression_params=params).compress(m04_image)
    header_zst = zstandard.ZstdCompressor(level=19, write_checksum=True).compress(m04_header)

    # Round-trip verify with the exact same raw-content dictionary used at runtime.
    back = zstandard.ZstdDecompressor(dict_data=dictionary, max_window_size=1 << 27).decompress(image_patch)
    if back != m04_image:
        sys.exit("Round-trip verification failed: decompressed image != Mandatory 04 image")

    disc_hash = xxhash.xxh3_64_intdigest(disc_image)
    m04_hash = xxhash.xxh3_64_intdigest(m04_image)
    blob = (
        MAGIC
        + struct.pack(
            "<IIIQQIII",
            FORMAT,
            len(disc_image),
            len(m04_image),
            disc_hash,
            m04_hash,
            len(m04_header),
            len(header_zst),
            len(image_patch),
        )
        + header_zst
        + image_patch
    )
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "wb") as f:
        f.write(blob)
    print(
        f"{a.out}: {len(blob):,} bytes ({len(blob) / (1024 * 1024):.2f} MiB) "
        f"[header {len(m04_header)} -> {len(header_zst)} B, image patch {len(image_patch):,} B; "
        f"disc {len(disc_image):#x} (xxh3={disc_hash:016X}) -> m04 {len(m04_image):#x} (xxh3={m04_hash:016X})]"
    )


if __name__ == "__main__":
    main()
