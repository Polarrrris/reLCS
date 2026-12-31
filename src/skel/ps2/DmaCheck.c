// The check of DMA chains of Sony's DMA debugger (0x2E3158-0x2E3D44): looks at one tag, writes what it does to the
// output module (renderer/DebugText.c) and goes on to the next one. Nothing in the released game calls it; all names
// are ours
#include "sonydebug.h"

enum {
	CHECK_TAG_REFE,
	CHECK_TAG_CNT,
	CHECK_TAG_NEXT,
	CHECK_TAG_REF,
	CHECK_TAG_REFS,
	CHECK_TAG_CALL,
	CHECK_TAG_RET,
	CHECK_TAG_END,
	NUM_DMA_TAGS
};
enum {
	DMA_VIF0,
	DMA_VIF1,
	DMA_GIF,
	DMA_FROM_IPU,
	DMA_TO_IPU,
	DMA_SIF0,
	DMA_SIF1,
	DMA_SIF2,
	DMA_FROM_SPR,
	DMA_TO_SPR,
	NUM_DMA_CHANNELS
};

typedef struct {
	uint32 m_words[4];
} sDmaTag; // REFE to END and the size in the first word, the address in the second

// Registers of a channel
typedef struct {
	// 0x00
	uint32 m_direction : 1, unk_0 : 1, m_mode : 2, m_stackDepth : 2, m_transferTag : 1, m_interrupt : 1, m_started : 1,
		unk_0b : 7, m_tag : 16;
	uint32 m_address; // 0x04
	uint32 m_size; // 0x08: in units of 16 bytes
	uint32 m_tagAddress; // 0x0C
	uint32 m_stack[2]; // 0x10
} sDmaCheckRegisters;

const char *gDmaTagNames[NUM_DMA_TAGS] = { "REFE", "CNT", "NEXT", "REF", "REFS", "CALL", "RET", "END" }; // 0x3988B8
// 0x3988D8
const char *gDmaChannelNames[NUM_DMA_CHANNELS] = { "VIF0", "VIF1", "GIF", "fromIPU", "toIPU", "SIF0", "SIF1", "SIF2",
	"fromSPR", "toSPR" };
const char *gDmaPriorityNames[4] = { "No priority", "*RESERVED*", "Disabled", "Enabled" }; // 0x398900
uint32 gLastMainAddress = 0x7FFFFFF; // 0x3D7AF8
int32 gDmaNotVU1 = 0; // 0x3D7AFC: other end of the last area
int32 gDmaPrintLines = 1; // 0x3D7B00
uint32 gDmaChannel; // 0x3DA138
static char gDmaMessage[1024]; // 0x628220
static char gDmaLine[1024]; // 0x628620
static sDmaCheckRegisters *gDmaRegisters; // 0x3D9AB8
static uint32 gNextDmaTag; // 0x3D9ABC
static int32 gNumDmaTags[NUM_DMA_TAGS]; // 0x628A20
static int32 gNumDmaQuads[NUM_DMA_TAGS]; // 0x628A40

uint32 DmaToMemoryAddress(uint32 address);

// Not in the program, but its texts are: the linker took it out. How it wrote them is a guess
void
PrintDmaStatistics(void)
{
	int32 numTags = 0;
	int32 numQuads = 0;
	int32 i;

	puts("==== DMA STATISTICS ====");
	puts("  Tags      # Tags    QWords Txfr'd");
	puts("  ----      ------    -------------");
	for (i = 0; i < NUM_DMA_TAGS; i++) {
		printf("  %-12s%4d%6s%6d", gDmaTagNames[i], gNumDmaTags[i], "", gNumDmaQuads[i]);
		numTags += gNumDmaTags[i];
		numQuads += gNumDmaQuads[i];
	}
	puts("            ======    =============");
	printf("  %12s%4d%6s%6d", "", numTags, "", numQuads);
}

