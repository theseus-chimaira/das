#!/usr/bin/env python3
"""Build a DOVL01 bundle and its trusted resident manifest assembly.

Link the resident image first with an equally sized placeholder manifest.
Link every overlay at the exported window address against the resident
map, then replace only the manifest's words and relink the resident image.
The build must verify that the resident addresses did not change.
"""
import argparse
import hashlib
from pathlib import Path
import struct
import subprocess

MASK = (1 << 36) - 1
HALF = (1 << 18) - 1
MAGIC = 0o445766542021
DXR = 0o447062
TX2 = 0o647022
HEADER = 4
RECORD = 4


def words(path):
    raw = path.read_bytes()
    if len(raw) % 8:
        raise ValueError(f"{path}: partial word")
    result = [v for v, in struct.iter_unpack("<Q", raw)]
    if any(v > MASK for v in result):
        raise ValueError(f"{path}: noncanonical word")
    return result


def pack(values):
    return b"".join(struct.pack("<Q", v) for v in values)


def checksum(values):
    h = 1
    for v in values:
        h = ((((h << 5) | (h >> 31)) & MASK) ^ v) + 0o10001
        h &= MASK
    return h


def read_map(path):
    result = {}
    for line in path.read_text(encoding="ascii").splitlines():
        fields = line.split()
        if len(fields) != 2:
            raise ValueError("unexpected DLINK map row: " + line)
        name, addr = fields
        if name in result:
            raise ValueError("duplicate map symbol: " + name)
        result[name] = int(addr, 8)
    return result


def write_manifest(path, values):
    path.write_text(
        "\t.data\n\t.globl das_overlay_manifest_v1\n"
        "das_overlay_manifest_v1:\n" +
        "".join(f"\t.word 0o{v:012o}\n" for v in values),
        encoding="ascii")


def resident_layout(image, symbols, capacity, count, max_user_words):
    """Check that the reserved logical range really belongs to resident BSS."""
    v = words(image)
    if len(v) < 4 or v[0] >> 18 != DXR:
        raise ValueError("resident must be a fixed-base DXR2")
    n, bss = v[1] >> 18, v[1] & 0o77777
    if (v[2] & HALF) != TX2 or len(v) != 3 + n + (n + 35) // 36:
        raise ValueError("invalid resident DXR2 extent")
    if any(v[3+n:]) or symbols.get("_start") != 0o20:
        raise ValueError("resident must be fixed at logical origin 020")
    if v[1] & (HALF ^ 0o77777) or v[2] >> 18 > n:
        raise ValueError("resident must be a private uncompressed image")
    base = symbols["das_overlay_window_v1"]
    manifest = symbols["das_overlay_manifest_v1"] - 0o20
    if (not 0o20 + n <= base or base + capacity > 0o20 + n + bss or
            not 0 <= manifest <= n - HEADER - count * RECORD):
        raise ValueError("window/manifest outside resident reserved ranges")
    for name, addr in symbols.items():
        if name != "das_overlay_window_v1" and base <= addr < base + capacity:
            raise ValueError("resident symbol overlaps window: " + name)
    # Include origin and page rounding in this static limit. Kernel-side
    # allocations and actual stack high water are separate guest tests.
    rounded = (0o20 + n + bss + 1024 + 1023) & ~1023
    if rounded > max_user_words:
        raise ValueError(f"rounded resident extent {rounded} exceeds user budget {max_user_words}")
    return v, manifest, rounded


def verify(args):
    old_map = read_map(args.resident_map)
    new_map = read_map(args.final_map)
    if old_map != new_map:
        raise ValueError("resident symbols moved after manifest replacement")
    bundle = words(args.verify_bundle)
    if len(bundle) < HEADER or bundle[0] != MAGIC:
        raise ValueError("invalid bundle")
    count, total = bundle[3] >> 18, bundle[3] & HALF
    capacity = bundle[2] & HALF
    if (not 1 <= count <= 16 or total != len(bundle) or
            bundle[2] >> 18 != old_map["das_overlay_window_v1"]):
        raise ValueError("invalid bundle header")
    end = HEADER + count * RECORD
    if end >= total:
        raise ValueError("invalid bundle directory")
    pos = end
    for idx in range(count):
        off, size, entry, check = bundle[HEADER + idx * RECORD:
                                         HEADER + (idx + 1) * RECORD]
        if (off != pos or not 0 < size <= capacity or entry >= size or
                off + size > total or checksum(bundle[off:off+size]) != check):
            raise ValueError("invalid bundle extent or checksum")
        pos += size
    if pos != total:
        raise ValueError("unexpected bundle tail")
    old, start, rounded = resident_layout(args.resident_image, old_map,
                                          capacity, count, args.max_user_words)
    new, final_start, final_rounded = resident_layout(args.final_image,
                                          new_map, capacity, count, args.max_user_words)
    start += 3
    if (final_start != start - 3 or rounded != final_rounded or
            len(old) != len(new) or any(old[start:start+end]) or
            new[start:start+end] != bundle[:end] or
            old[:start] != new[:start] or old[start+end:] != new[start+end:]):
        raise ValueError("resident relink changed more than manifest words")
    print(f"DOVL01 resident verified: rounded user extent {rounded} words")


