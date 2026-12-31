#!/usr/bin/env python3
"""join.py [PROGRAM] [-o FILE] [-v]

Compiles the decompiled files of the game, puts every piece at its place in the executable of the American version
(SLUS_214.23) as the linker did, and compares each byte with PROGRAM. What the source does not contain yet is taken from
PROGRAM and counted. See README.md.

Without PROGRAM, each piece is compared with its checksum in pieces.csv; for this nobody needs the game. --record writes
that table, only if the joined file is identical.

Exit code: 0 if the joined file is identical, 1 if something differs."""

import argparse
import bisect
import collections
import concurrent.futures
import csv
import hashlib
import itertools
import os
import struct
import sys
import tempfile

import compare
import elf
import vuas

# In these functions our assembler puts a nop at this offset that the original does not have. Why is not known yet
EXTRA_NOPS = {0x165F40: 0x174, 0x308338: 0x4CC, 0x34AF20: 0x914}
LAYOUT = compare.HERE + "/layout.csv"
SYMBOLS = compare.HERE + "/symbols.csv"
PIECES = compare.HERE + "/pieces.csv"

Piece = collections.namedtuple("Piece", "offset size address")


def compiled(source, folders, count):
    with tempfile.TemporaryDirectory(prefix="join-") as work:
        return elf.ObjectFile(compare.compile_file(source, folders, count, work))


def read_table(path, *numbers):
    with open(path) as f:
        return [{k: int(v, 16) if k in numbers else v for k, v in r.items()} for r in csv.DictReader(f)]


class VectorPrograms:
    """The files for the assembler of the vector units (.dsm) and the places of their sections"""

    def __init__(self, layout):
        with open(compare.HERE + "/not_built.txt") as f:
            paths = [compare.ROOT + "/src/" + l.strip() for l in f if l.strip().endswith(".dsm")]
        self.files = {os.path.splitext(os.path.basename(p))[0]: vuas.assemble(p) for p in paths}
        self.pieces = [r for r in layout if r["file"] in self.files]
        self.addresses = {n: self.place(f, *o.labels[n]) for f, o in self.files.items() for n in o.exported}

    def place(self, file, section, offset):
        pieces = [r for r in self.pieces if (r["file"], r["section"]) == (file, section) and r["offset"] <= offset]
        if pieces:
            r = max(pieces, key=lambda r: r["offset"])
            return r["address"] + offset - r["offset"]
        sys.exit("%s.dsm: no place for %s + %x in layout.csv" % (file, section, offset))

    def parts(self):
        for r in self.pieces:
            o = self.files[r["file"]]
            data = bytearray(o.sections[r["section"]])
            for section, offset, name in o.words:
                if section == r["section"]:
                    struct.pack_into("<I", data, offset, self.place(r["file"], *o.labels[name]))
            yield r["address"], bytes(data[r["offset"] : r["offset"] + r["size"]]), r["file"]


