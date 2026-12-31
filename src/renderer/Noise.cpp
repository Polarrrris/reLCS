// CNoise (0x3027c0-0x302fc8): noise for the waves, in two fields of random values that are blended with time.
// All names except SetPersistence, Update and the constructor are ours
#include "types.h"
#include "waterlevel.h"

#include "vumath.h"
float Truncate(float f); // 0x302E28

CNoise::CNoise(int32 logWidth, int32 logHeight, float (*random)(), float period)
{
	m_period = period;
	m_maskX = (1 << logWidth) - 1;
	m_maskY = (1 << logHeight) - 1;
	m_random = random;
	m_logWidth = logWidth;
	m_logHeight = logHeight;
	for (uint32 i = 0; i < 2; i++) {
		m_fields[i] = new tNoise *[(1 << m_logWidth) + 1];
		uint32 x = 0;
		do {
			m_fields[i][x] = new tNoise[(1 << m_logHeight) + 1];
			x++;
		} while (!(x >> m_logWidth));
		m_fields[i][x] = m_fields[i][0];
	}
	Generate();
}

tNoise
CNoise::Get(float x, float y)
{
	tNoise weights;
	tNoise values[2];
	tNoise current[4];
	tNoise next[4];
	//! FAKE: a second counter with the value of i
	uint32 octave = 0;
	tNoise *p = current, *q = next;
	for (uint32 i = 0; i < 3; i++, p++, q++)
		GetOctave(p, q, octave++, x, y);
	weights.x = 1.0f;
	weights.y = 0.5f;
	weights.z = 0.25f;
	weights.w = 0.0f; // the fourth value is not set
	values[0] = *(const cVuMatrix *)current * weights;
	values[1] = *(const cVuMatrix *)next * weights;
	return (1.0f - m_blend) * values[m_current] + m_blend * values[m_next];
}

void
CNoise::Update(float timeStep)
{
	uint32 changed = 0;
	m_timeNext -= timeStep;
	m_timeCurrent -= timeStep;
	while (m_timeNext < 0.0f) {
		m_timeCurrent = m_timeNext;
		m_timeNext += m_period;
		m_current ^= 1;
		m_next ^= 1;
		changed |= 1 << m_next;
	}
	m_blend = -m_timeCurrent / (m_timeNext - m_timeCurrent);
	if (changed & 1)
		Generate(0);
	if (changed & 2)
		Generate(1);
}

void
CNoise::SetPersistence(float period)
{
	if (m_period != period) {
		m_period = period;
		Generate();
	}
}

void
CNoise::GetOctave(tNoise *current, tNoise *next, uint32 octave, float x, float y)
{
	tNoise weights;
	x *= (1 << (m_logWidth + octave));
	y *= (1 << (m_logHeight + octave));
	float floorX = Truncate(x);
	float floorY = Truncate(y);
	uint32 ix = (uint32)(floorX)&m_maskX;
	uint32 iy = (uint32)(floorY)&m_maskY;
	float u = x - floorX;
	float v = y - floorY;
	tNoise corners[4];
	weights.x = (1.0f - u) * (1.0f - v);
	weights.y = u * (1.0f - v);
	weights.z = u * v; //! @bug should be (1 - u) * v
	weights.w = u * v;
	tNoise **field = m_fields[0];
	corners[0] = field[ix][iy];
	corners[1] = field[ix + 1][iy];
	corners[2] = field[ix][iy + 1];
	corners[3] = field[ix + 1][iy + 1];
	*current = *(const cVuMatrix *)corners * weights;
	field = m_fields[1];
	corners[0] = field[ix][iy];
	corners[1] = field[ix + 1][iy];
	corners[2] = field[ix][iy + 1];
	corners[3] = field[ix + 1][iy + 1];
	*next = *(const cVuMatrix *)corners * weights;
}

float
Truncate(float f)
{
	uint32 i = *(uint32 *)&f;
	if (f < 1.0f)
		return 0.0f;
	i &= ~(0x7FFFFF >> ((i >> 23) + 1)); // the sign is known to be 0
	return *(float *)&i;
}

void
CNoise::Generate()
{
	for (uint32 i = 0; i < 2; i++)
		Generate(i);
	m_timeCurrent = 0.0f;
	m_timeNext = m_period;
	m_current = 0;
	m_next = 1;
}

void
CNoise::Generate(uint32 field)
{
	uint32 x = 0;
	do {
		tNoise *column = m_fields[field][x];
		uint32 y = 0;
		do {
			column[y].x = m_random();
			column[y].y = m_random();
			column[y].z = m_random();
			column[y].w = m_random();
			y++;
		} while (!(y >> m_logHeight));
		column[y] = column[0];
		x++;
	} while (!(x >> m_logWidth));
}
