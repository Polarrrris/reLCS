// Waiting for the DMA controller, and the channel to vector unit 0. Names ours
#include "types.h"
#include "dmaregisters.h"

#define REG(address) (*(volatile uint32 *)IOREG(address))
#define D_CTRL REG(0x1000E000)
#define D_STAT REG(0x1000E010)
#define D_PCR REG(0x1000E020)

static void EnableChannel(int32 channel);
static int32 WaitForChannel(volatile uint32 *chcr);

void
DmaWaitVu0() // 0x18A100: name not good, it switches the channel on
{
	EnableChannel(0);
}

void
DmaWait() // 0x18A120
{
	WaitForChannel((volatile uint32 *)IOREG(0x10008000));
}

void
DmaStartChain(void *chain, uint32 mode) // 0x18A140
{
	REG(0x10008020) = 0;
	REG(0x10008030) = (uint32)chain;
	D_STAT = 1;
	REG(0x10008000) = mode | CHCR_STR | CHCR_CHAIN;
	PC_ONLY(PlatformDmaStart(0);)
}

static void
EnableChannel(int32 channel) // 0x18A1B0
{
	uint32 control = D_CTRL;
	uint32 priority = D_PCR;
	D_CTRL = control | 1;
	D_PCR = priority | 1 << (channel + 16);
}

// How often it looked
static int32
WaitForChannel(volatile uint32 *chcr) // 0x18A1F0
{
	int32 n = 0;
	while (*chcr & CHCR_STR)
		n++;
	return n;
}
