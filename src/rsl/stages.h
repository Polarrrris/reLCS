// Vertex programs of the display library: a list of stages, compiled for a set of routines of the vector unit. Names
// ours
#pragma once
#include "types.h"
class cMatrixState;
class cVertexList;
typedef void (*tStageFunction)(void *data, int32 arg1, int32 arg2);
// A piece of a chain of the DMA controller: one tag for data, one that leads to the next piece
struct sDmaLink { // size 0x30
	struct sTag {
		uint64 dma;
		uint32 vif[2];
		void Set(uint64 tag, uint32 vif0, uint32 vif1)
		{
			dma = tag;
			vif[0] = vif0;
			vif[1] = vif1;
		} // name ours
	};
	sDmaLink *m_prev; // 0x00
	sDmaLink *m_next; // 0x04
	int32 m_data, m_link; // 0x08, index of the tags: always 0 and 1
	sTag m_tags[2];  // 0x10

	sDmaLink();  // 0x154650
	void Insert(sDmaLink *prev, sDmaLink *next); // 0x1546A0
	sDmaLink *GetPrev(); // 0x154708
	void SetPrev(sDmaLink *prev); // 0x154710
	void SetNext(sDmaLink *next); // 0x154718
	void SetData(void *data, uint32 size, uint32 vif0, uint32 vif1); // 0x154760
	void SetNoData(); // 0x154798
	void SetCall(void *list); // 0x1547C8
	void SetReturn(); // 0x154800
	void SetEnd();  // 0x154828
} __attribute__((aligned(16)));

// A chain that can be extended between its two ends and is called as a whole
struct sDmaChain { // size 0x60
	sDmaLink m_first, m_last;
	sDmaChain()
	{
		m_first.SetNoData();
		m_first.SetNext(&m_last);
		m_last.SetNoData();
		m_last.SetPrev(&m_first);
		m_last.SetReturn();
	}
	void Add(sDmaLink *link) { link->Insert(m_last.GetPrev(), &m_last); }
	void *GetList() { return m_first.m_tags; }
};

// Loads a program into a vector unit; a list of DMA tags
struct cVuUpload { // size 8
	uint64 *list;
	uint32 size; // in 16 bytes
	cVuUpload(void *start, void *end, uint32 address, int32 isEnd); // 0x2BA090
	void *GetList() { return list; }
	~cVuUpload(); // 0x2BA1D0
};
struct cProgramCode : cVuUpload { // size 0x10; RSL3D_VuCodePkt in a message of the original
	struct sFunction {
		void *label;
		uint32 address;
	};
	int32 m_numFunctions;  // 0x08
	sFunction *m_functions;  // 0x0C
	cProgramCode(void *start, void *end, void **functions, uint32 address); // 0x267210; functions: ends with -1
	~cProgramCode();  // 0x267308
	int32 Find(void *label); // 0x267350
};

struct cBatchProgram { // the parts of a vertex program that belong to the kind of primitives, names ours
	cVuUpload *parts[3];
	uint32 size;
	cBatchProgram(void *start1, void *end1, void *start2, void *end2, void *start3, void *end3); // 0x2DA808
};
struct cVu0Program : cVuUpload { // for the tests of visibility
	uint32 address;  // 0x08
	uint8 *start;  // 0x0C, name ours
	cVu0Program(void *start, void *end, uint32 address); // 0x1FC218
	void Load();  // 0x1FC270
	void Wait();  // 0x1FC2A0
	uint32 GetAddress(void *label) { return ((uint32)(uintptr)((uint8 *)label - start) >> 3) + address; }
};

