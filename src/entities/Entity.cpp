#include "illegalcopy.h"
#include "tostring.h"
#include "zones.h"
#include "streaming.h"
#include "heap.h"
#include "modelindices.h"
#include "entityext.h"
#include "effects.h"

int32 gBuildings = 0; // number of buildings with an RSL object

CEntity::CEntity()
{
	m_type = ENTITY_TYPE_NOTHING;
	m_status = STATUS_ABANDONED;

	bUsesCollision = false;
	bCollisionProcessed = false;
	bIsStatic = false;
	bHasContacted = false;
	bPedPhysics = false;
	bIsStuck = false;
	bIsInSafePosition = false;
	bUseCollisionRecords = false;

	bWasPostponed = false;
	bExplosionProof = false;
	bIsVisible = true;
	bHasCollided = false;
	bRenderScorched = false;
	bHasBlip = false;
	bIsBIGBuilding = false;
	bStreamBIGBuilding = false;

	bRenderDamaged = false;
	bBulletProof = false;
	bFireProof = false;
	bCollisionProof = false;
	bMeleeProof = false;
	bOnlyDamagedByPlayer = false;
	bStreamingDontDelete = false;
	bRemoveFromWorld = false;

	bHasHitWall = false;
	bTouchingWater = false;
	bIsSubway = false;
	bDrawLast = false;
	bNoBrightHeadLights = false;
	bDoNotRender = false;
	bImBeingRendered = false;
	bDistanceFade = false;

	m_flagE1 = false;
	bDontCastShadowsOn = false;
	bOffscreen = false;
	bIsStaticWaitingForCollision = false;
	bDontStream = false;
	bUnderwater = false;
	bHasPreRenderEffects = false;
	bIsTreeModel = false;
	bUnk17 = false;
	bUnk18 = false;
	bUnk19 = false;

	m_scanCode = 0;
	m_modelIndex = -1;
	m_rslObject = nil;
	m_area = 0;
	m_randomSeed = base::Random();
	m_pFirstReference = nil;
}

CEntity::~CEntity()
{
	DeleteRslObject();
	ResolveReferences();
}

void
CEntity::SetModelIndex(uint32 id)
{
	m_modelIndex = id;
	bIsTreeModel = IsTreeModel(m_modelIndex);
	if (bIsTreeModel == true)
		bDrawLast = true;
	bHasPreRenderEffects = HasPreRenderEffects();
	CreateRslObject();
}

void
CEntity::SetModelIndexNoCreate(uint32 id)
{
	m_modelIndex = id;
	bIsTreeModel = IsTreeModel(m_modelIndex);
	if (bIsTreeModel == true)
		bDrawLast = true;
	bHasPreRenderEffects = HasPreRenderEffects();
}

// a leftover: always true, the caller does not look at the result
bool
IsTextureLoaded(int id, CBaseModelInfo *mi)
{
	return true;
}

void
CEntity::CreateRslObject()
{
	CBaseModelInfo *mi = CModelInfo::GetModelInfo(m_modelIndex);

	gMainHeap.PushMemId(2);
	m_rslObject = mi->CreateInstance();
	gMainHeap.PopMemId();

	if (m_rslObject) {
		if (IsBuilding())
			gBuildings++;
		if (RslObjectGetType(m_rslObject) == RSL_ELEMENT)
			AttachRW(RslNodeGetMatrix(RslObjectGetParent(m_rslObject)), false);
		else if (RslObjectGetType(m_rslObject) == RSL_ELEMENTGROUP)
			AttachRW(RslNodeGetMatrix(RslObjectGetParent(m_rslObject)), false);

		IsTextureLoaded(m_modelIndex, mi);
		mi->AddRef();
	}
}