class Linker:
    def __init__(self, objects, tables, layout, symbols):
        self.objects = objects
        self.addresses = dict(symbols)  # names that the source uses but does not define, or whose section has no place
        self.functions = {}  # by name; those of one file: by file and name
        self.pieces = collections.defaultdict(list)  # file, section -> pieces, in the order of the offsets
        self.kept = []  # (file, section number, piece)
        self.problems = []
        starts = {address for table in tables.values() for address, _ in table.values()}
        for file, table in tables.items():
            for name, (address, _) in table.items():
                self.functions.setdefault(name, address)
                self.functions[file, name] = address

        for file, o in objects.items():
            by_section = collections.defaultdict(list)
            for s in o.symbols:
                if s.kind == elf.FUNC and s.section is not None:
                    by_section[s.section].append((s.value, s.name))
            for section, found in by_section.items():
                found.sort()
                ends = [f[0] for f in found[1:]] + [o.sections[section].size]
                for (start, name), end in zip(found, ends):
                    if name not in tables[file] and o.sections[section].name == ".text":
                        continue
                    address = self.functions.get((file, name), self.functions.get(name))
                    if address is None:
                        continue
                    size = end - start
                    if name in tables[file]:
                        extra = 4 if address in EXTRA_NOPS else 0
                        if address + size - extra not in starts:  # else with the padding up to the next function
                            size = min(size, 4 * tables[file][name][1] + extra)
                    pieces = [Piece(start, size, address)]
                    if name in tables[file] and address in EXTRA_NOPS:
                        n = EXTRA_NOPS[address]
                        pieces = [Piece(start, n, address), Piece(start + n + 4, size - n - 4, address + n)]
                    self.pieces[file, section] += pieces
                    if name in tables[file]:
                        self.kept += [(file, section, p) for p in pieces]
        for r in layout:
            o = objects[r["file"]]
            section = next((i for i, s in enumerate(o.sections) if s.name == r["section"]), None)
            if section is None:
                self.problems.append("%s has no section %s" % (r["file"], r["section"]))
                continue
            piece = Piece(r["offset"], r["size"], r["address"])
            self.pieces[r["file"], section].append(piece)
            if o.sections[section].type != elf.NOBITS:
                self.kept.append((r["file"], section, piece))
        for p in self.pieces.values():
            p.sort()
        self.defined = {}
        for file, o in objects.items():
            for s in o.symbols:
                if not s.local and s.section is not None and not o.sections[s.section].flags & elf.CODE:
                    self.defined.setdefault(s.name, (file, s.section, s.value))

    def place(self, file, section, offset):
        """address of a part of a section"""
        pieces = self.pieces.get((file, section))
        if not pieces:
            return None
        # an address between two pieces is counted from the nearest one
        distance = lambda p: 0 if p.offset <= offset < p.offset + p.size else 1 + min(
            abs(offset - p.offset), abs(offset - p.offset - p.size)
        )
        p = min(pieces, key=distance)
        return p.address + offset - p.offset

    def value(self, file, symbol, addend):
        if symbol.kind == elf.SECTION:
            address, addend = self.place(file, symbol.section, addend), 0
        elif symbol.section is not None:
            address = self.functions.get((file, symbol.name))
            if address is None and not symbol.local:  # the linker kept one of the copies of an inline function
                address = self.functions.get(symbol.name)
            if address is None:
                address = self.place(file, symbol.section, symbol.value)
        elif symbol.name in self.functions:
            address = self.functions[symbol.name]
        elif symbol.name in self.defined:
            address = self.place(*self.defined[symbol.name])
        else:
            address = None
        if address is None:
            address = self.addresses.get(symbol.name)
        if address is None:
            text = "%s: the place of %s is not known" % (file, symbol.name or self.objects[file].sections[symbol.section].name)
            if text not in self.problems:
                self.problems.append(text)
            return 0
        return address + addend

    def relocated(self, file, section):
        """The bytes of a section with the addresses in all parts that were kept"""
        o = self.objects[file]
        data = bytearray(o.sections[section].data)
        kept = sorted(p for f, s, p in self.kept if f == file and s == section)
        starts = [p.offset for p in kept]
        upper, lower = collections.defaultdict(list), collections.defaultdict(list)
        for offset, (kind, symbol) in sorted(o.relocations.get(section, {}).items()):
            p = kept[bisect.bisect(starts, offset) - 1]
            if not p.offset <= offset < p.offset + p.size:
                continue  # in a function that the linker removed
            word = struct.unpack_from("<I", data, offset)[0]
            if kind == compare.R_32:
                word = self.value(file, symbol, word)
            elif kind == compare.R_26:
                word = word & 0xFC000000 | self.value(file, symbol, (word & 0x3FFFFFF) << 2) >> 2 & 0x3FFFFFF
            elif kind == compare.R_GPREL16:
                # the assembler counts from its own $gp for symbols of this file
                addend = compare.signed(word) + (o.gp if symbol.local else 0)
                distance = self.value(file, symbol, addend) - compare.GP
                if not -0x8000 <= distance < 0x8000:
                    self.problems.append("%s: %s is too far from $gp" % (file, symbol.name))
                word = word & 0xFFFF0000 | distance & 0xFFFF
            elif kind == compare.R_HI16:
                upper[symbol].append((offset, word))
            elif kind == compare.R_LO16:
                lower[symbol].append((offset, word))
            struct.pack_into("<I", data, offset, word & 0xFFFFFFFF)

        # branches over a nop that is left out
        for before, after in zip(kept, kept[1:]):
            if before.address + before.size == after.address and before.offset + before.size + 4 == after.offset:
                for p in before, after:
                    for offset in range(p.offset, p.offset + p.size, 4):
                        word = struct.unpack_from("<I", data, offset)[0]
                        target = offset + 4 + 4 * compare.signed(word)
                        if compare.is_branch(word) and (offset < after.offset) != (target < after.offset - 4):
                            change = -1 if offset < after.offset else 1
                            struct.pack_into("<H", data, offset, word + change & 0xFFFF)

        # The two halves of an address: the lower one is a number with a sign, so the upper one depends on it
        for symbol, halves in lower.items():
            done = {}
            total = lambda u, l: self.value(file, symbol, ((u[1] & 0xFFFF) << 16) + compare.signed(l[1]))
            for l in halves:
                before = [u for u in upper[symbol] if u[0] < l[0]]
                same_register = [u for u in before[-8:] if u[1] >> 16 & 31 == l[1] >> 21 & 31]
                u = (same_register or before or upper[symbol])[0 if not before else -1]
                address = total(u, l)
                done[u[0]] = address
                struct.pack_into("<H", data, l[0], address & 0xFFFF)
            for u in upper[symbol]:
                address = done.get(u[0])
                if address is None:
                    after = [l for l in halves if l[0] > u[0]]
                    address = total(u, after[0] if after else halves[-1])
                struct.pack_into("<H", data, u[0], address + 0x8000 >> 16 & 0xFFFF)
        for symbol in upper:
            if symbol not in lower:
                self.problems.append("%s: only the upper half of the address of %s" % (file, symbol.name))
        return data

    def parts(self):
        """(address, bytes, file) of everything that the source gives"""
        ready = {}
        for file, section, piece in self.kept:
            if (file, section) not in ready:
                ready[file, section] = self.relocated(file, section)
            data = ready[file, section][piece.offset : piece.offset + piece.size]
            yield piece.address, bytes(data), file