struct sStageFunctions {
	tStageFunction begin, setConstants, setLights; // setConstants also gets the address of the data
	intptr arg1, arg2;
	sStageFunctions()
	{
		begin = nil;
		setConstants = nil;
		setLights = nil;
		arg1 = 0;
		arg2 = 0;
	}
	sStageFunctions(void *b, void *c, void *l, void *a1, void *a2)
	{
		begin = (tStageFunction)b;
		setConstants = (tStageFunction)c;
		setLights = (tStageFunction)l;
		arg1 = (intptr)a1;
		arg2 = (intptr)a2;
	}
};
struct sStageRoutines { // what the program of the stage does at the beginning of a batch; labels, -1: nothing
	void *routine[3];
	sStageRoutines()
	{
		routine[0] = (void *)-1;
		routine[1] = (void *)-1;
		routine[2] = (void *)-1;
	}
};
struct sStage { // size 0x70
	sDmaLink unk_0;   // not used
	cProgramCode *key;  // 0x30
	void *data;   // 0x34: address of its data in the vector unit
	int32 hasRoutines;  // 0x38
	sStageRoutines routines; // 0x3C
	sStageFunctions functions; // 0x48
	uint32 unk_5C;
	sStage *prev, *next;  // 0x60
	struct iterator {
		sStage *p;
		iterator(sStage *s) { p = s; }
		sStage *operator->() const { return p; }
		void operator++() { p = p->next; }
		bool operator==(const iterator &o) const
		{
			if (p == o.p)
				return true;
			return false;
		}
		bool operator!=(const iterator &o) const { return !(*this == o); }
	};
};
struct sStageRing { // size 0x80
	sStage head;
	uint32 count;  // 0x70
	sStageRing()
	{
		head.next = &head;
		head.prev = &head;
		count = 0;
	}
	~sStageRing()
	{
		sStage *s = head.next;
		while (s != &head) {
			sStage *n = s->next;
			n->prev = s->prev;
			s->prev->next = s->next;
			if (s)
				delete s;
			s = n;
		}
	}
	sStage *begin() { return head.next; }
	sStage *end() { return &head; }
	void Clear()
	{
		sStage *s = head.next;
		while (s != &head) {
			sStage *n = s->next;
			n->prev = s->prev;
			s->prev->next = s->next;
			if (s)
				delete s;
			s = n;
		}
	}
	sStage *Add()
	{
		sStage *s = new sStage;
		sStage *last = head.prev;
		last->next->prev = s;
		s->next = last->next;
		last->next = s;
		s->prev = last;
		count++;
		return s;
	}
	uint32 size() const { return count; }
};
class cStageList;
// Stages; each sends its data when it has changed and the display library draws the next time
class cLightingStage {
public: // size 0x38: coordinates of a texture from the normals (reflection)
	CVuVector m_axes[2];  // 0x00: right, up
	int32 m_alpha;   // 0x20
	uint32 m_flags;   // 0x24: 1 changed, 2 has a texture from the memory of the GS, 4 fixed alpha, 8, 16
	uint32 m_address, m_logWidth, m_logHeight, m_format; // 0x28, of that texture
	cLightingStage(int32 fromMemory); // 0x2EA298
	void SetVectors(const CVuVector &right, const CVuVector &up); // 0x2EA398
	void SetAlpha(uint8 alpha); // 0x2EA3D0
	void SetType(int32 type); // 0x2EA408: 4 or 0
	void SetMode(int32 mode); // 0x2EA438: 8 or 0
	void SetFlags(int32 flag); // 0x2EA468: 16 or 0
	void MakeTexture(uint32 source, uint32 sourceFormat, uint32 sourceWidth, uint32 sourceHeight, uint32 zAddress,
		uint32 zFormat, uint32 address, uint32 logWidth, uint32 logHeight, uint32 format); // 0x2EA4A0
	void Attach(cStageList *stages, int32 noColours); // 0x2EA790
};
class cFadeStage {
public: // size 0x34: the water
	int32 r, g, b, a; // 0x00
	float slope, offset; // 0x10
	float unk_18, unk_1C; // 0x18
	float value1, value2, distance1, distance2; // 0x20
	int32 m_changed; // 0x30
	cFadeStage();  // 0x2F5A50
	void SetColour(int8 r, int8 g, int8 b); // 0x2F5AE0
	void SetRange(float distance1, float value1, float distance2, float value2); // 0x2F5B48
	void SetTimes(float a, float b); // 0x2F5C00
	void Attach(cStageList *stages); // 0x2F5C50
};
class cStageList {
public: // size 0x140
	struct sEntry {
		uint32 routine, data, routine2, routine3;
	};
	sDmaChain m_chain;  // 0x00
	sEntry m_entries[4];  // 0x60
	sDmaLink *m_links;  // 0xA0, one for each stage; never freed
	sStageRing m_stages;  // 0xB0
	uint32 m_codeAddress;  // 0x130
	void *m_pVertexProgram;  // 0x134: first free address behind the constants
	uint32 m_base, m_offset; // 0x138, of the two buffers for vertices
	cStageList();  // 0x151060
	~cStageList();  // 0x151170
	void *GetList() { return m_chain.GetList(); }
	void Add(void *code, void *codeEnd, void *data, void *dataEnd, void **functions, const sStageRoutines *routines,
		const sStageFunctions *callbacks); // 0x151290
	void Add(void *code, void *codeEnd, uint32 dataSize, void **functions, const sStageRoutines *routines,
		const sStageFunctions *callbacks); // 0x1512C0
	void SetLit(bool lit);  // 0x151468: makes the list; the name is not good, lit: do not load the first stage again
	int32 Find(void *function, void **data); // 0x151728
};
class cShader {
public: // size 0x60; begins with its display list
	uint64 tag;   // 0x00
	uint32 vif[2];   // 0x08
	uint32 m_routine;  // 0x10: the program that calls this number of functions
	uint32 unk_14[3];
	struct {
		uint32 function;
		void *data;
	} m_functions[6]; // 0x20, the last one at 0x48
	cStageList *m_stages;  // 0x50
	uint8 unk_54[0xC];
	cShader(cStageList *stages); // 0x104BE0
	~cShader();   // 0x104BF0
	void Begin();   // 0x104C18
	void AddStage(void *function); // 0x104C20
	void End();   // 0x104C80
};
struct cVertexFormat { // size 0x40
	uint32 commands[12];  // 0x00; 0x10: address of each of the 6 streams
	uint32 numVertices;  // 0x30, of one batch
	uint32 unk_34, unk_38, unk_3C;
	uint32 Create(void *program, int32 format, int32);
};
