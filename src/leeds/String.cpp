// base::cStringT<char> (0x115270, 0x1549b0)
#include "types.h"
#include "basestring.h"

namespace base {

template<> void
cStringT<char>::SetImpl(const char *s, uint32 length)
{
	if (length != 0) {
		if (m_data != msEmptyString) {
			if (cMainMemoryManager::Instance()->GetUsableSize(m_data) < length + 1)
				m_data = (char *)cMainMemoryManager::Instance()->Realloc(m_data, (length + 32) & ~31, true);
		} else {
			m_data = (char *)cMainMemoryManager::Instance()->Allocate(GetSize(length));
			m_data[0] = '\0';
		}
		memcpy(m_data, s, length + 1); // the zero as well
		m_length = length;
	} else if (m_data != msEmptyString) {
		cMainMemoryManager::Instance()->Free(m_data);
		m_data = msEmptyString;
		m_length = 0;
	}
}

template<> cStringT<char>::cStringT(const char *a, uint32 lengthA, const char *b, uint32 lengthB)
{
	uint32 length = lengthA + lengthB;
	m_length = length;
	if (length == 0)
		m_data = msEmptyString;
	else {
		m_data = (char *)cMainMemoryManager::Instance()->Allocate(GetSize(length));
		memcpy(m_data, a, lengthA);
		memcpy(m_data + lengthA, b, lengthB);
		m_data[m_length] = '\0';
	}
}

template<> void
cStringT<char>::operator+=(const char *s)
{
	uint32 add = strlen(s);
	uint32 length = m_length + add;
	if (m_data != msEmptyString) {
		if (cMainMemoryManager::Instance()->GetUsableSize(m_data) < length + 1)
			m_data = (char *)cMainMemoryManager::Instance()->Realloc(m_data, (length + 32) & ~31, true);
	} else {
		m_data = (char *)cMainMemoryManager::Instance()->Allocate(GetSize(length));
		m_data[0] = '\0';
	}
	memcpy(m_data + m_length, s, add + 1); // the zero as well
	m_length += add;
}

}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
namespace base {
template<> char cStringT<char>::msEmptyString[1] = "";
}