void
CEntity::AttachToRslObject(RslObject *obj)
{
	m_rslObject = obj;
	if (m_rslObject) {
		if (RslObjectGetType(m_rslObject) == RSL_ELEMENT)
			Attach(RslNodeGetMatrix(RslObjectGetParent(m_rslObject)), false);
		else if (RslObjectGetType(m_rslObject) == RSL_ELEMENTGROUP)
			Attach(RslNodeGetMatrix(RslObjectGetParent(m_rslObject)), false);

		CModelInfo::GetModelInfo(m_modelIndex)->AddRef();
	}
}

void
CEntity::DetachFromRslObject()
{
	if (m_rslObject)
		CModelInfo::GetModelInfo(m_modelIndex)->RemoveRef();
	m_rslObject = nil;
	Detach();
}

RslElement *
ElementRemoveAnimFromSkinCB(RslElement *element, void *data)
{
	if (RslSkinGeometryGetSkin(RslElementGetGeometry(element))) {
		RslTAnimTree *hier = RslSkinElementGetTAnimTree(element);
		if (hier) {
			if (RslTAnimTreeGetAnim(hier))
				RslTAnimAnimationDestroy(RslTAnimTreeGetAnim(hier));
			RslTAnimTreeClearAnim(hier);
		}
	}
	return element;
}

void
CEntity::DeleteRslObject()
{
	Detach();
	RslObject *obj = m_rslObject;
	if (obj) {
		if (RslObjectGetType(obj) == RSL_ELEMENT) {
			RslNode *node = RslObjectGetParent(obj);
			CStreaming::UnregisterInstance((RslElement *)obj, nil);
			RslElementDestroy((RslElement *)obj);
			RslNodeDestroy(node);
		} else if (RslObjectGetType(obj) == RSL_ELEMENTGROUP) {
			CStreaming::UnregisterInstance((RslElementGroup *)obj);
			if (IsElementGroupSkinned((RslElementGroup *)obj))
				RslElementGroupForAllElements((RslElementGroup *)obj, ElementRemoveAnimFromSkinCB, nil);
			RslElementGroupDestroy((RslElementGroup *)obj);
		}
		m_rslObject = nil;
		CModelInfo::GetModelInfo(m_modelIndex)->RemoveRef();
		if (IsBuilding())
			gBuildings--;
	}
}

CRect
CEntity::GetBoundRect()
{
	CRect rect;
	CVector min(CModelInfo::GetColModel(m_modelIndex)->boundingBox.min);
	CVector max(CModelInfo::GetColModel(m_modelIndex)->boundingBox.max);

	CVector point;
	RslV3 *p = (RslV3 *)&point;

	point = min;
	RslV3TransformPoints(p, p, 1, (RslMatrix *)(CMatrix *)this);
	rect.ContainPoint(point.x, point.y);

	point = max;
	RslV3TransformPoints(p, p, 1, (RslMatrix *)(CMatrix *)this);
	rect.ContainPoint(point.x, point.y);

	float x = min.x;
	min.x = max.x;
	max.x = x;

	point = min;
	RslV3TransformPoints(p, p, 1, (RslMatrix *)(CMatrix *)this);
	rect.ContainPoint(point.x, point.y);

	point = max;
	RslV3TransformPoints(p, p, 1, (RslMatrix *)(CMatrix *)this);
	rect.ContainPoint(point.x, point.y);

	return rect;
}

void
CEntity::UpdateRslNode()
{
	if (m_rslObject) {
		if (RslObjectGetType(m_rslObject) == RSL_ELEMENT)
			RslNodeUpdateObjects(RslObjectGetParent(m_rslObject));
		else
			RslNodeUpdateObjects(RslObjectGetParent(m_rslObject));
	}
}

void
CEntity::UpdateRslTAnim()
{
	if (IsElementGroupSkinned((RslElementGroup *)m_rslObject))
		RslTAnimTreeUpdateMatrices(GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject));
}

