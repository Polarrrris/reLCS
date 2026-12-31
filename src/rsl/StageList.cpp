// cStageList: the list of stages that makes a vertex program. Names ours, see stages.h
#include "vuprogram.h"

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
