# pc/ps2div-arm64.sed: ps2div.sed for 64-bit ARM. FPCR: flush to zero, toward zero. v29 to v31 and x16 are not used by the compiler (-ffixed in cmake/Game.cmake)
# x / 0 is the largest number with the sign of both (also 0 / 0); sqrt ignores the sign; float to int stops at the ends by itself;
# float to unsigned goes through 64 bits, so that negative numbers keep their bits as on the PC and the PS2
s/^\tfdiv\t(s[0-9]+), s([0-9]+), s([0-9]+)$/\teor\tv31.8b, v\2.8b, v\3.8b\n\tfdiv\ts30, s\2, s\3\n\tmov\tw16, 0x7f7fffff\n\tfabs\ts30, s30\n\tfmov\ts29, w16\n\tfminnm\ts30, s30, s29\n\tmovi\tv29.2s, 0x80, lsl 24\n\tbit\tv30.8b, v31.8b, v29.8b\n\tfmov\t\1, s30/
s/^\tfsqrt\t(s[0-9]+), (s[0-9]+)$/\tfabs\ts30, \2\n\tfsqrt\t\1, s30/
s/^\tfcvtzu\tw([0-9]+), (s[0-9]+)(, .*)?$/\tfcvtzs\tx\1, \2\3\n\tmov\tw\1, w\1/
s/^\tfcvtzu\t(s[0-9]+), (s[0-9]+)(, .*)?$/\tfcvtzs\tx16, \2\3\n\tfmov\t\1, w16/
