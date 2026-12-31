#!/usr/bin/env python3
"""setup.py [--binaries [--compiler cc1plus.exe cc1.exe Ps2EeAs.exe] [--wibo FILE]]

Prepares tools/local for compare.py: the compilers of the game (C++ and C) and their assembler.

They are built from source: GCC 2.95.3 with the changes of SN Systems' build 1.36, by Joseph DiGiovanni, with compiler.patch
(README.md, "The compiler"), and the assembler by the same author. This needs git, make, bison and a GCC that can build
32-bit programs (gcc-multilib on Debian and Ubuntu), and takes 1 to 5 minutes.

--binaries: the programs of that time with a few bytes changed, and wibo, which runs them on Linux. What is not given is
downloaded from the collection of decomp.me and from wibo's releases. Every file is checked by its SHA-256."""

import argparse
import hashlib
import io
import os
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request

HERE = os.path.dirname(os.path.realpath(__file__))
LOCAL = os.path.join(HERE, "local")

# git finds exactly these commits or nothing
COMPILER = "https://github.com/Joseph-DiGiovanni/ps2-gcc", "81d16331e38044292d0a326ef61c7476ae045f76"
ASSEMBLER = "https://github.com/Joseph-DiGiovanni/ps2eeas", "3ac8d6b044d093a1a54b870fa93429a7246d1051"

# --binaries
COMPILER_URL = "https://github.com/decompme/compilers/releases/download/compilers/ee-gcc2.95.3-136.tar.gz"
WIBO_URL = "https://github.com/decompals/wibo/releases/download/1.3.0/wibo-i686"
SHA256 = {
    "cc1plus.exe": "78a0df900a396098986cbc97a8d3eab6dbbc587a343d4dbd22929a4112c003fb",
    "cc1.exe": "0393bcd31f91a6b9f0255db97f1cc99eba78ee8fc003e9a04dfabed1ae1d522e",
    "Ps2EeAs.exe": "cb5adda955e64626564212ef7e0c1434708c4e1ef423344a92ec8033306ed3aa",
    "wibo": "0c84510f18d3236771d31865900b3cf99911541f1c2cda2895f9be287cabe191",
}

# offset in cc1plus.exe, bytes before, bytes after. What each change does: README.md, "The compiler"
CHANGES = [
    (0x78A20, "538b5c", "31c0c3"),  # alias.c: no rule "fixed scalar and varying structure"
    (0x10ED85, "75", "eb"),  # mips.md, extzv: no 64-bit load of a structure with an alignment of 4
    (0x13B266, "c1e018c1f8", "e9a9000000"),  # loop.c: equal constants of different width are not moved as one
]
C_CHANGES = [(0xF000, "538b5c", "31c0c3"), (0xEAC46, "c1e018c1f8", "e9a9000000")]  # alias.c and loop.c in cc1.exe
# offset in Ps2EeAs.exe: a loop is filled up to 5 instructions before the delay slot, not to 6
ASSEMBLER_CHANGES = [(0x4DB6, "6683fefa", "6683fefb"), (0x4DE9, "8d7006", "8d7005")]
REGISTER_COUNT = 0x157B71, "892d84046200"
COUNT_63 = "83ed01909090"  # usable registers for the threshold of loop.c lowered by 1: nearly all files
COUNT_64 = "83ed00909090"  # as it was: the files in register_count_64.txt


def download(url):
    print("downloading", url)
    with urllib.request.urlopen(url) as r:
        return r.read()


def checked(name, data):
    found = hashlib.sha256(data).hexdigest()
    if found != SHA256[name]:
        sys.exit("%s is another version: SHA-256 %s, expected %s" % (name, found, SHA256[name]))
    return data


def changed(program, changes):
    program = bytearray(program)
    for offset, before, after in changes:
        before, after = bytes.fromhex(before), bytes.fromhex(after)
        assert program[offset : offset + len(before)] == before
        program[offset : offset + len(after)] = after
    return bytes(program)


