// DMA controller (0x212680-0x212930) and the channel to vector unit 0 (0x18A100-0x18A210). All names ours
#include "types.h"

#define REG(address) (*(volatile uint32 *)IOREG(address))
#define D_CTRL REG(0x1000E000)
#define D_STAT REG(0x1000E010)
#define D_PCR REG(0x1000E020)
#define D_SQWC REG(0x1000E030)
#define D_ENABLER REG(0x1000F520)
#define D_ENABLEW REG(0x1000F590)
enum { CHCR_MODE = 0xC, CHCR_CHAIN = 4, CHCR_ASP = 0x30, CHCR_TTE = 0x40, CHCR_TIE = 0x80, CHCR_STR = 0x100 };
#define DMA_CALL 0x20 // identifier "next" in the highest byte of the tag

struct sDmaTag {
	uint16 qwc;
	uint8 pad;
	uint8 id;
	uint32 address;
};
struct sDmaChannel {
	uint32 chcr;
	uint32 pad0[3];
	uint32 madr;
	uint32 pad1[3];
	uint32 qwc;
	uint32 pad2[3];
	uint32 tadr;
};

static volatile sDmaChannel *const gDmaChannels[10] = { // 0x392608
	(volatile sDmaChannel *)IOREG(0x10008000), (volatile sDmaChannel *)IOREG(0x10009000),
	(volatile sDmaChannel *)IOREG(0x1000A000), (volatile sDmaChannel *)IOREG(0x1000B000),
	(volatile sDmaChannel *)IOREG(0x1000B400), 0, 0, 0, (volatile sDmaChannel *)IOREG(0x1000D000),
	(volatile sDmaChannel *)IOREG(0x1000D400)
};
static uint32 gDmaModes[10];  // 0x42C000
static void *gFirstChain;  // 0x3D98C0: chains that wait for DmaFlush
static sDmaTag *gLastTag;  // 0x3D98C4

// Address as the controller wants it: no cache bits, bit 31 for the scratch pad
//! MAYBE: a helper of ours, whether the original had one is not known
static inline uint32
DmaAddress(const void *p)
{
	uint32 address = (uint32)p & 0xCFFFFFFF;
	if (address & 0xC0000000)
		address += 0x40000000;
	return address;
}

void DmaSend(int32 channel, void *chain);

void
DmaFlush() // 0x212610
{
	if (gFirstChain) {
		uint32 mode = gDmaModes[1];
		gDmaModes[1] = mode | CHCR_TTE | 1;
		gLastTag->id = 0x70; // "end"
		DmaSend(1, gFirstChain);
		gDmaModes[1] = mode;
		gFirstChain = 0;
	}
}

// Appends a chain; tag is its last one
void
DmaSendChainDouble(void *chain, void *tag) // 0x212680
{
	if (gFirstChain == 0) {
		gFirstChain = chain;
		gLastTag = (sDmaTag *)tag;
		return;
	}
	uint32 address = DmaAddress(chain);
	gLastTag->id = DMA_CALL;
	gLastTag->address = address;
	gLastTag = (sDmaTag *)tag;
}

// Puts a chain in front of the others
void
DmaSendChainFirst(void *chain, void *tag) // 0x2126E8
{
	if (gFirstChain == 0) {
		gFirstChain = chain;
		gLastTag = (sDmaTag *)tag;
		return;
	}
	uint32 address = DmaAddress(gFirstChain);
	((sDmaTag *)tag)->address = address;
	((sDmaTag *)tag)->id = DMA_CALL;
	gFirstChain = chain;
}

void
DmaInit() // 0x212740
{
	D_CTRL = 1;
	D_STAT = D_STAT & 0x631F0000 | 0xE31F;
	D_PCR = 0;
	D_ENABLEW = 0;
	gFirstChain = 0;
	gLastTag = 0;
	for (int32 i = 0; i < 10; i++)
		gDmaModes[i] = 1;
}

void
DmaSetup(
	int32 channel, int32 fromMemory, int32 transferTag, int32 interrupt, int32 unk, int32 skip, int32 size) // 0x2127C8
{
	D_SQWC = skip | size << 16;
	uint32 mode = fromMemory != 0;
	uint32 withTag = transferTag ? mode | CHCR_TTE : mode;
	uint32 withInterrupt = interrupt ? withTag | CHCR_TIE : withTag;
	gDmaModes[channel] = unk ? withInterrupt | 8 : withInterrupt;
}

void
DmaSend(int32 channel, void *chain) // 0x212810
{
	volatile sDmaChannel *c = gDmaChannels[channel];
	c->tadr = DmaAddress(chain);
	c->qwc = 0;
	D_STAT = 1 << channel;
	c->chcr = gDmaModes[channel] & ~CHCR_MODE | CHCR_STR | CHCR_CHAIN;
	SYNC();
	PC_ONLY(PlatformDmaStart(channel);)
}

// false: still busy after `timeout` looks. Assembly as in the original, which leaves the loop also when the coprocessor
// condition tells the end of the transfer
bool
DmaWait(int32 channel, int32 timeout) // 0x2128A8
{
	volatile sDmaChannel *c = gDmaChannels[channel];
	volatile uint32 *priority = &D_PCR;
	uint32 mask = 1;
	mask <<= channel;
#ifndef LCS_PC
	asm volatile(".set noreorder\n"
				 "sync.l\n"
				 "sync.p\n"
				 "addiu %0, %0, -1\n"
				 "1: lw $8, (%1)\n"
				 "andi $8, $8, 0x100\n" // CHCR_STR
				 "beqz $8, 3f\n"
				 "2: andi $8, %0, 0x7F\n"
				 "addiu %0, %0, -1\n"
				 "beqz $8, 1b\n"
				 "nop\n"
				 "beqz %0, 3f\n"
				 "nop\n"
				 "bc0f 2b\n"
				 "nop\n"
				 "3: add %0, %0, $0\n"
				 ".set reorder"
		: "+r"(timeout)
		: "r"(c)
		: "$8");
#else
	timeout--;
	while (c->chcr & CHCR_STR) {
		int32 rest = timeout & 0x7F;
		timeout--;
		if (rest != 0 && timeout == 0)
			break;
	}
#endif
	*priority = mask;
	if (timeout == 0)
		return false;
	while (c->chcr & CHCR_STR)
		;
	return true;
}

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
