// CAnimBlendSequence, CAnimBlendNode and the half floats of the key frames. LCS stores every key frame with half
// floats: rotation 4x at 0x0, time difference at 0x8, translation 3x from 0xA; 10 bytes without and 16 bytes with a
// translation.
#pragma once
#include "types.h"
#include "matrix.h"
#include "heap.h"
#include "streaming.h"
#include "modelinfo.h"
#include "animation.h"
float HalfToFloat(uint16 half); // 0x1459D8, name ours
uint16 FloatToHalf(float f); // 0x145A28, name ours
struct CompressedFloat { // name ours
	uint16 v;
	CompressedFloat() {}
	CompressedFloat(const CompressedFloat &f)
	{
		v = f.v;
	} // makes the compiler keep the temporaries in memory, as in the original
	CompressedFloat(float f) { v = FloatToHalf(f); }
	operator float() const { return HalfToFloat(v); }
};
uint16 SubtractHalf(uint16 a,
	uint16 b); // 0x145AC0, name ours (the table: operator-(CompressedAnimVector const&, CompressedAnimVector const&))
inline CompressedFloat
operator-(const CompressedFloat &a, const CompressedFloat &b)
{
	CompressedFloat r(a);
	r.v = SubtractHalf(r.v, b.v);
	return r;
}
inline CompressedFloat
operator-(const CompressedFloat &a)
{
	CompressedFloat r(0.0f);
	r.v = SubtractHalf(r.v, a.v);
	return r;
}
struct CompressedAnimVector { // the name is in the symbol tables
	CompressedFloat x, y, z;
	CompressedAnimVector() {}
	CompressedAnimVector(CompressedFloat x, CompressedFloat y, CompressedFloat z)
	{
		this->x = x;
		this->y = y;
		this->z = z;
	}
};
float CompressedFloatToFloat(CompressedFloat f); // 0x22E6B0, name ours
inline CompressedAnimVector
operator-(const CompressedAnimVector &a, const CompressedAnimVector &b) // inline in the original
{
	return CompressedAnimVector(a.x - b.x, a.y - b.y, a.z - b.z);
}
struct CompressedAnimQuat { // name ours
	CompressedFloat x, y, z, w;
	operator CQuaternion() const { return CQuaternion(x, y, z, w); }
};
struct KeyFrame {
	CompressedAnimQuat rotation;
	CompressedFloat deltaTime;
}; // 0xA
struct KeyFrameTrans : KeyFrame {
	CompressedAnimVector translation;
}; // 0x10
class CAnimBlendSequence {
public: // size 0xC
	enum { KF_ROT = 1, KF_TRANS = 2, KF_BONETAG = 0x10 };
	uint16 type;  // 0x0 ok
	int16 numFrames; // 0x2 ok
	void *keyFrames; // 0x4 ok
	union {
		uint32 nameKey;
		int16 boneTag;
	}; // 0x8 ok
	CAnimBlendSequence();
	~CAnimBlendSequence();
	void SetName(const char *name);
	void SetBoneTag(int32 tag);
	void SetNumFrames(int32 n, bool translation, bool compress);
	void RemoveQuaternionFlips();
	bool HasTranslation() const
	{
		if (type & KF_TRANS)
			return true;
		return false;
	}
	int32 GetNumFrames() const { return numFrames; } // name ours
	bool HasFlag(uint16 flag) const { return (type & flag) != 0; }
	KeyFrame *GetKeyFrame(int32 n)
	{
		if (HasFlag(KF_TRANS))
			return &((KeyFrameTrans *)keyFrames)[n];
		return &((KeyFrame *)keyFrames)[n];
	}
};
class CAnimBlendNode {
public: // size 0x1C
	float theta0, theta1; // 0x00 ok, angle and 1/sin of the interpolation (names from the use in CQuaternion::Slerp)
	int32 frameA, frameB; // 0x08 ok, byte offsets of the key frames
	float remainingTime; // 0x10 ok
	CAnimBlendSequence *sequence; // 0x14 ok
	CAnimBlendAssociation *association; // 0x18 ok
	void Init();  // 0x22DB40, name of Vice City
	void Deinit(); // 0x22E598
	bool Update(CVector &trans, CQuaternion &rot, float weight);
	bool NextKeyFrame();
	void CalcDeltas();
	void GetCurrentTranslation(CVector &trans, float weight);
	void GetEndTranslation(CVector &trans, float weight);
	bool FindKeyFrame(float t);
	void SetSequence(CAnimBlendSequence *seq);
	CAnimBlendNode &operator=(const CAnimBlendNode &other);
};
inline void
MainMemoryFree(void *p)
{
	cMainMemoryManager::Instance()->Free(p);
} // name ours, as 0x1CC628
void MainMemoryFreeAligned(void *p); // 0x1CC628, name ours
RslSkin *RslSkinGeometryGetSkin(RslGeometry *geometry);
int32 RslSkinGetNumBones(RslSkin *skin);
RslTAnimTree *RslSkinElementGetTAnimTree(const RslElement *element);
RslTAnimTree *GetAnimTreeFromSkinElementGroup(RslElementGroup *group);
RslTAnimTree *GetAnimTreeFromElementGroup(RslElementGroup *group);
RslTAnimTree *RslTAnimFrameGetTree(RslNode *node);
RslTAnimAnimation *RslTAnimAnimationCreate(int32 typeID, int32 numFrames, int32 flags, float duration);
bool IsElementGroupSkinned(RslElementGroup *group);
RslElement *GetFirstElement(RslElementGroup *group);
void SkinGetBonePositionsToTable(RslElementGroup *group, RslV3 *table);
bool RslElementGroupDestroy(RslElementGroup *group);
RslElementGroup *RslElementGroupForAllElements(
	RslElementGroup *group, RslElement *(*callback)(RslElement *, void *), void *data);
