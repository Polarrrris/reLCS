// CPedIK
#pragma once
#include "animation.h"
#include "matrix.h"
class CPed;
struct LimbOrientation {
	float yaw, pitch;
};
struct LimbMovementInfo {
	float maxYaw, minYaw, yawD, maxPitch, minPitch, pitchD;
};
enum LimbMoveStatus { ANGLES_SET_TO_MAX, ONE_ANGLE_COULDNT_BE_SET_EXACTLY, ANGLES_SET_EXACTLY };
class CPedIK {
public: // size 0x30 ok
	enum {
		GUN_POINTED_SUCCESSFULLY = 1,
		LOOKAROUND_HEAD_ONLY = 2,
		AIMS_WITH_ARM = 4
	}; // 8 to 0x80, new in LCS: which bones were turned
	CPed *m_ped;   // 0x00 ok
	LimbOrientation m_headOrient; // 0x04 ok
	LimbOrientation m_torsoOrient; // 0x0C ok
	LimbOrientation m_upperArmOrient; // 0x14 ok
	LimbOrientation m_lowerArmOrient; // 0x1C ok
	float m_uaRoll, m_handRoll; // 0x24 ok, names ours
	int32 m_flags;   // 0x2C ok
	void SetFlag(int32 flag) { m_flags |= flag; }  // ok, names ours
	void ClearFlag(int32 flag) { m_flags &= ~flag; } // ok
	static LimbMovementInfo ms_torsoInfo, ms_headInfo, ms_headRestoreInfo, ms_upperArmInfo, ms_lowerArmInfo;
	CPedIK(CPed *ped);
	RslMatrix *GetComponentMatrix(int32 node); // inline in PedIK.cpp
	RslMatrix *GetNodeMatrix(RslTAnimTree *tree, int32 node); // the same with the tree already at hand, name ours
	void GetComponentPosition(RslV3 &pos, uint32 node);
	void ExtractYawAndPitchWorld(RslMatrix *mat, float &yaw, float &pitch);
	LimbMoveStatus MoveLimb(LimbOrientation &limb, float targetYaw, float targetPitch, LimbMovementInfo &moveInfo);
	bool LookAtPosition(const CVector &pos);
	bool LookInDirection(float targetYaw, float targetPitch);
	bool RestoreLookAt();
	bool PointGunAtPosition(const CVector &position);
	bool PointGunInDirection(float targetYaw, float targetPitch);
	bool PointGunInDirectionUsingArm(float targetYaw, float targetPitch);
	bool RestoreGunPosn();
	void RotateTorso(AnimBlendNodeData *node, LimbOrientation &limb, bool changeRoll);
	void ExtractYawAndPitchLocalSkinned(AnimBlendNodeData *node, float &yaw, float &pitch);
};
