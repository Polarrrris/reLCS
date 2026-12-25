// Programs of the vector units: loading, and the list of stages that makes a vertex program (0x104BE0-0x104D3C, 0x150EC8-0x151800, 0x154650-0x154850,
// 0x1BA000, 0x1FC218, 0x267210-0x267390, 0x2BA090-0x2BA218, 0x2DA808). Names ours, see stages.h
#include "vumath.h"
#include "stages.h"


extern uint8 vuProgram;		// 0x24B5A0: the program that is always there
extern uint8 vuProgramEnd;		// 0x24DCA0
extern uint8 vuTransform;		// 0x24BBE0
extern uint8 vuDefaultRoutine;	// 0x24B770: does nothing (?)
extern uint8 vuStart;		// 0x24B6E8
extern uint8 vuPart1, vuPart2, vuPart3;	// 0x24BD90, 24C1D8, 24C9E0: places of the three parts of cBatchProgram
extern uint8 vuData, vuDataEnd;	// 0x3A1F40, 0x3A2900
extern uint8 vuDataStages, vuDataShader, vuDataFormat;	// 0x3A2160, 0x3A21A0, 0x3A2230
extern void *gBasicFunctions[];		// 0x398938
extern void *gShaderRoutines[];		// 0x388FA8: the programs that call 0, 1, 2 ... functions

struct sShaderFunction { uint32 function; void *data; };
static sShaderFunction gShaderFunctions[8];	// 0x64A0A8, size not known
static uint32 gNumShaderFunctions;		// 0x3D9BA4

#define VIF_UNPACK(num, label) (0x6C000000 | (num) << 16 | (uint32)((uint8*)(label) - (uint8*)&vuData) >> 4)
#define VU_ADDRESS(label) ((uint32)((uint8*)(label) - (uint8*)&vuProgram) >> 3)

// cShader: calls functions of the stages one after the other

cShader::cShader(cStageList *stages) { m_stages = stages; }

cShader::~cShader() {}

void
cShader::Begin()
{
	gNumShaderFunctions = 0;
}

void
cShader::AddStage(void *stage)
{
	void *data;
	uint32 function = m_stages->Find(stage, &data);
	if(function != 0xFFFFFFFF){
		uint32 n = gNumShaderFunctions;
		gShaderFunctions[n].function = function;
		gShaderFunctions[n].data = data;
		gNumShaderFunctions = n + 1;
	}
}

// The functions are stored from the end
void
cShader::End()
{
	m_routine = VU_ADDRESS(gShaderRoutines[gNumShaderFunctions]);
	sShaderFunction *to = (sShaderFunction*)&m_functions[5];
	sShaderFunction *from = &gShaderFunctions[gNumShaderFunctions - 1];
	for(uint32 i = 0; i < gNumShaderFunctions; i++)
		*to-- = *from--;
	vif[1] = VIF_UNPACK(4, &vuDataShader);
	tag = 0x60000004;	// DMA: ret with 4 quadwords
	vif[0] = 0x01000101;	// STCYCL
}

// cStageList

cStageList::cStageList()
{
	m_pVertexProgram = 0;
	m_codeAddress = 0;
	sStageRoutines routines;
	routines.routine[0] = &vuTransform;
	routines.routine[2] = &vuTransform;
	Add(&vuProgram, &vuProgramEnd, &vuData, &vuDataEnd, gBasicFunctions, &routines, nil);
}

cStageList::~cStageList()
{
	sStage::iterator end(m_stages.end());
	for(sStage::iterator stage(m_stages.begin()); !(stage == end); ++stage)
		if(stage->key)
			delete stage->key;
	m_stages.Clear();
}

void
cStageList::Add(void *code, void *codeEnd, void *data, void *dataEnd, void **functions, const sStageRoutines *routines, const sStageFunctions *callbacks)
{
	Add(code, codeEnd, (uint32)((uint8*)dataEnd - (uint8*)data) >> 4, functions, routines, callbacks);
}

void
cStageList::Add(void *code, void *codeEnd, uint32 dataSize, void **functions, const sStageRoutines *routines, const sStageFunctions *callbacks)
{
	sStage *stage = m_stages.Add();
	stage->key = new cProgramCode(code, codeEnd, functions, m_codeAddress);
	stage->data = m_pVertexProgram;
	if(callbacks)
		stage->functions = *callbacks;
	else{
		stage->functions.setConstants = nil;
		stage->functions.setLights = nil;
	}
	if(routines){
		stage->routines = *routines;
		stage->hasRoutines = true;
	}else
		stage->hasRoutines = false;
	m_codeAddress += (uint32)((uint8*)codeEnd - (uint8*)code) >> 3;
	*(uint32*)&m_pVertexProgram += dataSize;
}

