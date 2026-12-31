"""The parts of the ELF format that compare.py needs: object files and the program itself, 32 bit, little endian"""

import struct
from collections import namedtuple

CODE, NOBITS, REL = 4, 8, 9
OBJECT, FUNC, SECTION = 1, 2, 3
Section = namedtuple("Section", "name type flags data size info")
Symbol = namedtuple("Symbol", "name value size kind local section")  # section: None if defined elsewhere


def _sections(d):
    start, count, names = struct.unpack_from("<I", d, 32)[0], *struct.unpack_from("<HH", d, 48)
    raw = [struct.unpack_from("<10I", d, start + 40 * i) for i in range(count)]
    text = lambda table, o: d[raw[table][4] + o : d.index(b"\0", raw[table][4] + o)].decode("latin1")
    return raw, text, names


class ObjectFile:
    def __init__(self, path):
        d = open(path, "rb").read()
        raw, text, names = _sections(d)
        self.sections = [
            Section(text(names, h[0]), h[1], h[2], b"" if h[1] == NOBITS else d[h[4] : h[4] + h[5]], h[5], h[7])
            for h in raw
        ]
        table = next(h for h in raw if h[1] == 2)
        self.symbols = []
        for o in range(table[4], table[4] + table[5], 16):
            name, value, size, info, _, section = struct.unpack_from("<IIIBBH", d, o)
            where = section if 0 < section < 0xFF00 else None
            self.symbols.append(Symbol(text(table[6], name), value, size, info & 15, info >> 4 == 0, where))
        info = next((s.data for s in self.sections if s.name == ".reginfo"), None)
        self.gp = struct.unpack_from("<i", info, 20)[0] if info else 0  # what the assembler took for $gp
        self.relocations = {}  # section -> {offset: (type, symbol)}
        for s in self.sections:
            if s.type == REL:
                found = self.relocations.setdefault(s.info, {})
                for o in range(0, s.size, 8):
                    offset, info = struct.unpack_from("<II", s.data, o)
                    found[offset] = info & 255, self.symbols[info >> 8]


class Program:
    def __init__(self, path):
        self.data = open(path, "rb").read()
        start, count = struct.unpack_from("<I", self.data, 28)[0], struct.unpack_from("<H", self.data, 44)[0]
        parts = [struct.unpack_from("<8I", self.data, start + 32 * i) for i in range(count)]
        self.parts = [(p[2], p[4], p[5], p[1]) for p in parts if p[0] == 1]  # address, in file, in memory, offset
        raw, text, names = _sections(self.data)
        # name, address, offset, size of the sections with contents that are loaded
        self.sections = [(text(names, h[0]), h[3], h[4], h[5]) for h in raw if h[3] and h[5] and h[1] != NOBITS]

    def offset(self, address):
        """where an address of the memory stands in the file"""
        return next(address - start + offset for start, stored, _, offset in self.parts if start <= address < start + stored)

    def bytes(self, address, n):
        """n bytes of the memory after loading, None outside of the program"""
        for start, stored, size, offset in self.parts:
            if start <= address and address + n <= start + size:
                o = address - start
                found = self.data[offset + o : offset + min(o + n, max(stored, o))]
                return found + bytes(n - len(found))
        return None

    def word(self, address):
        b = self.bytes(address, 4)
        return struct.unpack("<I", b)[0] if b else None
