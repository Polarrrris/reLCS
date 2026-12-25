// For tests: what refrun (the original in a processor written by us) prints too, so that both programs can be compared picture by picture (refrun/first.py).
// LCS_TRACE=FILE: a line for every picture with the time, the seed of the random numbers, the calls to the second processor and a sum over place and speed of every ped, vehicle and object
// LCS_TRACE_RAW=" p0 v13 ": the numbers of these too. LCS_TRACE_RPC=1: every call to the second processor. LCS_SAVEMENU=N: after picture N the save menu opens, as in the safe house
#include "skel.h"
#include "timer.h"
#include "world.h"
#include "pools.h"
#include "ped.h"
#include "frontend.h"
typedef struct _IO_FILE FILE;
extern "C" { FILE *fopen(const char *, const char *); int fputc(int, FILE *); int fclose(FILE *); }
static FILE *gTrace;
static uint32 gSaveMenu, gRpcCount, gRpcSum, gSoundSum;
static const char *gRaw;
static bool gPrintRpc;
int32 TraceRandomSeed();	// Random.cpp

void
TraceInit()
{
	if(const char *file = getenv("LCS_TRACE")) gTrace = fopen(file, "w");
	if(const char *picture = getenv("LCS_SAVEMENU")) gSaveMenu = atoi(picture);
	gRaw = getenv("LCS_TRACE_RAW"); gPrintRpc = getenv("LCS_TRACE_RPC") != nil;
}

void TraceExit() { if(gTrace) fclose(gTrace); gTrace = nil; }

template<class P> static void
TracePool(char kind, P *pool)
{
	if(pool)
		for(int32 i = 0; i < pool->GetSize(); i++)
			if(CPhysical *e = (CPhysical*)pool->GetSlot(i)){
				const uint32 *m = (const uint32*)&e->GetMatrix(), *v = (const uint32*)&e->m_vecMoveSpeed, *t = (const uint32*)&e->m_vecTurnSpeed;
				uint32 h = (uint16)e->GetModelIndex();
				for(int32 k = 0; k < 16; k++)
					if((k & 3) != 3) h = h * 31 + (m[k] << 1 ? m[k] : 0);
				for(int32 k = 0; k < 3; k++)
					h = (h * 31 + (v[k] << 1 ? v[k] : 0)) * 31 + (t[k] << 1 ? t[k] : 0);
				fprintf(gTrace, " %c%d:%08x", kind, i, h);
				char name[16];
				snprintf(name, sizeof(name), " %c%d ", kind, i);
				if(gRaw && strstr(gRaw, name)){
					fprintf(gTrace, " %c%d.model:%d", kind, i, e->GetModelIndex());
					for(int32 k = 0; k < 16; k++)
						if((k & 3) != 3) fprintf(gTrace, " %c%d.%d:%08x", kind, i, k, m[k]);
					for(int32 k = 0; k < 7; k++)
						if(k != 3) fprintf(gTrace, " %c%d.%d:%08x", kind, i, 16 + k, v[k]);
				}
			}
}
void
TracePicture()
{
	if(gTrace){
		fprintf(gTrace, "T %u %08x now:%x cycles:%x rpc:%u-%x snd:%x", gNumPictures, TraceRandomSeed(), (uint32)gNow, CTimer::m_snFrameTimeInCycles, gRpcCount, gRpcSum, gSoundSum);
		TracePool('p', CPools::ms_pPedPool); TracePool('v', CPools::ms_pVehiclePool); TracePool('o', CPools::ms_pObjectPool);
		fputc('\n', gTrace);
	}
	if(gSaveMenu && gNumPictures == gSaveMenu)
		FrontEndMenuManager.m_bActivateSaveMenu = true;
}

void
TraceRpc(uint32 server, uint32 function, const uint32 *send, int32 size)
{
	gRpcCount++;
	gRpcSum = (gRpcSum * 31 + (server & 0xFF) * 0x1000000 + function) * 31 + (size ? send[0] : 0);
	if(function == 0xB0000)
		for(int32 i = 0; i < size / 4; i++) gSoundSum = gSoundSum * 31 + send[i];
	if(gPrintRpc){
		printf("rpc %u %u %x %x", gNumPictures, (uint32)gNow, server & 0xF, function);
		for(int32 i = 0; i < size / 4 && i < (function == 0xB0000 ? 361 : 4); i++) printf(" %x", send[i]);
		printf("\n");
	}
}
