#!/usr/bin/env python3
"""Build a DOVL01/DOVL02 bundle and its trusted resident manifest assembly.

Link the resident image first with an equally sized placeholder manifest.
Link every overlay at the exported window address against the resident
map, then replace only the manifest's words and relink the resident image.
The build must verify that the resident addresses did not change.
"""
import argparse
import hashlib
import re
from pathlib import Path
import struct
import subprocess

MASK = (1 << 36) - 1
HALF = (1 << 18) - 1
MAGIC = 0o445766542021
STREAM_MAGIC = 0o445766542022
DXR = 0o447062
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


def write_manifest(path, values, symbol="das_overlay_manifest_v1"):
    path.write_text(
        f"\t.data\n\t.globl {symbol}\n{symbol}:\n" +
        "".join(f"\t.word 0o{v:012o}\n" for v in values),
        encoding="ascii")


def resident_layout(image, symbols, capacity, count, max_user_words,
                    dynamic=False, symbol="das_overlay_manifest_v1"):
    """Verify a static BSS window or a reserved-at-startup BRK window."""
    v = words(image)
    if len(v) < 4 or v[0] >> 18 != DXR:
        raise ValueError("resident must be a fixed-base DXR")
    n, bss = v[1] >> 18, v[1] & 0o77777
    if not 0 < (v[2] & HALF) <= 1024 or len(v) != 3 + n + (n + 35) // 36:
        raise ValueError("invalid resident DXR extent")
    if any(v[3+n:]) or symbols.get("_start") != 0o20:
        raise ValueError("resident must be fixed at logical origin 020")
    if v[1] & (HALF ^ 0o77777) or v[2] >> 18 > n:
        raise ValueError("resident must be a private uncompressed image")
    manifest = symbols[symbol] - 0o20
    if not 0 <= manifest <= n - HEADER - count * RECORD:
        raise ValueError("manifest outside resident image")
    rounded = (0o20 + n + bss + (v[2] & HALF) + 1023) & ~1023
    base = rounded if dynamic else symbols["das_overlay_window_v1"]
    if not 0 < capacity <= 0o40000 - base:
        raise ValueError("overlay window exceeds logical limit")
    if not dynamic and not 0o20 + n <= base <= 0o20 + n + bss - capacity:
        raise ValueError("window outside resident BSS")
    for name, addr in symbols.items():
        if (dynamic or name != "das_overlay_window_v1") and base <= addr < base + capacity:
            raise ValueError("resident symbol overlaps window: " + name)
    # Dynamic code is above the complete initial extent, including
    # the fixed EXEC stack. The caller must reserve it before heap use.
    extent = (base + capacity + 1023) & ~1023 if dynamic else rounded
    if extent > max_user_words:
        raise ValueError(f"rounded resident extent {extent} exceeds user budget {max_user_words}")
    return v, manifest, extent, base


def live_tail_limits(args, count, capacity):
    limits = {}
    for spec in args.live_tail:
        try:
            index, reserve = map(int, spec.split(":"))
        except ValueError as exc:
            raise ValueError("live tail requires index:words") from exc
        if not 0 <= index < count or not 0 < reserve < capacity or index in limits:
            raise ValueError("invalid or duplicate live tail reservation")
        limits[index] = capacity - reserve
    return limits


def stream_order(args, count):
    if args.stream_order is None:
        return None
    order = [int(x) for x in args.stream_order.split(",")]
    if sorted(order) != list(range(count)):
        raise ValueError("stream order must be a permutation of overlay IDs")
    return order


def verify(args):
    old_map = read_map(args.resident_map)
    new_map = read_map(args.final_map)
    if old_map != new_map:
        raise ValueError("resident symbols moved after manifest replacement")
    bundle = words(args.verify_bundle)
    if len(bundle) < HEADER or bundle[0] not in (MAGIC, STREAM_MAGIC):
        raise ValueError("invalid bundle")
    count, total = bundle[3] >> 18, bundle[3] & HALF
    capacity = bundle[2] & HALF
    if (not 1 <= count <= 16 or total != len(bundle) or
            capacity == 0):
        raise ValueError("invalid bundle header")
    end = HEADER + count * RECORD
    if end >= total:
        raise ValueError("invalid bundle directory")
    limits = live_tail_limits(args, count, capacity)
    order = stream_order(args, count)
    if (order is not None) != (bundle[0] == STREAM_MAGIC):
        raise ValueError("bundle version does not match stream order")
    directory = [None] * count
    pos = HEADER if order is not None else end
    for idx in order if order is not None else range(count):
        rec = pos if order is not None else HEADER + idx * RECORD
        off, size, entry, check = bundle[rec:rec+RECORD]
        expected = pos + RECORD if order is not None else pos
        if (off != expected or not 0 < size <= limits.get(idx, capacity) or
                entry >= size or off + size > total or
                checksum(bundle[off:off+size]) != check):
            raise ValueError("invalid bundle extent or checksum")
        directory[idx] = bundle[rec:rec+RECORD]
        pos = off + size
    if pos != total:
        raise ValueError("unexpected bundle tail")
    manifest = bundle[:HEADER] + [v for rec in directory for v in rec]
    old, start, rounded, base = resident_layout(args.resident_image, old_map,
                                          capacity, count, args.max_user_words,
                                          args.dynamic_window, args.manifest_symbol)
    new, final_start, final_rounded, final_base = resident_layout(args.final_image,
                                          new_map, capacity, count, args.max_user_words,
                                          args.dynamic_window, args.manifest_symbol)
    start += 3
    if (bundle[2] >> 18 != base or base != final_base or
            final_start != start - 3 or rounded != final_rounded or
            len(old) != len(new) or any(old[start:start+end]) or
            new[start:start+end] != manifest or
            old[:start] != new[:start] or old[start+end:] != new[start+end:]):
        raise ValueError("resident relink changed more than manifest words")
    name = "DOVL02" if order is not None else "DOVL01"
    print(f"{name} resident verified: rounded user extent {rounded} words")


