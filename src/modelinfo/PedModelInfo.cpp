// CPedModelInfo. A resource chunk holds the hit collision model in LCS, so CreateHitColModelSkinned is only a fallback
#include "illegalcopy.h"
#include "animblend.h"
#include "ped.h"
#include "surface.h"
#ifdef LCS_LIBRW
#include "native.h"
#endif

ColNodeInfo CPedModelInfo::m_pColNodeInfos[NUM_PED_COL_NODES] = { // 0x392320
	{ nil, 2, 6, 0.0f, 0.05f, 0.15f }, // head
	{ nil, 1, 0, 0.0f, 0.15f, 0.2f }, // torso
	{ nil, 1, 0, 0.0f, -0.05f, 0.25f }, { nil, 1, 1, 0.0f, -0.25f, 0.25f }, // mid
	{ nil, 3, 2, 0.03f, -0.05f, 0.16f }, // left arm
	{ nil, 4, 3, -0.03f, -0.05f, 0.16f }, // right arm
	{ nil, 12, 4, 0.0f, 0.15f, 0.2f }, // left leg
	{ nil, 11, 5, 0.0f, 0.15f, 0.2f }, // right leg
	{ nil, 9, 4, 0.0f, 0.15f, 0.15f }, { nil, 10, 5, 0.0f, 0.15f, 0.15f }
};

void
CPedModelInfo::DeleteRslObject()
{
	CStreaming::UnregisterPointer(&m_hitColModel, 2);
	CElementGroupModelInfo::DeleteRslObject();
#ifdef LCS_64
	if (m_hitColModel) { // not a part of the chunk (HitColModel)
		delete[] m_hitColModel->spheres;
		delete m_hitColModel;
	}
#endif
	m_hitColModel = nil;
}

bool
CPedModelInfo::CreateHitColModelSkinned(RslElementGroup *group)
{
	GetAnimTreeFromSkinElementGroup(group); // result not used
	CColModel *colmodel = new CColModel;
	CColSphere *spheres = (CColSphere *)new uint8[NUM_PED_COL_NODES * sizeof(CColSphere)];
	CVector center(0.0f, 0.0f, 0.0f);
	//! GUESS: unused, inferred from the size of the frame
	CVector pos;

	for (int32 i = 0; i < NUM_PED_COL_NODES; i++) {
		pos = center; // not used
		*(RslV3 *)&spheres[i].center = CVector(0.0f, 0.0f, 0.0f);
		spheres[i].radius = m_pColNodeInfos[i].radius;
		spheres[i].surface.type = SURFACE_PED;
		spheres[i].surface.piece = m_pColNodeInfos[i].pieceType;
	}
	colmodel->spheres = spheres;
	colmodel->numSpheres = NUM_PED_COL_NODES;
	colmodel->boundingSphere.Set(2.0f, CVector(0.0f, 0.0f, 0.0f));
	colmodel->boundingBox.Set(CVector(-0.5f, -0.5f, -1.2f), CVector(0.5f, 0.5f, 1.2f));
	colmodel->level = 0;
	m_hitColModel = colmodel;
	return true;
}

CColModel *
CPedModelInfo::AnimatePedColModelSkinned(RslElementGroup *group)
{
	if (m_hitColModel == nil) {
		CreateHitColModelSkinned(group);
		return m_hitColModel;
	}
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(group);
	CVector zero(0.0f, 0.0f, 0.0f);
	CVector pos;
	RslMatrix invmatrix, matrix;
	RslMatrix *invmat = &invmatrix;
	RslMatrix *mat = &matrix;
	RslMatrixInvert(invmat, RslNodeGetMatrix((RslNode *)RslObjectGetParent(group)));

	for (int32 i = 0; i < NUM_PED_COL_NODES; i++) {
		pos = zero;
		*mat = *invmat;
		int32 idx = RslTAnimIDGetIndex(tree, ConvertPedNode2BoneTag(m_pColNodeInfos[i].pedNode));
		RslMatrixTransform(mat, &RslTAnimTreeGetMatrixArray(tree)[idx], rslCOMBINEPRECONCAT);
		RslV3TransformPoints(&pos, &pos, 1, mat);
		CVector center = pos + CVector(m_pColNodeInfos[i].x, 0.0f, m_pColNodeInfos[i].z);
		*(RslV3 *)&m_hitColModel->spheres[i].center = center;
	}
	return m_hitColModel;
}

CColModel *
CPedModelInfo::AnimatePedColModelSkinnedWorld(RslElementGroup *group)
{
	if (m_hitColModel == nil)
		CreateHitColModelSkinned(group);
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(group);
	CVector zero(0.0f, 0.0f, 0.0f);

	for (int32 i = 0; i < NUM_PED_COL_NODES; i++) {
		CVector pos = zero;
		int32 idx = RslTAnimIDGetIndex(tree, ConvertPedNode2BoneTag(m_pColNodeInfos[i].pedNode));
		RslV3TransformPoints(&pos, &pos, 1, &RslTAnimTreeGetMatrixArray(tree)[idx]);
		CVector center = pos + CVector(m_pColNodeInfos[i].x, 0.0f, m_pColNodeInfos[i].z);
		*(RslV3 *)&m_hitColModel->spheres[i].center = center;
	}
	return m_hitColModel;
}

#ifdef LCS_64
// The model of the file has spheres and nothing else, and it moves in the streaming heap
static CColModel *
HitColModel(const uint8 *file)
{
	if (file == nil)
		return nil;
	CColModel *model = new CColModel;
	model->boundingSphere = *(const CSphere *)file;
	model->boundingBox = *(const CBox *)(file + 0x10);
	model->numSpheres = *(const int16 *)(file + 0x30);
	model->spheres = new CColSphere[model->numSpheres];
	memcpy(model->spheres, FromDisc(*(const uint32 *)(file + 0x3C)), model->numSpheres * sizeof(CColSphere));
	return model;
}
#endif

void
CPedModelInfo::LoadModel(void *data, const void *chunk)
{
	struct PedModelData {
		CColModel *hitColModel;
		RslElementGroup *group;
	}; // name ours
	PedModelData *d = (PedModelData *)data;
#ifdef LCS_64
	const uint32 *file = (const uint32 *)data;
	PedModelData native = { HitColModel(FromDisc(file[0])), (RslElementGroup *)FromDisc(file[1]) };
	d = &native;
#endif
	m_hitColModel = d->hitColModel;
	CStreaming::RegisterPointer(&m_hitColModel, 2, true);
#ifndef LCS_LIBRW
	CElementGroupModelInfo::LoadModel(d->group, chunk);
#else
	cNativeReader reader(data);
	SetGroup(reader.Group(d->group), chunk);
#endif
}

namespace base {
class cRelocatableChunkClassInfo {
public:
	uint8 unk_0[4 * sizeof(void *)];
	cRelocatableChunkClassInfo(const char *name, const void *instance, int size);
};
}
static CPedModelInfo sInstance; // 426eb0, see SimpleModelInfo.cpp
static base::cRelocatableChunkClassInfo sClassInfo("CPedModelInfo", &sInstance, 0x24); // 426ef8
