// Animations that belong to single missions (0x1F13B0-0x1F16E4). id: number of the animation in the script commands
#include "camera.h"
#include "ped.h"
#include "animation.h"
#include "streaming.h"

void AnimBlockRemoved(int32 animBlock);	// 0x18A0F8, empty

void
LoadScriptAnimBlock(int32 id)
{
	int32 block;	// not set for other numbers, as in the original
	switch(id){
	case 36: case 37:
		block = CAnimManager::GetAnimationBlockIndex("MPNote");
		break;
	case 38: case 39: case 40: case 41: case 42: case 43: case 44: case 45:
		block = CAnimManager::GetAnimationBlockIndex("cs_misc");
		break;
	case 46:
		block = CAnimManager::GetAnimationBlockIndex("donh2");
		break;
	case 47:
		block = CAnimManager::GetAnimationBlockIndex("donh3");
		break;
	case 48: case 49:
		block = CAnimManager::GetAnimationBlockIndex("jdt2");
		break;
	case 50:
		block = CAnimManager::GetAnimationBlockIndex("jdt4");
		break;
	case 51: case 52:
		block = CAnimManager::GetAnimationBlockIndex("jdt5");
		break;
	case 53: case 83:
		block = CAnimManager::GetAnimationBlockIndex("jdt6");
		break;
	case 54:
		block = CAnimManager::GetAnimationBlockIndex("mar1");
		break;
	case 55: case 56: case 57: case 58:
		block = CAnimManager::GetAnimationBlockIndex("mar2");
		break;
	case 59: case 60: case 61:
		block = CAnimManager::GetAnimationBlockIndex("mar3");
		break;
	case 62:
		block = CAnimManager::GetAnimationBlockIndex("sal1");
		break;
	case 63: case 64:
		block = CAnimManager::GetAnimationBlockIndex("sal2");
		break;
	case 65: case 66: case 84:
		block = CAnimManager::GetAnimationBlockIndex("sal3");
		break;
	case 67: case 68:
		block = CAnimManager::GetAnimationBlockIndex("sal4");
		break;
	case 69: case 70:
		block = CAnimManager::GetAnimationBlockIndex("sal6");
		break;
	case 71:
		block = CAnimManager::GetAnimationBlockIndex("sal7");
		break;
	case 72:
		block = CAnimManager::GetAnimationBlockIndex("vic2");
		break;
	case 73: case 74:
		block = CAnimManager::GetAnimationBlockIndex("vic3");
		break;
	case 75: case 76: case 77:
		block = CAnimManager::GetAnimationBlockIndex("vic4");
		break;
	case 78:
		block = CAnimManager::GetAnimationBlockIndex("vic6");
		break;
	case 79: case 80: case 81:
		block = CAnimManager::GetAnimationBlockIndex("tourist");
		break;
	case 82:
		block = CAnimManager::GetAnimationBlockIndex("mac2");
		break;
	case 85:
		block = CAnimManager::GetAnimationBlockIndex("vic7");
		break;
	}
	CStreaming::RequestAnim(block, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
	CStreaming::LoadAllRequestedModels(false);
}

inline void
RemoveAnimBlock(const char *name)	// name ours
{
	if(CAnimManager::GetAnimationBlock(name)){
		int32 block = CAnimManager::GetAnimationBlockIndex(name);
		CStreaming::RemoveAnim(block);
		AnimBlockRemoved(block);
	}
}

void
RemoveScriptAnimBlock(int32 id)
{
	switch(id){
	case 36: case 37:
		RemoveAnimBlock("MPNote");
		break;
	case 38: case 39: case 40: case 41: case 42: case 43: case 44: case 45:
		RemoveAnimBlock("cs_misc");
		break;
	case 46:
		RemoveAnimBlock("donh2");
		break;
	case 47:
		RemoveAnimBlock("donh3");
		break;
	case 48: case 49:
		RemoveAnimBlock("jdt2");
		break;
	case 50:
		RemoveAnimBlock("jdt4");
		break;
	case 51: case 52:
		RemoveAnimBlock("jdt5");
		break;
	case 53: case 83:
		RemoveAnimBlock("jdt6");
		break;
	case 54:
		RemoveAnimBlock("mar1");
		break;
	case 55: case 56: case 57: case 58:
		RemoveAnimBlock("mar2");
		break;
	case 59: case 60: case 61:
		RemoveAnimBlock("mar3");
		break;
	case 62:
		RemoveAnimBlock("sal1");
		break;
	case 63: case 64:
		RemoveAnimBlock("sal2");
		break;
	case 65: case 66: case 84:
		RemoveAnimBlock("sal3");
		break;
	case 67: case 68:
		RemoveAnimBlock("sal4");
		break;
	case 69: case 70:
		RemoveAnimBlock("sal6");
		break;
	case 71:
		RemoveAnimBlock("sal7");
		break;
	case 72:
		RemoveAnimBlock("vic2");
		break;
	case 73: case 74:
		RemoveAnimBlock("vic3");
		break;
	case 75: case 76: case 77:
		RemoveAnimBlock("vic4");
		break;
	case 78:
		RemoveAnimBlock("vic6");
		break;
	case 79: case 80: case 81:
		RemoveAnimBlock("tourist");
		break;
	case 82:
		RemoveAnimBlock("mac2");
		break;
	case 85:
		RemoveAnimBlock("vic7");
		break;
	}
}
