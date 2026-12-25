// cAudioScriptObject: a sound of a script or of the world without an entity
#pragma once
#include "vector.h"
class cAudioScriptObject { public:	// size 0x30
	int16 AudioId;		// 0x00
	CVector Posn;		// 0x10
	int32 AudioEntity;	// 0x20
	cAudioScriptObject();
	~cAudioScriptObject();
	void Reset();
	static void *operator new(size_t size);	// 13CA60
	static void *operator new(size_t size, int32 handle);
	static void operator delete(void *p);	// 13CA90
};
void PlayOneShotScriptObject(uint8 id, const CVector &pos);
