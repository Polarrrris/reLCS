// WindModifiers.cpp: the wind of helicopters, moves plants, flags and clothes
#include "windmodifiers.h"
#include "camera.h"
#include "general.h"

#define MAX_WIND_MODIFIERS 16
#define MAX_HEIGHT_DIST 40.0f
#define MIN_FADE_DIST 20.0f
#define MAX_FADE_DIST 50.0f

static CWindModifiers Array[MAX_WIND_MODIFIERS]; // 0x43A8D0
int32 CWindModifiers::Number = 0;

void
CWindModifiers::RegisterOne(CVector pos, int32 type)
{
	if (Number < MAX_WIND_MODIFIERS && (pos - TheCamera.GetPosition()).Magnitude() < 100.0f) {
		Array[Number].m_pos = pos;
		Array[Number].m_type = type;
		Number++;
	}
}

int32
CWindModifiers::FindWindModifier(CVector pos, float *x, float *y)
{
	bool found = false;
	float dirX = 0.0f;
	float dirY = 0.0f;
	CVector dist;
	for (int32 i = 0; i < Number; i++) {
		if (Array[i].m_type == 0)
			continue;
		if (Array[i].m_type == 1) {
			float zDist = __builtin_fabsf(pos.z + 15.0f - Array[i].m_pos.z);
			if (zDist < MAX_HEIGHT_DIST) {
				float heightFade = 1.0f - zDist * (1.0f / MAX_HEIGHT_DIST);
				dist = pos - Array[i].m_pos;
				float distance = dist.Magnitude();
				if (distance < MAX_FADE_DIST) {
					float fade;
					if (distance < MIN_FADE_DIST)
						fade = 1.0f;
					else
						fade = 1.0f - (distance - MIN_FADE_DIST) * (1.0f / (MAX_FADE_DIST - MIN_FADE_DIST));
					fade = fade * (heightFade * 0.5f);
					dirX = dist.x * fade / distance;
					dirY = dist.y * fade / distance;
					found = true;
				}
			}
		}
	}
	if (!found)
		return false;
	float mult = ((base::Random() & 0x1F) - 16) * 0.0035f + 1.0f;
	dirX *= mult;
	dirY *= mult;
	*x += dirX;
	*y += dirY;
	return true;
}
