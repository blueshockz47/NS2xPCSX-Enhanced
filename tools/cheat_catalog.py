#!/usr/bin/env python3
"""Build a standalone CC BY-SA catalog from exact Libretro / Redump names."""
from collections import defaultdict
from pathlib import Path
import re
import sys
import unicodedata

SERIAL = re.compile(r"[A-Z]{4}-?[0-9]{5}")
PAIR = re.compile(r"[0-9A-Fa-f]{8}\+[0-9A-Fa-f]{4}")
BANNED = re.compile(r"\b(master|enable code|must be on|anti.?codes?|protection)\b", re.I)


def canonical_name(text):
    return unicodedata.normalize("NFC", text.strip()).casefold()


def payload(raw):
    parts = raw.split("+")
    if len(parts) % 2 or not (2 <= len(parts) <= 64):
        return None
    guarded = False
    for i in range(0, len(parts), 2):
        a, v = parts[i:i+2]
        if not PAIR.fullmatch(a + "+" + v):
            return None
        address, value = int(a, 16), int(v, 16)
        op, offset = address >> 24, address & 0xFFFFFF
        condition = op in (0xD0, 0xD1, 0xD2, 0xD3, 0xE0, 0xE1, 0xE2, 0xE3)
        if op not in (0x30, 0x80) and not condition:
            return None
        if offset >= 0x200000 or ((op == 0x80 or 0xD0 <= op <= 0xD3) and offset % 2):
            return None
        if (op == 0x30 or 0xE0 <= op <= 0xE3) and value > 255:
            return None
        if condition and (guarded or i + 2 >= len(parts)):
            return None
        guarded = condition
    return raw.upper()


def main(source, output):
    dat = (source / "metadat/redump/Sony - PlayStation.dat").read_text(encoding="utf-8-sig")
    by_name, by_serial = defaultdict(set), defaultdict(set)
    for block in re.split(r"(?m)^game \(\s*$", dat)[1:]:
        name = re.search(r'^\s*name\s+"([^"\r\n]+)"', block, re.M)
        serial = re.search(r'^\s*serial\s+"([^"\r\n]+)"', block, re.M)
        if not (name and serial):
            continue
        key = canonical_name(name[1])
        for token in re.findall(r"(?<![A-Z0-9])[A-Z]{4}-?[0-9]{5}(?![A-Z0-9])", serial[1].upper()):
            if SERIAL.fullmatch(token):
                token = token.replace("-", "")
                by_name[key].add(token)
                by_serial[token].add(key)
    cheats = defaultdict(dict)
    for path in sorted((source / "cht/Sony - PlayStation").glob("* (GameShark).cht")):
        name = canonical_name(path.stem.removesuffix(" (GameShark)"))
        ids = by_name[name]
        if len(ids) != 1:
            continue
        serial = next(iter(ids))
        if by_serial[serial] != {name}:
            continue  # Same serial reused by another disc/revision; do not guess.
        fields = defaultdict(dict)
        for n, field, value in re.findall(r'^cheat([0-9]+)_(desc|code)\s*=\s*"([^"\r\n]*)"\s*$', path.read_text(encoding="utf-8-sig", errors="replace"), re.M):
            fields[int(n)][field] = value
        if any(BANNED.search(f.get("desc", "")) for f in fields.values()):
            continue  # A master code may be a dependency of any entry in this file.
        for n in sorted(fields):
            f = fields[n]
            label = " ".join(f.get("desc", "").split())
            code = payload(f.get("code", ""))
            if label and "\ufffd" not in label and len(label.encode()) <= 160 and code and len(cheats[serial]) < 256:
                cheats[serial].setdefault(code, label)
    rows = [f"{serial}\t{title}\t{code}\n" for serial, entries in sorted(cheats.items()) for code, title in entries.items()]
    if not rows:
        raise SystemExit("No usable PS1 cheats")
    output.write_text("NS2XPCSX-CHEATS-1\n" + "".join(rows), encoding="utf-8", newline="\n")
    print(f"PS1 cheats: {len(rows)} groups across {sum(bool(v) for v in cheats.values())} disc serials")


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
