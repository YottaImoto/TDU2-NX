use lzxd::{Lzxd, WindowSize};
use rayon::prelude::*;
use std::collections::HashSet;
use std::env;
use std::fs::{self, File};
use std::io::{Read, Seek, SeekFrom};
use std::path::{Path, PathBuf};
use std::sync::atomic::{AtomicUsize, Ordering};
use std::sync::Mutex;
use std::time::Instant;
use xxhash_rust::xxh3::xxh3_64;

#[derive(Debug, Clone, Copy)]
struct BigEntry {
    uncomp_size: u32,
    comp_size: u32,
    offset: u32,
}

fn read_be_u32(buf: &[u8], off: usize) -> u32 {
    u32::from_be_bytes([buf[off], buf[off + 1], buf[off + 2], buf[off + 3]])
}

fn read_be_u16(buf: &[u8], off: usize) -> u16 {
    u16::from_be_bytes([buf[off], buf[off + 1]])
}

fn parse_xmbf_map(path: &Path) -> Result<Vec<BigEntry>, String> {
    let data = fs::read(path).map_err(|e| format!("read {}: {}", path.display(), e))?;
    if data.len() < 28 || &data[0..4] != b"XMBF" {
        return Err(format!("{} is not XMBF", path.display()));
    }
    let data_off = read_be_u32(&data, 16) as usize;
    if data_off + 20 > data.len() {
        return Err(format!("{} truncated data_off", path.display()));
    }
    let _ver = read_be_u32(&data, data_off);
    let _h_cnt = read_be_u32(&data, data_off + 4) as usize;
    let _h_off = read_be_u32(&data, data_off + 8) as usize;
    let f_cnt = read_be_u32(&data, data_off + 12) as usize;
    let f_off = read_be_u32(&data, data_off + 16) as usize;
    let table_start = data_off + f_off;
    if table_start + f_cnt * 12 > data.len() {
        return Err(format!("{} truncated file table", path.display()));
    }
    let mut entries = Vec::with_capacity(f_cnt);
    for i in 0..f_cnt {
        let base = table_start + i * 12;
        entries.push(BigEntry {
            uncomp_size: read_be_u32(&data, base),
            comp_size: read_be_u32(&data, base + 4),
            offset: read_be_u32(&data, base + 8),
        });
    }
    Ok(entries)
}

fn try_decompress_xmem_lzx(src: &[u8], expected_uncomp: usize, win: WindowSize) -> Option<Vec<u8>> {
    let mut dec = Lzxd::new(win);
    let mut out = Vec::with_capacity(expected_uncomp);
    let mut pos = 0usize;

    while pos < src.len() && out.len() < expected_uncomp {
        if pos + 2 > src.len() {
            break;
        }
        let (uncomp_chunk, comp_chunk) = if src[pos] == 0xFF {
            if pos + 5 > src.len() {
                return None;
            }
            let u = read_be_u16(src, pos + 1) as usize;
            let c = read_be_u16(src, pos + 3) as usize;
            pos += 5;
            (u, c)
        } else {
            let c = read_be_u16(src, pos) as usize;
            pos += 2;
            (0x8000usize, c)
        };
        if comp_chunk == 0 || uncomp_chunk == 0 {
            break;
        }
        if pos + comp_chunk > src.len() {
            return None;
        }
        let chunk_slice = &src[pos..pos + comp_chunk];
        pos += comp_chunk;
        match dec.decompress_next(chunk_slice, uncomp_chunk) {
            Ok(bytes) => out.extend_from_slice(bytes),
            Err(_) => return None,
        }
    }
    if out.len() == expected_uncomp {
        Some(out)
    } else {
        None
    }
}

fn decompress_entry(src: &[u8], expected_uncomp: usize) -> Option<Vec<u8>> {
    // Try common Xbox 360 XMemDecompress window sizes (64KB / 128KB / 32KB / 256KB)
    for win in [
        WindowSize::KB64,
        WindowSize::KB128,
        WindowSize::KB32,
        WindowSize::KB256,
        WindowSize::KB512,
    ] {
        if let Some(out) = try_decompress_xmem_lzx(src, expected_uncomp, win) {
            return Some(out);
        }
    }
    // Check if raw/uncompressed
    if src.len() == expected_uncomp {
        return Some(src.to_vec());
    }
    None
}