bool
CEntity::HasPreRenderEffects()
{
	if (IsTreeModel(GetModelIndex()))
		return true;
	// the last eight are the street lamps and traffic lights
	if (GetModelIndex() == gpModelIndices->MI_COLLECTABLE1 || GetModelIndex() == gpModelIndices->MI_MONEY ||
		GetModelIndex() == gpModelIndices->MI_CARMINE || GetModelIndex() == gpModelIndices->MI_NAUTICALMINE ||
		GetModelIndex() == gpModelIndices->MI_BRIEFCASE || GetModelIndex() == MI_MISSILE ||
		GetModelIndex() == MI_GRENADE || GetModelIndex() == MI_MOLOTOV ||
		GetModelIndex() == gpModelIndices->MI_BEACHBALL || IsGlass(GetModelIndex()) ||
		IsObject() && ((CObject *)this)->bIsPickup == true || GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS ||
		GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_VERTICAL ||
		GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_MIAMI ||
		GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_TWOVERTICAL ||
		GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS1 ||
		GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS2 ||
		GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS3 ||
		GetModelIndex() == gpModelIndices->MI_DOUBLESTREETLIGHTS)
		return true;
	return false;
}

void
CEntity::PreRender()
{
	if (CModelInfo::GetModelInfo(GetModelIndex())->m_num2dEffects != 0)
		ProcessLightsForEntity();

	if (bHasPreRenderEffects == false)
		return;

	switch (m_type) {
	case ENTITY_TYPE_BUILDING:
		if (bIsTreeModel == true) {
			float dx = TheCamera.px - px;
			float dy = TheCamera.py - py;
			float dist = sqrtf(dx * dx + dy * dy);
			CObject::fDistToNearestTree = Min(CObject::fDistToNearestTree, dist);
			ModifyMatrixForTreeInWind();
		}
		break;
	case ENTITY_TYPE_OBJECT:
		if (GetModelIndex() == gpModelIndices->MI_COLLECTABLE1) {
			CPickups::DoCollectableEffects(this);
			UpdateRW();
			UpdateRslNode();
		} else if (GetModelIndex() == gpModelIndices->MI_MONEY) {
			CPickups::DoMoneyEffects(this);
			UpdateRW();
			UpdateRslNode();
		} else if (GetModelIndex() == gpModelIndices->MI_CARMINE ||
			GetModelIndex() == gpModelIndices->MI_NAUTICALMINE || GetModelIndex() == gpModelIndices->MI_BRIEFCASE) {
			if (((CObject *)this)->bIsPickup == true) {
				CPickups::DoMineEffects(this);
				UpdateRW();
				UpdateRslNode();
			}
		} else if (GetModelIndex() == MI_MISSILE) {
			CVector pos = GetPosition();
			float flicker = (base::Random() & 0xF) / (float)0x10;
			CShadows::StoreShadowToBeRendered(CShadows::SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 8.0f, 0.0f,
				0.0f, -8.0f, 255, 200.0f * flicker, 160.0f * flicker, 120.0f * flicker, 20.0f, false, 1.0f);
			CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f), 8.0f, 1.0f * flicker,
				0.8f * flicker, 0.6f * flicker, CPointLights::FOG_NONE, true);
			CCoronas::RegisterCorona((uintptr)this, 255.0f * flicker, 220.0f * flicker, 190.0f * flicker, 255, pos,
				6.0f * flicker, 80.0f, gpCoronaTexture[CCoronas::TYPE_STAR], CCoronas::FLARE_NONE,
				CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
		} else if (IsGlass(GetModelIndex())) {
			PreRenderForGlassWindow();
		} else if (((CObject *)this)->bIsPickup == true) {
			CPickups::DoPickUpEffects(this);
			UpdateRW();
			UpdateRslNode();
		} else if (GetModelIndex() == MI_GRENADE) {
			CVector left, right;
			left = GetPosition() - 0.07f * TheCamera.GetRight();
			right = GetPosition() + 0.07f * TheCamera.GetRight();
			CMotionBlurStreaks::RegisterStreak((uintptr)this, 100, 100, 100, left, right);
		} else if (GetModelIndex() == MI_MOLOTOV) {
			CVector left, right;
			left = GetPosition() - 0.07f * TheCamera.GetRight();
			right = GetPosition() + 0.07f * TheCamera.GetRight();
			CMotionBlurStreaks::RegisterStreak((uintptr)this, 0, 100, 0, left, right);
		} else if (GetModelIndex() == gpModelIndices->MI_BEACHBALL) {
			if ((TheCamera.GetPosition() - GetPosition()).Magnitude() < 50.0f) {
				CVector pos = GetPosition();
				CShadows::StoreShadowToBeRendered(CShadows::SHADOWTYPE_DARK, gpShadowPedTex, &pos, 0.4f, 0.0f, 0.0f,
					0.4f, pTimeCycle->m_nCurrentShadowStrength, pTimeCycle->m_nCurrentShadowStrength,
					pTimeCycle->m_nCurrentShadowStrength, pTimeCycle->m_nCurrentShadowStrength, 20.0f, false, 1.0f);
			}
		}
		// fall through
	case ENTITY_TYPE_DUMMY:
		if (GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS) {
			CTrafficLights::DisplayActualLight(this);
			CShadows::StoreShadowForPole(this, 2.957f, 0.147f, 0.0f, 16.0f, 0.4f, 0);
		} else if (GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_VERTICAL) {
			CTrafficLights::DisplayActualLight(this);
		} else if (GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_MIAMI) {
			CTrafficLights::DisplayActualLight(this);
			CShadows::StoreShadowForPole(this, 4.819f, 1.315f, 0.0f, 16.0f, 0.4f, 0);
		} else if (GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_TWOVERTICAL) {
			CTrafficLights::DisplayActualLight(this);
			CShadows::StoreShadowForPole(this, 7.503f, 0.0f, 0.0f, 16.0f, 0.4f, 0);
		} else if (GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS1)
			CShadows::StoreShadowForPole(this, 0.744f, 0.0f, 0.0f, 16.0f, 0.4f, 0);
		else if (GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS2)
			CShadows::StoreShadowForPole(this, 0.043f, 0.0f, 0.0f, 16.0f, 0.4f, 0);
		else if (GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS3)
			CShadows::StoreShadowForPole(this, 1.143f, 0.145f, 0.0f, 16.0f, 0.4f, 0);
		else if (GetModelIndex() == gpModelIndices->MI_DOUBLESTREETLIGHTS)
			CShadows::StoreShadowForPole(this, 0.0f, -0.048f, 0.0f, 16.0f, 0.4f, 0);
		break;
	}
}

