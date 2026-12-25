#!/usr/bin/env python3
"""Extract Test Drive Unlimited 2 (49470804) GOD container into app/assets/."""
import argparse
import hashlib
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import extract_iso as iso

BLOCK = 4096
GROUP = 204 * BLOCK


class GodDisc:
    def __init__(self, data_dir: Path):
        self.folder = data_dir
        self.pos = 0
        self.key = None
        self.data = b""

    def seek(self, pos: int):
        self.pos = pos

    def read(self, size: int) -> bytes:
        result = bytearray()
        while size:
            group, offset = divmod(self.pos, GROUP)
            part, table = divmod(group, 203)
            if self.key != group:
                path = self.folder / f"Data{part:04d}"
                with path.open("rb") as stream:
                    stream.seek(table * 20)
                    expected = stream.read(20)
                    stream.seek((1 + table * 205) * BLOCK)
                    hashes = stream.read(BLOCK)
                    data = stream.read(GROUP)
                if hashlib.sha1(hashes).digest() != expected or len(data) % BLOCK:
                    raise ValueError(f"{path}: invalid table {table}")
                self.data, self.key = data, group
            count = min(size, len(self.data) - offset)
            if count <= 0:
                raise EOFError(self.pos)
            result.extend(self.data[offset:offset + count])
            size -= count
            self.pos += count
        return bytes(result)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--data-dir", type=Path, default=ROOT.parent / "49470804" / "00007000" / "08E4294A5AE13A903BAF.data")
    ap.add_argument("--out", type=Path, default=ROOT / "app" / "assets")
    ap.add_argument("--include-sysupdate", action="store_true")
    args = ap.parse_args()

    disc = GodDisc(args.data_dir)
    root_sector, root_size = iso.read_volume_descriptor(disc, 0)
    files = [(p, e) for p, e in iso.walk(disc, 0, root_sector, root_size) if not e["is_dir"]]
    files.sort(key=lambda pair: pair[1]["sector"])

    args.out.mkdir(parents=True, exist_ok=True)
    for rel, entry in files:
        if not args.include_sysupdate and rel.lower().startswith("$systemupdate/"):
            continue
        dest = Path(iso._safe_destination(str(args.out), rel))
        if rel.lower() == "default.xex":
            dest = args.out / "default.xex"
        if dest.exists() and dest.stat().st_size == entry["size"]:
            print(f"SKIP (exists): {rel} ({entry['size']:,} B)", flush=True)
            continue
        print(f"EXTRACT: {rel} ({entry['size']:,} B) -> {dest}", flush=True)
        temp = dest.with_name(dest.name + ".partial")
        dest.parent.mkdir(parents=True, exist_ok=True)
        iso.extract_file(disc, 0, entry, temp)
        temp.replace(dest)
    print("DONE.", flush=True)


if __name__ == "__main__":
    main()
