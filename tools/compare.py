#!/usr/bin/env python3
"""compare.py [PROGRAM] [FILE ..]

Compiles the decompiled files of the game with its compiler and compares every function with PROGRAM, the executable of the
American version (SLUS_214.23), or without it with the checksums in functions.csv. FILE: only these, without folder and
ending (Ped Automobile). See README.md.

Exit code: 0 if everything is the same, 1 if something differs. The nops for padding are only counted so far."""

import argparse
import bisect
import collections
import concurrent.futures
import csv
import hashlib
import os
import re
import struct
import subprocess
import sys
import tempfile

import elf
import stackframe

HERE = os.path.dirname(os.path.realpath(__file__))
ROOT = os.path.dirname(HERE)
LOCAL = os.path.join(HERE, "local")
PROGRAM_SHA256 = "65bc2ec3d8a1b9f8482fb7e69427f2539e7e7b49d9dd262bf31aa8aa54ec53b2"
GP = 0x3D6EF0  # the register $gp in the original: variables of up to 8 bytes lie around it
SMALL = "-G8"
# -g: the labels of the source lines decide where the assembler puts nops
FLAGS = [*"-O2 -g -ffast-math -fno-exceptions -fno-rtti -fopt-stack -fno-static-dtors".split(), SMALL]
C_FLAGS = [*"-O2 -g -ffast-math -fopt-stack".split(), SMALL]
INITIALISER = (
    "__static_initialization_and_destruction_0"  # GCC's name for the function that sets up the globals of a file
)

R_32, R_26, R_HI16, R_LO16, R_GPREL16 = 2, 4, 5, 6, 7
MASK = {R_32: 0, R_26: 0xFC000000, R_HI16: 0xFFFF0000, R_LO16: 0xFFFF0000, R_GPREL16: 0xFFFF0000}
WIDTH = {
    32: 1,
    36: 1,
    40: 1,
    33: 2,
    37: 2,
    41: 2,
    35: 4,
    39: 4,
    43: 4,
    49: 4,
    57: 4,
    55: 8,
    63: 8,
    30: 16,
    31: 16,
    54: 16,
    62: 16,
}

Result = collections.namedtuple("Result", "file error functions references definitions problems others checksums")


# --- compiling


def compile_file(source, folders, count, work):
    """source -> object file, by the steps of the original: preprocessor, compiler, assembler"""
    include = [x for f in [*folders, HERE + "/include"] for x in ("-I", f)]
    c = source.endswith(".c")
    first = ["-include", ROOT + "/src/leeds/badalloc.h"]  # see there
    language = ["-x", "c", "-std=gnu89", "-undef"] if c else ["-x", "c++", *first]
    r = subprocess.run(["cpp", "-nostdinc", *include, "-P", *language, source, work + "/a.ii"], capture_output=True, text=True)
    if r.returncode:
        raise RuntimeError(r.stderr)
    wibo = LOCAL + "/wibo"
    built = os.path.exists(LOCAL + "/ps2eeas")  # from source, or the Windows programs: setup.py
    if built:
        compiler = [LOCAL + ("/cc1" if c else "/cc1plus")]
        if c or count == 64:
            compiler.append("-floop-registers-64")
        assembler = [LOCAL + "/ps2eeas"]
    else:
        compiler = [wibo, LOCAL + ("/cc1.exe" if c else "/cc1plus-%d.exe" % count)]
        assembler = [wibo, LOCAL + "/Ps2EeAs.exe"]
    r = subprocess.run(
        [*compiler, *(C_FLAGS if c else FLAGS), "-quiet", "a.ii", "-o", "a.s"],
        cwd=work,
        capture_output=True,
        text=True,
        errors="replace",
    )
    if r.returncode:
        raise RuntimeError(r.stdout + r.stderr)
    if not built:
        with open(work + "/a.s", encoding="latin1") as f:
            assembly = stackframe.rewrite(f.read())
        with open(work + "/a.s", "w", encoding="latin1") as f:
            f.write(assembly)
    for _ in range(3):  # the assembler hangs now and then in wibo
        try:
            r = subprocess.run(
                [*assembler, SMALL, "-o", "a.o", "a.s"],
                cwd=work,
                capture_output=True,
                text=True,
                errors="replace",
                timeout=60,
            )
        except subprocess.TimeoutExpired:
            continue
        if r.returncode:
            raise RuntimeError(r.stdout + r.stderr)
        return work + "/a.o"
    raise RuntimeError("the assembler hangs")