void
CEntity::Render()
{
	if (m_rslObject) {
		if (RslObjectGetType(m_rslObject) == RSL_ELEMENT)
			RslElementRender((RslElement *)m_rslObject);
		else
			RslElementGroupRender((RslElementGroup *)m_rslObject);
	}
}

bool
CEntity::GetIsTouching(CEntity *other)
{
	CVector centre1, centre2;
	GetBoundCentre(centre1);
	other->GetBoundCentre(centre2);
	return sq(GetBoundRadius() + other->GetBoundRadius()) > (centre1 - centre2).MagnitudeSqr();
}

bool
CEntity::GetIsTouching(const CVector &center, float radius)
{
	CVector boundCentre;
	GetBoundCentre(boundCentre);
	return sq(radius + GetBoundRadius()) > (boundCentre -= center).MagnitudeSqr();
}

bool
CEntity::IsVisible()
{
	if (m_rslObject == nil || bIsVisible == false)
		return false;
	return GetIsOnScreen();
}

bool
CEntity::GetIsOnScreen()
{
	CVuVector sphere;
	sphere = CVuVector(CModelInfo::GetColModel(m_modelIndex)->boundingSphere.center);
	sphere.w = CModelInfo::GetColModel(m_modelIndex)->boundingSphere.radius;
	SetClipMatrix(this, &gCurrentViewOffs);
	return IsSphereInFrustum(&sphere, 1);
}

