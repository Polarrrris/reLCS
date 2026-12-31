// bits of the control register of a DMA channel (CHCR)
#pragma once
enum { CHCR_MODE = 0xC, CHCR_CHAIN = 4, CHCR_ASP = 0x30, CHCR_TTE = 0x40, CHCR_TIE = 0x80, CHCR_STR = 0x100 };
