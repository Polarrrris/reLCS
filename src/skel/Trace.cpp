// For tests: what refrun (the original in a processor written by us) prints too, so that both programs can be compared
// picture by picture (refrun/first.py). LCS_TRACE=FILE: a line for every picture with the time, the seed of the random
// numbers, the calls to the second processor and a sum over place and speed of every ped, vehicle and object
// LCS_TRACE_RAW=" p0 v13 ": the numbers of these too. LCS_TRACE_RPC=1: every call to the second processor.
// LCS_SAVEMENU=N: after picture N the save menu opens, as in the safe house
#include "skel.h"
#include "timer.h"
#include "world.h"
#include "pools.h"
#include "ped.h"
#ifndef GTA_VCS
#include "frontend.h"
#else /* GTA_VCS */
#include "menu.h"
#include "particle.h"
#endif /* GTA_VCS */
typedef struct _IO_FILE FILE;
extern "C" {
FILE *fopen(const char *, const char *);
int fputc(int, FILE *);
int fclose(FILE *);
}
static FILE *gTrace;
static uint32 gSaveMenu, gRpcCount, gRpcSum, gSoundSum;
static const char *gRaw;
static bool gPrintRpc;
int32 TraceRandomSeed(); // Random.cpp

void
TraceInit()
{
	if (const char *file = getenv(GAME_ENV "TRACE"))
		gTrace = fopen(file, "w");
	if (const char *picture = getenv(GAME_ENV "SAVEMENU"))
		gSaveMenu = atoi(picture);
	gRaw = getenv(GAME_ENV "TRACE_RAW");
	gPrintRpc = getenv(GAME_ENV "TRACE_RPC") != nil;
}

void
TraceExit()
{
	if (gTrace)
		fclose(gTrace);
	gTrace = nil;
}

template<class P> static void
TracePool(char kind, P *pool)
{
	if (pool)
		for (int32 i = 0; i < pool->GetSize(); i++)
			if (CPhysical *e = (CPhysical *)pool->GetSlot(i)) {
				const uint32 *m = (const uint32 *)&e->GetMatrix(), *v = (const uint32 *)&e->m_vecMoveSpeed,
							 *t = (const uint32 *)&e->m_vecTurnSpeed;
				uint32 h = (uint16)e->GetModelIndex();
				for (int32 k = 0; k < 16; k++)
					if ((k & 3) != 3)
						h = h * 31 + (m[k] << 1 ? m[k] : 0);
				for (int32 k = 0; k < 3; k++)
					h = (h * 31 + (v[k] << 1 ? v[k] : 0)) * 31 + (t[k] << 1 ? t[k] : 0);
				fprintf(gTrace, " %c%d:%08x", kind, i, h);
				char name[16];
				snprintf(name, sizeof(name), " %c%d ", kind, i);
				if (gRaw && strstr(gRaw, name)) {
					fprintf(gTrace, " %c%d.model:%d", kind, i, e->GetModelIndex());
					for (int32 k = 0; k < 16; k++)
						if ((k & 3) != 3)
							fprintf(gTrace, " %c%d.%d:%08x", kind, i, k, m[k]);
					for (int32 k = 0; k < 7; k++)
						if (k != 3)
							fprintf(gTrace, " %c%d.%d:%08x", kind, i, 16 + k, v[k]);
				}
			}
}
void
TracePicture()
{
	if (gTrace) {
		fprintf(gTrace, "T %u %08x now:%x cycles:%x rpc:%u-%x snd:%x", gNumPictures, TraceRandomSeed(), (uint32)gNow,
			CTimer::m_snFrameTimeInCycles, gRpcCount, gRpcSum, gSoundSum);
		TracePool('p', CPools::ms_pPedPool);
		TracePool('v', CPools::ms_pVehiclePool);
		TracePool('o', CPools::ms_pObjectPool);
#ifdef GTA_VCS
		if (CPools::ms_pPedPool)
			for (int32 i = 0; i < CPools::ms_pPedPool->GetSize(); i++) // the bones of the peds and how they aim
				if (CPed *ped = CPools::ms_pPedPool->GetSlot(i)) {
					uint32 h = 0;
					if (CAnimBlendElementGroupData *data =
							ped->m_rslObject ? RslElementGroupGetAnimBlend((RslElementGroup *)ped->m_rslObject) : nil)
						for (int32 k = 0; k < data->numNodes; k++)
							if (RslTAnimInterpFrame *frame = data->nodes[k].hanimFrame)
								for (int32 j = 0; j < 7; j++)
									h = h * 31 + (j < 4 ? ((uint32 *)&frame->q)[j] : ((uint32 *)&frame->t)[j - 4]);
					uint32 k = 0;
					for (int32 j = 0; j < 3; j++)
						k = k * 31 + ((uint32 *)&ped->m_pedIK.m_torsoOrient)[j] +
							((uint32 *)&ped->m_pedIK.m_upperArmOrient)[j < 2 ? j : 0] +
							((uint32 *)&ped->m_pedIK.m_lowerArmOrient)[j < 2 ? j : 0];
					fprintf(gTrace, " b%d:%08x.%08x", i, h, k);
					fprintf(gTrace, " s%d:%x.%x.%d.%d.%d", i, ped->m_speech.m_lastSoundStart,
						ped->m_speech.m_soundStart, ped->m_speech.m_lastQueuedSound, ped->m_speech.m_queuedSound,
						ped->m_audioEntityId); // what he says
				}
		for (int32 i = 0; mod_ParticleSystemManager.m_aParticles && i < MAX_PARTICLES;
			i++) { // place and ground of the particles of each kind
			uint32 h = 0, n = 0;
			for (CParticle *p = mod_ParticleSystemManager.m_aParticles[i].m_pParticles; p; p = p->m_pNext, n++)
				h = ((h * 31 + *(uint32 *)&p->m_vecPosition.x) * 31 + *(uint32 *)&p->m_vecPosition.y) * 31 +
					*(uint32 *)&p->m_vecPosition.z + *(uint32 *)&p->m_fZGround;
			if (n)
				fprintf(gTrace, " P%d:%u.%08x", i, n, h);
		}
#endif /* GTA_VCS */
		fputc('\n', gTrace);
	}
	if (gSaveMenu && gNumPictures == gSaveMenu)
#ifndef GTA_VCS
		FrontEndMenuManager.m_bActivateSaveMenu = true;
#else /* GTA_VCS */
		gbOpenSaveMenu = true;
#endif /* GTA_VCS */
}

void
TraceRpc(uint32 server, uint32 function, const uint32 *send, int32 size)
{
	gRpcCount++;
	gRpcSum = (gRpcSum * 31 + (server & 0xFF) * 0x1000000 + function) * 31 + (size ? send[0] : 0);
	if (function == 0xB0000)
		for (int32 i = 0; i < size / 4; i++)
			gSoundSum = gSoundSum * 31 + send[i];
	if (gPrintRpc) {
		printf("rpc %u %u %x %x", gNumPictures, (uint32)gNow, server & 0xF, function);
		for (int32 i = 0; i < size / 4 && i < (function == 0xB0000 ? 361 : 4); i++)
			printf(" %x", send[i]);
		printf("\n");
	}
}
