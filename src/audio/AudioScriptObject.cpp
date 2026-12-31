// cAudioScriptObject
#include "pools.h"
#include "audioscriptobject.h"
#include "dmaudio.h"

cAudioScriptObject::cAudioScriptObject() { Reset(); }
cAudioScriptObject::~cAudioScriptObject() { Reset(); }
void *
cAudioScriptObject::operator new(size_t)
{
	return CPools::ms_pAudioScriptObjectPool->New();
}
void
cAudioScriptObject::operator delete(void *p)
{
	CPools::ms_pAudioScriptObjectPool->Delete((cAudioScriptObject *)p);
}

void
cAudioScriptObject::Reset()
{
	AudioId = SCRIPT_SOUND_INVALID;
	Posn.x = 0.0f;
	Posn.y = 0.0f;
	Posn.z = 0.0f;
	AudioEntity = AEHANDLE_NONE;
}

void
PlayOneShotScriptObject(uint8 id, const CVector &pos)
{
	cAudioScriptObject *audioScriptObject = new cAudioScriptObject();
	if (audioScriptObject) {
		audioScriptObject->Posn = pos;
		audioScriptObject->AudioId = id;
		audioScriptObject->AudioEntity = AEHANDLE_NONE;
		DMAudio.CreateOneShotScriptObject(audioScriptObject);
	}
}