// Makes the list that loads the programs of all stages, the table of their routines and the addresses of the two buffers for vertices.
// basicLoaded: leave out the program of the first stage
void
cStageList::SetLit(bool basicLoaded)
{
	sEntry *entry = m_entries;
	uint32 address = (uint32)m_pVertexProgram;
	uint32 offset = (0x400 - address) >> 1;
	m_chain.m_first.m_tags[m_chain.m_first.m_data].vif[0] = 0x03000000 | address;	// VIF: base
	m_chain.m_first.m_tags[m_chain.m_first.m_data].vif[1] = 0x02000000 | offset;	// offset
	m_offset = offset;
	m_base = (uint32)m_pVertexProgram;
	uint32 nothing = VU_ADDRESS(&vuDefaultRoutine);
	for(int32 i = 0; i < 4; i++){
		m_entries[i].routine2 = nothing;
		m_entries[i].routine3 = nothing;
		m_entries[i].routine = nothing;
		m_entries[i].data = 0;
	}
	sDmaLink *link = new sDmaLink[m_stages.count];
	m_links = link;
	sStage::iterator end(m_stages.end());
	for(sStage::iterator stage(m_stages.begin()); !(stage == end); ++stage, link++){
		if(stage.p == m_stages.begin()){
			if(!basicLoaded){
				link->SetCall(stage->key->list);
				m_chain.Add(link);
			}
		}else{
			link->SetCall(stage->key->list);
			m_chain.Add(link);
		}
		if(stage->hasRoutines == true){
			if((int32)stage->routines.routine[0] != -1)
				entry->routine = Find(stage->routines.routine[0], (void**)&entry->data);
			if((int32)stage->routines.routine[1] != -1)
				entry->routine2 = Find(stage->routines.routine[1], (void**)&entry->data);
			if((int32)stage->routines.routine[2] != -1)
				entry->routine3 = Find(stage->routines.routine[2], (void**)&entry->data);
			entry->data = (uint32)stage->data;
			entry++;
		}
	}
	m_chain.m_last.SetData(m_entries, 4, 0x01000101, VIF_UNPACK(4, &vuDataStages));
	m_chain.m_last.m_tags[m_chain.m_last.m_link].vif[0] = 0;
	m_chain.m_last.m_tags[m_chain.m_last.m_link].vif[1] = 0x14000000 | VU_ADDRESS(&vuStart);	// VIF: run
}

// Address of a function of any stage and of the data of that stage
int32
cStageList::Find(void *function, void **data)
{
	sStage::iterator end(m_stages.end());
	for(sStage::iterator stage(m_stages.begin()); !(stage == end); ++stage){
		int32 address = stage->key->Find(function);
		if(address != -1){
			*data = stage->data;
			return address;
		}
	}
	DebugPrintf("RSL3D_VuCodePkt::ReturnFunctionAddress()...Function not found.\n");
	return -1;
}

// sDmaLink

sDmaLink::sDmaLink()
{
	m_data = 0;
	m_link = 1;
	SetNoData();
	SetEnd();
	m_tags[0].vif[0] = 0;
	m_tags[0].vif[1] = 0;
	m_tags[1].vif[0] = 0;
	m_tags[1].vif[1] = 0;
}

void
sDmaLink::Insert(sDmaLink *prev, sDmaLink *next)
{
	prev->SetNext(this);
	SetPrev(prev);
	SetNext(next);
	next->SetPrev(this);
}

sDmaLink *sDmaLink::GetPrev() { return m_prev; }
void sDmaLink::SetPrev(sDmaLink *prev) { m_prev = prev; }

void
sDmaLink::SetNext(sDmaLink *next)
{
	sTag *tag = &m_tags[m_link];
	uint32 vif0 = tag->vif[0];
	uint32 vif1 = tag->vif[1];
	tag->dma = (uint64)(int32)next->m_tags << 32 | 0x20000000;	// next
	tag->vif[1] = vif1;
	tag->vif[0] = vif0;
	m_next = next;
}

void
sDmaLink::SetData(void *data, uint32 size, uint32 vif0, uint32 vif1)
{
	sTag *tag = &m_tags[m_data];
	tag->dma = (uint64)(int32)data << 32 | (size | 0x30000000);	// ref
	tag->vif[1] = vif1;
	tag->vif[0] = vif0;
}

void
sDmaLink::SetNoData()
{
	sTag *tag = &m_tags[m_data];
	tag->dma = 0x30000000;
	tag->vif[1] = 0;
	tag->vif[0] = 0;
}

void
sDmaLink::SetCall(void *list)
{
	sTag *tag = &m_tags[m_data];
	tag->dma = (uint64)(int32)list << 32 | 0x50000000;	// call
	tag->vif[1] = 0;
	tag->vif[0] = 0;
}

void
sDmaLink::SetReturn()
{
	sTag *tag = &m_tags[m_link];
	tag->dma = 0x60000000;	// ret
	tag->vif[1] = 0;
	tag->vif[0] = 0;
}

void
sDmaLink::SetEnd()
{
	sTag *tag = &m_tags[m_link];
	tag->dma = 0x70000000;	// end
	tag->vif[1] = 0;
	tag->vif[0] = 0;
}

