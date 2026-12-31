// CPedIK: head, torso and arm movement of peds
#include "ped.h"
#include "camera.h"
#include "pedmisc.h"
#include "general.h"
RslTAnimTree *GetAnimTreeFromSkinElementGroup(RslElementGroup *group);
extern const RslV3 XaxisIK, YaxisIK, ZaxisIK;

// tuning values; names ours
float gfUpperArmRoll = 45.0f; // 0x3D6AA8, 45.0
float gfHandRoll = 30.0f; // 0x3D6AAC, 30.0
float gfRollReduceAngle = 30.0f; // 0x3D6AB0, 30 degrees
float gfLowerArmYawMult = 1.9f; // 0x3D6AB4, 1.9
float gfUpperArmPitchAdd = 0.2f; // 0x3D6AB8, 0.2
float gfUpperArmYawOffset = 0.0f; // 0x3D6ABC, 15 degrees in radians
float gfUpperArmPitchOffset = 0.0f; // 0x3D6AC0, 10 degrees in radians
float gfUpperArmPitchMult = 0.34f; // 0x3D6AC4, 0.34
inline RslMatrix *
CPedIK::GetComponentMatrix(int32 node)
{
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(m_ped->GetClump());
	int32 idx = RslTAnimIDGetIndex(tree, m_ped->m_pFrames[node]->nodeID);
	RslMatrix *mats = RslTAnimTreeGetMatrixArray(tree);
	return &mats[idx];
}
inline RslMatrix *
CPedIK::GetNodeMatrix(RslTAnimTree *tree, int32 node)
{
	int32 idx = RslTAnimIDGetIndex(tree, m_ped->m_pFrames[node]->nodeID);
	RslMatrix *mats = RslTAnimTreeGetMatrixArray(tree);
	return &mats[idx];
}