def build(args):
    symbols = read_map(args.resident_map)
    base = symbols["das_overlay_window_v1"]
    count = len(args.objects)
    cap = args.capacity
    if not 1 <= count <= 16 or not 0o20 <= base < 0o40000:
        raise ValueError("overlay count or base out of range")
    if not 0 < cap <= 0o40000 - base:
        raise ValueError("overlay window exceeds logical limit")
    resident_layout(args.resident_image, symbols, cap, count, args.max_user_words)
    args.out.mkdir(parents=True, exist_ok=False)
    images = []
    directory = []
    offset = HEADER + count * RECORD
    for idx, obj in enumerate(args.objects):
        target = args.out / f"overlay-{idx}-v1.dxr"
        # Link from the object, rather than trusting a DXR whose original
        # link base is not encoded in its header.
        subprocess.run([str(args.dlink), "-b", f"{base:o}", "-A",
                        str(args.resident_map), "--pure", "-o",
                        str(target), "-M", str(target.with_suffix(".map")),
                        str(obj)], check=True)
        v = words(target)
        if len(v) < 4 or v[0] >> 18 != DXR:
            raise ValueError("bad linked DXR2")
        length, bss = v[1] >> 18, v[1] & 0o77777
        entry = v[0] & HALF
        if not 0 < length <= cap:
            raise ValueError(f"{obj}: overlay length {length} outside window capacity {cap}")
        if (entry >= length or bss or
                v[2] != ((length << 18) | TX2) or
                len(v) != 3 + length + (length + 35) // 36 or
                any(v[3 + length:])):
            raise ValueError("overlay must contain fixed-base TEXT only")
        image = v[3:3 + length]
        directory += [offset, length, entry, checksum(image)]
        images += image
        offset += length
    if offset > HALF:
        raise ValueError("bundle too large for v1")
    digest = hashlib.sha256(args.resident_map.read_bytes() +
                            pack(directory + images)).digest()
    identity = int.from_bytes(digest[:5], "big") & MASK
    manifest = [MAGIC, identity, (base << 18) | cap,
                (count << 18) | offset] + directory
    (args.out / "DOVL01").write_bytes(pack(manifest + images))
    write_manifest(args.out / "manifest-v1.s", manifest)
    print(f"DOVL01: base={base:06o} capacity={cap} "
          f"overlays={count} file_words={offset} identity={identity:012o}")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--placeholder", type=Path)
    p.add_argument("--count", type=int)
    p.add_argument("--resident-map", type=Path)
    p.add_argument("--resident-image", type=Path)
    p.add_argument("--verify-bundle", type=Path)
    p.add_argument("--final-map", type=Path)
    p.add_argument("--final-image", type=Path)
    p.add_argument("--capacity", type=int)
    p.add_argument("--max-user-words", type=int, default=16384)
    p.add_argument("--dlink", type=Path)
    p.add_argument("--out", type=Path)
    p.add_argument("objects", nargs="*", type=Path)
    a = p.parse_args()
    if not 1024 <= a.max_user_words <= 16384 or a.max_user_words % 1024:
        p.error("user budget must be a whole 1K allocation within 16K")
    if a.placeholder is not None:
        if a.count is None or not 1 <= a.count <= 16 or a.objects:
            p.error("placeholder requires count 1..16 and no objects")
        write_manifest(a.placeholder, [0] * (HEADER + RECORD * a.count))
    elif a.verify_bundle is not None:
        if None in (a.resident_map, a.resident_image, a.final_map, a.final_image):
            p.error("verify requires old and final resident map/image")
        verify(a)
    else:
        if None in (a.resident_map, a.resident_image, a.capacity, a.dlink, a.out) or not a.objects:
            p.error("bundle requires map, capacity, linker, output and objects")
        build(a)


if __name__ == "__main__":
    main()
