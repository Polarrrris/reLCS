// CSkidmarks (0x34f318-0x34fcc0)
#include "types.h"
#include "skidmarks.h"
#include "render.h"
#include "rgba.h"
#include "texlist.h"
#include "timer.h"

CSkidmark CSkidmarks::aSkidmarks[NUMSKIDMARKS];
static uint16 SkidmarkIndexList[SKIDMARK_LENGTH * 6]; // 638050
RslTexture *gpSkidTex = nil;

void
CSkidmarks::Init()
{
	int i, slot;
	CTexListStore::PushCurrentTexList();
	slot = CTexListStore::FindTexListSlot("particle");
	CTexListStore::SetCurrentTexList(slot);
	gpSkidTex = RslTextureRead("particleskid", nil);
	CTexListStore::PopCurrentTexList();

	for (i = 0; i < NUMSKIDMARKS; i++) {
		aSkidmarks[i].m_state = 0;
		aSkidmarks[i].m_wasUpdated = false;
	}

	for (i = 0; i < SKIDMARK_LENGTH; i++) {
		SkidmarkIndexList[i * 6 + 0] = i * 2 + 0;
		SkidmarkIndexList[i * 6 + 1] = i * 2 + 2;
		SkidmarkIndexList[i * 6 + 2] = i * 2 + 1;
		SkidmarkIndexList[i * 6 + 3] = i * 2 + 1;
		SkidmarkIndexList[i * 6 + 4] = i * 2 + 2;
		SkidmarkIndexList[i * 6 + 5] = i * 2 + 3;
	}
}

void
CSkidmarks::Update()
{
	int i;
	for (i = 0; i < NUMSKIDMARKS; i++) {
		switch (aSkidmarks[i].m_state) {
		case 1:
			if (!aSkidmarks[i].m_wasUpdated) {
				// Didn't continue this one last time, so finish it and set fade times
				aSkidmarks[i].m_state = 2;
				if (aSkidmarks[i].m_last < 4) {
					aSkidmarks[i].m_fadeStart = CTimer::GetTimeInMilliseconds() + 2500;
					aSkidmarks[i].m_fadeEnd = CTimer::GetTimeInMilliseconds() + 5000;
				} else if (aSkidmarks[i].m_last < 9) {
					aSkidmarks[i].m_fadeStart = CTimer::GetTimeInMilliseconds() + 5000;
					aSkidmarks[i].m_fadeEnd = CTimer::GetTimeInMilliseconds() + 10000;
				} else {
					aSkidmarks[i].m_fadeStart = CTimer::GetTimeInMilliseconds() + 10000;
					aSkidmarks[i].m_fadeEnd = CTimer::GetTimeInMilliseconds() + 20000;
				}
			}
			break;
		case 2:
			if (CTimer::GetTimeInMilliseconds() > aSkidmarks[i].m_fadeEnd)
				aSkidmarks[i].m_state = 0;
			break;
		}
		aSkidmarks[i].m_wasUpdated = false;
	}
}

void
CSkidmarks::Render()
{
	int i, j;

	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpSkidTex));

	for (i = 0; i < NUMSKIDMARKS; i++) {
		CSkidmark &mark = aSkidmarks[i];
		if (mark.m_state == 0 || mark.m_last < 1)
			continue;

		RslRGBA color = { 0, 0, 0, 255 };
		switch (mark.m_type) {
		case SKIDMARK_BLOODY: color = CRGBA(132, 34, 11, 255); break;
		case SKIDMARK_MUDDY: color = CRGBA(90, 62, 9, 255); break;
		case SKIDMARK_SANDY: color = CRGBA(108, 108, 96, 255); break;
		case SKIDMARK_NORMAL: color = CRGBA(0, 0, 0, 255); break;
		}

		int16 fade;
		if (mark.m_state == 1 || CTimer::GetTimeInMilliseconds() < aSkidmarks[i].m_fadeStart)
			fade = 255;
		else
			fade = 255 * (mark.m_fadeEnd - CTimer::GetTimeInMilliseconds()) / (mark.m_fadeEnd - mark.m_fadeStart);

		int32 last = mark.m_last;
		for (j = 0; j <= last; j++) {
			uint32 alpha = 128;
			if (j == 0 || j == mark.m_last && mark.m_state == 2)
				alpha = 0;
			alpha = alpha * fade / 256;

			cVertex3D *vertex = &TempVertexBuffer[j * 2 + 0];
			vertex->SetRGBA(GS_COLOUR(color.r), GS_COLOUR(color.g), GS_COLOUR(color.b), GS_COLOUR(alpha));
			vertex->SetPos(
				mark.m_pos[j].x + mark.m_sideX[j], mark.m_pos[j].y + mark.m_sideY[j], mark.m_pos[j].z + 0.1f);
			vertex->SetUV(0.0f, j * 5.01f);
			vertex = &TempVertexBuffer[j * 2 + 1];
			vertex->SetRGBA(GS_COLOUR(color.r), GS_COLOUR(color.g), GS_COLOUR(color.b), GS_COLOUR(alpha));
			vertex->SetPos(
				mark.m_pos[j].x - mark.m_sideX[j], mark.m_pos[j].y - mark.m_sideY[j], mark.m_pos[j].z + 0.1f);
			vertex->SetUV(1.0f, j * 5.01f);
		}

		if (Draw3DBegin(TempVertexBuffer, 2 * (mark.m_last + 1), nil, 1)) {
			Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, SkidmarkIndexList, 6 * mark.m_last);
			Draw3DEnd();
		}
	}

	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
}

