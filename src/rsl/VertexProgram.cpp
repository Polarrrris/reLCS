// Programs of the vector units: loading, and the list of stages that makes a vertex program (0x104BE0-0x104D3C,
// 0x150EC8-0x151800, 0x154650-0x154850, 0x1BA000, 0x1FC218, 0x267210-0x267390, 0x2BA090-0x2BA218, 0x2DA808). Names
// ours, see stages.h
#include "vumath.h"
#include "stages.h"

extern uint8 vuProgram;  // 0x24B5A0: the program that is always there
extern uint8 vuProgramEnd;  // 0x24DCA0
extern uint8 vuTransform;  // 0x24BBE0
extern uint8 vuDefaultRoutine; // 0x24B770: does nothing (?)
extern uint8 vuStart;  // 0x24B6E8
extern uint8 vuPart1, vuPart2, vuPart3; // 0x24BD90, 24C1D8, 24C9E0: places of the three parts of cBatchProgram
extern uint8 vuData, vuDataEnd; // 0x3A1F40, 0x3A2900
extern uint8 vuDataStages, vuDataShader, vuDataVertexFormat; // 0x3A2160, 0x3A21A0, 0x3A2230
extern void *gBasicFunctions[];  // 0x398938
extern void *gShaderRoutines[];  // 0x388FA8: the programs that call 0, 1, 2 ... functions

struct sShaderFunction {
	uint32 function;
	void *data;
};
static sShaderFunction gShaderFunctions[8]; // 0x64A0A8, size not known
static uint32 gNumShaderFunctions;  // 0x3D9BA4

#define VIF_UNPACK(num, label) (0x6C000000 | (num) << 16 | (uint32)((uint8 *)(label) - (uint8 *)&vuData) >> 4)
#define VU_ADDRESS(label) ((uint32)((uint8 *)(label) - (uint8 *)&vuProgram) >> 3)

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
	if (function != 0xFFFFFFFF) {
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
	sShaderFunction *to = (sShaderFunction *)&m_functions[5];
	sShaderFunction *from = &gShaderFunctions[gNumShaderFunctions - 1];
	for (uint32 i = 0; i < gNumShaderFunctions; i++)
		*to-- = *from--;
	vif[1] = VIF_UNPACK(4, &vuDataShader);
	vif[0] = 0x01000101; // STCYCL
	tag = 0x60000004; // DMA: ret with 4 quadwords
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
	for (sStage::iterator stage(m_stages.begin()); !(stage == end); ++stage)
		if (stage->key)
			delete stage->key;
	m_stages.Clear();
}

void
cStageList::Add(void *code, void *codeEnd, void *data, void *dataEnd, void **functions, const sStageRoutines *routines,
	const sStageFunctions *callbacks)
{
	Add(code, codeEnd, (uint32)((uint8 *)dataEnd - (uint8 *)data) >> 4, functions, routines, callbacks);
}

void
cStageList::Add(void *code, void *codeEnd, uint32 dataSize, void **functions, const sStageRoutines *routines,
	const sStageFunctions *callbacks)
{
	sStage *stage = m_stages.Add();
	stage->key = new cProgramCode(code, codeEnd, functions, m_codeAddress);
	stage->data = m_pVertexProgram;
	if (callbacks)
		stage->functions = *callbacks;
	else {
		stage->functions.setConstants = nil;
		stage->functions.setLights = nil;
	}
	if (routines) {
		stage->routines = *routines;
		stage->hasRoutines = true;
	} else
		stage->hasRoutines = false;
	m_codeAddress += (uint32)((uint8 *)codeEnd - (uint8 *)code) >> 3;
	*(uint32 *)&m_pVertexProgram += dataSize;
}