RslElement *ElementRemoveAnimFromSkinCB(RslElement *element, void *data);
RslNode *RslNodeForAllChildren(RslNode *node, RslNode *(*callback)(RslNode *, void *), void *data);
RslNode *RslNodeUpdateObjects(RslNode *node);
extern "C" const char *GetNodeNodeName(RslNode *node); // no mangled name in the table
RslMatrix *RslMatrixInvert(RslMatrix *dst, const RslMatrix *src); // 0x32FA90
RslMatrix *RslMatrixMultiply(RslMatrix *dst, const RslMatrix *a, const RslMatrix *b);
RslV3 *RslV3TransformPoints(RslV3 *out, const RslV3 *in, int32 num, const RslMatrix *matrix);
CVector *RslV3TransformPoints(CVector *out, const CVector *in, int32 num, const RslMatrix *matrix);
RslElement *RslSkinElementSetTAnimTree(RslElement *element, RslTAnimTree *tree); // 0x333850
RslMatrix *RslSkinGetSkinToBoneMatrices(RslSkin *skin);
int32 RslTAnimTreeSetCurrentAnim(RslTAnimTree *tree, RslTAnimAnimation *anim);
RslTAnimAnimation *TAnimAnimationCreateForTree(RslTAnimTree *tree);
int32 RslNodeDirty(const RslNode *node);
RslMatrix *RslNodeGetLTM(RslNode *node);
RslNode *RslNodeCreate();
bool RslNodeDestroy(RslNode *node);
RslNode *RslNodeRotate(RslNode *node, const RslV3 *axis, float angle, RslOpCombineType op);
RslNode *RslNodeTransform(RslNode *node, const RslMatrix *matrix, RslOpCombineType op);
RslNode *RslNodeScale(RslNode *node, const RslV3 *scale, RslOpCombineType op);
RslNode *RslNodeAddChild(RslNode *parent, RslNode *child);
RslNode *RslNodeForAllObjects(RslNode *node, RslObject *(*callback)(RslObject *, void *), void *data);
RslElement *RslElementDuplicate(RslElement *element);
bool RslElementDestroy(RslElement *element);
RslElement *RslElementSetNode(RslElement *element, RslNode *node);
RslElementGroup *RslElementGroupAddElement(RslElementGroup *group, RslElement *element);
RslElementGroup *RslElementGroupRemoveElement(RslElementGroup *group, RslElement *element);
RslElementGroup *RslElementGroupDuplicate(RslElementGroup *group);
RslGeometry *RslGeometryForAllMaterials(
	RslGeometry *geometry, RslMaterial *(*callback)(RslMaterial *, void *), void *data);
const RslRGBA *RslMaterialGetColor(const RslMaterial *material);
void LoadResource(RslElement *element);
void LoadResource(RslElementGroup *group);
const char *ConvertBoneTag2BoneName(int32 tag); // 0x2F44A8, name of Vice City
int32 ConvertPedNode2BoneTag(int32 node); // 0x2F45E0, name of Vice City
CBaseModelInfo *GetModelFromName(const char *name);
void AllocateAnimBlendElementGroupData(RslElementGroup *group); // 0x2D6578, name ours
extern CAnimBlendElementGroupData *gpAnimBlendElementGroup; // 0x3CF930, after gpAnimBlendClump
struct AnimBlendUpdateData {
	int32 hasPartial;
	CAnimBlendNode *nodes[12];
}; // after AnimBlendFrameUpdateData; count from the frame of RslAnimBlendElementGroupUpdateAnimations
extern "C" {
char *strncpy(char *, const char *, size_t);
}
