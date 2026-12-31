#include "colstore.h"

extern int32 gUnk3D9E10; // never read, defined at the end
static int32 gUnk3D9E14; // the same
int32 CCollision::ms_collisionInMemory; // 0x3D9E18
//! GUESS: a list that nothing uses any more, only its constructor is left; of what is not known
CLinkList<CColModel *> gUnk42B468;
CLinkList<CColModel *> CCollision::ms_colModelCache; // 0x42B4A0

void
CCollision::Init()
{
	gUnk3D9E10 = 0;
	gUnk3D9E14 = 0;
	ms_colModelCache.Init(50);
	ms_collisionInMemory = 0;
	CColStore::Initialise();
}

int32 gUnk3D9E10 = 0;
