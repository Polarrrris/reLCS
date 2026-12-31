"""Rewrites the stack frames of functions that take arguments on the stack. Only for setup.py --binaries: the compiler
built from source does it itself.

The compiler of the game saves s0-s7 and fp with sq/lq (16 bytes) instead of sd/ld (8 bytes) in every function with
arguments on the stack; the build that is left does not. The layout, measured in the original program:

    locals | saved registers, 16 bytes each | ra | saved float registers | end

each part and the end aligned to 16. Only offsets, the size of the frame and the opcodes of the saves change; no
instruction is added, removed or moved."""

import re

SAVED = {"$%d" % r for r in (16, 17, 18, 19, 20, 21, 22, 23, 30)} | {"$fp"}
RA = "$31"
QUAD = {"sd": "sq", "ld": "lq"}


def align(x):
    return (x + 15) & ~15


# --- does the mangled name (GCC 2.95) show more than 8 integer or more than 8 float arguments?


def _number(s, p):
    if s[p] == "_":
        q = s.index("_", p + 1)
        return int(s[p + 1 : q]), q + 1
    return int(s[p]), p + 1


def _skip_type(s, p):
    c = s[p]
    if c in "PRCVUSG":  # pointer, reference, const, ..
        return _skip_type(s, p + 1)
    if c == "A":  # array
        return _skip_type(s, s.index("_", p) + 1)
    if c in "vbcwsilxfdr":
        return p + 1
    if c.isdigit():  # class
        m = re.match(r"\d+", s[p:])
        return p + len(m[0]) + int(m[0])
    if c == "Q":  # class in a namespace or class
        if s[p + 1] == "_":
            q = s.index("_", p + 2)
            count, p = int(s[p + 2 : q]), q + 1
        else:
            count, p = int(s[p + 1]), p + 2
        for _ in range(count):
            p = _skip_type(s, p)
        return p
    if c == "t":  # template
        m = re.match(r"t(\d+)", s[p:])
        q = p + len(m[0]) + int(m[1])
        count, q = int(s[q]), q + 1
        for _ in range(count):
            if s[q] == "Z":
                q = _skip_type(s, q + 1)
            else:
                q = _skip_type(s, q)
                q += len(re.match(r"m?\d+|_\d+_", s[q:])[0])
        return q
    if c == "F":  # function
        p += 1
        while s[p] != "_":
            if s[p] == "T":
                p = _number(s, p + 1)[1]
            elif s[p] == "N":
                p = _number(s, p + 2)[1]
            elif s[p] == "e":
                p += 1
            else:
                p = _skip_type(s, p)
        return _skip_type(s, p + 1)
    raise ValueError(c)


def _argument_kinds(s, p):
    if s[p] == "C":
        p += 1
    if s[p] == "H":
        return None
    types = []
    if s[p] == "F":
        p += 1
    else:
        p = _skip_type(s, p)
        types.append("i")
    kinds = []
    while p < len(s):
        c = s[p]
        if c == "T":  # same type as argument k
            k, p = _number(s, p + 1)
            kinds.append(types[k])
            types.append(types[k])
        elif c == "N":  # the same n times
            n = int(s[p + 1])
            k, p = _number(s, p + 2)
            kinds += [types[k]] * n
            types += [types[k]] * n
        elif c in "ev":
            p += 1
        else:
            kind = "f" if c == "f" else "i"
            p = _skip_type(s, p)
            types.append(kind)
            kinds.append(kind)
    return kinds


def has_stack_arguments(name):
    for m in re.finditer(r"__(?=(?:C?(?:\d|Q|t)|F|H))", name):
        try:
            kinds = _argument_kinds(name, m.end())
        except (IndexError, ValueError, KeyError, TypeError):
            continue
        if kinds:
            return kinds.count("i") > 8 or kinds.count("f") > 8
    return False


# --- the rewriting


def _layout(old, start):
    """old: offset -> register. Returns the new offset of each old one, and the new size of the frame"""
    new = {}
    p = align(start)
    for o in sorted(o for o, r in old.items() if r in SAVED):
        new[o] = p
        p += 16
    for o, r in old.items():
        if r == RA:
            new[o] = p
            p += 8
    p = align(p)
    for o in sorted(o for o, r in old.items() if r not in SAVED and r != RA):
        new[o] = p
        p += 8
    return new, align(p)


