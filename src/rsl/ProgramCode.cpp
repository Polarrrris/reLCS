// cProgramCode: a program for vector unit 1 and the addresses of its routines. Names ours, see stages.h
#include "vuprogram.h"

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
