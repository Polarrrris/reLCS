// What Entity.cpp needs from other parts of the game
#pragma once
#include "pools.h"
#include "modelinfo.h"
#include "timer.h"
#include "weather.h"
#include "game.h"
#include "windmodifiers.h"
#include "world.h"
#include "modelindices.h"
class CAnimBlendAssociation;
class CBuilding;
class CDummy;
RslSkin *RslSkinGeometryGetSkin(RslGeometry *geometry);
RslTAnimTree *RslSkinElementGetTAnimTree(const RslElement *element);
void RslTAnimAnimationDestroy(RslTAnimAnimation *anim);
void RslTAnimTreeUpdateMatrices(RslTAnimTree *tree);
RslTAnimTree *GetAnimTreeFromSkinElementGroup(RslElementGroup *group);
int32 RslTAnimIDGetIndex(RslTAnimTree *tree, int id);
RslMatrix *RslTAnimTreeGetMatrixArray(RslTAnimTree *tree);
bool IsElementGroupSkinned(RslElementGroup *group);
bool RslElementDestroy(RslElement *element);
bool RslNodeDestroy(RslNode *node);
bool RslElementGroupDestroy(RslElementGroup *group);
RslElementGroup *RslElementGroupForAllElements(
	RslElementGroup *group, RslElement *(*callback)(RslElement *, void *), void *data);
RslNode *RslNodeUpdateObjects(RslNode *node);
void RslElementGroupRender(RslElementGroup *group);
CAnimBlendAssociation *RslAnimBlendElementGroupGetFirstAssociation(RslElementGroup *group);
void RslAnimBlendElementGroupUpdateAnimations(RslElementGroup *group, float timeDelta, bool update);
bool IsBuildingPointerValid(CBuilding *building);
bool IsVehiclePointerValid(CVehicle *vehicle);
bool IsPedPointerValid(CPed *ped);
bool IsObjectPointerValid(CObject *object);
bool IsDummyPointerValid(CDummy *dummy);
bool IsTextureLoaded(int id, CBaseModelInfo *mi);
// names ours: load object matrix and view matrix for the VU0 frustum test, then test a sphere (radius in w)
extern CVector gCurrentViewOffs; // defined in Shadows.cpp
void SetClipMatrix(const CMatrix *matrix, const CVector *viewOffset);
int32 IsSphereInFrustum(const CVuVector *sphere, int32 mode);

#include "glass.h"
