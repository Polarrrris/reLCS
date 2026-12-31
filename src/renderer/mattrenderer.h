// CMattRenderer: draws the world (new in LCS). Member names ours
#pragma once
#include "worldstream.h"
class CMattRenderer : public base::cSingleton<CMattRenderer> {
public: // size 0x40
	uint32 m_numFrames; // 0xC
	uint8 unk_10[0x10];
	_STL::list<CEntity *> m_entities; // 0x20; the flag of the entities is reset with the list
	struct sUnk {
		uint32 unk_0, unk_4;
		~sUnk() {}
	}; // 8 bytes with an empty destructor: the destructor of the class (0x112868) runs over them
	_STL::vector<sUnk> unk_28; // 0x28, never used in the code found
	_STL::list<CEntity *> m_others; // 0x38
	CMattRenderer();
	void Reset();
	void ResetRenderStates();
	void RenderWater();
	void Render();
};
void MattRenderScene();