def _large(lines, frame, locals_end):
    """frames of 32 KB and more: the saves go through $13 = $sp + frame, other offsets through li and ori"""
    access = re.compile(r"^(\s+)(sd|ld|s\.s|l\.s)(\s+)(\$(?:f?\d+|fp)),(-\d+)\(\$13\)(.*)$")
    old = {}
    for l in lines:
        m = access.match(l)
        if m:
            old.setdefault(frame + int(m[5]), m[4])
    assert min(old) >= locals_end
    new, size = _layout(old, locals_end)
    out, high = [], {}
    for l in lines:
        m = access.match(l)
        li = re.match(r"^\s+li\s+(\$\d+),(\d+)\s", l)
        ori = re.match(r"^(\s+ori\s+)(\$\d+),(\$\d+),(0x[0-9a-f]+)(.*)$", l)
        if m:
            op = QUAD[m[2]] if m[4] in SAVED else m[2]
            l = "%s%s%s%s,%d($13)%s" % (m[1], op, m[3], m[4], new[frame + int(m[5])] - size, m[6])
        elif li:
            high[li[1]] = int(li[2])
        elif ori and ori[2] == ori[3] and ori[2] in high:
            value = high.pop(ori[2]) + int(ori[4], 16)
            if value >= frame:
                moved = value + size - frame
                assert moved >> 16 == value >> 16
                l = "%s%s,%s,0x%x%s" % (ori[1], ori[2], ori[3], moved & 0xFFFF, ori[5])
        out.append(l.replace("$sp,%d," % frame, "$sp,%d," % size) if ".frame" in l else l)
    return out


def _function(lines):
    text = "\n".join(lines)
    m = re.search(r"\.frame\s+\$sp,(\d+),\$31\s+# vars= (\d+), regs= \d+/\d+, args= (\d+)", text)
    if not m or not int(m[1]):
        return lines
    frame, locals_end = int(m[1]), int(m[2]) + int(m[3])
    name = re.search(r"\.ent\s+(\S+)", text)
    by_name = bool(name) and has_stack_arguments(name[1])
    if frame > 32767:
        return _large(lines, frame, locals_end) if by_name else lines

    access = re.compile(r"^(\s+)([a-z0-9.]+)(\s+)(\$(?:f?\d+|fp)),(-?\d+)\(\$sp\)(.*)$")
    found = [m for m in map(access.match, lines) if m]
    if not by_name and not any(int(m[5]) >= frame and m[2][0] == "l" for m in found):
        return lines
    old = {}  # the saves: the first sd/s.s/s.d of a saved register above the locals
    for m in found:
        if locals_end <= int(m[5]) < frame:
            integer = m[2] == "sd" and (m[4] in SAVED or m[4] == RA)
            floating = m[2] in ("s.s", "s.d") and m[4] != "$fp" and int(m[4][2:]) >= 20
            if integer or floating:
                old.setdefault(int(m[5]), m[4])
    if not any(r in SAVED for r in old.values()):
        return lines
    new, size = _layout(old, locals_end)

    def moved(o, line):
        if o >= frame:
            return o + size - frame
        if o >= locals_end:
            raise SystemExit("stackframe: unexpected access: " + line)
        return o

    out = []
    for l in lines:
        m = access.match(l)
        address = re.match(r"^(\s+(?:addu|addiu|subu)\s+)(\$(?:\d+|sp|fp)),\$sp,(\d+)(.*)$", l)
        if m:
            o, op = int(m[5]), m[2]
            if o in new and m[4] == old[o]:
                op = QUAD[op] if m[4] in SAVED else op
                o = new[o]
            else:
                o = moved(o, l)
            l = "%s%s%s%s,%d($sp)%s" % (m[1], op, m[3], m[4], o, m[6])
        elif address:
            o = int(address[3])
            l = "%s%s,$sp,%d%s" % (address[1], address[2], size if address[2] == "$sp" else moved(o, l), address[4])
        elif re.match(r"^\s+\.frame", l):
            l = l.replace("$sp,%d," % frame, "$sp,%d," % size)
        out.append(l)
    return out


def rewrite(assembly):
    out, current, inside = [], [], False
    for l in assembly.split("\n"):
        inside = inside or bool(re.match(r"\s+\.ent\s", l))
        (current if inside else out).append(l)
        if inside and re.match(r"\s+\.end\s", l):
            out += _function(current)
            current, inside = [], False
    return "\n".join(out + current)
