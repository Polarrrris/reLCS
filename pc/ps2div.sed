# pc/ps2div.sed: like ps2float.sed without additions and subtractions: division by zero, roots of negative numbers and too large integers as on the PS2, so that no infinity and no NaN can appear. Costs next to nothing; the last bit of about every fifth subtraction differs from the PS2 (pc/build.sh with EXACT=div)
s/^\t(div)ss\t(.*), (%xmm[0-9]+)$/\tmovss\t\3, ps2_a\n\tmovss\t\2, \3\n\tmovss\t\3, ps2_b\n\tcall\tps2_\1\n\tmovss\tps2_r, \3/
s/^\tsqrtss\t(.*), (%xmm[0-9]+)$/\tmovss\t\1, \2\n\tandps\tps2_abs, \2\n\tsqrtss\t\2, \2/
s/^\tcvttss2sil?\t(%xmm[0-9]+), (%e[a-z]+|%r[0-9]+d)$/\tmovss\t\1, ps2_a\n\tcall\tps2_toi\n\tmovl\tps2_r, \2/
s/^\tcvttss2sil?\t(.*), (%e[a-z]+|%r[0-9]+d)$/\tmovl\t\1, \2\n\tmovl\t\2, ps2_a\n\tcall\tps2_toi\n\tmovl\tps2_r, \2/