def build(args):
    symbols = read_map(args.resident_map)
    count = len(args.objects)
    cap = args.capacity
    if not 1 <= count <= 16:
        raise ValueError("overlay count out of range")
    _, _, _, base = resident_layout(args.resident_image, symbols, cap, count,
        args.max_user_words, args.dynamic_window, args.manifest_symbol)
    args.out.mkdir(parents=True, exist_ok=False)
    limits = live_tail_limits(args, count, cap)
    order = stream_order(args, count)
    payloads = []
    entries = []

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
            raise ValueError("bad linked DXR")
        length, bss = v[1] >> 18, v[1] & 0o77777
        entry = v[0] & HALF
        if not 0 < length <= limits.get(idx, cap):
            raise ValueError(f"{obj}: overlay length {length} exceeds allowed {limits.get(idx, cap)} (live tail)")
        if (entry >= length or bss or
                v[2] >> 18 != length or not 0 < (v[2] & HALF) <= 1024 or
                len(v) != 3 + length + (length + 35) // 36 or
                any(v[3 + length:])):
            raise ValueError("overlay must contain fixed-base TEXT only")
        image = v[3:3 + length]
        payloads.append(image)
        entries.append(entry)
    directory = [None] * count
    images = []
    offset = HEADER if order is not None else HEADER + count * RECORD
    for idx in order if order is not None else range(count):
        image = payloads[idx]
        if order is not None:
            offset += RECORD
        rec = [offset, len(image), entries[idx], checksum(image)]
        directory[idx] = rec
        if order is not None:
            images += rec
        images += image
        offset += len(image)
    directory = [v for rec in directory for v in rec]
    if offset > HALF:
        raise ValueError("bundle too large for v1")
    digest = hashlib.sha256(args.resident_map.read_bytes() +
                            pack(directory + images)).digest()
    identity = int.from_bytes(digest[:5], "big") & MASK
    manifest = [STREAM_MAGIC if order is not None else MAGIC, identity, (base << 18) | cap,
                (count << 18) | offset] + directory
    name = "DOVL02" if order is not None else "DOVL01"
    (args.out / name).write_bytes(pack(
        (manifest[:HEADER] if order is not None else manifest) + images))
    write_manifest(args.out / "manifest-v1.s", manifest, args.manifest_symbol)
    print(f"{name}: base={base:06o} capacity={cap} "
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
    p.add_argument("--dynamic-window", action="store_true",
                   help="fixed base at initial rounded EXEC BRK, reserved by caller")
    p.add_argument("--manifest-symbol", default="das_overlay_manifest_v1")
    p.add_argument("--stream-order",
                   help="DOVL02 physical payload order as comma-separated logical IDs")
    p.add_argument("--live-tail", action="append", default=[], metavar="INDEX:WORDS",
                   help="reserve a live tail for this overlay and verify its payload bound")
    p.add_argument("--max-user-words", type=int, default=16384)
    p.add_argument("--dlink", type=Path)
    p.add_argument("--out", type=Path)
    p.add_argument("objects", nargs="*", type=Path)
    a = p.parse_args()
    if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", a.manifest_symbol):
        p.error("invalid manifest symbol")
    if not 1024 <= a.max_user_words <= 16384 or a.max_user_words % 1024:
        p.error("user budget must be a whole 1K allocation within 16K")
    if a.placeholder is not None:
        if a.count is None or not 1 <= a.count <= 16 or a.objects:
            p.error("placeholder requires count 1..16 and no objects")
        write_manifest(a.placeholder, [0] * (HEADER + RECORD * a.count), a.manifest_symbol)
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