void
CSkidmarks::RegisterOne(uintptr id, const CVector &pos, float fwdX, float fwdY, eSkidmarkType type, bool *isBloody)
{
	int i;

	// Find a skidmark to continue
	for (i = 0; i < NUMSKIDMARKS; i++)
		if (aSkidmarks[i].m_state == 1 && aSkidmarks[i].m_id == id)
			break;

	if (i < NUMSKIDMARKS) {
		// Continue this one

		if ((aSkidmarks[i].m_type == SKIDMARK_BLOODY) != *isBloody) {
			// Blood-status changed, end this one
			aSkidmarks[i].m_state = 2;
			aSkidmarks[i].m_fadeStart = CTimer::GetTimeInMilliseconds() + 10000;
			aSkidmarks[i].m_fadeEnd = CTimer::GetTimeInMilliseconds() + 20000;
			return;
		}

		aSkidmarks[i].m_wasUpdated = true;

		if (CTimer::GetTimeInMilliseconds() - aSkidmarks[i].m_lastUpdate > 100) {
			aSkidmarks[i].m_lastUpdate = CTimer::GetTimeInMilliseconds();
			if (aSkidmarks[i].m_last < SKIDMARK_LENGTH - 1) {
				aSkidmarks[i].m_last++;

				aSkidmarks[i].m_pos[aSkidmarks[i].m_last] = pos;

				float rightX =
					aSkidmarks[i].m_pos[aSkidmarks[i].m_last].y - aSkidmarks[i].m_pos[aSkidmarks[i].m_last - 1].y;
				float rightY =
					aSkidmarks[i].m_pos[aSkidmarks[i].m_last - 1].x - aSkidmarks[i].m_pos[aSkidmarks[i].m_last].x;
				float len = Sqrt(rightX * rightX + rightY * rightY);
				if (len <= 0.0f)
					rightX = 1.0f;
				else {
					rightX /= len;
					rightY /= len;
				}
				len = Sqrt(fwdX * fwdX + fwdY * fwdY);
				if (len <= 0.0f)
					fwdX = 1.0f;
				else {
					fwdX /= len;
					fwdY /= len;
				}
				float turn = Abs(rightX * fwdX + rightY * fwdY) + 1.0f;
				rightX *= turn;
				rightY *= turn;
				aSkidmarks[i].m_sideX[aSkidmarks[i].m_last] = rightX * 0.125f;
				aSkidmarks[i].m_sideY[aSkidmarks[i].m_last] = rightY * 0.125f;
				if (aSkidmarks[i].m_last == 1) {
					aSkidmarks[i].m_sideX[0] = aSkidmarks[i].m_sideX[1];
					aSkidmarks[i].m_sideY[0] = aSkidmarks[i].m_sideY[1];
				}

				if (aSkidmarks[i].m_last > 8)
					*isBloody = false; // stop blood marks after 8
			} else {
				// No space to continue, end it
				aSkidmarks[i].m_state = 2;
				aSkidmarks[i].m_fadeStart = CTimer::GetTimeInMilliseconds() + 10000;
				aSkidmarks[i].m_lastUpdate = CTimer::GetTimeInMilliseconds();
				aSkidmarks[i].m_fadeEnd = CTimer::GetTimeInMilliseconds() + 20000;
				*isBloody = false; // stop blood marks at end
			}
		} else
			// Last update was recently, just change last coords
			aSkidmarks[i].m_pos[aSkidmarks[i].m_last] = pos;
		return;
	}

	// Start a new one
	int j;
	for (j = 0; j < NUMSKIDMARKS; j++)
		if (aSkidmarks[j].m_state == 0)
			break;
	if (j < NUMSKIDMARKS) {
		// Found a free slot
		aSkidmarks[j].m_state = 1;
		aSkidmarks[j].m_id = id;
		aSkidmarks[j].m_pos[0] = pos;
		aSkidmarks[j].m_sideX[0] = 0.0f;
		aSkidmarks[j].m_sideY[0] = 0.0f;
		aSkidmarks[j].m_wasUpdated = true;
		aSkidmarks[j].m_last = 0;
		aSkidmarks[j].m_lastUpdate = CTimer::GetTimeInMilliseconds() - 1000;
		if (*isBloody)
			aSkidmarks[j].m_type = SKIDMARK_BLOODY;
		else
			aSkidmarks[j].m_type = type;
	} else
		*isBloody = false; // stop blood marks if no space
}