int32
DmaMessage(int32 number, int32 kind, uint32 tag, const char *text)
{
	sprintf(gDmaMessage, "%s : ", gDmaChannelNames[gDmaChannel]);
	if (tag) {
		uint32 *p = (uint32 *)DmaToMemoryAddress(tag);
		sprintf(gDmaMessage + strlen(gDmaMessage), ESC "[33m%08x" ESC "[0m:[" ESC "[35m%08x.%08x" ESC "[0m] ", p, p[1],
			p[0]);
	}
	switch (kind) {
	case DEBUG_WARNING: strcat(gDmaMessage, ESC "[43m" ESC "[30m" ESC "[5m"); break;
	case DEBUG_EXIT:
	case DEBUG_FATAL: strcat(gDmaMessage, ESC "[41m" ESC "[30m" ESC "[5m"); break;
	}
	strcat(gDmaMessage, text);
	strcat(gDmaMessage, ESC "[0m");
	return DebugMessage(number, kind, gDmaMessage);
}

// In the main memory, the scratchpad or the memories of the vector units
int32
IsDmaAddress(uint32 address)
{
	uint32 last;
	int32 valid;

	if (address >> 28 == 2 || address >> 28 == 3)
		address &= 0xFFFFFFF;
	last = gDmaNotVU1 ? 0x11007FFF : 0x11004FFF;
	valid = false;
	if ((address >= 0x100000 && address <= gLastMainAddress) || (address >= 0x70000000 && address < 0x70004000) ||
		(address >= 0x11000000 && address < 0x11001000) || (address >= 0x11004000 && address <= last) ||
		(address >= 0x1100C000 && address < 0x11010000) || (address >= 0x11008000 && address < 0x1100C000))
		valid = true;
	return valid;
}

// The address where the processor finds it: not in the cache
uint32
DmaToMemoryAddress(uint32 address)
{
	if ((int32)address < 0)
		address = (address & 0xFFFFFF0) | 0x70000000; // bit 31: scratchpad
	if (address >> 28 == 0 || address >> 28 == 3)
		address = (address & 0xFFFFFFF) | 0x20000000;
	return address;
}

uint32
MemoryToDmaAddress(uint32 address)
{
	if ((address & 0xF0000000) == 0x70000000) {
		address &= 0xFFFFFFF;
		address |= 0x80000000;
	}
	return address;
}

int32
CheckDmaAddress(uint32 address, const char *name)
{
	int32 result = 0;
	if ((address & 0xF0000000) == 0x70000000) {
		sprintf(gDebugInitError, "%s at %p looks like a scratchpad address, but bit 31 is not set.", name, address);
		result = DmaMessage(1040, DEBUG_WARNING, 0, gDebugInitError);
	}
	if (address & 15) {
		sprintf(gDebugInitError, "%s at %p is not quadword aligned.", name, address);
		result |= DmaMessage(30, DEBUG_EXIT, 0, gDebugInitError);
	}
	if (!IsDmaAddress(DmaToMemoryAddress(address))) {
		sprintf(gDebugInitError, "%s (0x%08x) is not in a valid address range", name, address);
		result |= DmaMessage(40, DEBUG_EXIT, 0, gDebugInitError);
	}
	return result;
}

// Not in the program, but its text is: the linker took it out
int32
CheckDmaData(uint32 address)
{
	return CheckDmaAddress(address, "DMA data");
}

