// base::cStringT, the string class of the new code (LCS). Member names ours
#pragma once
#include "heap.h"
namespace base {
template<class T> class cStringT {
public:
	uint32 m_length; // 0x0
	T *m_data; // 0x4, in the main heap, a multiple of 32 bytes
	static T msEmptyString[1]; // the size is known: the original takes the address with la
	cStringT()
	{
		m_length = 0;
		m_data = msEmptyString;
	}
	cStringT(const T *a, uint32 lengthA, const T *b, uint32 lengthB); // 0x1549B0, joins two
	~cStringT()
	{
		if (m_data != msEmptyString)
			cMainMemoryManager::Instance()->Free(m_data);
	}
	void SetImpl(const T *s, uint32 length); // 0x115270
	void operator+=(const T *s); // 0x1548B0
	static uint32 GetSize(uint32 length) { return (length + 33) & ~31; }
};
}