/// Scans `data` for valid Xbox 360 Xenos shader containers (0x102A11xx / 0x102A10xx / 0x102A0Exx),
/// matching tools/renut_shader_dump.py `find_shader_headers(aligned=False)`.
fn find_and_extract_shaders(data: &[u8]) -> Vec<(&'static str, u64, Vec<u8>)> {
    let mut results = Vec::new();
    let len = data.len();
    if len < 0x24 {
        return results;
    }
    let mut o = 0usize;
    while o + 0x24 <= len {
        // Fast scan for 0x10 0x2A
        if data[o] != 0x10 || data[o + 1] != 0x2A {
            o += 1;
            continue;
        }
        let ver = data[o + 2];
        if ver != 0x11 && ver != 0x10 && ver != 0x0E {
            o += 1;
            continue;
        }
        let virt = read_be_u32(data, o + 4) as usize;
        let phys = read_be_u32(data, o + 8) as usize;
        let mut valid = false;

        if ver == 0x0E {
            let defs = read_be_u32(data, o + 12) as usize;
            let consts = read_be_u32(data, o + 16) as usize;
            let info = read_be_u32(data, o + 20) as usize;
            if virt >= 0x18
                && virt < 0x10000
                && phys > 0
                && phys < 0x100000
                && o + virt + phys <= len
                && defs < virt
                && consts < virt
                && info >= 0x18
                && info < virt
            {
                valid = true;
            }
        } else {
            let ct = read_be_u32(data, o + 0x10) as usize;
            let dt = read_be_u32(data, o + 0x14) as usize;
            let so = read_be_u32(data, o + 0x18) as usize;
            if virt >= 0x24
                && virt < 0x10000
                && phys > 0
                && phys < 0x100000
                && o + virt + phys <= len
                && ct < virt
                && dt < virt
                && so >= 0x24
                && so + 8 <= virt
            {
                let poff = read_be_u32(data, o + so) as usize;
                let psize = read_be_u32(data, o + so + 4) as usize;
                if poff.checked_add(psize) == Some(phys) {
                    valid = true;
                }
            }
        }

        if valid {
            let total = virt + phys;
            let blob = &data[o..o + total];
            let kind = if (data[o + 3] & 1) != 0 { "vs" } else { "ps" };
            let hash = xxh3_64(blob);
            results.push((kind, hash, blob.to_vec()));
            o += total;
        } else {
            o += 1;
        }
    }
    results
}

