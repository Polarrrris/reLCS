// CObject: things that are not vehicles or pedestrians but have physics (Object.o, 0x21F9B8)
#include "object.h"
#include "pools.h"
#include "radar.h"
#include "particle.h"
#include "general.h"
#include "objectdata.h"
#include "modelindices.h"
#include "modelinfo.h"
#include "world.h"
#include "buoyancy.h"
#include "dmaudio.h"
#include "waterlevel.h"
#include "timecycle.h"
#include "timer.h"
#include "stats.h"
#include "specialfx.h"
#include "game.h"
#include "main.h"
#include "rgba.h"

#define BEACHBALL_MAX_SCORE 250
#define BEACHBALL_SPEED_PROPORTION 0.4f // speed of the ball compared to the player when it is hit

uint16 CObject::nNoTempObjects = 0;
static int16 nBodyCastHealth = 1000; // not used any more
float CObject::fDistToNearestTree = 999999.9f;

CObject::CObject()
{
	m_type = ENTITY_TYPE_OBJECT;
	m_fUprootLimit = 0.0f;
	m_nCollisionDamageEffect = 0;
	m_nSpecialCollisionResponseCases = COLLRESPONSE_NONE;
	m_bCameraToAvoidThisObject = false;
	ObjectCreatedBy = UNKNOWN_OBJECT;
	m_nEndOfLifeTime = 0;
	m_nRefModelIndex = -1;
	bUseVehicleColours = false;
	m_colour2 = 0;
	m_colour1 = m_colour2;
	m_nBonusValue = 0;
	m_nCostValue = 0;
	bIsPickup = false;
	bPickupObjWithMessage = false;
	bOutOfStock = false;
	bGlassCracked = false;
	bGlassBroken = false;
	bHasBeenDamaged = false;
	m_nRefModelIndex = -1;
	bUseVehicleColours = false;
	bIsStreetLight = false;
	m_pCurSurface = nil;
	m_pCollidingEntity = nil;
	m_attachedTo = nil;
	m_nBeachballBounces = 0;
	bIsStreetLight = false;
	m_area = AREA_EVERYWHERE;
}

CObject::CObject(int32 mi, bool createRsl)
{
	if (createRsl)
		SetModelIndex(mi);
	else
		SetModelIndexNoCreate(mi);
	Init();
}

CObject::CObject(CDummyObject *dummy)
{
	SetModelIndexNoCreate(dummy->GetModelIndex());
	if (dummy->m_rslObject)
		AttachToRslObject(dummy->m_rslObject);
	else
		GetMatrix() = dummy->GetMatrix();
	m_objectMatrix = dummy->GetMatrix();
	dummy->DetachFromRslObject();
	Init();
	m_level = dummy->m_level;
	m_area = dummy->m_area;
}

CObject::~CObject()
{
	if (GetModelIndex() == gpModelIndices->MI_MAGNET) {
		DebugPrintf("****************************\n");
		DebugPrintf("DESTROYED CRANE MAGNET!!!\n");
		DebugPrintf("DESTROYED CRANE MAGNET!!!\n");
		DebugPrintf("DESTROYED CRANE MAGNET!!!\n");
		DebugPrintf("DESTROYED CRANE MAGNET!!!\n");
		DebugPrintf("DESTROYED CRANE MAGNET!!!\n");
		DebugPrintf("****************************\n");
	}
	CRadar::ClearBlipForEntity(BLIP_OBJECT, CPools::GetObjectPool()->GetIndex(this));
	if (m_nRefModelIndex != -1)
		CModelInfo::GetModelInfo(m_nRefModelIndex)->RemoveRef();
	if (ObjectCreatedBy == TEMP_OBJECT && nNoTempObjects != 0)
		nNoTempObjects--;
}

void *
CObject::operator new(size_t size)
{
	return CPools::GetObjectPool()->New();
}
void *
CObject::operator new(size_t size, int32 handle)
{
	return CPools::GetObjectPool()->New(handle);
}
void
CObject::operator delete(void *p)
{
	CPools::GetObjectPool()->Delete((CObject *)p);
}

// like IsLightObject, but tested directly
#define IS_LIGHT_OBJECT(id) \
	((id) == gpModelIndices->MI_TRAFFICLIGHTS_MIAMI || (id) == gpModelIndices->MI_MLAMPPOST || \
		(id) == gpModelIndices->MI_SINGLESTREETLIGHTS1 || (id) == gpModelIndices->MI_SINGLESTREETLIGHTS2 || \
		(id) == gpModelIndices->MI_SINGLESTREETLIGHTS3 || (id) == gpModelIndices->MI_DOUBLESTREETLIGHTS || \
		(id) == gpModelIndices->MI_TRAFFICLIGHTS_TWOVERTICAL || (id) == gpModelIndices->MI_TRAFFICLIGHTS || \
		(id) == gpModelIndices->MI_FENCE || (id) == gpModelIndices->MI_FENCE2)

