# pc/ps2float.sed: put between g++ -S and the assembler. The float instructions whose result differs on the PS2 become calls of pc/ps2float.S (explained there).
# Neither the calls nor the moves touch a register or flag that the compiler counts on; the operand is read before the call because it may be relative to %esp.
s/^\t(add|sub|div)ss\t(.*), (%xmm[0-9]+)$/\tmovss\t\3, ps2_a\n\tmovss\t\2, \3\n\tmovss\t\3, ps2_b\n\tcall\tps2_\1\n\tmovss\tps2_r, \3/
s/^\tsqrtss\t(.*), (%xmm[0-9]+)$/\tmovss\t\1, \2\n\tandps\tps2_abs, \2\n\tsqrtss\t\2, \2/
s/^\tcvttss2sil?\t(%xmm[0-9]+), (%e[a-z]+|%r[0-9]+d)$/\tmovss\t\1, ps2_a\n\tcall\tps2_toi\n\tmovl\tps2_r, \2/
s/^\tcvttss2sil?\t(.*), (%e[a-z]+|%r[0-9]+d)$/\tmovl\t\1, \2\n\tmovl\t\2, ps2_a\n\tcall\tps2_toi\n\tmovl\tps2_r, \2/