# --- comparing instructions


def is_branch(x):
    return x >> 26 in (1, 4, 5, 6, 7, 20, 21, 22, 23) or (x >> 26 == 17 and x >> 21 & 31 == 8)


def is_jump(x):
    return x >> 26 in (2, 3) or (x >> 26 == 0 and x & 63 in (8, 9) and x != 0)


def signed(x):
    return (x & 0xFFFF) - ((x & 0x8000) << 1)


def real_instructions(code):
    """[(index, instruction, target)] without the nops that only pad: they are compared on their own, by the index. A nop in
    the delay slot of a branch stays. Branches get the number of the instruction they go to"""
    keep = [k for k, x in enumerate(code) if x or (k and (is_branch(code[k - 1]) or is_jump(code[k - 1])))]
    out = []
    for k in keep:
        x, target = code[k], None
        if is_branch(x):
            to = k + 1 + signed(x)
            target = bisect.bisect_left(keep, to) if 0 <= to <= len(code) else "outside"
            x &= 0xFFFF0000
        out.append((k, x, target))
    return out


def differences(original, ours, relocated):
    """pairs of instructions that differ; fields that the linker fills in are compared later, by the addresses"""
    out = []
    for i in range(max(len(original), len(ours))):
        o = original[i] if i < len(original) else None
        u = ours[i] if i < len(ours) else None
        mask = MASK.get(relocated[u[0]][0], 0xFFFF0000) if u and u[0] in relocated else 0xFFFFFFFF
        if not o or not u or (o[1] ^ u[1]) & mask or o[2] != u[2]:
            out.append((o, u))
    return out


# --- one file


