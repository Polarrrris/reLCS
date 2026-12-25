// CProjectile
#pragma once
#include "object.h"
class CProjectile : public CObject { public:	// size 0x1F4
	int32 m_unk_1F0;	// 0x1F0, third argument of the constructor (a bool), name ours
	CProjectile(int32 model, bool unk = false);
	virtual ~CProjectile();
};