fn main() {
    let args: Vec<String> = env::args().collect();
    if args.len() < 3 {
        eprintln!("Usage: tdu2_shader_extract <game_root> <out_shader_dump_dir>");
        std::process::exit(1);
    }
    let game_root = PathBuf::from(&args[1]);
    let out_dir = PathBuf::from(&args[2]);
    fs::create_dir_all(&out_dir).expect("create out_dir");

    let start = Instant::now();

    // Load already-existing shader names so we can report new vs existing accurately
    let mut existing = HashSet::new();
    if let Ok(rd) = fs::read_dir(&out_dir) {
        for e in rd.flatten() {
            if let Some(name) = e.file_name().to_str() {
                if name.ends_with(".bin") {
                    existing.insert(name.to_string());
                }
            }
        }
    }
    let initial_count = existing.len();
    let seen = Mutex::new(existing);
    let new_vs = AtomicUsize::new(0);
    let new_ps = AtomicUsize::new(0);
    let total_found_hits = AtomicUsize::new(0);

    for idx in 0..=2 {
        let map_path = game_root.join(format!("bigfile{}.map", idx));
        let big_path = game_root.join(format!("bigfile{}.big", idx));
        if !map_path.exists() || !big_path.exists() {
            continue;
        }
        let entries = parse_xmbf_map(&map_path).expect("parse map");
        let n_entries = entries.len();
        let decomp_ok = AtomicUsize::new(0);
        let decomp_fail = AtomicUsize::new(0);
        let big_bytes = AtomicUsize::new(0);

        println!(
            "Scanning bigfile{}.big ({} entries)...",
            idx, n_entries
        );

        // Quick probe of entry 0 to verify decompression and print its magic
        {
            let mut f = File::open(&big_path).expect("open big");
            let e0 = entries.iter().min_by_key(|e| e.offset).unwrap();
            let mut buf = vec![0u8; e0.comp_size as usize];
            f.seek(SeekFrom::Start(e0.offset as u64)).unwrap();
            f.read_exact(&mut buf).unwrap();
            match decompress_entry(&buf, e0.uncomp_size as usize) {
                Some(dec) => {
                    let preview: String = dec.iter().take(16).map(|b| format!("{:02X}", b)).collect();
                    println!("  probe entry@0 OK ({} -> {} B, head={})", e0.comp_size, dec.len(), preview);
                }
                None => {
                    println!("  probe entry@0 FAILED ({} -> {} B, head={:02X?})", e0.comp_size, e0.uncomp_size, &buf[..buf.len().min(16)]);
                }
            }
        }

        // Parallel scan across all entries (each thread opens its own File handle for zero contention)
        entries.par_chunks(64).for_each(|chunk| {
            let mut f = File::open(&big_path).expect("open bigfile");
            let mut comp_buf = Vec::new();
            for e in chunk {
                if e.comp_size == 0 || e.uncomp_size == 0 {
                    continue;
                }
                // Skip gigantic audio/video/world streaming blobs > 64 MB only if needed? No, 64MB is fine!
                comp_buf.resize(e.comp_size as usize, 0);
                if f.seek(SeekFrom::Start(e.offset as u64)).is_err()
                    || f.read_exact(&mut comp_buf).is_err()
                {
                    decomp_fail.fetch_add(1, Ordering::Relaxed);
                    continue;
                }
                let raw = match decompress_entry(&comp_buf, e.uncomp_size as usize) {
                    Some(d) => {
                        decomp_ok.fetch_add(1, Ordering::Relaxed);
                        big_bytes.fetch_add(d.len(), Ordering::Relaxed);
                        d
                    }
                    None => {
                        decomp_fail.fetch_add(1, Ordering::Relaxed);
                        // Also scan raw bytes just in case entry is uncompressed with different header
                        comp_buf.clone()
                    }
                };
                let shaders = find_and_extract_shaders(&raw);
                if !shaders.is_empty() {
                    total_found_hits.fetch_add(shaders.len(), Ordering::Relaxed);
                    let mut guard = seen.lock().unwrap();
                    for (kind, hash, blob) in shaders {
                        let name = format!("{}_{:016x}.bin", kind, hash);
                        if guard.insert(name.clone()) {
                            let path = out_dir.join(&name);
                            fs::write(&path, &blob).expect("write shader");
                            if kind == "vs" {
                                new_vs.fetch_add(1, Ordering::Relaxed);
                            } else {
                                new_ps.fetch_add(1, Ordering::Relaxed);
                            }
                        }
                    }
                }
            }
        });

        println!(
            "  bigfile{}: decomp_ok={}, decomp_fail={}, scanned={:.1} MB",
            idx,
            decomp_ok.load(Ordering::Relaxed),
            decomp_fail.load(Ordering::Relaxed),
            big_bytes.load(Ordering::Relaxed) as f64 / (1024.0 * 1024.0)
        );
    }

    let final_count = seen.lock().unwrap().len();
    println!(
        "\nDONE in {:.2}s! Total shader hits={}, initial={}, NEW vs={}, NEW ps={}, TOTAL unique={}",
        start.elapsed().as_secs_f64(),
        total_found_hits.load(Ordering::Relaxed),
        initial_count,
        new_vs.load(Ordering::Relaxed),
        new_ps.load(Ordering::Relaxed),
        final_count
    );
}