class File:
    """compares the object file of one source file with the program"""

    def __init__(self, name, obj, program, table):
        self.name, self.obj, self.program, self.table = name, obj, program, table
        self.others = []  # functions of our source that functions.csv does not know: copies of inline functions and the like
        self.functions = []  # name, address, length in the original, instructions that differ, same padding
        self.references = {}  # symbol -> (address in the original, function): checked over all files at the end
        self.problems = []
        self.placed = collections.defaultdict(list)  # code section -> (start, end, address, position ours -> original)
        self.used = {}  # (section, offset) of data of this file -> (address, opcode, function)
        self.text = {}  # function -> differences, for -v
        self.checksums = {}  # function -> checksum

    def run(self):
        starts = {}  # (section, offset) -> name of the function there
        found = []
        for s in self.obj.symbols:
            if s.kind == elf.FUNC and s.section is not None:
                starts[s.section, s.value] = s.name
                found.append(s)
        self.starts = starts
        found.sort(key=lambda s: (s.section, s.value))
        for i, s in enumerate(found):
            section = self.obj.sections[s.section]
            end = section.size
            if i + 1 < len(found) and found[i + 1].section == s.section:
                end = found[i + 1].value
            if s.size:
                end = s.value + s.size
            self.function(s, section, end)
        if self.program:
            self.contents()
        return self

    def function(self, s, section, end):
        row = self.table.get(s.name)
        if not row:
            self.others.append(s.name)
            return
        address, length = row
        code = list(struct.unpack_from("<%dI" % ((end - s.value) // 4), section.data, s.value))
        while code and code[-1] == 0:
            code.pop()
        if code and is_jump(code[-1]):
            code.append(0)
        all_ = self.obj.relocations.get(s.section, {})
        relocated = {(o - s.value) // 4: all_[o] for o in all_ if s.value <= o < end}
        self.checksums[s.name] = self.checksum(code, relocated)
        if not self.program:
            return
        original = real_instructions([self.program.word(address + 4 * k) for k in range(length)])
        ours = real_instructions(code)
        different = differences(original, ours, relocated)
        padded = [o[0] for o in original] == [u[0] for u in ours]
        self.functions.append((s.name, address, length, len(different), padded))
        if different:
            self.text[s.name] = different, relocated
            return
        place = {u[0]: o[0] for o, u in zip(original, ours)}
        self.placed[s.section].append((s.value, end, address, place))
        self.addresses(s.name, address, code, relocated, place)

    def checksum(self, code, relocated):
        """of the instructions, the addresses of the functions that are called, and the constants that are loaded. Not of names
        and not of the padding, so that both can change"""
        text, high = [], {}
        for k, x, target in real_instructions(code):
            kind, symbol = relocated.get(k, (None, None))
            text.append("%x %s" % (x & MASK.get(kind, 0xFFFFFFFF) if kind else x, target))
            if not kind:
                continue
            if kind == R_HI16:
                high[symbol.name, symbol.section] = (x & 0xFFFF) << 16
                continue
            offset = signed(x)
            if kind == R_LO16:
                offset += high.get((symbol.name, symbol.section), 0)
            elif kind == R_GPREL16 and symbol.local:
                offset += self.obj.gp
            elif kind == R_26:
                offset = (x & 0x3FFFFFF) << 2
            if symbol.section is None:
                text.append(ADDRESSES.get(symbol.name, "") if kind == R_26 else "")
                continue
            offset += 0 if symbol.kind == elf.SECTION else symbol.value
            section = self.obj.sections[symbol.section]
            if section.flags & elf.CODE:
                name = self.starts.get((symbol.section, offset))
                text.append("%x" % self.table[name][0] if name in self.table else "")
            elif section.type != elf.NOBITS and offset not in self.obj.relocations.get(symbol.section, {}):
                n = WIDTH.get(x >> 26)  # what a load reads, or the string whose address is taken
                data = section.data[offset : offset + n] if n else section.data[offset : offset + 200].split(b"\0")[0]
                text.append(data.hex())
        return hashlib.sha256("\n".join(text).encode()).hexdigest()[:12]

    def addresses(self, function, address, code, relocated, place):
        """the address that the original has for every symbol that this function uses"""
        high = {}
        for k in sorted(relocated):
            kind, symbol = relocated[k]
            ours, original = code[k], self.program.word(address + 4 * place[k])
            key = symbol.name, symbol.section
            if kind == R_HI16:
                high[key, ours >> 16 & 31] = high[key] = (ours & 0xFFFF) << 16, (original & 0xFFFF) << 16
            elif kind == R_LO16 and key in high:
                h = high.get((key, ours >> 21 & 31)) or high[key]
                self.reference(function, symbol, h[0] + signed(ours), h[1] + signed(original), ours >> 26)
            elif kind == R_GPREL16:
                # the assembler counts from its own $gp for symbols of this file
                addend = signed(ours) + (self.obj.gp if symbol.local else 0)
                self.reference(function, symbol, addend, GP + signed(original), ours >> 26)
            elif kind == R_26:
                self.reference(function, symbol, (ours & 0x3FFFFFF) << 2, (original & 0x3FFFFFF) << 2, 0)

    def reference(self, function, symbol, addend, address, opcode):
        if symbol.section is None:
            self.symbol(symbol.name, address - addend, function)
            return
        offset = addend + (0 if symbol.kind == elf.SECTION else symbol.value)
        if self.obj.sections[symbol.section].flags & elf.CODE:
            name = self.starts.get((symbol.section, offset))
            if name in self.table:
                if self.table[name][0] != address:
                    self.problems.append(
                        "%s calls %s at %x, the original something at %x"
                        % (function, name, self.table[name][0], address)
                    )
            elif name:
                self.symbol(name + (" of " + self.name if symbol.local else ""), address, function)
            return
        before = self.used.setdefault((symbol.section, offset), (address, opcode, function))
        if before[0] != address:
            self.problems.append(
                "%s: %s is at %x here, at %x in %s"
                % (function, self.describe(symbol.section, offset), address, before[0], before[2])
            )

    def symbol(self, name, address, function):
        before = self.references.setdefault(name, (address & 0xFFFFFFFF, function))
        if before[0] != address & 0xFFFFFFFF:
            self.problems.append("%s: %s is at %x here, at %x in %s" % (function, name, address, before[0], before[1]))

    def describe(self, section, offset):
        for s in self.obj.symbols:
            if s.section == section and s.kind == elf.OBJECT and s.value <= offset < s.value + max(s.size, 1):
                return s.name + ("+%x" % (offset - s.value) if offset > s.value else "")
        return "%s+%x" % (self.obj.sections[section].name, offset)

    # the data of this file: constants, strings, tables of switches, variables with their first values

    def objects(self, section):
        return sorted(
            {
                (s.value, s.size, s.name)
                for s in self.obj.symbols
                if s.section == section and s.size and s.kind != elf.FUNC
            }
        )

    def contents(self):
        by_section = collections.defaultdict(dict)
        for (section, offset), use in self.used.items():
            by_section[section][offset] = use
        for number, uses in by_section.items():
            section = self.obj.sections[number]
            relocated = self.obj.relocations.get(number, {})
            objects = self.objects(number)
            cuts = sorted(set(uses) | {o for o, *_ in objects} | {section.size})
            for offset, (address, opcode, function) in sorted(uses.items()):
                if not 0 <= offset < section.size:
                    continue
                around = next(((o, n) for o, n, _ in objects if o <= offset < o + n), None)
                if around:
                    start, end = around[0], around[0] + around[1]
                else:
                    start, end = offset, self.end_of_constant(section, relocated, offset, cuts, opcode)
                self.compare_data(number, start, end, address - (offset - start), function)

    def end_of_constant(self, section, relocated, offset, cuts, opcode):
        end = next(c for c in cuts if c > offset)
        if section.type == elf.NOBITS:
            return end
        text = section.data[offset:end].split(b"\0")[0]
        width = WIDTH.get(opcode, 1)
        if (
            width == 1
            and len(text) > 1
            and all(9 <= c < 127 for c in text)
            and not any(offset <= r < end for r in relocated)
        ):
            return offset + len(text) + 1
        # a string of no or one character: the next one stands at the next multiple of 8
        after = (offset | 7) + 1
        following = section.data[after:end].split(b"\0")[0]
        if (
            width == 1
            and all(9 <= c < 127 for c in text)
            and not any(section.data[offset + len(text) : after])
            and len(following) > 1
            and all(9 <= c < 127 for c in following)
            and not any(offset <= r < end for r in relocated)
        ):
            return offset + len(text) + 1
        while end > offset + width and section.data[end - 1] == 0 and not any(r < end <= r + 4 for r in relocated):
            end -= 1  # may be padding
        return end

    def compare_data(self, number, start, end, address, function):
        section = self.obj.sections[number]
        relocated = self.obj.relocations.get(number, {})
        original = self.program.bytes(address, end - start)
        if original is None:
            return
        o, own = start, None
        while o < end:
            if o in relocated:
                symbol = relocated[o][1]
                addend = struct.unpack_from("<I", section.data, o)[0]
                value = struct.unpack_from("<I", original, o - start)[0] if o - start + 4 <= len(original) else None
                if value is None:
                    return
                if symbol.section is None:
                    self.symbol(symbol.name, value - addend, function)
                elif self.obj.sections[symbol.section].flags & elf.CODE:
                    to = addend + (0 if symbol.kind == elf.SECTION else symbol.value)
                    owner = max((v for s, v in self.starts if s == symbol.section and v <= to), default=None)
                    own = owner if own is None else own
                    if owner != own and not self.objects(number):
                        return  # the table of the next function
                    self.compare_code_pointer(symbol.section, to, value, function, number, o)
                o += 4
                continue
            if own is not None and not self.objects(number):
                return  # behind the table of the switch
            ours = section.data[o] if section.type != elf.NOBITS else 0
            if ours != original[o - start]:
                a = section.data[o : min(end, o + 8)].hex() if section.type != elf.NOBITS else "zero"
                self.problems.append(
                    "%s: contents of %s differ (%x in the original)"
                    % (function, self.describe(number, o), address + o - start)
                    + ": %s, original %s" % (a, original[o - start : o - start + 8].hex())
                )
                return
            o += 1

    def compare_code_pointer(self, section, to, value, function, number, o):
        name = self.starts.get((section, to))
        if name in self.table:
            expected = self.table[name][0]
        else:
            expected = None
            for start, end, address, place in self.placed.get(section, []):
                if start < to < end and (to - start) // 4 in place:
                    expected = address + 4 * place[(to - start) // 4]
        if expected is not None and expected != value:
            self.problems.append(
                "%s: %s points to %x, in the original to %x" % (function, self.describe(number, o), expected, value)
            )

    def definitions(self):
        """global variables with their first values, for the comparison over all files"""
        out = {}
        for s in self.obj.symbols:
            if s.section is None or s.local or not s.size or s.kind == elf.FUNC:
                continue
            section = self.obj.sections[s.section]
            if section.flags & elf.CODE:
                continue
            data = bytes(s.size) if section.type == elf.NOBITS else section.data[s.value : s.value + s.size]
            pointers = {
                o - s.value: (r[1].name, r[1].section is None)
                for o, r in self.obj.relocations.get(s.section, {}).items()
                if s.value <= o < s.value + s.size
            }
            out[s.name] = data, pointers
        return out


def instruction(x, address):
    try:
        import capstone
    except ImportError:
        return ""
    if instruction.engine is None:
        instruction.engine = capstone.Cs(
            capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS64 + capstone.CS_MODE_LITTLE_ENDIAN
        )
    found = next(instruction.engine.disasm(struct.pack("<I", x), address), None)
    return "%s %s" % (found.mnemonic, found.op_str) if found else "?"


instruction.engine = None


def show(file, limit):
    for name, (different, relocated) in file.text.items():
        print("--- %s (%s)" % (name, file.name))
        for o, u in different[:limit]:
            side = lambda x: "%4x: %08x %-30s" % (4 * x[0], x[1], instruction(x[1], 4 * x[0])) if x else " " * 45
            symbol = relocated[u[0]][1].name if u and u[0] in relocated else ""
            print("   original %s  ours %s %s" % (side(o), side(u), symbol))
        if len(different) > limit:
            print("   .. %d more" % (len(different) - limit))


ADDRESSES = {}  # name of a function -> its addresses, for the checksums


def know(addresses):
    ADDRESSES.update(addresses)


def job(path, folders, count, program, table, limit):
    name = os.path.splitext(os.path.basename(path))[0]
    with tempfile.TemporaryDirectory(prefix="compare-") as work:
        try:
            o = elf.ObjectFile(compile_file(path, folders, count, work))
        except RuntimeError as e:
            return Result(name, str(e).strip(), [], {}, {}, [], [], {})
    f = File(name, o, elf.Program(program) if program else None, table).run()
    if limit:
        show(f, limit)
        sys.stdout.flush()
    return Result(name, None, f.functions, f.references, f.definitions(), f.problems, f.others, f.checksums)


# --- all files together


def over_all(results, program, table):
    """one name is one address in the whole program, and what stands there first is the same"""
    problems, where = [], {}
    names = {}
    for (file, name), (address, _) in table.items():
        names.setdefault(name, set()).add(address)
    for r in results:
        for name, (address, function) in r.references.items():
            if name in names:
                if address not in names[name]:
                    problems.append(
                        "%s: %s uses %s at %x, the original something at %x"
                        % (r.file, function, name, min(names[name]), address)
                    )
                continue
            before = where.setdefault(name, (address, r.file, function))
            if before[0] != address:
                problems.append(
                    "%s: %s: %s is at %x here, at %x in %s (%s)"
                    % (r.file, function, name, address, before[0], before[2], before[1])
                )
    for name in sorted({n for r in results for n in r.others} & set(where)):
        problems.append("%s is used at %x, but functions.csv lacks it, so nothing compares it" % (name, where[name][0]))
    for r in results:
        for name, (data, pointers) in r.definitions.items():
            if name not in where:
                continue
            address = where[name][0]
            original = program.bytes(address, len(data))
            if original is None:
                continue
            for o in range(len(data)):
                if any(p <= o < p + 4 for p in pointers):
                    continue
                if data[o] != original[o]:
                    problems.append(
                        "%s: first value of %s+%x differs (%x): %s, original %s"
                        % (r.file, name, o, address + o, data[o : o + 8].hex(), original[o : o + 8].hex())
                    )
                    break
    return problems


def need_compiler():
    if not os.path.exists(LOCAL + "/ps2eeas") and not os.path.exists(LOCAL + "/wibo"):
        sys.exit("first: tools/setup.py")


def read_program(path):
    """The bytes of the executable, if it is the right one"""
    need_compiler()
    with open(path, "rb") as f:
        data = f.read()
    if hashlib.sha256(data).hexdigest() != PROGRAM_SHA256:
        sys.exit("%s is not SLUS_214.23 of the American version" % path)
    return data


def read_lists():
    """name -> source file, folders of all files, files of register_count_64.txt, file -> functions of functions.csv"""
    listed = []
    for name in ("/cmake/game_files.txt", "/tools/not_built.txt"):
        with open(ROOT + name) as f:
            listed += [ROOT + "/src/" + l.strip() for l in f if l.strip() and l[0] != "#"]
    folders = sorted({os.path.dirname(f) for f in listed})
    sources = {os.path.splitext(os.path.basename(f))[0]: f for f in listed if f.endswith((".cpp", ".c"))}
    with open(HERE + "/register_count_64.txt") as f:
        count_64 = {l.strip() for l in f}
    tables = collections.defaultdict(dict)
    for r in read_functions():
        tables[r["file"]][r["name"]] = int(r["address"], 16), int(r["instructions"])
    return sources, folders, count_64, tables


def read_functions():
    with open(HERE + "/functions.csv", newline="") as f:
        return list(csv.DictReader(f))


def compare_checksums(results, tables, record):
    """compares with the checksums of functions.csv, or writes them"""
    rows = read_functions()
    checksums = {(r.file, name): c for r in results for name, c in r.checksums.items()}
    if record:
        for row in rows:
            row["checksum"] = checksums[row["file"], row["name"]]
        with open(HERE + "/functions.csv", "w", newline="") as f:
            w = csv.DictWriter(f, list(rows[0]), lineterminator="\n")
            w.writeheader()
            w.writerows(rows)
        print("%d checksums written" % len(rows))
        return True
    compiled = {r.file for r in results if not r.error}
    rows = [r for r in rows if r["file"] in compiled]
    wrong = 0
    for row in rows:
        found = checksums.get((row["file"], row["name"]))
        if found != row["checksum"]:
            wrong += 1
            print("%-12s %s %s (%s)" % ("DIFFERENT" if found else "MISSING", row["address"], row["name"], row["file"]))
    print("%d of %d functions have the right checksum; %d files" % (len(rows) - wrong, len(rows), len(compiled)))
    return not wrong


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("program", nargs="?")
    p.add_argument("files", nargs="*")
    p.add_argument("--record", action="store_true", help="write the checksums again; needs PROGRAM and no difference")
    p.add_argument(
        "-j", type=int, default=os.cpu_count() or 1, help="files at the same time, default: number of processors"
    )
    p.add_argument(
        "-v",
        type=int,
        nargs="?",
        const=20,
        default=0,
        metavar="N",
        help="show up to N different instructions of every function (names of the instructions: with the Python package capstone)",
    )
    a = p.parse_args()
    if a.program and not os.path.isfile(a.program):  # no program, only names of files
        a.files.insert(0, a.program)
        a.program = None
    if a.record and (a.files or not a.program):
        p.error("--record needs PROGRAM and all files")
    if a.program:
        read_program(a.program)
    need_compiler()
    sources, folders, count_64, tables = read_lists()
    names = a.files or sorted(sources)
    for n in names:
        if n not in sources:
            sys.exit("no such file: " + n)

    results = []
    addresses = collections.defaultdict(list)
    for f in tables.values():
        for name, (address, _) in f.items():
            addresses[name].append("%x" % address)
    addresses = {name: " ".join(sorted(x)) for name, x in addresses.items()}
    with concurrent.futures.ProcessPoolExecutor(a.j, initializer=know, initargs=(addresses,)) as pool:
        jobs = [
            pool.submit(job, sources[n], folders, 64 if n in count_64 else 63, a.program, tables[n], a.v) for n in names
        ]
        for j in concurrent.futures.as_completed(jobs):
            results.append(j.result())
    results.sort(key=lambda r: r.file)

    bad = False
    padded = 0
    ordinary = [0, 0, 0, 0]
    initialisers = [0, 0]
    for r in results:
        if r.error:
            bad = True
            lines = [l for l in r.error.split("\n") if "warning:" not in l and not l.endswith("':")]
            print("NOT COMPILED %s\n%s" % (r.file, "\n".join(lines[:8])))
            continue
        if not a.program:
            continue
        found = {f[0] for f in r.functions}
        for name, (address, length) in tables[r.file].items():
            if name not in found:
                bad = True
                print("MISSING      %06x %s (%s)" % (address, name, r.file))
        for name, address, length, different, padding in r.functions:
            same = not different
            padded += same and padding
            if same and not padding and a.v:
                print("PADDING      %06x %s (%s)" % (address, name, r.file))
            if name == INITIALISER:
                initialisers[0] += same
                initialisers[1] += 1
            else:
                ordinary[0] += same
                ordinary[1] += 1
                ordinary[2] += length * same
                ordinary[3] += length
            if different:
                bad = True
                print("DIFFERENT    %06x %s (%s): %d of %d instructions" % (address, name, r.file, different, length))
    if not a.program:
        sys.exit(not compare_checksums(results, tables, False) or bad)
    table = {(f, n): v for f, t in tables.items() for n, v in t.items()}
    problems = ["%s: %s" % (r.file, x) for r in results for x in r.problems]
    problems += over_all(results, elf.Program(a.program), table)
    problems = list(dict.fromkeys(problems))
    for x in problems:
        print("ADDRESS/DATA", x)
    print(
        "%d of %d functions are the same (%d of %d instructions), %d of %d initialisers of global variables; %d files"
        % (*ordinary, *initialisers, len(results))
    )
    print("%d of these %d have the nops for padding at the same places too" % (padded, ordinary[1] + initialisers[1]))
    others = {n for r in results for n in r.others}
    if a.v:
        for n in sorted(others):
            print("NOT IN TABLE", n)
    print("%d functions of the source are not in functions.csv" % len(others))
    tables = []
    for name, column in ("functions.csv", "name"), ("names.csv", "function"):
        with open(os.path.join(HERE, name), newline="") as f:
            tables.append({(r["address"], r[column]) for r in csv.DictReader(f)})
    if tables[0] != tables[1]:
        print("names.csv is out of date: %d entries differ from functions.csv" % len(tables[0] ^ tables[1]))
    print("%d differences in addresses and data" % len(problems))
    if a.record:
        if bad or problems:
            sys.exit("the checksums are written only when nothing differs")
        compare_checksums(results, tables, True)
    sys.exit(bad or bool(problems))


if __name__ == "__main__":
    main()