void
CObject::Init()
{
	CColPoint point;
	CEntity *entity;
	m_type = ENTITY_TYPE_OBJECT;
	CObjectData::SetObjectData(GetModelIndex(), *this);
	ObjectCreatedBy = GAME_OBJECT;
	SetIsStatic(true);
	bIsPickup = false;
	bPickupObjWithMessage = false;
	bOutOfStock = false;
	bGlassCracked = false;
	bGlassBroken = false;
	bHasBeenDamaged = false;
	bUseVehicleColours = false;
	m_nRefModelIndex = -1;
	m_nEndOfLifeTime = 0;
	m_colour2 = 0;
	m_colour1 = m_colour2;
	m_nBonusValue = 0;
	bIsWeapon = false;
	m_nCostValue = 0;
	m_pCollidingEntity = nil;
	m_attachedTo = nil;
	const CVector &pos = GetPosition();
	if (CWorld::ProcessVerticalLine(pos, pos.z - 10.0f, point, entity, true, false, false, false, false, false, nil))
		m_pCurSurface = entity;
	else
		m_pCurSurface = nil;

	if (GetModelIndex() == gpModelIndices->MI_BUOY)
		bTouchingWater = true;
	if (CModelInfo::GetModelInfo(GetModelIndex())->GetModelType() == MITYPE_WEAPON)
		bIsWeapon = true;
	int16 mi = GetModelIndex();
	if (IS_LIGHT_OBJECT(mi))
		bIsStreetLight = true;
	else
		bIsStreetLight = false;
	m_area = AREA_EVERYWHERE;
}

bool
CObject::CanBeDeleted()
{
	switch (ObjectCreatedBy) {
	case GAME_OBJECT: return true;
	case MISSION_OBJECT: return false;
	case TEMP_OBJECT: return true;
	case CUTSCENE_OBJECT: return false;
	case CONTROLLED_SUB_OBJECT: return false;
	case UNKNOWN_OBJECT:
	default: return true;
	}
}

void
CObject::ProcessControl()
{
	if (m_attachedTo)
		return;
	CVector point, impulse;
	if (m_nCollisionDamageEffect)
		ObjectDamage(m_fDamageImpulse, nil);
	CPhysical::ProcessControl();
	if (mod_Buoyancy.ProcessBuoyancy(this, m_fBuoyancy, &point, &impulse)) {
		bIsInWater = true;
		bIsStatic = false;
		ApplyMoveForce(impulse);
		ApplyTurnForce(impulse, point);
		float damp = Pow(0.97f, CTimer::GetTimeStep());
		m_vecMoveSpeed *= damp;
		m_vecTurnSpeed *= damp;
	}
	if (IsExplosiveThingModel(GetModelIndex()) && bHasBeenDamaged && bIsVisible != 0 &&
		(CGeneral::GetRandomNumber() & 0x1F) == 10) {
		bExplosionProof = true;
		bIsVisible = false;
		bUsesCollision = false;
		m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		bAffectedByGravity = false;
	}
	if (GetModelIndex() == gpModelIndices->MI_RCBOMB) {
		float turnForce = m_fTurnMass * -0.05f;
		ApplyTurnForce(m_vecMoveSpeed * turnForce, -GetForward());
		float damp = Pow(1.0f - m_vecMoveSpeed.MagnitudeSqr() / 5.0f, CTimer::GetTimeStep());
		m_vecMoveSpeed *= damp;
	}
	if (GetModelIndex() == gpModelIndices->MI_BEACHBALL) {
		float speed = Sqrt(SQR(m_vecMoveSpeed.x) + SQR(m_vecMoveSpeed.y));
		float damp = Pow(0.95f, CTimer::GetTimeStep());
		m_vecMoveSpeed.x *= damp;
		m_vecMoveSpeed.y *= damp;
		m_vecMoveSpeed.z += speed - Sqrt(SQR(m_vecMoveSpeed.x) + SQR(m_vecMoveSpeed.y));
		if (FindPlayerVehicle() == nil) {
			float distX = FindPlayerCoors().x - GetPosition().x;
			float distY = FindPlayerCoors().y - GetPosition().y;
			float distZ = FindPlayerCoors().z - GetPosition().z;
			if (distZ > 0.0f && distZ < 1.5f && Sqrt(SQR(distX) + SQR(distY)) < 1.0f) {
				CVector playerSpeed = FindPlayerSpeed();
				if (speed < 0.05f && playerSpeed.Magnitude() > 0.1f) {
					playerSpeed.z = 0.0f;
					playerSpeed.Normalise();
					playerSpeed.z = 0.3f;
					m_vecMoveSpeed = CVector(playerSpeed.x * BEACHBALL_SPEED_PROPORTION,
						playerSpeed.y * BEACHBALL_SPEED_PROPORTION, playerSpeed.z * BEACHBALL_SPEED_PROPORTION);
					PlayOneShotScriptObject(SCRIPT_SOUND_HIT_BALL, GetPosition());
					m_vecTurnSpeed += CVector(((CGeneral::GetRandomNumber() & 0xF) - 7) * 0.1f,
						((CGeneral::GetRandomNumber() & 0xF) - 7) * 0.1f, 0.0f);
					if (m_nBeachballBounces != 0)
						m_nBeachballBounces++;
					if (m_nBeachballBounces != 0) {
						sprintf(gString, "%d", m_nBeachballBounces);
						CMoneyMessages::RegisterOne(GetPosition(), gString, 255, 50, 0, 0.6f, 0.5f);
						CStats::RegisterHighestScore(3, m_nBeachballBounces);
					}
				}
			}
			if (Sqrt(SQR(distX) + SQR(distY)) < 0.9f && distZ < -0.6f && distZ > -1.05f && m_vecMoveSpeed.z < 0.0f) {
				m_vecMoveSpeed.z = Max(0.2f, m_vecMoveSpeed.z + 0.3f);
				m_vecMoveSpeed.x += ((CGeneral::GetRandomNumber() & 7) - 3) * 0.01f;
				m_vecMoveSpeed.y += ((CGeneral::GetRandomNumber() & 7) - 3) * 0.01f;
				PlayOneShotScriptObject(SCRIPT_SOUND_HIT_BALL, GetPosition());
				m_vecTurnSpeed += CVector(((CGeneral::GetRandomNumber() & 0xF) - 7) * 0.1f,
					((CGeneral::GetRandomNumber() & 0xF) - 7) * 0.1f, 0.0f);
				m_nBeachballBounces++;
				int32 bounces = m_nBeachballBounces;
				int32 score;
				if (bounces >= BEACHBALL_MAX_SCORE)
					score = BEACHBALL_MAX_SCORE;
				else
					score = bounces;
				m_nBeachballBounces = score;
				sprintf(gString, "%d", m_nBeachballBounces);
				CMoneyMessages::RegisterOne(GetPosition(), gString, 255, 50, 0, 0.6f, 0.5f);
				CStats::RegisterHighestScore(3, m_nBeachballBounces);
			}
		}
	}
	if (bIsBIGBuilding != 0)
		SetIsInSafePosition(true);
}

