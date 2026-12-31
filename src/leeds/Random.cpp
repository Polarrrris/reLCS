// Random.cpp: random numbers of the base library (new in LCS)
#include "types.h"
namespace base {

#define MT_N 624
#define MT_M 397
static int32 gRandomSeed = 0x2C093; // 0x3D9178
static int32 gIndexMT = MT_N + 1; // 0x3D917C
static uint32 gStateMT[MT_N];  // 0x638110
void SeedRandomMT(uint32 seed);
uint32 RandomMT();

void
SeedRandom(int32 seed)
{
	SeedRandomMT(seed);
	gRandomSeed = RandomMT();
}

// minimal standard generator of Park and Miller: 16807, 2^31-1
int32
Random()
{
	gRandomSeed = gRandomSeed % 127773 * 16807 - gRandomSeed / 127773 * 2836;
	if (gRandomSeed <= 0)
		gRandomSeed += 0x7FFFFFFF;
	return gRandomSeed;
}

float
RandomReal()
{
	return (uint32)Random() * (1.0f / 2147483647.0f);
}

// Mersenne Twister MT19937
void
SeedRandomMT(uint32 seed)
{
	gStateMT[0] = seed;
	for (gIndexMT = 1; gIndexMT < MT_N; gIndexMT++)
		gStateMT[gIndexMT] = 1812433253UL * (gStateMT[gIndexMT - 1] ^ (gStateMT[gIndexMT - 1] >> 30)) + gIndexMT;
}

uint32
RandomMT()
{
	static uint32 mag01[2] = { 0, 0x9908B0DF }; // 0x3D9180
	uint32 y;

	if (gIndexMT >= MT_N) {
		int32 k = 0;
		if (gIndexMT == MT_N + 1)
			SeedRandomMT(5489UL);
		do {
			y = (gStateMT[k] & 0x80000000) | (gStateMT[k + 1] & 0x7FFFFFFF);
			gStateMT[k] = gStateMT[k + MT_M] ^ (y >> 1) ^ mag01[gStateMT[k + 1] & 1];
			k++;
		} while (k < MT_N - MT_M);
		do {
			y = (gStateMT[k] & 0x80000000) | (gStateMT[k + 1] & 0x7FFFFFFF);
			gStateMT[k] = gStateMT[k + (MT_M - MT_N)] ^ (y >> 1) ^ mag01[gStateMT[k + 1] & 1];
			k++;
		} while (k < MT_N - 1);
		y = (gStateMT[MT_N - 1] & 0x80000000) | (gStateMT[0] & 0x7FFFFFFF);
		gStateMT[MT_N - 1] = gStateMT[MT_M - 1] ^ (y >> 1) ^ mag01[y & 1];
		gIndexMT = 1;
		y = gStateMT[0];
	} else
		y = gStateMT[gIndexMT++];
	y ^= y >> 11;
	y ^= (y << 7) & 0x9D2C5680;
	y ^= (y << 15) & 0xEFC60000;
	y ^= y >> 18;
	return y;
}

}
#ifdef LCS_PC
int32
TraceRandomSeed()
{
	return base::gRandomSeed;
} // pc/platform_main.cpp, LCS_TRACE
#endif