int32
CheckDmaTag(void)
{
	uint32 first[4], end[4];
	int32 i;
	int32 result = 0;
	uint32 id;
	sDmaTag *tag = (sDmaTag *)DmaToMemoryAddress(gDmaRegisters->m_tagAddress);
	uint32 word = tag->m_words[0];
	uint32 tagAddress = tag->m_words[1];
	uint32 address;
	int32 transferTag = gDmaRegisters->m_transferTag;
	int32 size, interrupt, priority, depth, numAreas;

	id = word >> 28 & 7;
	size = word & 0xFFFF;
	interrupt = word >> 31;
	priority = word >> 26 & 3;

	address = tagAddress;
	depth = gDmaRegisters->m_stackDepth;

	gDmaLine[0] = '\0';
	DEBUG_addField(FIELD_NAME, gDmaLine, ESC "[42m" ESC "[30mDMA %s%s %-4s" ESC "[0m [" ESC "[36m%08x" ESC "[0m]",
		depth ? "->" : "  ", depth == 2 ? "->" : "  ", gDmaTagNames[id], tag);
	DEBUG_addField(FIELD_VALUE, gDmaLine, "[" ESC "[35m%08x.%08x" ESC "[0m]", tagAddress, word);
	DEBUG_addField(FIELD_VALUE, gDmaLine, "CHAN=" ESC "[32m%s" ESC "[0m", gDmaChannelNames[gDmaChannel]);
	DEBUG_addField(FIELD_VALUE, gDmaLine, "TTE=" ESC "[32m%d" ESC "[0m", transferTag);
	DEBUG_addField(FIELD_VALUE, gDmaLine, "IRQ=" ESC "[32m%d" ESC "[0m", interrupt);
	DEBUG_addField(FIELD_VALUE, gDmaLine, "PCE=" ESC "[32m%11s" ESC "[0m", gDmaPriorityNames[priority]);
	DEBUG_addField(FIELD_VALUE, gDmaLine, "QWC:" ESC "[32m0x%04x" ESC "[0m" ESC "[0m", size);

	if (priority == 1)
		result = DmaMessage(20, DEBUG_FATAL, (uint32)tag, "PCE field is 1, which is reserved.");
	if (word >> 16 & 0x3FF)
		result |= DmaMessage(1010, DEBUG_WARNING, (uint32)tag,
			"Bits 16-25 in this DMA tag are not 0. You may be trying to transfer >= 1Mb?");
	if (id == CHECK_TAG_REFS && gDmaChannel != DMA_VIF1 && gDmaChannel != DMA_SIF1 && gDmaChannel != DMA_GIF)
		result |= DmaMessage(70, DEBUG_FATAL, (uint32)tag,
			"DMA tag of type REFS encountered, but this is only permitted on VIF1, GIF & SIF1 channels!");
	if ((id == CHECK_TAG_CALL || id == CHECK_TAG_RET) && gDmaChannel > DMA_GIF)
		result |= DmaMessage(70, DEBUG_FATAL, (uint32)tag,
			"DMA tag of type CALL/RET encountered, but this is only permitted on VIF0, VIF1 & GIF channels!");
	if (id != CHECK_TAG_CNT && id != CHECK_TAG_RET && id != CHECK_TAG_END) {
		if (size == 0 && id == CHECK_TAG_REFE && tagAddress == 0)
			result |= DmaMessage(1100, DEBUG_WARNING, (uint32)tag,
				"REFE tag's QWC=0 and trying to transfer from ADDR=0 - accidentally nulled DMA tag?");
		else if (!(size == 0 && id == CHECK_TAG_REF && tagAddress == 0)) {
			result |= CheckDmaAddress(tagAddress, "ADDR field");
			address = DmaToMemoryAddress(tagAddress);
			if (result & (DEBUG_EXIT | DEBUG_FATAL))
				result |= DmaMessage(40, DEBUG_FATAL, (uint32)tag, "DMA tag ADDR field is invalid");
		}
	}

	// what is transferred
	numAreas = 0;
	if (id == CHECK_TAG_REF || id == CHECK_TAG_REFE || id == CHECK_TAG_REFS) {
		if (transferTag) {
			first[numAreas] = (uint32)tag;
			end[numAreas] = (uint32)(tag + 1);
			numAreas++;
		}
		if (size) {
			first[numAreas] = DmaToMemoryAddress(address);
			end[numAreas] = first[numAreas] + size * 16;
			numAreas++;
		}
	} else {
		if (transferTag)
			first[0] = (uint32)tag;
		else
			first[0] = (uint32)(tag + 1);
		if (size || transferTag) {
			end[numAreas] = (uint32)(tag + (size + 1));
			numAreas++;
		}
	}
	for (i = 0; i < numAreas; i++) {
		int32 areaResult = CheckDmaAddress(MemoryToDmaAddress(first[i]), "Transfer start address");
		areaResult |= CheckDmaAddress(MemoryToDmaAddress(end[i] - 16), "Transfer end address");
		if (areaResult & (DEBUG_EXIT | DEBUG_FATAL)) {
			sprintf(gDebugInitError, "Data to be transferred falls outside main mem/scratch pad RAM. [%08x -> %08x]",
				first[i], end[i]);
			result |= DmaMessage(40, DEBUG_FATAL, 0, gDebugInitError);
			break;
		}
	}
	if (numAreas == 0)
		DEBUG_addField(FIELD_LINE, gDmaLine, "Transfers from: [" ESC "[33mNo data is transferred" ESC "[0m]");
	else
		for (i = 0; i < numAreas; i++)
			DEBUG_addField(FIELD_LINE, gDmaLine,
				"Transfers: [" ESC "[33m%08x" ESC "[0m->" ESC "[33m%08x" ESC "[0m) [len(qwords):" ESC "[32m0x%x" ESC
				"[0m]%s",
				first[i], end[i], (end[i] - first[i]) / 16, i == 0 && transferTag ? " (Includes DMA tag)" : "");
	gNumDmaTags[id]++;
	for (i = 0; i < numAreas; i++)
		gNumDmaQuads[id] += (end[i] - first[i]) / 16;

	// what the hardware does
	gDmaRegisters->m_size = size;
	if (id < NUM_DMA_TAGS) {
		switch (id) {
		case CHECK_TAG_CNT:
			gNextDmaTag = (uint32)(tag + (size + 1));
			gDmaRegisters->m_address = MemoryToDmaAddress((uint32)(tag + 1));
			break;
		case CHECK_TAG_REFE:
		case CHECK_TAG_REF:
		case CHECK_TAG_REFS:
			if (id == CHECK_TAG_REFE)
				gNextDmaTag = 0;
			else
				gNextDmaTag = MemoryToDmaAddress((uint32)(tag + 1));
			gDmaRegisters->m_address = MemoryToDmaAddress(address);
			break;
		case CHECK_TAG_END:
			gNextDmaTag = 0;
			gDmaRegisters->m_address = MemoryToDmaAddress((uint32)(tag + 1));
			break;
		case CHECK_TAG_RET: {
			uint8 calls = gDmaRegisters->m_stackDepth;
			if (calls == 0) {
				gNextDmaTag = 0;
				result |= DmaMessage(
					1030, DEBUG_WARNING, (uint32)tag, "RET tag encountered, but the call stack is not empty!");
			} else if (calls == 1)
				gNextDmaTag = gDmaRegisters->m_stack[0];
			else if (calls == 2)
				gNextDmaTag = gDmaRegisters->m_stack[1];
			else
				DEBUG_ERROR(610, ("Logic error - ASP of CHCR is > 2\n"));
			gDmaRegisters->m_address = MemoryToDmaAddress((uint32)(tag + 1));
			break;
		}
		case CHECK_TAG_NEXT:
			gNextDmaTag = MemoryToDmaAddress(address);
			gDmaRegisters->m_address = MemoryToDmaAddress((uint32)(tag + 1));
			break;
		case CHECK_TAG_CALL: {
			uint8 calls;
			gNextDmaTag = MemoryToDmaAddress(address);
			calls = gDmaRegisters->m_stackDepth;
			if (calls == 0) {
				gDmaRegisters->m_stack[0] = (uint32)(tag + (size + 1));
				gDmaRegisters->m_stackDepth++;
			} else if (calls == 1) {
				gDmaRegisters->m_stack[1] = (uint32)(tag + (size + 1));
				gDmaRegisters->m_stackDepth++;
			} else if (calls == 2) {
				gNextDmaTag = 0;
				result |= DmaMessage(
					60, DEBUG_EXIT, (uint32)tag, "DMA tag of type CALL encountered, but call stack is full!");
			}
			gDmaRegisters->m_address = MemoryToDmaAddress((uint32)(tag + 1));
			break;
		}
		}
	}
	if (gDmaPrintLines)
		result |= DebugAddLine(gDmaLine);
	return result;
}
