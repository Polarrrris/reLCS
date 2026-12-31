// CAntenna, CAntennas (0x25a9e0-0x25b100): the aerials of the cars
#include "types.h"
#include "antennas.h"
#include "render.h"

CAntenna CAntennas::aAntennas[NUMANTENNAS];
static cVertex3D vertexbufferA[2];

void
CAntennas::Init()
{
	for (int16 i = 0; i < NUMANTENNAS; i++) {
		aAntennas[i].active = false;
		aAntennas[i].updatedLastFrame = false;
	}
}

// frees those that are not used any more
void
CAntennas::Update()
{
	for (int16 i = 0; i < NUMANTENNAS; i++) {
		if (aAntennas[i].active == true && !aAntennas[i].updatedLastFrame)
			aAntennas[i].active = false;
		aAntennas[i].updatedLastFrame = false;
	}
}

void
CAntennas::Render()
{
	for (int32 i = 0; i < NUMANTENNAS; i++) {
		if (!aAntennas[i].active)
			continue;
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
		for (int32 j = 0; j < 5; j++) {
			vertexbufferA[0].SetRGBA(GS_COLOUR(200), GS_COLOUR(200), GS_COLOUR(200), GS_COLOUR(100));
			vertexbufferA[0].SetPos(aAntennas[i].pos[j].x, aAntennas[i].pos[j].y, aAntennas[i].pos[j].z);
			vertexbufferA[1].SetRGBA(GS_COLOUR(200), GS_COLOUR(200), GS_COLOUR(200), GS_COLOUR(100));
			vertexbufferA[1].SetPos(aAntennas[i].pos[j + 1].x, aAntennas[i].pos[j + 1].y, aAntennas[i].pos[j + 1].z);
			if (Draw3DBegin(vertexbufferA, 2, nil, 0)) {
				REPLAY(ReplayKey((uintptr)&aAntennas[i].pos[j]);)
				Draw3DLine(0, 1);
				REPLAY(ReplayKey(0);)
				Draw3DEnd();
			}
		}
	}
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
}

void
CAntennas::RegisterOne(uintptr id, CVector dir, CVector position, float length)
{
	int32 i, j;
	for (i = 0; i < NUMANTENNAS; i++)
		if (aAntennas[i].active == true && aAntennas[i].id == id)
			break;
	if (i < NUMANTENNAS) {
		aAntennas[i].Update(dir, position);
		aAntennas[i].updatedLastFrame = true;
	} else {
		for (i = 0; i < NUMANTENNAS; i++)
			if (aAntennas[i].active != true)
				break;
		if (i < NUMANTENNAS) {
			aAntennas[i].active = true;
			aAntennas[i].updatedLastFrame = true;
			aAntennas[i].id = id;
			aAntennas[i].segmentLength = length / 6.0f;
			for (j = 0; j < 6; j++) {
				aAntennas[i].pos[j] = position + dir * (j * aAntennas[i].segmentLength);
				aAntennas[i].speed[j] = CVector(0.0f, 0.0f, 0.0f);
			}
		}
	}
}

void
CAntenna::Update(CVector dir, CVector basepos)
{
	CVector newpos, straight;
	pos[0] = basepos;
	pos[1] = basepos + dir * segmentLength;
	for (int32 i = 2; i < 6; i++) {
		newpos = pos[i] + speed[i] + dir * 0.1f;
		float length = (newpos - pos[i - 1]).Magnitude();
		newpos = pos[i - 1] + (newpos - pos[i - 1]) * (segmentLength / length);
		straight = pos[i - 1] + (pos[i - 1] - pos[i - 2]);
		newpos = (newpos + straight) * 0.5f;
		speed[i] = (newpos - pos[i]) * 0.9f;
		pos[i] = newpos;
	}
}