// written out: the original tests and copies here, it does not use min.s and max.s
#define CLAMP_COLOUR(v) \
	if ((v) < 0.0f) \
		(v) = 0.0f; \
	else if ((v) > 255.0f) \
	(v) = 255.0f

void
CObject::Render()
{
	if (bDoNotRender != 0)
		return;

	if (m_nRefModelIndex != -1 && ObjectCreatedBy == TEMP_OBJECT && bUseVehicleColours) {
		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_nRefModelIndex);
		mi->SetVehicleColour(m_colour1, m_colour2);
	}

	float red = (pTimeCycle->m_fCurrentAmbientRed_Obj + pTimeCycle->m_fCurrentDirectionalRed * 0.8f) * 165.75f;
	float green = (pTimeCycle->m_fCurrentAmbientGreen_Obj + pTimeCycle->m_fCurrentDirectionalGreen * 0.8f) * 165.75f;
	float blue = (pTimeCycle->m_fCurrentAmbientBlue_Obj + pTimeCycle->m_fCurrentDirectionalBlue * 0.8f) * 165.75f;
	CLAMP_COLOUR(red);
	CLAMP_COLOUR(green);
	CLAMP_COLOUR(blue);
	float alpha = CGeneral::GetRandomNumberInRange(196, 225);
	RslRGBA colour = { red, green, blue, alpha };

	if (GetModelIndex() == gpModelIndices->MI_YT_MAIN_BODY) {
		float speed = m_vecMoveSpeed.Magnitude();
		if (speed > 0.0f) {
			float length = GetColModel()->boundingBox.max.y * 0.85f;
			float size = speed * 1.2f;
			CVector dir, pos;
			dir = m_vecMoveSpeed;
			dir += 0.3f * GetRight();
			dir += -0.5f * GetForward();
			dir.z += m_vecMoveSpeed.Magnitude() * 0.05f;
			pos = GetPosition() + 2.25f * GetRight() + length * GetForward();
			float level;
			CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &level, true);
			pos.z = level + 0.75f;
			CParticle::AddParticle(PARTICLE_BOAT_SPLASH, pos, dir, nil, size, colour,
				CGeneral::GetRandomNumberInRange(0.0f, 0.4f), CGeneral::GetRandomNumberInRange(0.0f, 45.0f), 0, 0);

			size = 0.9f;
			length = GetColModel()->boundingBox.min.y;
			dir = m_vecMoveSpeed + -0.5f * GetForward();
			dir.z += m_vecMoveSpeed.Magnitude() * 0.05f;
			pos = GetPosition() + 4.5f * GetRight() + length * GetForward();
			CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &level, true);
			pos.z = level + 0.55f;
			CParticle::AddParticle(PARTICLE_BOAT_SPLASH, pos, dir, nil, 0.9f, colour,
				CGeneral::GetRandomNumberInRange(0.0f, 0.4f), CGeneral::GetRandomNumberInRange(0.0f, 45.0f), 0, 0);

			pos = GetPosition() + 2.25f * GetRight() + 1.1f * (length * GetForward());
			CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &level, true);
			pos.z = level + 0.55f;
			CParticle::AddParticle(PARTICLE_BOAT_SPLASH, pos, dir, nil, 0.9f, colour,
				CGeneral::GetRandomNumberInRange(0.0f, 0.4f), CGeneral::GetRandomNumberInRange(0.0f, 45.0f), 0, 0);

			pos = GetPosition() + -0.05f * GetRight() + 1.1f * (length * GetForward());
			CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &level, true);
			pos.z = level + 0.55f;
			CParticle::AddParticle(PARTICLE_BOAT_SPLASH, pos, dir, nil, 0.9f, colour,
				CGeneral::GetRandomNumberInRange(0.0f, 0.4f), CGeneral::GetRandomNumberInRange(0.0f, 45.0f), 0, 0);
		}
	}

	if (GetModelIndex() == gpModelIndices->MI_YT_MAIN_BODY2) {
		float speed = m_vecMoveSpeed.Magnitude();
		if (speed > 0.0f) {
			float length = GetColModel()->boundingBox.max.y * 0.85f;
			float size = speed * 1.2f;
			CVector dir, pos;
			dir = m_vecMoveSpeed;
			dir -= 0.3f * GetRight();
			dir += -0.5f * GetForward();
			dir.z += m_vecMoveSpeed.Magnitude() * 0.05f;
			pos = GetPosition() - 2.25f * GetRight() + length * GetForward();
			float level;
			CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &level, true);
			pos.z = level + 0.75f;
			CParticle::AddParticle(PARTICLE_BOAT_SPLASH, pos, dir, nil, size, colour,
				CGeneral::GetRandomNumberInRange(0.0f, 0.4f), CGeneral::GetRandomNumberInRange(0.0f, 45.0f), 0, 0);

			size = 0.9f;
			length = GetColModel()->boundingBox.min.y;
			dir = m_vecMoveSpeed + -0.5f * GetForward();
			dir.z += m_vecMoveSpeed.Magnitude() * 0.05f;
			pos = GetPosition() - 4.5f * GetRight() + length * GetForward();
			CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &level, true);
			pos.z = level + 0.55f;
			CParticle::AddParticle(PARTICLE_BOAT_SPLASH, pos, dir, nil, 0.9f, colour,
				CGeneral::GetRandomNumberInRange(0.0f, 0.4f), CGeneral::GetRandomNumberInRange(0.0f, 45.0f), 0, 0);

			pos = GetPosition() - 2.25f * GetRight() + 1.1f * (length * GetForward());
			CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &level, true);
			pos.z = level + 0.55f;
			CParticle::AddParticle(PARTICLE_BOAT_SPLASH, pos, dir, nil, 0.9f, colour,
				CGeneral::GetRandomNumberInRange(0.0f, 0.4f), CGeneral::GetRandomNumberInRange(0.0f, 45.0f), 0, 0);
		}
	}

	CEntity::Render();
}

