// Names and numbers of the bones (0x2F44A8-0x2F4698), as Bones.cpp of Vice City
#include "types.h"
#include "bones.h"

const char *
ConvertBoneTag2BoneName(int32 tag)
{
	switch (tag) {
	case BONE_head: return "Head";
	case BONE_neck: return "Neck";
	case BONE_spine1: return "Spine1";
	case BONE_spine: return "Spine";
	case BONE_pelvis: return "Pelvis";
	case BONE_root: return "Root";
	case BONE_r_clavicle: return "Bip01 R Clavicle";
	case BONE_r_upperarm: return "R UpperArm";
	case BONE_r_forearm: return "R Forearm";
	case BONE_r_hand: return "R Hand";
	case BONE_r_finger: return "R Fingers";
	case BONE_l_clavicle: return "Bip01 L Clavicle";
	case BONE_l_upperarm: return "L UpperArm";
	case BONE_l_forearm: return "L Forearm";
	case BONE_l_hand: return "L Hand";
	case BONE_l_finger: return "L Fingers";
	case BONE_l_thigh: return "L Thigh";
	case BONE_l_calf: return "L Calf";
	case BONE_l_foot: return "L Foot";
	case BONE_r_thigh: return "R Thigh";
	case BONE_r_calf: return "R Calf";
	case BONE_r_foot: return "R Foot";
	}
	return nil;
}

// node: enum PedNode
int32
ConvertPedNode2BoneTag(int32 node)
{
	int32 tag = -1;
	switch (node) {
	case 1: tag = BONE_spine1; break; // PED_MID
	case 2: tag = BONE_head; break;
	case 3: tag = BONE_l_upperarm; break;
	case 4: tag = BONE_r_upperarm; break;
	case 5: tag = BONE_l_hand; break;
	case 6: tag = BONE_r_hand; break;
	case 7: tag = BONE_l_thigh; break;
	case 8: tag = BONE_r_thigh; break;
	case 9: tag = BONE_l_foot; break;
	case 10: tag = BONE_r_foot; break;
	case 12: tag = BONE_l_calf; break;
	case 11: tag = BONE_r_calf; break;
	case 13: tag = BONE_l_forearm; break;
	case 14: tag = BONE_r_forearm; break;
	case 15: tag = BONE_l_clavicle; break;
	case 16: tag = BONE_r_clavicle; break;
	case 17: tag = BONE_neck; break;
	}
	return tag;
}