// Where the streams of a batch lie in the buffer of the vector unit. Drawing in parts uses single buffers at the beginning of its memory
void
cVertexFormat::Create(void *program, int32 format, int32 inParts)	// 0x1BA000
{
	uint32 address = (uint32)program;
	uint32 bits, size, stream;
	uint32 next, bit;
	uint32 *streams = &commands[4];
	if(inParts){
		next = address + 1;
		size = 0;
		for(bits = format; bits; bits >>= 1)
			size += bits & 1;
		numVertices = (0x3F5 - address) / (size + 6) & ~1;
		streams = &commands[4];
		for(stream = 0, bit = 1; stream < 6; stream++, bit <<= 1, streams++){
			*streams = 1;
			if(format & bit){
				*streams = next;
				next += numVertices;
			}
		}
		uint32 offset = (0x400 - next) >> 1;
		commands[11] = 4;		// 0x2C
		commands[0] = next | 0x03000000;	// VIF: base
		commands[1] = offset | 0x02000000;	// offset
		commands[3] = VIF_UNPACK(2, &vuDataFormat);
		commands[10] = 0;		// 0x28
		commands[2] = 0;
		unk_34 = next;
		unk_38 = offset;
	}else{
		uint32 offset = (0x400 - address) >> 1;
		size = 0;
		for(bits = format; bits; bits >>= 1)
			size += bits & 1;
		uint32 num = (offset - 2) / (size + 3);
		next = 1;
		for(stream = 0, bit = 1; stream < 6; stream++, bit <<= 1, streams++){
			*streams = 1;
			if(format & bit){
				*streams = next;
				next += num;
			}
		}
		commands[11] = next;
		commands[10] = 0xFFFF;
		commands[0] = address | 0x03000000;
		commands[1] = offset | 0x02000000;
		commands[3] = VIF_UNPACK(2, &vuDataFormat);
		numVertices = num & ~1;
		unk_34 = address;
		unk_38 = offset;
		commands[2] = 0;
	}
}

// cVu0Program

cVu0Program::cVu0Program(void *start, void *end, uint32 address)
 : cVuUpload(start, end, address, 1)
{
	this->start = (uint8*)start;
	this->address = address;
}

void DmaWaitVu0();			// 0x18A100
void DmaWait();				// 0x18A120
void DmaStartChain(void *list, uint32 flags);	// 0x18A140

void
cVu0Program::Load()
{
	DmaWaitVu0();
	DmaStartChain(list, 0x40);
}

void
cVu0Program::Wait()
{
	DmaWait();
}

// cProgramCode

cProgramCode::cProgramCode(void *start, void *end, void **functions, uint32 address)
 : cVuUpload(start, end, address, 0)
{
	m_numFunctions = 0;
	for(void **f = functions; (int32)*f != -1; f++)
		m_numFunctions++;
	m_functions = new sFunction[m_numFunctions];
	for(uint32 i = 0; i < (uint32)m_numFunctions; i++, functions++){
		m_functions[i].label = *functions;
		m_functions[i].address = ((uint32)((uint8*)*functions - (uint8*)start) >> 3) + address;
	}
}

cProgramCode::~cProgramCode()
{
	if(m_functions)
		delete[] m_functions;
}

int32
cProgramCode::Find(void *label)
{
	for(int32 i = 0; i < m_numFunctions; i++)
		if(m_functions[i].label == label)
			return m_functions[i].address;
	return -1;
}

// cVuUpload: in blocks of 256 instructions

cVuUpload::cVuUpload(void *start, void *end, uint32 address, int32 isEnd)
{
	uint8 *from = (uint8*)start;
	uint32 length = (uint8*)end - from;
	uint32 num = length >> 11;
	if(length >> 3 & 0xFF)
		num++;
	size = length >> 4;
	list = new uint64[(num + 1) * 2];
	for(uint32 i = 0; i < num; i++){
		uint8 *to = (uint8*)end;
		if((uint32)(to - from) > 0x800)
			to = from + 0x800;
		uint32 bytes = to - from;
		uint64 *tag = &list[i * 2];
		tag[0] = (uint64)(int32)from << 32 | (bytes >> 4 | 0x30000000);	// DMA: ref
		((uint32*)tag)[3] = (bytes >> 3 & 0xFF) << 16 | (address | 0x4A000000);	// VIF: program, 0 means 256
		((uint32*)tag)[2] = 0;
		address += bytes >> 3;
		from = to;
	}
	uint64 *tag = &list[num * 2];
	tag[0] = isEnd ? 0x70000000 : 0x60000000;	// end or ret
	((uint32*)tag)[3] = 0;
	((uint32*)tag)[2] = 0;
}

cVuUpload::~cVuUpload()
{
	if(list)
		delete[] list;
}

// cBatchProgram

cBatchProgram::cBatchProgram(void *start1, void *end1, void *start2, void *end2, void *start3, void *end3)
{
	parts[0] = new cVuUpload(start1, end1, VU_ADDRESS(&vuPart1), 0);
	parts[1] = new cVuUpload(start2, end2, VU_ADDRESS(&vuPart2), 0);
	parts[2] = new cVuUpload(start3, end3, VU_ADDRESS(&vuPart3), 0);
	size = parts[0]->size + parts[1]->size + parts[2]->size;
}
