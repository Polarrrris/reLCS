// The matrices of the bones for the vector unit (0x23AAA8-0x23AEB8). Names ours
#include "vumath.h"
#include "display.h"
#include "rsl.h"
#include "lights.h"

extern "C" void *memcpy(void *, const void *, size_t);

extern uint8 vuSkinCode, vuSkinCodeEnd; // 0x153110, 0x153AF0
extern uint8 vuSkinLoad2;   // 0x1531A8
extern void *gSkinFunctions[];   // 0x392740

sSkinState::sSkinState(uint32 max)
{
	if (max > 64)
		max = 64;
	maxMatrices = max;
	int32 bits = 0;
	max--;
	while (max) {
		bits++;
		max >>= 1;
	}
	copy = 0;
	mask = (1 << (bits + 2)) - 1;
	numMatrices = 0;
	matrices[0] = nil;
	matrices[1] = nil;
}

sSkinState::~sSkinState() {}

static int32 GetSkinRoutines(cStageList *stages, sSkinState *skin); // 0x23ABF0
static int32 SendMatrices(uint32 data, sSkinState *skin); // 0x23AC48
static int32 SendChangedMatrices(uint32 data, sSkinState *skin); // 0x23AE98

void
sSkinState::Attach(cStageList *stages)
{
	sStageFunctions functions((void *)GetSkinRoutines, (void *)SendMatrices, (void *)SendChangedMatrices, this, stages);
	stages->Add(&vuSkinCode, &vuSkinCodeEnd, maxMatrices * 4 | 1, gSkinFunctions, nil, &functions);
}

void
sSkinState::SetMatrices(RslMatrix *m, int32 num, bool doCopy)
{
	changed = true;
	if (doCopy)
		copy = 1;
	else
		copy = 0;
	numMatrices = num;
	matrices[0] = m;
	matrices[1] = nil;
	SetLightsDirty();
}

static int32
GetSkinRoutines(cStageList *stages, sSkinState *skin)
{
	void *data;
	skin->routines[0] = stages->Find(&vuSkinCode, &data);
	skin->routines[1] = stages->Find(&vuSkinLoad2, &data);
	PC_ONLY(return 0;)
}

struct sSkinQuad { // one quadword of the list, name ours
	union {
		uint32 w[4];
		uint64 d[2];
	};
	void SetTag(uint32 dma, uint32 vif0, uint32 vif1, void *addr = nil)
	{
		d[0] = dma | (uint64)(uint32)addr << 32;
		w[2] = vif0;
		w[3] = vif1;
	}
	void Set(sSkinState *skin, uint32 data)
	{
		w[1] = skin->mask;
		w[0] = skin->numMatrices;
		w[2] = data;
	}
};

// With 64 matrices the number of vectors is 256, which the VIF wants to have as 0; but the original uses the 0 for the
// DMA controller as well, which then sends nothing
static int32
SendMatrices(uint32 data, sSkinState *skin)
{
	uint32 cnt = 0x10000000; // DMA: what follows the tag
	uint32 ref = 0x30000000; // DMA: from another address
	int32 size = 0;
	uint32 bit = 1;
	for (uint32 i = 0; i < 2; i++) {
		if (skin->matrices[i]) {
			if (skin->copy & bit) {
				uint32 num = skin->numMatrices * 4;
				sSkinQuad *p = (sSkinQuad *)gDisplayList.AllocQuads(num + 4);
				if (num == 256)
					num = 0;
				// DMA: 1 quadword from here; VIF: one vector to the beginning of the buffer
				p->SetTag(0x10000001, 0, 0x6C018000);
				(p + 1)->Set(skin, data);
				(p + 2)->SetTag(num | cnt, 0, num << 16 | 0x6C008001); // the matrices behind it
				memcpy(p + 3, skin->matrices[i], skin->numMatrices * 64);
				p += num + 3;
				p->SetTag(0x30000000, 0, skin->routines[i] | 0x14000000); // run
			} else {
				uint32 num = skin->numMatrices * 4;
				sSkinQuad *p = (sSkinQuad *)gDisplayList.AllocQuads(4);
				if (num == 256)
					num = 0;
				p->SetTag(0x10000001, 0, 0x6C018000);
				(p + 1)->Set(skin, data);
				// the matrices from where they are
				(p + 2)->SetTag(num | ref, 0, num << 16 | 0x6C008001, skin->matrices[i]);
				(p + 3)->SetTag(0x30000000, 0, skin->routines[i] | 0x14000000);
			}
			size += 1 + skin->numMatrices * 4;
		}
		bit <<= 1;
	}
	skin->changed = false;
	return size;
}

static int32
SendChangedMatrices(uint32 data, sSkinState *skin)
{
	if (skin->changed)
		return SendMatrices(data, skin);
	return 0;
}