void
CEntity::Add()
{
	int x, xstart, xmid, xend;
	int y, ystart, ymid, yend;
	CSector *s;
	CPtrList *list;

	CRect bounds = GetBoundRect();
	xstart = GetSectorIndexX(bounds.left);
	xend = GetSectorIndexX(bounds.right);
	ystart = GetSectorIndexY(bounds.top);
	yend = GetSectorIndexY(bounds.bottom);
	xmid = GetSectorIndexX((bounds.left + bounds.right) / 2.0f);
	ymid = GetSectorIndexY((bounds.top + bounds.bottom) / 2.0f);

	for (y = ystart; y <= yend; y++)
		for (x = xstart; x <= xend; x++) {
			s = CWorld::GetSector(x, y);
			if (x == xmid && y == ymid)
				switch (GetType()) {
				case ENTITY_TYPE_BUILDING: list = &s->m_lists[ENTITYLIST_BUILDINGS]; break;
				case ENTITY_TYPE_VEHICLE: list = &s->m_lists[ENTITYLIST_VEHICLES]; break;
				case ENTITY_TYPE_PED: list = &s->m_lists[ENTITYLIST_PEDS]; break;
				case ENTITY_TYPE_OBJECT: list = &s->m_lists[ENTITYLIST_OBJECTS]; break;
				case ENTITY_TYPE_DUMMY: list = &s->m_lists[ENTITYLIST_DUMMIES]; break;
				}
			else
				switch (GetType()) {
				case ENTITY_TYPE_BUILDING: list = &s->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]; break;
				case ENTITY_TYPE_VEHICLE: list = &s->m_lists[ENTITYLIST_VEHICLES_OVERLAP]; break;
				case ENTITY_TYPE_PED: list = &s->m_lists[ENTITYLIST_PEDS_OVERLAP]; break;
				case ENTITY_TYPE_OBJECT: list = &s->m_lists[ENTITYLIST_OBJECTS_OVERLAP]; break;
				case ENTITY_TYPE_DUMMY: list = &s->m_lists[ENTITYLIST_DUMMIES_OVERLAP]; break;
				}
			list->InsertItem(this);
		}
}

void
CEntity::Remove()
{
	int x, xstart, xmid, xend;
	int y, ystart, ymid, yend;
	CSector *s;
	CPtrList *list;

	CRect bounds = GetBoundRect();
	xstart = GetSectorIndexX(bounds.left);
	xend = GetSectorIndexX(bounds.right);
	ystart = GetSectorIndexY(bounds.top);
	yend = GetSectorIndexY(bounds.bottom);
	xmid = GetSectorIndexX((bounds.left + bounds.right) / 2.0f);
	ymid = GetSectorIndexY((bounds.top + bounds.bottom) / 2.0f);

	for (y = ystart; y <= yend; y++)
		for (x = xstart; x <= xend; x++) {
			s = CWorld::GetSector(x, y);
			if (x == xmid && y == ymid)
				switch (GetType()) {
				case ENTITY_TYPE_BUILDING: list = &s->m_lists[ENTITYLIST_BUILDINGS]; break;
				case ENTITY_TYPE_VEHICLE: list = &s->m_lists[ENTITYLIST_VEHICLES]; break;
				case ENTITY_TYPE_PED: list = &s->m_lists[ENTITYLIST_PEDS]; break;
				case ENTITY_TYPE_OBJECT: list = &s->m_lists[ENTITYLIST_OBJECTS]; break;
				case ENTITY_TYPE_DUMMY: list = &s->m_lists[ENTITYLIST_DUMMIES]; break;
				}
			else
				switch (GetType()) {
				case ENTITY_TYPE_BUILDING: list = &s->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]; break;
				case ENTITY_TYPE_VEHICLE: list = &s->m_lists[ENTITYLIST_VEHICLES_OVERLAP]; break;
				case ENTITY_TYPE_PED: list = &s->m_lists[ENTITYLIST_PEDS_OVERLAP]; break;
				case ENTITY_TYPE_OBJECT: list = &s->m_lists[ENTITYLIST_OBJECTS_OVERLAP]; break;
				case ENTITY_TYPE_DUMMY: list = &s->m_lists[ENTITYLIST_DUMMIES_OVERLAP]; break;
				}
			list->RemoveItem(this);
		}
}

