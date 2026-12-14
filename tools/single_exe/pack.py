import hashlib
import os
import struct
import sys
import zlib


MAGIC = b"IRBDL001"


def main() -> int:
    if len(sys.argv) != 3:
        print("Usage: pack.py <stage_dir> <output_payload_bin>", file=sys.stderr)
        return 1

    stage_dir = os.path.abspath(sys.argv[1])
    out_path = os.path.abspath(sys.argv[2])

    files = []
    for root, _, filenames in os.walk(stage_dir):
        for name in sorted(filenames):
            full = os.path.join(root, name)
            rel = os.path.relpath(full, stage_dir).replace("\\", "/")
            files.append((rel, full))
    files.sort(key=lambda item: item[0])

    if not files:
        print("Stage directory is empty.", file=sys.stderr)
        return 1

    digest = hashlib.sha256()
    entries = []
    total_raw = 0
    total_comp = 0

    for rel, full in files:
        with open(full, "rb") as f:
            raw = f.read()
        comp = zlib.compress(raw, level=9)
        rel_bytes = rel.encode("utf-8")
        digest.update(rel_bytes)
        digest.update(struct.pack("<Q", len(raw)))
        digest.update(raw)
        entries.append((rel_bytes, len(raw), comp))
        total_raw += len(raw)
        total_comp += len(comp)

    tag = struct.unpack("<Q", digest.digest()[:8])[0]

    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    with open(out_path, "wb") as out:
        out.write(MAGIC)
        out.write(struct.pack("<QI", tag, len(entries)))
        for rel_bytes, raw_len, comp in entries:
            out.write(struct.pack("<H", len(rel_bytes)))
            out.write(rel_bytes)
            out.write(struct.pack("<QQ", raw_len, len(comp)))
            out.write(comp)

    print(
        f"Packed {len(entries)} files: {total_raw / (1024 * 1024):.2f} MB -> "
        f"{os.path.getsize(out_path) / (1024 * 1024):.2f} MB (tag={tag:016x})"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
