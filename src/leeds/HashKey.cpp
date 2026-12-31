// HashKey.cpp: hash value of a text (Jenkins, "one at a time")
#include "types.h"
extern "C" size_t strlen(const char *s);
namespace base {

uint32 CalcHashKey(const uint8 *data, uint32 length); // 0x24DCD0, not in the tables

uint32
CalcHashKey(const char *str)
{
	return CalcHashKey((const uint8 *)str, strlen(str));
}

uint32
CalcHashKey(const uint8 *data, uint32 length)
{
	uint32 hash = 0;
	while (length--) {
		hash += *data++;
		hash += hash << 10;
		hash ^= hash >> 6;
	}
	hash += hash << 3;
	hash ^= hash >> 11;
	hash += hash << 15;
	return hash;
}

}
