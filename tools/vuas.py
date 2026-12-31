"""vuas.py FILE.dsm OUTPUT

Assembler for the programs of the vector units (src/rsl/vu/*.dsm); join.py uses it as a module. The syntax is the one of
dvp-as, the assembler of the PlayStation 2 development tools and of ps2dev, with one addition: the name of a place in
.vudata stands for its address in the memory of the vector unit, in 16 bytes from the label vuData, and the name of an
instruction for its number in the program. See README.md."""

import collections
import os
import re
import struct
import sys

Output = collections.namedtuple("Output", "sections labels exported words")
# sections: name -> bytes; labels: name -> (section, offset); exported: names of .global; words: [(section, offset, name)],
# places that hold the address of a label

AXES = "xyzw"
FLAGS = {"i": 1 << 31, "e": 1 << 30, "m": 1 << 29, "d": 1 << 28, "t": 1 << 27}

# upper instructions: 6 bits, or 0x3C + 2 bits and 5 bits more
UPPER = {}
for first, names in ((0x00, "add sub madd msub max mini mul"), (0x100, "adda suba madda msuba - - mula")):
    for k, name in enumerate(names.split()):
        for n, axis in enumerate(AXES):
            UPPER[name + axis] = first + 4 * k + n, "bc"
for text, kind in (
    ("mulq 1c maxi 1d muli 1e minii 1f addq 20 maddq 21 addi 22 maddi 23 subq 24 msubq 25 subi 26 msubi 27", "one"),
    ("mulaq 11c mulai 11e addaq 120 maddaq 121 addai 122 maddai 123 subaq 124 msubaq 125 subai 126 msubai 127", "one"),
    ("add 28 madd 29 mul 2a max 2b sub 2c msub 2d opmsub 2e mini 2f", "three"),
    ("adda 128 madda 129 mula 12a suba 12c msuba 12d opmula 12e", "three"),
    ("itof0 110 itof4 111 itof12 112 itof15 113 ftoi0 114 ftoi4 115 ftoi12 116 ftoi15 117 abs 11d", "convert"),
    ("clipw 11f", "clip"),
    ("nop 12f", "none"),
):
    words = text.split()
    for name, code in zip(words[::2], words[1::2]):
        UPPER[name] = int(code, 16), kind

# lower instructions: the upper 7 bits; those with 0x40 there have 6 or 11 bits more (written here as 0x100, 0x200 +)
LOWER = {}
for text, kind in (
    ("lq 00 sq 01", "vector"),
    ("ilw 04 isw 05", "integer"),
    ("iaddiu 08 isubiu 09", "immediate"),
    ("fcand 12", "clipflags"),
    ("fmand 1a", "macflags"),
    ("fcget 1c", "it"),
    ("b 20", "branch"),
    ("bal 21", "branch_it"),
    ("jr 24", "is"),
    ("jalr 25", "it_is"),
    ("ibeq 28 ibne 29", "compare"),
    ("ibltz 2c ibgtz 2d iblez 2e ibgez 2f", "compare0"),
    ("iadd 130 isub 131 iand 134 ior 135", "integers"),
    ("iaddi 132", "immediate5"),
    ("move 230 mr32 231", "move"),
    ("lqi 234 sqi 235", "increment"),
    ("div 238 rsqrt 23a", "divide"),
    ("sqrt 239", "root"),
    ("waitq 23b waitp 27b", "none"),
    ("mtir 23c", "to_integer"),
    ("mfir 23d", "from_integer"),
    ("mfp 264", "from_p"),
    ("xtop 268", "it"),
    ("xgkick 26c", "is"),
    ("erleng 273", "to_p"),
):
    words = text.split()
    for name, code in zip(words[::2], words[1::2]):
        LOWER[name] = int(code, 16), kind

DMA = {"cnt": 1, "next": 2, "ref": 3, "call": 5, "ret": 6, "end": 7}
VIF = {"flushe": 0x10000000, "flush": 0x11000000, "mscal": 0x14000000}


class Problem(Exception):
    pass