def checksum(data):
    return hashlib.sha256(data).hexdigest()[:16]


def record(parts):
    with open(PIECES, "w") as f:
        f.write("address,size,sha256\n")
        for address, size, value in sorted({(address, len(data), checksum(data)) for address, data, _ in parts}):
            f.write("%x,%x,%s\n" % (address, size, value))


def check(parts, tables):
    """Compares with pieces.csv, returns the number of differences"""
    names = {address: name for t in tables.values() for name, (address, _) in t.items()}
    expected = {(r["address"], r["size"]): r["sha256"] for r in read_table(PIECES, "address", "size")}
    found, wrong = set(), 0
    for address, data, file in sorted(parts):
        found.add((address, len(data)))
        value = expected.get((address, len(data)))
        if value != checksum(data):
            wrong += 1
            what = "DIFFERENT" if value else "NEW PIECE"  # new: also when only the length is another one
            print("%s %06x %s (%s)" % (what, address, names.get(address, "data"), file))
    for address, size in sorted(set(expected) - found):
        wrong += 1
        print("MISSING   %06x %s, %d bytes" % (address, names.get(address, "data"), size))
    size = sum(size for _, size in expected)
    print("%d pieces, %d bytes; %d differences from the original" % (len(expected), size, wrong))
    return wrong


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("program", nargs="?")
    p.add_argument("-o", metavar="FILE", help="write the joined file")
    p.add_argument("-j", type=int, default=os.cpu_count() or 1, help="files at the same time")
    p.add_argument("-v", action="store_true", help="list what was taken from PROGRAM")
    p.add_argument("--record", action="store_true", help="write pieces.csv")
    a = p.parse_args()
    if a.program:
        original = compare.read_program(a.program)
    elif a.o or a.v or a.record:
        p.error("-o, -v and --record need PROGRAM")
    else:
        compare.need_compiler()
    sources, folders, count_64, tables = compare.read_lists()

    with concurrent.futures.ProcessPoolExecutor(a.j) as pool:
        names = sorted(sources)
        jobs = [pool.submit(compiled, sources[n], folders, 64 if n in count_64 else 63) for n in names]
        objects = {n: j.result() for n, j in zip(names, jobs)}
    layout = read_table(LAYOUT, "address", "size", "offset")
    symbols = {r["name"]: r["address"] for r in read_table(SYMBOLS, "address")}
    vector = VectorPrograms(layout)
    symbols.update(vector.addresses)
    linker = Linker(objects, tables, [r for r in layout if r["file"] in objects], symbols)

    parts = list(itertools.chain(linker.parts(), vector.parts()))
    if not a.program:
        wrong = check(parts, tables)
        for x in linker.problems:
            print("PROBLEM  ", x)
        sys.exit(bool(wrong or linker.problems))

    program = elf.Program(a.program)
    joined, ours = bytearray(original), bytearray(len(original))
    different = collections.Counter()
    for address, data, file in parts:
        o = program.offset(address)
        for k in range(0, len(data), 4):
            if data[k : k + 4] != original[o + k : o + min(k + 4, len(data))]:
                different[file] += 1
                if a.v:
                    print("DIFFERENT %06x %s" % (address + k, file))
        joined[o : o + len(data)] = data
        ours[o : o + len(data)] = b"\1" * len(data)

    for x in linker.problems:
        print("PROBLEM  ", x)
    for file, n in different.most_common():
        print("DIFFERENT %s: %d words" % (file, n))
    print("%-24s %10s %10s %10s" % ("", "bytes", "source", "PROGRAM"))
    total = [0, 0]
    for name, address, offset, size in program.sections:
        n = sum(ours[offset : offset + size])
        total[0] += size
        total[1] += n
        print("%-24s %10d %10d %10d  %5.1f %%" % (name, size, n, size - n, 100 * n / size))
        if a.v:
            k = offset
            while k < offset + size:
                end = ours.find(b"\1" if not ours[k] else b"\0", k, offset + size)
                end = offset + size if end < 0 else end
                if not ours[k] and any(original[k:end]):
                    print("    from PROGRAM: %06x, %d bytes" % (address + k - offset, end - k))
                k = end
    print("%-24s %10d %10d %10d  %5.1f %%" % ("all of them", *total, total[0] - total[1], 100 * total[1] / total[0]))
    if a.o:
        with open(a.o, "wb") as f:
            f.write(joined)
    same = hashlib.sha256(joined).hexdigest() == compare.PROGRAM_SHA256
    print("the joined file is %s the original" % ("identical to" if same else "NOT the same as"))
    if a.record and same and not different and not linker.problems:
        record(parts)
    sys.exit(not same or bool(linker.problems))


if __name__ == "__main__":
    main()