CPedIK::CPedIK(CPed *ped) : m_ped(ped)
{
	m_flags = 0;
	m_headOrient.yaw = 0.0f;
	m_headOrient.pitch = 0.0f;
	m_torsoOrient.yaw = 0.0f;
	m_torsoOrient.pitch = 0.0f;
	m_upperArmOrient.yaw = 0.0f;
	m_upperArmOrient.pitch = 0.0f;
	m_lowerArmOrient.yaw = 0.0f;
	m_lowerArmOrient.pitch = 0.0f;
}
void
CPedIK::GetComponentPosition(RslV3 &pos, uint32 node)
{
	pos = GetComponentMatrix(node)->pos;
}
void
CPedIK::ExtractYawAndPitchWorld(RslMatrix *mat, float &yaw, float &pitch)
{
	const RslV3 &up = mat->up;
	float f = DotProduct(up, CVector(0.0f, 1.0f, 0.0f));
	if (f < -1.0f)
		f = -1.0f;
	else if (f > 1.0f)
		f = 1.0f;
	yaw = Acos(f);
	if (mat->up.x > 0.0f)
		yaw = -yaw;
	f = DotProduct(mat->right, CVector(0.0f, 0.0f, 1.0f));
	if (f < -1.0f)
		f = -1.0f;
	else if (f > 1.0f)
		f = 1.0f;
	pitch = Acos(f);
	if (mat->up.z > 0.0f)
		pitch = -pitch;
}
LimbMoveStatus
CPedIK::MoveLimb(LimbOrientation &limb, float targetYaw, float targetPitch, LimbMovementInfo &moveInfo)
{
	LimbMoveStatus result = ONE_ANGLE_COULDNT_BE_SET_EXACTLY;
	if (Abs(limb.yaw - targetYaw) < moveInfo.yawD) {
		limb.yaw = targetYaw;
		result = ANGLES_SET_EXACTLY;
	} else if (limb.yaw < targetYaw)
		limb.yaw += moveInfo.yawD;
	else if (limb.yaw > targetYaw)
		limb.yaw -= moveInfo.yawD;
	if (limb.yaw > moveInfo.maxYaw) {
		limb.yaw = moveInfo.maxYaw;
		result = ANGLES_SET_TO_MAX;
	} else if (limb.yaw < moveInfo.minYaw) {
		limb.yaw = moveInfo.minYaw;
		result = ANGLES_SET_TO_MAX;
	}
	if (Abs(limb.pitch - targetPitch) < moveInfo.pitchD)
		limb.pitch = targetPitch;
	else {
		if (limb.pitch < targetPitch) {
			limb.pitch += moveInfo.pitchD;
			result = ONE_ANGLE_COULDNT_BE_SET_EXACTLY;
		} else if (limb.pitch > targetPitch) {
			limb.pitch -= moveInfo.pitchD;
			result = ONE_ANGLE_COULDNT_BE_SET_EXACTLY;
		}
	}
	if (limb.pitch > moveInfo.maxPitch) {
		limb.pitch = moveInfo.maxPitch;
		result = ANGLES_SET_TO_MAX;
	} else if (limb.pitch < moveInfo.minPitch) {
		limb.pitch = moveInfo.minPitch;
		result = ANGLES_SET_TO_MAX;
	}
	return result;
}
bool
CPedIK::LookAtPosition(const CVector &pos)
{
	CVector pedpos;
	m_ped->m_pedIK.GetComponentPosition(pedpos, PED_MID);
	float yaw = CGeneral::GetRadianAngleBetweenPoints(pos.x, pos.y, pedpos.x, pedpos.y);
	float pitch = CGeneral::GetRadianAngleBetweenPoints(
		pos.z, Sqrt(SQR(m_ped->GetPosition().x - pos.x) + SQR(m_ped->GetPosition().y - pos.y)), pedpos.z, 0.0f);
	return LookInDirection(yaw, pitch);
}
bool
CPedIK::LookInDirection(float targetYaw, float targetPitch)
{
	bool success = true;
	int32 idx;
	RslMatrix *mat;
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(m_ped->GetClump());
	if (!(m_ped->m_pFrames[PED_HEAD]->flag & AnimBlendNodeData::IGNORE_ROTATION)) {
		m_ped->m_pFrames[PED_HEAD]->flag |= AnimBlendNodeData::IGNORE_ROTATION;
		idx = RslTAnimIDGetIndex(tree, m_ped->m_pFrames[PED_NECK]->nodeID);
		mat = &RslTAnimTreeGetMatrixArray(tree)[idx];
		m_headOrient.yaw = Atan2(-mat->at.y, -mat->at.x);
		m_headOrient.yaw -= m_ped->m_fRotationCur;
		m_headOrient.yaw = CGeneral::LimitRadianAngle(m_headOrient.yaw);
		m_headOrient.pitch = asinf(Clamp(-mat->up.z, -1.0f, 1.0f));
	}
	idx = RslTAnimIDGetIndex(tree, m_ped->m_pFrames[PED_NECK]->nodeID);
	mat = &RslTAnimTreeGetMatrixArray(tree)[idx];
	float yaw = Atan2(-mat->at.y, -mat->at.x);
	yaw = CGeneral::LimitRadianAngle(yaw);
	float pitch = asinf(Clamp(-mat->up.z, -1.0f, 1.0f));
	float headYaw = CGeneral::LimitRadianAngle(targetYaw - yaw);
	float headPitch = CGeneral::LimitRadianAngle(targetPitch - pitch) * cosf(MinF(Abs(headYaw), HALFPI));
	LimbMoveStatus headStatus = MoveLimb(m_headOrient, headYaw, headPitch, ms_headInfo);
	if (headStatus == ANGLES_SET_TO_MAX)
		success = false;
	if (headStatus != ANGLES_SET_EXACTLY && !(m_flags & LOOKAROUND_HEAD_ONLY))
		if (MoveLimb(m_torsoOrient, headYaw, targetPitch, ms_torsoInfo))
			success = true;
	RslQuat *q = &m_ped->m_pFrames[PED_HEAD]->hanimFrame->q;
	RslQuatRotate(q, &ZaxisIK, RADTODEG(m_headOrient.pitch), rslCOMBINEREPLACE);
	RslQuatRotate(q, &XaxisIK, RADTODEG(m_headOrient.yaw), rslCOMBINEPRECONCAT);
	m_flags |= 0x20;
	m_ped->bDontAcceptIKLookAts = true;
	if (!(m_flags & LOOKAROUND_HEAD_ONLY))
		RotateTorso(m_ped->m_pFrames[PED_MID], m_torsoOrient, false);
	return success;
}
bool
CPedIK::RestoreLookAt()
{
	bool result = false;
	if (m_ped->m_pFrames[PED_HEAD]->flag & AnimBlendNodeData::IGNORE_ROTATION)
		m_ped->m_pFrames[PED_HEAD]->flag &= ~AnimBlendNodeData::IGNORE_ROTATION;
	else {
		float yaw, pitch;
		ExtractYawAndPitchLocalSkinned(m_ped->m_pFrames[PED_HEAD], yaw, pitch);
		if (MoveLimb(m_headOrient, yaw, pitch, ms_headRestoreInfo) == ANGLES_SET_EXACTLY)
			result = true;
	}
	RotateTorso(m_ped->m_pFrames[PED_HEAD], m_headOrient, false);
	if (!(m_flags & LOOKAROUND_HEAD_ONLY))
		MoveLimb(m_torsoOrient, 0.0f, 0.0f, ms_torsoInfo);
	if (!(m_flags & LOOKAROUND_HEAD_ONLY))
		RotateTorso(m_ped->m_pFrames[PED_MID], m_torsoOrient, false);
	return result;
}
bool
CPedIK::PointGunAtPosition(const CVector &position)
{
	CVector startPoint(0.0f, 0.0f, 0.0f);
	if (m_ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_STUBBY_SHOTGUN &&
		m_ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_SPAS12_SHOTGUN) {
		GetComponentPosition(startPoint, PED_UPPERARMR);
		startPoint.x = m_ped->GetPosition().x;
		startPoint.y = m_ped->GetPosition().y;
	} else
		startPoint = m_ped->GetPosition();
	float yaw = CGeneral::GetRadianAngleBetweenPoints(position.x, position.y, startPoint.x, startPoint.y);
	float pitch = CGeneral::GetRadianAngleBetweenPoints(
		position.z, Distance2D(startPoint, position.x, position.y), startPoint.z, 0.0f);
	return PointGunInDirection(yaw, pitch);
}
bool
CPedIK::PointGunInDirection(float targetYaw, float targetPitch)
{
	bool result = true;
	bool armPointedToGun = false;
	targetYaw = CGeneral::LimitRadianAngle(targetYaw - Atan2(-m_ped->GetForward().x, m_ped->GetForward().y));
	m_flags &= ~GUN_POINTED_SUCCESSFULLY;
	m_flags |= LOOKAROUND_HEAD_ONLY;
	if (m_flags & AIMS_WITH_ARM) {
		armPointedToGun = PointGunInDirectionUsingArm(targetYaw, targetPitch);
		targetYaw = CGeneral::LimitRadianAngle(targetYaw - (m_upperArmOrient.yaw + m_lowerArmOrient.yaw));
	}
	if (!armPointedToGun) {
		float yaw, pitch;
		RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(m_ped->GetClump());
		int32 idx = RslTAnimIDGetIndex(tree, m_ped->m_pFrames[PED_CLAVICLER]->nodeID);
		RslMatrix matrix = RslTAnimTreeGetMatrixArray(tree)[idx];
		ExtractYawAndPitchWorld(&matrix, yaw, pitch);
		if (m_flags & AIMS_WITH_ARM) {
			if (targetPitch > 0.0f)
				targetPitch = Max(0.0f, targetPitch - Abs(targetYaw));
			else
				targetPitch = Min(0.0f, targetPitch + Abs(targetYaw));
		}
		LimbMoveStatus status = MoveLimb(m_torsoOrient, targetYaw, targetPitch, ms_torsoInfo);
		if (status == ANGLES_SET_TO_MAX)
			result = false;
		else if (status == ANGLES_SET_EXACTLY)
			m_flags |= GUN_POINTED_SUCCESSFULLY;
	} else if (m_flags & AIMS_WITH_ARM && m_torsoOrient.yaw * m_upperArmOrient.yaw < 0.0f)
		MoveLimb(m_torsoOrient, 0.0f, m_torsoOrient.pitch, ms_torsoInfo);
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(m_ped->GetClump());
	RslMatrix *mats = RslTAnimTreeGetMatrixArray(tree);
	float axisangle = Atan2(-mats[2].at.y, -mats[2].at.x);
	axisangle -= m_ped->m_fRotationCur;
	axisangle = -CGeneral::LimitRadianAngle(axisangle);
	RslV3 rotAxis;
	RslV3 axis = { 0.0f, 0.0f, 0.0f };
	axis.y = -sinf(axisangle);
	axis.z = cosf(axisangle);
	rotAxis = axis;
	RslQuat *q = &m_ped->m_pFrames[PED_MID]->hanimFrame->q;
	RslQuatRotate(q, &rotAxis, RADTODEG(m_torsoOrient.pitch), rslCOMBINEPOSTCONCAT);
	RslQuatRotate(q, &XaxisIK, RADTODEG(m_torsoOrient.yaw), rslCOMBINEPOSTCONCAT);
	m_flags |= 0x80;
	m_ped->bDontAcceptIKLookAts = true;
	return result;
}
bool
CPedIK::PointGunInDirectionUsingArm(float targetYaw, float targetPitch)
{
	bool result = false;
	RslTAnimInterpFrame *frame;
	float uaRoll = gfUpperArmRoll;
	float handRoll = gfHandRoll;
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(m_ped->GetClump());
	int32 idx = RslTAnimIDGetIndex(tree, m_ped->m_pFrames[PED_CLAVICLER]->nodeID);
	RslMatrix *matrix = &RslTAnimTreeGetMatrixArray(tree)[idx];
	float yaw = Atan2(matrix->right.y, matrix->right.x);
	yaw = CGeneral::LimitRadianAngle(yaw - m_ped->m_fRotationCur);
	float pitch = asinf(Clamp(matrix->up.z, -1.0f, 1.0f));
	targetYaw -= yaw;
	targetPitch -= pitch;
	RslV3 zaxis = { 0.0f, 0.0f, 1.0f }; // not used
	RslV3 yaxis = { 0.0f, 1.0f, 0.0f };
	RslV3 xaxis = { 1.0f, 0.0f, 0.0f };
	targetYaw = CGeneral::LimitRadianAngle(targetYaw - gfUpperArmYawOffset);
	targetPitch = CGeneral::LimitRadianAngle(targetPitch - gfUpperArmPitchOffset);
	LimbMoveStatus uaStatus = MoveLimb(m_upperArmOrient, targetYaw, targetPitch, ms_upperArmInfo);
	if (uaStatus == ANGLES_SET_EXACTLY) {
		m_flags |= GUN_POINTED_SUCCESSFULLY;
		result = true;
	}
	if (uaStatus == ANGLES_SET_TO_MAX) {
		targetYaw -= m_upperArmOrient.yaw;
		LimbMoveStatus laStatus;
		if (targetYaw > 0.0f) {
			float rollReduce = targetYaw / DEGTORAD(gfRollReduceAngle);
			uaRoll *= 1.0f - MinF(rollReduce, 1.0f);
			handRoll *= 1.0f - MinF(rollReduce, 1.0f);
			targetYaw *= gfLowerArmYawMult;
			targetPitch = 0.0f;
			laStatus = MoveLimb(m_lowerArmOrient, targetYaw, targetPitch, ms_lowerArmInfo);
			float uaPitchAmount = 1.0f - gfUpperArmPitchMult * (m_lowerArmOrient.yaw + m_upperArmOrient.yaw);
			m_upperArmOrient.pitch = MinF(m_upperArmOrient.pitch + gfUpperArmPitchAdd * m_lowerArmOrient.yaw,
				ms_upperArmInfo.maxPitch * MaxF(uaPitchAmount, 0.0f));
		} else
			laStatus = MoveLimb(m_lowerArmOrient, targetYaw, 0.0f, ms_lowerArmInfo);
		if (laStatus == ANGLES_SET_EXACTLY) {
			m_flags |= GUN_POINTED_SUCCESSFULLY;
			result = true;
		}
		tree = GetAnimTreeFromSkinElementGroup(m_ped->GetClump());
		idx = RslTAnimIDGetIndex(tree, m_ped->m_pFrames[PED_FOREARMR]->nodeID);
		tElementGroupAnimData *data = GetAnimData(m_ped->GetClump());
		AnimBlendNodeData *node = &data->frames[idx];
		RslQuat *q = &node->hanimFrame->q;
		RslQuatRotate(q, &ZaxisIK, -RADTODEG(m_lowerArmOrient.yaw), rslCOMBINEREPLACE);
		RslQuatRotate(q, &XaxisIK, -RADTODEG(m_lowerArmOrient.pitch), rslCOMBINEPOSTCONCAT);
		m_ped->bDontAcceptIKLookAts = true;
		m_flags |= 8;
	}
	frame = m_ped->m_pFrames[PED_UPPERARMR]->hanimFrame;
	RslQuatRotate(&frame->q, &XaxisIK, uaRoll, rslCOMBINEREPLACE);
	m_uaRoll = DEGTORAD(uaRoll);
	m_handRoll = DEGTORAD(handRoll);
	RslQuatRotate(&frame->q, &YaxisIK, -RADTODEG(m_upperArmOrient.pitch), rslCOMBINEPOSTCONCAT);
	RslQuatRotate(&frame->q, &ZaxisIK, -RADTODEG(m_upperArmOrient.yaw + HALFPI), rslCOMBINEPOSTCONCAT);
	m_ped->bDontAcceptIKLookAts = true;
	frame = m_ped->m_pFrames[PED_HANDR]->hanimFrame;
	RslQuatRotate(&frame->q, &XaxisIK, handRoll, rslCOMBINEPRECONCAT);
	m_flags |= 0x10;
	return result;
}
bool
CPedIK::RestoreGunPosn()
{
	LimbMoveStatus limbStatus = MoveLimb(m_torsoOrient, 0.0f, 0.0f, ms_torsoInfo);
	RotateTorso(m_ped->m_pFrames[PED_MID], m_torsoOrient, false);
	return limbStatus == ANGLES_SET_EXACTLY;
}
void
CPedIK::RotateTorso(AnimBlendNodeData *node, LimbOrientation &limb, bool changeRoll)
{
	RslQuat *q = &node->hanimFrame->q;
	RslQuatRotate(q, &XaxisIK, RADTODEG(limb.yaw), rslCOMBINEREPLACE);
	RslQuatRotate(q, &ZaxisIK, RADTODEG(limb.pitch), rslCOMBINEPRECONCAT);
	m_flags |= 0x40;
	m_ped->bDontAcceptIKLookAts = true;
}
void
CPedIK::ExtractYawAndPitchLocalSkinned(AnimBlendNodeData *node, float &yaw, float &pitch)
{
	RslTAnimInterpFrame *frame = node->hanimFrame;
	RslMatrix *mat = RslMatrixCreate();
	RslQuatConvertToMatrix(&frame->q, mat);
	float f = DotProduct(mat->at, CVector(0.0f, 0.0f, 1.0f));
	if (f < -1.0f)
		f = -1.0f;
	else if (f > 1.0f)
		f = 1.0f;
	yaw = Acos(f);
	if (mat->at.y > 0.0f)
		yaw = -yaw;
	f = DotProduct(mat->right, CVector(1.0f, 0.0f, 0.0f));
	if (f < -1.0f)
		f = -1.0f;
	else if (f > 1.0f)
		f = 1.0f;
	pitch = Acos(f);
	if (mat->up.x > 0.0f)
		pitch = -pitch;
	RslMatrixDestroy(mat);
	pitch = 0.0f;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
LimbMovementInfo CPedIK::ms_headInfo = { 1.5707964f, -1.5707964f, 0.2617994f, 0.7853982f, -0.7853982f,
	0.13962635f }; // 0x393568
LimbMovementInfo CPedIK::ms_headRestoreInfo = { 1.5707964f, -1.5707964f, 0.17453294f, 0.7853982f, -0.7853982f,
	0.08726647f }; // 0x393580
LimbMovementInfo CPedIK::ms_torsoInfo = { 0.8726647f, -0.8726647f, 0.13962635f, 0.7853982f, -0.7853982f,
	0.08726647f }; // 0x393598
LimbMovementInfo CPedIK::ms_upperArmInfo = { 0.08726647f, -2.0943952f, 0.34906587f, 1.2217306f, -1.2217306f,
	0.34906587f }; // 0x3935B0
LimbMovementInfo CPedIK::ms_lowerArmInfo = { 1.0471976f, 0.0f, 0.2617994f, 1.5707964f, -1.5707964f,
	0.17453294f }; // 0x3935C8
extern const RslV3 XaxisIK = { 1.0f, 0.0f, 0.0f }; // 0x3BB810
extern const RslV3 YaxisIK = { 0.0f, 1.0f, 0.0f }; // 0x3BB820
extern const RslV3 ZaxisIK = { 0.0f, 0.0f, 1.0f }; // 0x3BB830