def extended(code):
    """the lowest 11 bits of an instruction of the second table"""
    return 0x3C | code & 3 | (code & 0x7C) << 4


class Assembler:
    def __init__(self):
        self.sections = collections.OrderedDict()
        self.section = ".text"
        self.labels = {}
        self.exported = set()
        self.later = []  # work for the second pass, when all labels are known
        self.words = []

    # expressions: numbers and labels with + and -
    def value(self, text):
        total, sign = 0, 1
        for part in re.findall(r"[+-]|[^\s+-]+", text):
            if part in "+-":
                sign = -1 if part == "-" else 1
                continue
            if re.fullmatch(r"0[xX][0-9a-fA-F]+|\d+", part):
                n = int(part, 0)
            elif part in self.labels:
                section, offset = self.labels[part]
                if section == ".vudata":
                    n = offset - self.labels["vuData"][1] >> 4
                else:
                    n = offset >> 3
            else:
                raise Problem("unknown name " + part)
            total, sign = total + sign * n, 1
        return total

    def data(self):
        return self.sections.setdefault(self.section, bytearray())

    @staticmethod
    def register(text, kind, axes=False):
        m = re.fullmatch(kind + r"(\d\d?)([xyzw]*)", text)
        if not m or int(m[1]) > (31 if kind == "vf" else 15) or bool(m[2]) != axes or len(m[2]) > 1:
            raise Problem("not a register here: " + text)
        return (int(m[1]), AXES.index(m[2])) if axes else int(m[1])

    @staticmethod
    def split(text):
        m = re.fullmatch(r"([a-z0-9]+)(?:\[([imedt]+)\])?(?:\.([xyzw]+))?(?:\s+(.*))?", text)
        if not m:
            raise Problem("not an instruction: " + text)
        name, flags, axes, rest = m.groups()
        dest = sum(8 >> AXES.index(a) for a in axes or "")
        return name, flags or "", dest, [o.strip() for o in rest.split(",")] if rest else []

    def upper(self, text):
        name, flags, dest, ops = self.split(text)
        if name not in UPPER:
            raise Problem("unknown upper instruction " + name)
        code, kind = UPPER[name]
        word = (code if code < 0x100 else extended(code)) | dest << 21
        for f in flags:
            word |= FLAGS[f]
        to_acc = code >= 0x100 and kind in ("bc", "one", "three")
        if to_acc:
            if ops[:1] != ["acc"]:
                raise Problem(name + " writes to acc")
            ops = ops[1:]
        elif kind in ("bc", "one", "three"):
            word |= self.register(ops[0], "vf") << 6
            ops = ops[1:]
        if kind == "none":
            fields = []
        elif kind == "bc":
            fields = [(self.register(ops[0], "vf"), 11), (self.register(ops[1], "vf", True)[0], 16)]
            if ops[1][-1] != name[-1]:
                raise Problem("another component than in the name: " + ops[1])
        elif kind == "one":
            fields = [(self.register(ops[0], "vf"), 11)]
            if ops[1] != name[-1]:
                raise Problem("the last operand has to be " + name[-1])
        elif kind == "three":
            fields = [(self.register(ops[0], "vf"), 11), (self.register(ops[1], "vf"), 16)]
        elif kind == "convert":
            fields = [(self.register(ops[0], "vf"), 16), (self.register(ops[1], "vf"), 11)]
        elif kind == "clip":
            fields = [(self.register(ops[0], "vf"), 11), (self.register(ops[1], "vf", True)[0], 16)]
        for n, shift in fields:
            word |= n << shift
        return word

    def lower(self, text, address):
        if text == "nop":
            return 0x8000033C  # move.xyzw vf00, vf00 without the bits for the components
        name, _, dest, ops = self.split(text)
        if name not in LOWER:
            raise Problem("unknown lower instruction " + name)
        code, kind = LOWER[name]
        if code < 0x100:
            word = code << 25
        elif code < 0x200:
            word = 0x80000000 | code & 0x3F
        else:
            word = 0x80000000 | extended(code)
        word |= dest << 21
        vi = lambda k: self.register(ops[k], "vi")
        vf = lambda k: self.register(ops[k], "vf")

        def fits(n, bits, signed=True):
            low, high = (-(1 << bits - 1), 1 << bits - 1) if signed else (0, 1 << bits)
            if not low <= n < high:
                raise Problem("number too large: %d" % n)
            return n & (1 << bits) - 1

        def memory(k):
            m = re.fullmatch(r"(.*)\((vi\d\d)\)", ops[k])
            if not m:
                raise Problem("not an address: " + ops[k])
            return fits(self.value(m[1]), 11), self.register(m[2], "vi")

        def branch(k):
            return fits(self.value(ops[k]) - address - 1, 11)

        if kind == "vector":
            offset, base = memory(1)
            word |= offset | (vf(0) << 16 | base << 11 if name == "lq" else base << 16 | vf(0) << 11)
        elif kind == "integer":
            offset, base = memory(1)
            word |= offset | vi(0) << 16 | base << 11
        elif kind == "immediate":
            n = fits(self.value(ops[2]), 15, False)
            word |= vi(0) << 16 | vi(1) << 11 | n & 0x7FF | n >> 11 << 21
        elif kind == "immediate5":
            word |= vi(0) << 16 | vi(1) << 11 | fits(self.value(ops[2]), 5) << 6
        elif kind == "integers":
            word |= vi(0) << 6 | vi(1) << 11 | vi(2) << 16
        elif kind == "clipflags":
            if vi(0) != 1:
                raise Problem("fcand writes to vi01")
            word |= fits(self.value(ops[1]), 24, False)
        elif kind in ("macflags", "it_is"):
            word |= vi(0) << 16 | vi(1) << 11
        elif kind == "it":
            word |= vi(0) << 16
        elif kind == "is":
            word |= vi(0) << 11
        elif kind == "branch":
            word |= branch(0)
        elif kind == "branch_it":
            word |= vi(0) << 16 | branch(1)
        elif kind == "compare":
            word |= vi(0) << 16 | vi(1) << 11 | branch(2)
        elif kind == "compare0":
            word |= vi(0) << 11 | branch(1)
        elif kind == "move":
            word |= vf(0) << 16 | vf(1) << 11
        elif kind == "increment":
            m = re.fullmatch(r"\((vi\d\d)\+\+\)", ops[1])
            if not m:
                raise Problem("not an address: " + ops[1])
            base = self.register(m[1], "vi")
            word |= vf(0) << 16 | base << 11 if name == "lqi" else base << 16 | vf(0) << 11
        elif kind in ("divide", "root"):
            if ops[0] != "q":
                raise Problem(name + " writes to q")
            if kind == "divide":
                n, axis = self.register(ops[1], "vf", True)
                word |= n << 11 | axis << 21
            n, axis = self.register(ops[-1], "vf", True)
            word |= n << 16 | axis << 23
        elif kind == "to_integer":
            n, axis = self.register(ops[1], "vf", True)
            word |= vi(0) << 16 | n << 11 | axis << 21
        elif kind == "from_integer":
            word |= vf(0) << 16 | vi(1) << 11
        elif kind == "from_p":
            word |= vf(0) << 16
        elif kind == "to_p":
            word |= vf(1) << 11 | 0xE << 21  # always x, y and z
        return word

    def pair(self, upper, lower, address):
        if lower.startswith("loi"):
            text = lower.split(None, 1)[1]
            n = int(text, 16) if text.startswith("0x") else struct.unpack("<I", struct.pack("<f", float(text)))[0]
            return n, self.upper(upper) | FLAGS["i"]
        return self.lower(lower, address), self.upper(upper)

    # one line without its comment
    def line(self, text, folder, where):
        m = re.match(r"([A-Za-z_]\w*):\s*", text)
        if m:
            if m[1] in self.labels:
                raise Problem("defined twice: " + m[1])
            self.labels[m[1]] = self.section, len(self.data())
            text = text[m.end() :]
        text = text.strip()
        if not text:
            return
        data = self.data()
        words = text.split(None, 1)
        name, rest = words[0].lower(), words[1].strip() if len(words) > 1 else ""
        if name in (".text", ".data", ".vutext", ".vudata"):
            self.section = name
        elif name == ".include":
            self.file(os.path.join(folder, rest.strip('"')))
        elif name == ".global":
            self.exported |= {n.strip() for n in rest.split(",")}
        elif name == ".space":
            data += bytes(int(rest, 0))
        elif name == ".align":
            data += bytes(-len(data) % (1 << int(rest)))
        elif name in (".word", ".float"):
            for n in rest.split(","):
                n = n.strip()
                if name == ".float":
                    data += struct.pack("<f", float(n))
                elif re.fullmatch(r"[A-Za-z_]\w*", n):
                    self.words.append((self.section, len(data), n))
                    data += bytes(4)
                else:
                    data += struct.pack("<I", int(n, 0) & 0xFFFFFFFF)
        elif name.startswith("dma"):
            # DMAcnt *   DMAcall 0, label   ... .EndDmaData; the two VIF codes behind them fill the tag
            count, _, target = (o.strip() for o in rest.partition(","))
            self.tag = self.section, len(data), count == "*"
            data += struct.pack("<II", DMA[name[3:]] << 28 | (0 if count == "*" else int(count, 0)), 0)
            if target:
                self.words.append((self.section, len(data) - 4, target))
        elif name == ".enddmadata":
            section, offset, counted = self.tag
            data += bytes(-len(data) % 16)
            if counted:
                data[offset : offset + 2] = struct.pack("<H", (len(data) - offset >> 4) - 1)
        elif name == "vifnop":
            data += bytes(4)
        elif name == "stcycl":
            cl, wl = (int(n, 0) for n in rest.split(","))
            data += struct.pack("<I", 0x01000000 | wl << 8 | cl)
        elif name in VIF:
            data += struct.pack("<I", VIF[name] | (int(rest, 0) if rest else 0))
        elif name in ("mpg", "unpack", "direct"):
            # MPG address, *   UNPACK V4_32, address, *   DIRECT *   ... .End...
            address = 0 if name == "direct" else int(rest.split(",")[-2], 0)
            size = 8 if name == "mpg" else 16
            data += bytes(-(len(data) + 4) % size)  # the data behind the code has to be aligned
            self.packet = self.section, len(data), size
            code = {"mpg": 0x4A000000, "unpack": 0x6C000000, "direct": 0x50000000}[name]
            data += struct.pack("<I", code | address)
        elif name in (".endmpg", ".endunpack", ".enddirect"):
            section, offset, size = self.packet
            count = (len(data) - offset - 4) // size
            word = struct.unpack_from("<I", data, offset)[0]
            struct.pack_into("<I", data, offset, word | (count if name == ".enddirect" else (count & 0xFF) << 16))
        else:
            parts = [p.strip() for p in re.split(r"\t+", text) if p.strip()]
            if len(parts) != 2:
                raise Problem("an upper and a lower instruction expected, with a tab between them")
            self.later.append((self.section, len(data), parts, where))
            data += bytes(8)

    def file(self, path):
        with open(path) as f:
            for n, text in enumerate(f, 1):
                try:
                    self.line(text.split(";")[0].rstrip(), os.path.dirname(path), (path, n))
                except (Problem, ValueError, KeyError, IndexError) as e:
                    raise SystemExit("%s:%d: %s" % (path, n, e))

    def finish(self):
        for section, offset, (upper, lower), (path, n) in self.later:
            try:
                struct.pack_into("<II", self.sections[section], offset, *self.pair(upper, lower, offset >> 3))
            except (Problem, ValueError, KeyError, IndexError) as e:
                raise SystemExit("%s:%d: %s" % (path, n, e))
        for name in self.exported:
            if name not in self.labels:
                raise SystemExit("exported but not defined: " + name)
        return Output({n: bytes(d) for n, d in self.sections.items() if d}, self.labels, self.exported, self.words)


def assemble(path):
    a = Assembler()
    a.file(path)
    return a.finish()


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    with open(sys.argv[2], "wb") as f:
        for data in assemble(sys.argv[1]).sections.values():
            f.write(data)