def write(name, data):
    path = os.path.join(LOCAL, name)
    with open(path, "wb") as f:
        f.write(data)
    os.chmod(path, 0o755)


def run(folder, *command):
    print("+", *command, flush=True)
    r = subprocess.run(command, cwd=folder, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
    if r.returncode:
        sys.exit("%s\nfailed: %s" % ("\n".join(r.stdout.splitlines()[-30:]), " ".join(command)))


def fetch(source, folder):
    os.mkdir(folder)
    run(folder, "git", "init", "-q")
    run(folder, "git", "fetch", "-q", "--depth", "1", *source)
    run(folder, "git", "-c", "core.autocrlf=false", "checkout", "-q", "FETCH_HEAD")


def build():
    jobs = "-j%d" % (os.cpu_count() or 1)
    with tempfile.TemporaryDirectory(prefix="setup-", dir=LOCAL) as work:
        gcc, assembler = work + "/gcc", work + "/ps2eeas"
        fetch(ASSEMBLER, assembler)
        run(assembler, "make", jobs)
        fetch(COMPILER, gcc)
        run(gcc, "git", "apply", HERE + "/compiler.patch")
        run(gcc, "contrib/gcc_update", "--touch")
        os.mkdir(gcc + "/build")
        # what the Windows programs did, for example how they lay out structures, decides about the code here and there
        host = ["--host=i686-pc-linux-gnu", "--target=ee", "--enable-win32-compat"]
        run(gcc + "/build", "env", "CC=gcc -m32", "../configure", *host, "--prefix=" + work + "/installed")
        # static: runs without the 32-bit libraries too
        run(gcc + "/build", "make", jobs, "MAKEINFO=true", "LDFLAGS=-static", "all-gcc")
        for f in gcc + "/build/gcc/cc1", gcc + "/build/gcc/cc1plus", assembler + "/ps2eeas":
            run(work, "strip", f)
            shutil.copy(f, LOCAL)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--binaries", action="store_true")
    p.add_argument("--compiler", nargs=3, metavar=("CC1PLUS", "CC1", "ASSEMBLER"))
    p.add_argument("--wibo")
    a = p.parse_args()
    if not a.binaries:
        if a.compiler or a.wibo:
            p.error("--compiler and --wibo need --binaries")
        os.makedirs(LOCAL, exist_ok=True)
        build()
        print("ready:", LOCAL)
        return
    if a.compiler:
        cc1plus, cc1, assembler = (open(f, "rb").read() for f in a.compiler)
    else:
        with tarfile.open(fileobj=io.BytesIO(download(COMPILER_URL))) as t:
            files = {os.path.basename(m.name): m for m in t.getmembers() if m.isfile()}
            cc1plus, cc1, assembler = (
                t.extractfile(files[n]).read() for n in ("cc1plus.exe", "cc1.exe", "Ps2EeAs.exe")
            )
    wibo = open(a.wibo, "rb").read() if a.wibo else download(WIBO_URL)

    checked("cc1plus.exe", cc1plus)
    os.makedirs(LOCAL, exist_ok=True)
    offset, before = REGISTER_COUNT
    write("cc1plus-63.exe", changed(cc1plus, CHANGES + [(offset, before, COUNT_63)]))
    write("cc1plus-64.exe", changed(cc1plus, CHANGES + [(offset, before, COUNT_64)]))
    write("cc1.exe", changed(checked("cc1.exe", cc1), C_CHANGES))
    write("Ps2EeAs.exe", changed(checked("Ps2EeAs.exe", assembler), ASSEMBLER_CHANGES))
    write("wibo", checked("wibo", wibo))
    for name in "cc1", "cc1plus", "ps2eeas":  # compare.py takes them if they are there
        if os.path.exists(os.path.join(LOCAL, name)):
            os.remove(os.path.join(LOCAL, name))
    print("ready:", LOCAL)


if __name__ == "__main__":
    main()
