// ModelFromName.cpp: finds the model of an animation group by its name (new in LCS; called by
// CAnimBlendAssocGroup::CreateAssociations)
#include "modelinfo.h"

extern const char *IGnames[]; // 0x38E210: "plr", "plr2" ... "plr16"
extern const char *CSnames[]; // 0x38E258: "csplr" ... "csplr7", ends with an empty text; names ours

CBaseModelInfo *
GetModelFromName(const char *name)
{
	//! GUESS: 16 bytes of the stack are not used; type and purpose are not known
	CVector unused; //! GUESS: unused, inferred from the size of the frame
	uint32 key = CKeyGen::GetUppercaseKey(name);
	if (key == CKeyGen::GetUppercaseKey("cstoni_a")) {
		for (int32 i = 0; *CSnames[i] != '\0'; i++) {
			uint32 playerKey = CModelInfo::GetModelInfo(0)->m_nameKey; // model 0 = the player
			if (playerKey == CKeyGen::GetUppercaseKey(IGnames[i])) {
				name = CSnames[i];
				break;
			}
		}
	}
	key = CKeyGen::GetUppercaseKey(name);
	for (int32 i = 0; i < CModelInfo::GetNumModelInfos(); i++) {
		CBaseModelInfo *mi = CModelInfo::GetModelInfo(i);
		if (mi && mi->GetRslObject() && RslObjectGetType(mi->GetRslObject()) == RSL_ELEMENTGROUP &&
			mi->m_nameKey == key)
			return mi;
	}
	return nil;
}