CEntity *
CObject::AttachObjectToEntity(CEntity *entity, CVector offset)
{
	if (entity == nil)
		return nil;
	m_attachedTo = entity;
	entity->RegisterReference(&m_attachedTo);
	m_vecAttachOffset = offset;
	m_pCollidingEntity = entity;
	if (bIsStatic != 0) {
		bIsStatic = false;
		AddToMovingList();
	}
	PositionAttachedObject();
	return entity;
}

void
CObject::DettachObjectFromEntity()
{
	m_attachedTo = nil;
	m_pCollidingEntity = nil;
}

void
CObject::PositionAttachedObject()
{
	if (m_attachedTo) {
		CMatrix matrix, unused; //! GUESS: unused: inferred from the size of the frame
		matrix = m_attachedTo->GetMatrix();
		CVector pos = Multiply3x3(matrix, m_vecAttachOffset) + m_attachedTo->GetPosition();
		matrix.px = pos.x;
		matrix.py = pos.y;
		matrix.pz = pos.z;
		CWorld::Remove(this);
		GetMatrix() = matrix;
		CWorld::Add(this);
		if (m_attachedTo->IsVehicle() || m_attachedTo->IsObject()) {
			m_vecMoveSpeed = ((CPhysical *)m_attachedTo)->m_vecMoveSpeed;
			m_vecTurnSpeed = ((CPhysical *)m_attachedTo)->m_vecTurnSpeed;
		}
	}
}

// Like CGeneral::GetRandomNumberInRange, but the limits are not folded into constants here: references
PC_ONLY(__attribute__((noipa))) static inline float RandomNumberInRange(const float &low, const float &high)
{
	return low + (high - low) * base::RandomReal();
}