// Makes the list that loads the programs of all stages, the table of their routines and the addresses of the two
// buffers for vertices. basicLoaded: leave out the program of the first stage
void
cStageList::SetLit(bool basicLoaded)
{
	uint32 address = (uint32)m_pVertexProgram;
	uint32 offset = (0x400 - address) >> 1;
	m_chain.m_first.m_tags[m_chain.m_first.m_data].vif[0] = 0x03000000 | address; // VIF: base
	m_chain.m_first.m_tags[m_chain.m_first.m_data].vif[1] = 0x02000000 | offset; // offset
	m_offset = offset;
	m_base = (uint32)m_pVertexProgram;
	for (int32 i = 0; i < 4; i++) {
		m_entries[i].routine2 = VU_ADDRESS(&vuDefaultRoutine);
		m_entries[i].routine3 = VU_ADDRESS(&vuDefaultRoutine);
		m_entries[i].routine = VU_ADDRESS(&vuDefaultRoutine);
		m_entries[i].data = 0;
	}
	m_links = new sDmaLink[m_stages.size()];
	sDmaLink *link = m_links;
	sEntry *entry = m_entries;
	sStage::iterator end(m_stages.end());
	for (sStage::iterator stage(m_stages.begin()); !(stage == end); ++stage, link++) {
		if (stage.p == m_stages.begin()) {
			if (!basicLoaded) {
				link->SetCall(stage->key->GetList());
				m_chain.Add(link);
			}
		} else {
			link->SetCall(stage->key->GetList());
			m_chain.Add(link);
		}
		if (stage->hasRoutines == true) {
			if ((int32)stage->routines.routine[0] != -1)
				entry->routine = Find(stage->routines.routine[0], (void **)&entry->data);
			if ((int32)stage->routines.routine[1] != -1)
				entry->routine2 = Find(stage->routines.routine[1], (void **)&entry->data);
			if ((int32)stage->routines.routine[2] != -1)
				entry->routine3 = Find(stage->routines.routine[2], (void **)&entry->data);
			entry->data = (uint32)stage->data;
			entry++;
		}
	}
	m_chain.m_last.SetData(m_entries, 4, 0x01000101, VIF_UNPACK(4, &vuDataStages));
	m_chain.m_last.m_tags[m_chain.m_last.m_link].vif[0] = 0;
	m_chain.m_last.m_tags[m_chain.m_last.m_link].vif[1] = 0x14000000 | VU_ADDRESS(&vuStart); // VIF: run
}