float
CEntity::GetDistanceFromCentreOfMassToBaseOfModel()
{
	return -CModelInfo::GetColModel(m_modelIndex)->boundingBox.min.z;
}

float WindTabel[] = {
	1.0f,
	0.5f,
	0.2f,
	0.7f,
	0.4f,
	1.0f,
	0.5f,
	0.3f,
	0.2f,
	0.1f,
	0.7f,
	0.6f,
	0.3f,
	1.0f,
	0.5f,
	0.2f,
};

void
CEntity::ModifyMatrixForTreeInWind()
{
	if (CTimer::m_UserPause || CTimer::m_CodePause)
		return;

	CMatrix mat(m_attachment);

	if (CWeather::Wind < 0.5f) {
		if (CWeather::Wind < 0.2f)
			mat.ux = Sin((CTimer::GetTimeInMilliseconds() + (uintptr)this & 0xFFF) / (float)0x1000 * 6.28f) * -0.005f;
		else
			mat.ux = Sin((CTimer::GetTimeInMilliseconds() + (uintptr)this & 0xFFF) / (float)0x1000 * 6.28f) * -0.008f;
	} else {
		uint32 t = 8 * CTimer::GetTimeInMilliseconds() + m_randomSeed;
		int i = (uint16)t >> 12;
		float f = (t & 0xFFF) / (float)0x1000;
		float strength = CWeather::Wind * -0.015f;
		mat.ux = ((1.0f - f) * WindTabel[i] + 1.0f + f * WindTabel[i + 1 & 0xF]) * strength;
	}
	mat.uy = mat.ux;

	CWindModifiers::FindWindModifier(GetPosition(), &mat.ux, &mat.uy);

	mat.UpdateRW();
	UpdateRslNode();
}

void
CEntity::PreRenderForGlassWindow()
{
	if (((CSimpleModelInfo *)CModelInfo::GetModelInfo(m_modelIndex))->m_flags & CSimpleModelInfo::FLAG_IS_ARTIST_GLASS)
		return;
	CGlass::AskForObjectToBeRenderedInGlass(this);
	bIsVisible = false;
}

bool
IsEntityPointerValid(CEntity *entity)
{
	if (entity == nil)
		return false;
	switch (entity->GetType()) {
	case ENTITY_TYPE_NOTHING: return false;
	case ENTITY_TYPE_BUILDING: return IsBuildingPointerValid((CBuilding *)entity);
	case ENTITY_TYPE_VEHICLE: return IsVehiclePointerValid((CVehicle *)entity);
	case ENTITY_TYPE_PED: return IsPedPointerValid((CPed *)entity);
	case ENTITY_TYPE_OBJECT: return IsObjectPointerValid((CObject *)entity);
	case ENTITY_TYPE_DUMMY: return IsDummyPointerValid((CDummy *)entity);
	case ENTITY_TYPE_6: return true;
	}
	return false;
}

void
CEntity::UpdateAnim()
{
	if (CSpecialFX::bSnapShotActive == true)
		return;
	if (m_rslObject && RslObjectGetType(m_rslObject) == RSL_ELEMENTGROUP &&
		RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject)) {
		if (m_type == ENTITY_TYPE_OBJECT)
			RslAnimBlendElementGroupUpdateAnimations(
				(RslElementGroup *)m_rslObject, CTimer::GetTimeStepNonClippedInSeconds(), true);
		else {
			if (bOffscreen == false)
				bOffscreen = !GetIsOnScreen();
			bool update = false;
			if (bOffscreen == false)
				update = true;
			RslAnimBlendElementGroupUpdateAnimations(
				(RslElementGroup *)m_rslObject, CTimer::GetTimeStepInSeconds(), update);
		}
	}
}
