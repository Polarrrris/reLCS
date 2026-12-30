// The matrices of the bones for the vector unit (0x23AAA8-0x23AEB8). Names ours
#include "vumath.h"
#include "display.h"
#include "rsl.h"
#include "lights.h"

extern "C" void *memcpy(void *, const void *, size_t);

extern uint8 vuSkinCode, vuSkinCodeEnd;	// 0x153110, 0x153AF0
extern uint8 vuSkinLoad2;			// 0x1531A8
extern void *gSkinFunctions[];			// 0x392740

sSkinState::sSkinState(uint32 max)
{
	if(max > 64)
		max = 64;
	maxMatrices = max;
	int32 bits = 0;
	max--;
	while(max){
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

static int32 GetSkinRoutines(cStageList *stages, sSkinState *skin);	// 0x23ABF0
static int32 SendMatrices(uint32 data, sSkinState *skin);	// 0x23AC48
static int32 SendChangedMatrices(uint32 data, sSkinState *skin);	// 0x23AE98

void
sSkinState::Attach(cStageList *stages)
{
	sStageFunctions functions((void*)GetSkinRoutines, (void*)SendMatrices, (void*)SendChangedMatrices, this, stages);
	stages->Add(&vuSkinCode, &vuSkinCodeEnd, maxMatrices * 4 | 1, gSkinFunctions, nil, &functions);
}

void
sSkinState::SetMatrices(RslMatrix *m, int32 num, bool doCopy)
{
	changed = true;
	if(doCopy)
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

// With 64 matrices the number of vectors is 256, which the VIF wants to have as 0; but the original uses the 0 for the DMA controller as well, which then sends nothing
static int32
SendMatrices(uint32 data, sSkinState *skin)
{
	int32 size = 0;
	uint32 bit = 1;
	for(uint32 i = 0; i < 2; i++){
		if(skin->matrices[i]){
			if(skin->copy & bit){
				uint32 num = skin->numMatrices * 4;
				uint64 *p = (uint64*)gDisplayList.m_current;
				gDisplayList.m_current = (uint8*)p + (num + 4) * 16;
				if(num == 256)
					num = 0;
				p[0] = 0x10000001;	// DMA: 1 quadword from here
				((uint32*)p)[2] = 0;
				((uint32*)p)[3] = 0x6C018000;	// VIF: one vector to the beginning of the buffer
				((uint32*)p)[4] = skin->numMatrices;
				((uint32*)p)[5] = skin->mask;
				((uint32*)p)[6] = data;
				p[4] = num | 0x10000000;
				((uint32*)p)[10] = 0;
				((uint32*)p)[11] = num << 16 | 0x6C008001;	// the matrices behind it
				memcpy(&p[6], skin->matrices[i], skin->numMatrices * 64);
				uint64 *tag = &p[6 + num * 2];
				((uint32*)tag)[2] = 0;
				((uint32*)tag)[3] = skin->routines[i] | 0x14000000;	// run
				tag[0] = 0x30000000;
			}else{
				uint32 num = skin->numMatrices * 4;
				uint64 *p = (uint64*)gDisplayList.m_current;
				gDisplayList.m_current = (uint8*)p + 0x40;
				if(num == 256)
					num = 0;
				p[0] = 0x10000001;
				((uint32*)p)[2] = 0;
				((uint32*)p)[3] = 0x6C018000;
				((uint32*)p)[4] = skin->numMatrices;
				((uint32*)p)[5] = skin->mask;
				((uint32*)p)[6] = data;
				p[4] = (uint64)(uint32)skin->matrices[i] << 32 | (num | 0x30000000);	// the matrices from where they are
				((uint32*)p)[10] = 0;
				((uint32*)p)[11] = num << 16 | 0x6C008001;
				p[6] = 0x30000000;
				((uint32*)p)[14] = 0;
				((uint32*)p)[15] = skin->routines[i] | 0x14000000;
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
	if(skin->changed)
		return SendMatrices(data, skin);
	return 0;
}