void
CObject::ObjectDamage(float amount, CColPoint *colpoint)
{
	static uint8 nFrameGen = 0;
	if (m_nCollisionDamageEffect && GetUsesCollision()) {
		if (amount * m_fCollisionDamageMultiplier > 150.0f) {
			switch (m_nCollisionDamageEffect) {
			case DAMAGE_EFFECT_NONE: break;

			case DAMAGE_EFFECT_CHANGE_MODEL: bRenderDamaged = true; break;

			case DAMAGE_EFFECT_SMASH_COMPLETELY:
				bIsVisible = false;
				bUsesCollision = false;
				if (!GetIsStatic())
					RemoveFromMovingList();
				bIsStatic = true;
				SetExplosionProof(true);
				SetMoveSpeed(0.0f, 0.0f, 0.0f);
				SetTurnSpeed(0.0f, 0.0f, 0.0f);
				break;

			case DAMAGE_EFFECT_CHANGE_THEN_SMASH:
				if (bRenderDamaged != 0) {
					bIsVisible = false;
					bUsesCollision = false;
					if (!GetIsStatic())
						RemoveFromMovingList();
					bIsStatic = true;
					SetExplosionProof(true);
					SetMoveSpeed(0.0f, 0.0f, 0.0f);
					SetTurnSpeed(0.0f, 0.0f, 0.0f);
				} else {
					bRenderDamaged = true;
				}
				break;

			case DAMAGE_EFFECT_SMASH_AND_DAMAGE_TRAFFICLIGHTS:
				if (bRenderDamaged == 0) {
					bIsVisible = false;
					bUsesCollision = false;
					if (!GetIsStatic())
						RemoveFromMovingList();
					bIsStatic = true;
					SetExplosionProof(true);
					bRenderDamaged = true;
					CVector dir;
					CVector min = 0.85f * GetColModel()->boundingBox.min;
					CVector max = 0.85f * GetColModel()->boundingBox.max;
					min.z = max.z;
					min = GetMatrix() * min;
					max = (GetMatrix() * max - min) * 0.02f;
					const RslRGBA debris = { 200, 200, 200, 255 };
					for (int32 i = 0; i < 50; i++) {
						dir.x = RandomNumberInRange(-0.35f, 0.35f);
						dir.y = RandomNumberInRange(-0.35f, 0.35f);
						dir.z = RandomNumberInRange(0.1f, 0.25f);
						int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
						int32 frame = ++nFrameGen & 3;
						float size = RandomNumberInRange(0.02f, 0.2f);
						float factor = RandomNumberInRange(0.6f, 1.2f);
						RslRGBA colour = debris;
						colour.r *= factor;
						colour.g *= factor;
						CParticle::AddParticle(PARTICLE_CAR_DEBRIS, min + max * (float)i, dir, nil, size, colour,
							rotationSpeed, 0, frame, 0);
					}

					const uint16 models[4] = { gpModelIndices->MI_TRAFFICLIGHTS_PART[0],
						gpModelIndices->MI_TRAFFICLIGHTS_PART[1], gpModelIndices->MI_TRAFFICLIGHTS_PART[2],
						gpModelIndices->MI_TRAFFICLIGHTS_PART[3] };
					CVector offsets[4] = { CVector(2.956997f, 0.28499985f, 0.341f),
						CVector(2.855999f, 0.9819999f, -0.361f), CVector(-3.7000008f, -0.2550001f, 2.868f),
						CVector(-3.7000008f, 0.605f, 2.868f) };
					for (int32 i = 0; i < 4; i++) {
						CObject *object = new CObject(models[i], true);
						if (object) {
							object->GetMatrix() = GetMatrix();
							CVector pos = GetMatrix() * offsets[i];
							object->GetPosition() = pos;
							object->ObjectCreatedBy = TEMP_OBJECT;
							object->bIsStatic = false;
							object->bIsPickup = false;
							object->bUseVehicleColours = false;
							object->bIsStreetLight = true;
							object->m_fMass = 100.0f;
							object->m_fTurnMass = 100.0f;
							float airResistance = 0.97f, elasticity = 0.01f, buoyancy = GRAVITY * 100.0f / 0.75f;
							object->m_fAirResistance = airResistance;
							object->m_fElasticity = elasticity;
							object->m_fBuoyancy = buoyancy;
							nNoTempObjects++;
							object->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 20000;
							if (colpoint) {
								CVector force = amount * (0.02f * colpoint->GetNormal());
								object->ApplyMoveForce(force);
								CVector dist = colpoint->point - GetPosition();
								object->ApplyTurnForce(force, dist);
							}
							CWorld::Add(object);
						}
					}
					PlayOneShotScriptObject(SCRIPT_SOUND_METAL_COLLISION, min);
				}
				break;

			case DAMAGE_EFFECT_SMASH_CARDBOARD_COMPLETELY:
			case DAMAGE_EFFECT_SMASH_YELLOW_TARGET_COMPLETELY: {
				bIsVisible = false;
				bUsesCollision = false;
				if (!GetIsStatic())
					RemoveFromMovingList();
				bIsStatic = true;
				SetExplosionProof(true);
				m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
				m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
				CVector pos = GetPosition();
				const RslRGBA cardboard = { 96, 48, 0, 255 };
				const RslRGBA yellow = { 255, 252, 0, 255 };
				float force = 0.0002f * amount;
				for (int32 i = 0; i < 25; i++) {
					CVector dir;
					dir.x = RandomNumberInRange(-0.35f, 0.35f);
					dir.y = RandomNumberInRange(-0.35f, 0.35f);
					dir.z = force + RandomNumberInRange(0.1f, 0.25f);
					int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
					int32 frame = ++nFrameGen & 3;
					float size = RandomNumberInRange(0.02f, 0.2f);
					RslRGBA colour = cardboard;
					switch (m_nCollisionDamageEffect) {
					case DAMAGE_EFFECT_SMASH_CARDBOARD_COMPLETELY: {
						float factor = RandomNumberInRange(0.01f, 1.0f);
						colour = cardboard;
						colour.r *= factor;
						colour.g *= factor;
						break;
					}
					case DAMAGE_EFFECT_SMASH_YELLOW_TARGET_COMPLETELY: colour = yellow; break;
					}
					CParticle::AddParticle(
						PARTICLE_CAR_DEBRIS, pos, dir, nil, size, colour, rotationSpeed, 0, frame, 0);
				}
				PlayOneShotScriptObject(SCRIPT_SOUND_BOX_DESTROYED_2, pos);
				break;
			}

			case DAMAGE_EFFECT_SMASH_WOODENBOX_COMPLETELY: {
				bIsVisible = false;
				bUsesCollision = false;
				if (!GetIsStatic())
					RemoveFromMovingList();
				bIsStatic = true;
				SetExplosionProof(true);
				SetMoveSpeed(0.0f, 0.0f, 0.0f);
				SetTurnSpeed(0.0f, 0.0f, 0.0f);
				CVector pos = GetPosition();
				const RslRGBA wood = { 128, 128, 128, 255 };
				float force = 0.0002f * amount;
				for (int32 i = 0; i < 45; i++) {
					CVector dir;
					dir.x = RandomNumberInRange(-0.35f, 0.35f);
					dir.y = RandomNumberInRange(-0.35f, 0.35f);
					dir.z = force + RandomNumberInRange(0.1f, 0.25f);
					int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
					int32 frame = ++nFrameGen & 3;
					float size = RandomNumberInRange(0.02f, 0.2f);
					float factor = RandomNumberInRange(0.5f, 1.0f);
					RslRGBA colour = wood;
					colour.r *= factor;
					colour.g *= factor;
					colour.b *= factor;
					CParticle::AddParticle(
						PARTICLE_CAR_DEBRIS, pos, dir, nil, size, colour, rotationSpeed, 0, frame, 0);
				}
				PlayOneShotScriptObject(SCRIPT_SOUND_BOX_DESTROYED_1, pos);
				break;
			}

			case DAMAGE_EFFECT_SMASH_TRAFFICCONE_COMPLETELY:
			case DAMAGE_EFFECT_BURST_BEACHBALL: {
				bIsVisible = false;
				bUsesCollision = false;
				if (!GetIsStatic())
					RemoveFromMovingList();
				bIsStatic = true;
				SetExplosionProof(true);
				SetMoveSpeed(0.0f, 0.0f, 0.0f);
				SetTurnSpeed(0.0f, 0.0f, 0.0f);
				RslRGBA colours[2] = { { 200, 0, 0, 255 }, { 200, 200, 200, 255 } };
				CVector pos = GetPosition();
				float force = 0.0002f * amount;
				for (int32 i = 0; i < 10; i++) {
					CVector dir;
					dir.x = RandomNumberInRange(-0.35f, 0.35f);
					dir.y = RandomNumberInRange(-0.35f, 0.35f);
					dir.z = force + RandomNumberInRange(0.1f, 0.25f);
					int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
					int32 frame = ++nFrameGen & 3;
					float size = RandomNumberInRange(0.02f, 0.2f);
					const RslRGBA &colour = nFrameGen & 1 ? colours[0] : colours[1];
					CParticle::AddParticle(
						PARTICLE_CAR_DEBRIS, pos, dir, nil, size, colour, rotationSpeed, 0, frame, 0);
				}
				if (m_nCollisionDamageEffect == DAMAGE_EFFECT_BURST_BEACHBALL)
					PlayOneShotScriptObject(SCRIPT_SOUND_HIT_BALL, pos);
				else
					PlayOneShotScriptObject(SCRIPT_SOUND_TIRE_COLLISION, pos);
				break;
			}

			case DAMAGE_EFFECT_SMASH_BARPOST_COMPLETELY: {
				bIsVisible = false;
				bUsesCollision = false;
				if (!GetIsStatic())
					RemoveFromMovingList();
				bIsStatic = true;
				SetExplosionProof(true);
				SetMoveSpeed(0.0f, 0.0f, 0.0f);
				SetTurnSpeed(0.0f, 0.0f, 0.0f);
				RslRGBA colours[2] = { { 200, 0, 0, 255 }, { 200, 200, 200, 255 } };
				CVector pos = GetPosition();
				float force = 0.0002f * amount;
				for (int32 i = 0; i < 32; i++) {
					CVector dir;
					dir.x = RandomNumberInRange(-0.35f, 0.35f);
					dir.y = RandomNumberInRange(-0.35f, 0.35f);
					dir.z = force + RandomNumberInRange(0.1f, 0.25f);
					int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
					int32 frame = ++nFrameGen & 3;
					float size = RandomNumberInRange(0.02f, 0.2f);
					const RslRGBA &colour = nFrameGen & 1 ? colours[0] : colours[1];
					CParticle::AddParticle(
						PARTICLE_CAR_DEBRIS, pos, dir, nil, size, colour, rotationSpeed, 0, frame, 0);
				}
				PlayOneShotScriptObject(SCRIPT_SOUND_METAL_COLLISION, pos);
				break;
			}

			case DAMAGE_EFFECT_SMASH_VEGPALM: {
				bIsVisible = false;
				bUsesCollision = false;
				if (!GetIsStatic())
					RemoveFromMovingList();
				bIsStatic = true;
				SetExplosionProof(true);
				m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
				m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
				RslRGBA colours[2] = { { 57, 77, 41, 255 }, { 148, 125, 115, 255 } };
				CVector pos = GetPosition();
				float radius = GetColModel()->boundingSphere.radius;
				float force = 0.0002f * amount;
				for (int32 i = 0; i < 32; i++) {
					CVector dir;
					dir.x = RandomNumberInRange(-0.25f, 0.25f);
					dir.y = RandomNumberInRange(-0.25f, 0.25f);
					dir.z = force + RandomNumberInRange(0.05f, 0.15f);
					CVector particlePos = pos;
					particlePos.z += RandomNumberInRange(0.0f, 1.0f) * radius;
					int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
					int32 frame = ++nFrameGen & 3;
					float size = RandomNumberInRange(0.02f, 0.2f);
					CParticle::AddParticle(PARTICLE_CAR_DEBRIS, particlePos, dir, nil, size,
						nFrameGen & 1 ? colours[0] : colours[1], rotationSpeed, 0, frame, 0);
					if (i % 7 == 0) {
						RslRGBA colour = { 0, 0, 0, 0 };
						CParticle::AddParticle(
							PARTICLE_DEBRIS, particlePos, dir, nil, 0.3f, colour, rotationSpeed, 0, 0, 0);
					}
				}
				PlayOneShotScriptObject(SCRIPT_SOUND_BOX_DESTROYED_2, pos);
				break;
			}

			case DAMAGE_EFFECT_SMASH_NEWSTANDNEW1:
			case DAMAGE_EFFECT_SMASH_NEWSTANDNEW2:
			case DAMAGE_EFFECT_SMASH_NEWSTANDNEW3:
			case DAMAGE_EFFECT_SMASH_NEWSTANDNEW4:
			case DAMAGE_EFFECT_SMASH_NEWSTANDNEW5: {
				bIsVisible = false;
				bUsesCollision = false;
				if (!GetIsStatic())
					RemoveFromMovingList();
				bIsStatic = true;
				SetExplosionProof(true);
				m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
				m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
				RslRGBA colours[2] = { { 0, 0, 0, 255 }, { 0, 0, 0, 255 } };
				switch (m_nCollisionDamageEffect) {
				case DAMAGE_EFFECT_SMASH_NEWSTANDNEW1: colours[0] = colours[1] = CRGBA(192, 62, 12, 255); break;
				case DAMAGE_EFFECT_SMASH_NEWSTANDNEW2: colours[0] = colours[1] = CRGBA(163, 54, 33, 255); break;
				case DAMAGE_EFFECT_SMASH_NEWSTANDNEW3: colours[0] = colours[1] = CRGBA(18, 49, 36, 255); break;
				case DAMAGE_EFFECT_SMASH_NEWSTANDNEW4:
					colours[0] = CRGBA(192, 200, 190, 255);
					colours[1] = CRGBA(16, 87, 133, 255);
					break;
				case DAMAGE_EFFECT_SMASH_NEWSTANDNEW5: colours[0] = colours[1] = CRGBA(208, 148, 27, 255); break;
				}
				CVector pos = GetPosition();
				float force = 0.0002f * amount;
				for (int32 i = 0; i < 16; i++) {
					CVector dir;
					dir.x = RandomNumberInRange(-0.35f, 0.35f);
					dir.y = RandomNumberInRange(-0.35f, 0.35f);
					dir.z = force + RandomNumberInRange(0.1f, 0.25f);
					int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
					int32 frame = ++nFrameGen & 3;
					float size = RandomNumberInRange(0.02f, 0.2f);
					const RslRGBA &colour = nFrameGen & 1 ? colours[0] : colours[1];
					CParticle::AddParticle(
						PARTICLE_CAR_DEBRIS, pos, dir, nil, size, colour, rotationSpeed, 0, frame, 0);
					if (i % 7 == 0) {
						RslRGBA colours2[4] = { { 160, 96, 96, 255 }, { 96, 160, 96, 255 }, { 96, 96, 160, 255 },
							{ 160, 160, 160, 255 } };
						CParticle::AddParticle(PARTICLE_DEBRIS, pos, dir * 0.5f, nil, 0.1f, colours2[nFrameGen & 3],
							rotationSpeed, 0, 1, 0);
					}
				}
				PlayOneShotScriptObject(SCRIPT_SOUND_METAL_COLLISION, pos);
				break;
			}

			case DAMAGE_EFFECT_SMASH_BLACKBAG:
			case DAMAGE_EFFECT_SMASH_BEACHLOUNGE_WOOD:
			case DAMAGE_EFFECT_SMASH_BEACHLOUNGE_TOWEL: {
				bIsVisible = false;
				bUsesCollision = false;
				if (!GetIsStatic())
					RemoveFromMovingList();
				bIsStatic = true;
				SetExplosionProof(true);
				m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
				m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
				RslRGBA colours[2] = { { 0, 0, 0, 255 }, { 0, 0, 0, 255 } };
				switch (m_nCollisionDamageEffect) {
				case DAMAGE_EFFECT_SMASH_BLACKBAG: colours[0] = colours[1] = CRGBA(0, 0, 0, 255); break;
				case DAMAGE_EFFECT_SMASH_BEACHLOUNGE_WOOD:
					colours[0] = CRGBA(143, 138, 140, 255);
					colours[1] = CRGBA(115, 117, 123, 255);
					break;
				case DAMAGE_EFFECT_SMASH_BEACHLOUNGE_TOWEL:
					colours[0] = CRGBA(82, 146, 74, 255);
					colours[1] = CRGBA(206, 207, 206, 255);
					break;
				}
				CVector pos = GetPosition();
				float force = 0.0002f * amount;
				for (int32 i = 0; i < 16; i++) {
					CVector dir;
					dir.x = RandomNumberInRange(-0.35f, 0.35f);
					dir.y = RandomNumberInRange(-0.35f, 0.35f);
					dir.z = force + RandomNumberInRange(0.1f, 0.25f);
					int32 rotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
					int32 frame = ++nFrameGen & 3;
					float size = RandomNumberInRange(0.02f, 0.2f);
					const RslRGBA &colour = nFrameGen & 1 ? colours[0] : colours[1];
					CParticle::AddParticle(
						PARTICLE_CAR_DEBRIS, pos, dir, nil, size, colour, rotationSpeed, 0, frame, 0);
				}
				switch (m_nCollisionDamageEffect) {
				case DAMAGE_EFFECT_SMASH_BLACKBAG: PlayOneShotScriptObject(SCRIPT_SOUND_BOX_DESTROYED_2, pos); break;
				case DAMAGE_EFFECT_SMASH_BEACHLOUNGE_WOOD:
					PlayOneShotScriptObject(SCRIPT_SOUND_METAL_COLLISION, pos);
					break;
				}
				break;
			}
			}
		}
	}
}