// Address of a function of any stage and of the data of that stage
int32
cStageList::Find(void *function, void **data)
{
	sStage::iterator end(m_stages.end());
	for (sStage::iterator stage(m_stages.begin()); !(stage == end); ++stage) {
		int32 address = stage->key->Find(function);
		if (address != -1) {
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

sDmaLink *
sDmaLink::GetPrev()
{
	return m_prev;
}
void
sDmaLink::SetPrev(sDmaLink *prev)
{
	m_prev = prev;
}

void
sDmaLink::SetNext(sDmaLink *next)
{
	m_tags[m_link].Set(
		(uint64)(int32)next->m_tags << 32 | 0x20000000, m_tags[m_link].vif[0], m_tags[m_link].vif[1]); // next
	m_next = next;
}

void
sDmaLink::SetData(void *data, uint32 size, uint32 vif0, uint32 vif1)
{
	m_tags[m_data].Set((size | 0x30000000) | (uint64)(int32)data << 32, vif0, vif1); // ref
}

void
sDmaLink::SetNoData()
{
	m_tags[m_data].Set(0x30000000, 0, 0);
}

void
sDmaLink::SetCall(void *list)
{
	m_tags[m_data].Set((uint64)(int32)list << 32 | 0x50000000, 0, 0); // call
}

void
sDmaLink::SetReturn()
{
	m_tags[m_link].Set(0x60000000, 0, 0); // ret
}

void
sDmaLink::SetEnd()
{
	m_tags[m_link].Set(0x70000000, 0, 0); // end
}

// Where the streams of a batch lie in the buffer of the vector unit. Drawing in parts uses single buffers at the
// beginning of its memory
uint32
cVertexFormat::Create(void *program, int32 format, int32 inParts) // 0x1BA000
{
	uint32 address = (uint32)program;
	uint32 stream;
	if (inParts) {
		uint32 start = address + 1;
		uint32 space = 0x3F5 - address;
		uint32 size = 0;
		uint32 bits = format;
		for (; bits; bits >>= 1)
			size += bits & 1;
		size += 6;
		numVertices = space / size & ~1;
		uint32 next = start;
		uint32 *streams = &commands[4];
		bits = 1;
		for (stream = 0; stream < 6; stream++, bits <<= 1, streams++) {
			*streams = 1;
			if (format & bits) {
				*streams = next;
				next += numVertices;
			}
		}
		uint32 offset = (0x400 - next) >> 1;
		commands[11] = 4;  // 0x2C
		commands[10] = 0;  // 0x28
		unk_34 = next;
		unk_38 = offset;
		commands[0] = next | 0x03000000; // VIF: base
		commands[1] = offset | 0x02000000; // offset
		commands[3] = VIF_UNPACK(2, &vuDataVertexFormat);
		commands[2] = 0;
	} else {
		uint32 offset = (0x400 - address) >> 1;
		uint32 size = 0;
		uint32 bits = format;
		for (; bits; bits >>= 1)
			size += bits & 1;
		size += 3;
		uint32 num = (offset - 2) / size;
		uint32 next = 1;
		uint32 *streams = &commands[4];
		bits = 1;
		for (stream = 0; stream < 6; stream++, bits <<= 1, streams++) {
			*streams = 1;
			if (format & bits) {
				*streams = next;
				next += num;
			}
		}
		commands[11] = next;
		commands[10] = 0xFFFF;
		commands[0] = address | 0x03000000;
		commands[1] = offset | 0x02000000;
		commands[3] = VIF_UNPACK(2, &vuDataVertexFormat);
		numVertices = num & ~1;
		unk_34 = address;
		unk_38 = offset;
		commands[2] = 0;
	}
	return numVertices;
}

// cVu0Program

cVu0Program::cVu0Program(void *start, void *end, uint32 address) : cVuUpload(start, end, address, 1)
{
	this->start = (uint8 *)start;
	this->address = address;
}

void DmaWaitVu0();   // 0x18A100
void DmaWait();    // 0x18A120
void DmaStartChain(void *list, uint32 flags); // 0x18A140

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

cProgramCode::cProgramCode(void *start, void *end, void **functions, uint32 address) : cVuUpload(start, end, address, 0)
{
	m_numFunctions = 0;
	void **f = functions;
	while (*f++ != (void *)0xFFFFFFFF)
		m_numFunctions++;
	m_functions = new sFunction[m_numFunctions];
	for (uint32 i = 0; i < m_numFunctions; i++) {
		m_functions[i].label = functions[i];
		m_functions[i].address = ((uint32)((uint8 *)functions[i] - (uint8 *)start) >> 3) + address;
	}
}

cProgramCode::~cProgramCode()
{
	if (m_functions)
		delete[] m_functions;
}

int32
cProgramCode::Find(void *label)
{
	for (int32 i = 0; i < m_numFunctions; i++)
		if (m_functions[i].label == label)
			return m_functions[i].address;
	return -1;
}

// cVuUpload: in blocks of 256 instructions

// num: units of 16 bytes
//! MAYBE: this helper and the next one are ours, whether the original had them is not known
inline uint64
DmaRef(void *address, uint32 num)
{
	return (uint64)(num | 0x30000000) | (uint64)(int32)address << 32;
}
// num: instructions, 0 means 256
inline uint32
VifProgram(uint32 address, uint32 num)
{
	uint32 code = address | 0x4A000000;
	return num << 16 | code;
}
struct sVuUploadTag {
	uint64 dma;
	uint32 vif0, vif1;
	void Set(uint64 d, uint32 a, uint32 b)
	{
		dma = d;
		vif0 = a;
		vif1 = b;
	}
};

cVuUpload::cVuUpload(void *start, void *end, uint32 address, int32 isEnd)
{
	uint8 *from = (uint8 *)start;
	uint32 length = (uint8 *)end - from;
	uint32 num = length >> 11;
	if (length >> 3 & 0xFF)
		num++;
	size = length >> 4;
	list = new uint64[(num + 1) * 2];
	for (uint32 i = 0; i < num; i++) {
		uint8 *to = (uint8 *)end;
		if (to - from > 0x800u) {
			to = from;
			to += 0x800;
		}
		uint32 bytes = to - from;
		uint32 code = VifProgram(address, bytes >> 3 & 0xFF);
		((sVuUploadTag *)list)[i].Set(DmaRef(from, bytes >> 4), 0, code);
		address += bytes >> 3;
		from = to;
	}
	if (!isEnd) { // ret
		((sVuUploadTag *)list)[num].Set(0x60000000, 0, 0);
	} else {  // end
		((sVuUploadTag *)list)[num].Set(0x70000000, 0, 0);
	}
}

cVuUpload::~cVuUpload()
{
	if (list)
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