void
CObject::RefModelInfo(int32 modelId)
{
	m_nRefModelIndex = modelId;
	CModelInfo::GetModelInfo(modelId)->AddRef();
}

void
CObject::Teleport(CVector pos)
{
	CWorld::Remove(this);
	SetPosition(pos);
	UpdateRW();
	UpdateRslNode();
	CWorld::Add(this);
}

void
CObject::DeleteAllTempObjects()
{
	CObjectPool *pool = CPools::GetObjectPool();
	int32 size = pool->GetSize();
	for (int32 i = 0; i < size; i++) {
		CObject *object = pool->GetSlot(i);
		if (object && object->ObjectCreatedBy == TEMP_OBJECT) {
			CWorld::Remove(object);
			delete object;
		}
	}
}

void
CObject::DeleteAllMissionObjects()
{
	CObjectPool *pool = CPools::GetObjectPool();
	int32 size = pool->GetSize();
	for (int32 i = 0; i < size; i++) {
		CObject *object = pool->GetSlot(i);
		if (object && object->ObjectCreatedBy == MISSION_OBJECT) {
			CWorld::Remove(object);
			delete object;
		}
	}
}

void
CObject::DeleteAllTempObjectsInArea(CVector point, float radius)
{
	CObjectPool *pool = CPools::GetObjectPool();
	int32 size = pool->GetSize();
	for (int32 i = 0; i < size; i++) {
		CObject *object = pool->GetSlot(i);
		if (object && object->ObjectCreatedBy == TEMP_OBJECT &&
			SQR(point.x - object->GetPosition().x) + SQR(point.y - object->GetPosition().y) +
					SQR(point.z - object->GetPosition().z) <
				SQR(radius)) {
			CWorld::Remove(object);
			delete object;
		}
	}
}

bool
IsObjectPointerValid(CObject *object)
{
	if (!IsObjectPointerValid_NotInWorld(object))
		return false;
	if (object->bIsBIGBuilding == 0)
		return object->m_entryInfoList.first != nil;
	return true;
}

bool
IsObjectPointerValid_NotInWorld(CObject *object)
{
	if (object == nil)
		return false;
	int32 index = CPools::GetObjectPool()->GetJustIndex_NoFreeAssert(object);
	return index >= 0 && index <= CPools::GetObjectPool()->GetSize();
}
