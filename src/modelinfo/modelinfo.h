// Model info classes. Offsets in comments; "ok" = proven by matching code.
#pragma once
#include "entity.h"
#include "collision.h"
#include "texlist.h"
#include "visibility.h"
enum ModelInfoType {
	MITYPE_NA,
	MITYPE_SIMPLE,
	MITYPE_MLO,
	MITYPE_TIME,
	MITYPE_WEAPON,
	MITYPE_CLUMP,
	MITYPE_VEHICLE,
	MITYPE_PED,
	MITYPE_XTRACOMPS
};
class C2dEffect;
class CKeyGen {
public:
	static uint32 GetUppercaseKey(const char *str);
};
#include "animation.h"
class CBaseModelInfo {
public:
	CBaseModelInfo *m_nextUsed[2]; // 0x00: list of the models that a display list uses, one for each of the two lists
									// (FrameReferences.cpp); nil: not used
	uint32 m_nameKey; // 0x08 ok, CKeyGen::GetUppercaseKey of the name
	void *m_chunk;  // 0x0C ok, resource chunk the model came from
	uint8 m_type;  // 0x10 ok
	uint8 m_num2dEffects; // 0x11 ok
	int32 GetNum2dEffects() { return m_num2dEffects; }
	inline C2dEffect *Get2dEffect(int32 n); // effect2d.h
	uint8 m_bOwnsColModel; // 0x12 ok (sizeof(bool) is 4 in this compiler)
	CColModel *m_colModel; // 0x14 ok
	int16 m_2dEffectsID; // 0x18 ok
	int16 m_objectId; // 0x1A ok
	int16 GetObjectID() const { return m_objectId; }
	bool HasObjectData() const { return m_objectId != -1; } // name ours
	int16 m_refCount; // 0x1C ok
	int16 m_texlistSlot; // 0x1E ok
	// 0x20: vtable

	CBaseModelInfo(ModelInfoType type);
	virtual ~CBaseModelInfo() {}   // vtable 0x08
	virtual void Shutdown();   // 0x10
	virtual void DeleteRslObject() = 0;  // 0x18
	virtual RslObject *CreateInstance() = 0; // 0x20
	virtual RslObject *CreateInstance(RslMatrix *matrix) = 0; // 0x28
	virtual RslObject *GetRslObject() = 0;  // 0x30
	virtual void SetAnimFile(const char *file) {} // 0x38
	virtual void ConvertAnimFileIndex() {}  // 0x40
	virtual int GetAnimFileIndex() { return -1; } // 0x48
	virtual void LoadModel(void *atomics, const void *chunk) = 0; // 0x50
	virtual void DeleteChunk();   // 0x58, name ours

	uint8 GetModelType() const { return m_type; }
	bool IsSimple() const { return m_type == MITYPE_SIMPLE || m_type == MITYPE_TIME || m_type == MITYPE_WEAPON; }
	int32 GetNumRefs() const { return m_refCount; }
	int32 GetTexListSlot() const { return m_texlistSlot; } // name ours
	bool IsBuilding() const { return m_type == MITYPE_SIMPLE || m_type == MITYPE_TIME; }
	CColModel *GetColModel() { return m_colModel; }
	void SetColModel(CColModel *col, bool owns = false)
	{
		m_colModel = col;
		m_bOwnsColModel = owns;
	}
	void DeleteCollisionModel();
	void SetTexList(const char *name);
	void ClearTexList();
	int GetNumTexListRefs();
	void AddTexListRef();
	void AddTexListRefGu();
	void RemoveTexListRef();
	void RemoveTexListRefGu();
	void AddRef();
	void RemoveRef();
	void SetModelName(const char *name);
	bool IsVehicle() const { return m_type == MITYPE_VEHICLE; }
};

class CSimpleModelInfo : public CBaseModelInfo {
public:
	RslElement **m_elements; // 0x24 ok, array inside the chunk
	float m_lodDistances[3]; // 0x28 ok
	uint8 m_numElements;  // 0x34 ok
	uint8 m_alpha;   // 0x35
	uint16 m_flags;   // 0x36 ok, plain 16-bit word (lhu + andi), not a bitfield. Order as in Vice City
	enum {
		FLAG_FIRST_DAMAGED = 3, // 0: no damage model, 1: 1 and 2 are damage models, 2: 2 is the damage model
		FLAG_WET_ROAD_REFLECTION = 4,
		FLAG_IS_DAMAGED = 8, // ok
		FLAG_NO_FADE = 0x20, // ok, Renderer.cpp
		FLAG_DRAW_LAST = 0x40, // ok, Renderer.cpp
		FLAG_NO_ZWRITE = 0x400, // ok, VisibilityPlugins.cpp
		FLAG_IS_CODE_GLASS = 0x2000, // ok
		FLAG_IS_ARTIST_GLASS = 0x4000 // ok
	};

	uint32 IsCodeGlass() const { return m_flags & FLAG_IS_CODE_GLASS; }
	uint32 IsArtistGlass() const { return m_flags & FLAG_IS_ARTIST_GLASS; }
	CSimpleModelInfo(ModelInfoType type = MITYPE_SIMPLE) : CBaseModelInfo(type) {}
	virtual void DeleteRslObject();
	virtual RslObject *CreateInstance();
	virtual RslObject *CreateInstance(RslMatrix *matrix);
	virtual RslObject *GetRslObject();
	virtual void LoadModel(void *atomics, const void *chunk);
	RslElement *GetElementFromDistance(float dist);
	float GetLargestLodDistance();
	RslElement *GetLastElement(float dist);
};

enum eCarPositions { CAR_POS_HEADLIGHTS, CAR_POS_TAILLIGHTS, CAR_POS_FRONTSEAT, CAR_POS_BACKSEAT, CAR_POS_EXHAUST };
enum { BOAT_POS_FRONTSEAT = 0 };
class CTimeModelInfo : public CSimpleModelInfo {
public: // size 0x48
	int32 unk_38;
	int32 m_timeOn;  // 0x3C ok
	int32 m_timeOff; // 0x40 ok
	int32 m_otherTimeModelID; // 0x44 ok
	CTimeModelInfo() : CSimpleModelInfo(MITYPE_TIME) { m_otherTimeModelID = -1; }
	int32 GetTimeOn() const { return m_timeOn; }
	int32 GetTimeOff() const { return m_timeOff; }
	int32 GetOtherTimeModel() const { return m_otherTimeModelID; }
};

class CWeaponModelInfo : public CSimpleModelInfo {
public: // size 0x40
	int32 m_weaponId; // 0x38, name ours: GetWeaponInfo returns it
	union {
		int32 m_animFileIndex;
		char *m_animFileName;
	}; // 0x3C ok, name until ConvertAnimFileIndex

	CWeaponModelInfo() : CSimpleModelInfo(MITYPE_WEAPON) { m_animFileIndex = -1; }
	int32 GetWeaponInfo(); // 333868
	virtual void SetAnimFile(const char *file);
	virtual void ConvertAnimFileIndex();
	virtual int GetAnimFileIndex() { return m_animFileIndex; } // 0x3339D0
};

struct RslObjectIdAssociation {
	int32 id;
	RslNode *node;
}; // as in Vice City
struct RslObjectNameIdAssocation {
	const char *name;
	int32 treeId;
	uint32 flags;
}; // size 0xC ok
class CElementGroupModelInfo : public CBaseModelInfo {
public: // size 0x2C
	RslElementGroup *m_group; // 0x24 ok
	union {
		int32 m_animFileIndex;
		char *m_animFileName;
	}; // 0x28 ok, name until ConvertAnimFileIndex

	CElementGroupModelInfo(ModelInfoType type = MITYPE_CLUMP) : CBaseModelInfo(type) { m_animFileIndex = -1; }
	virtual void DeleteRslObject();
	virtual RslObject *CreateInstance();
	virtual RslObject *CreateInstance(RslMatrix *matrix);
	virtual RslObject *GetRslObject();
	virtual void SetAnimFile(const char *file);
	virtual void ConvertAnimFileIndex();
	virtual int GetAnimFileIndex();
	virtual void LoadModel(void *group, const void *chunk);
#ifdef LCS_LIBRW
	void SetGroup(RslElementGroup *group,
		const void *chunk); // the rest of LoadModel, when the group has been made from the chunk
#endif
	static RslNode *GetNodeFromId(RslElementGroup *group, int32 id);
	static RslNode *FillNodeArrayCB(RslNode *node, void *data);
	static void FillNodeArray(RslElementGroup *group, RslNode **nodes);
};

class CVehicleModelInfo : public CElementGroupModelInfo {
public: // size 0x190
	CVehicleModelInfo();
	uint8 m_lastColour1, m_lastColour2; // 0x2C ok, colours of the last car (AvoidSameVehicleColour)
	char m_gameName[10]; // 0x2E ok (CCurrentVehicle::Display)
	int32 m_vehicleType; // 0x38 ok
	float m_wheelScale; // 0x3C ok
	union {
		int16 m_wheelId, m_planeLodId;
	}; // 0x40 ok (CPlane::ProcessControl)
	int16 m_handlingId; // 0x42 ok
	int8 m_numDoors; // 0x44 ok
	int8 m_vehicleClass; // 0x45, -1: not used for traffic
	void SetWheel(int16 id, float scale)
	{
		m_wheelId = id;
		m_wheelScale = scale;
	} // name ours
	struct Info {
		uint8 unk_0[4];
		RslRGBA vehicleColourTable[256];
		int8 m_compsUsed[2];
		int8 m_compsToUse[2];
	}; // one allocation in LCS instead of single statics
	static Info *mspInfo;
	static int32 GetMaximumNumberOfPassengersFromNumberOfDoors(int32 id);
	static void SetComponentsToUse(int8 comp1, int8 comp2)
	{
		mspInfo->m_compsToUse[0] = comp1;
		mspInfo->m_compsToUse[1] = comp2;
	}
	int8 m_levels;  // 0x46, name ours: bit for each island on which the vehicle is used
	int8 m_numComps; // 0x47 ok
	int16 m_frequency; // 0x48
	uint8 unk_4A[6];
	CVector m_positions[5]; // 0x50 ok (CPed::SetPedPositionInCar: front seat at 0x70, in a boat 0x50; back seat 0x80)
	uint32 m_compRules; // 0xA0 ok
	float m_bikeSteerAngle; // 0xA4 ok, degrees
	enum { NUM_FIRST_MATERIALS = 25, NUM_SECOND_MATERIALS = 25, NUM_VEHICLE_COLOURS = 8, NUM_VEHICLE_POSITIONS = 5 };
	RslMaterial *m_materials1[NUM_FIRST_MATERIALS]; // 0xA8 ok, end of the list: nil
	RslMaterial *m_materials2[NUM_SECOND_MATERIALS]; // 0x10C ok
	uint8 m_colours1[NUM_VEHICLE_COLOURS]; // 0x170 ok
	uint8 m_colours2[NUM_VEHICLE_COLOURS]; // 0x178 ok
	uint8 m_numColours; // 0x180 ok
	uint8 m_lastColorVariation; // 0x181 ok
	uint8 m_currentColour1, m_currentColour2; // 0x182 ok
	float unk_184;  // 0x184, 0.3
	RslElement **m_comps; // 0x188 ok
	union {
		int32 m_vehAnimFileIndex;
		char *m_vehAnimFileName;
	}; // 0x18C ok, name until ConvertAnimFileIndex; m_animFileIndex of the base stays -1
	static RslObjectNameIdAssocation *ms_vehicleDescs[];

	virtual void DeleteRslObject();
	virtual RslObject *CreateInstance();
	virtual RslObject *CreateInstance(RslMatrix *matrix); // 0x2B7BA0
	virtual void SetAnimFile(const char *file);
	virtual void ConvertAnimFileIndex();
	virtual int GetAnimFileIndex();
	virtual void LoadModel(void *group, const void *chunk);
	void RemoveWheels();
	int32 ChooseComponent();
	int32 ChooseSecondComponent();
	static RslElement *HideDamagedElementCB(RslElement *element, void *data);
	static RslMaterial *HasAlphaMaterialCB(RslMaterial *material, void *data);
	static RslElement *SetElementRendererCB(RslElement *element, void *data);
	static RslElement *SetElementRendererCB_RealHeli(RslElement *element, void *data);
	static RslElement *SetElementRendererCB_BigVehicle(RslElement *element, void *data);
	static RslElement *SetElementRendererCB_Boat(RslElement *element, void *data);
	static RslElement *SetElementRendererCB_Boat_Far(RslElement *element, void *data);
	static RslElement *SetElementRendererCB_Heli(RslElement *element, void *data);
	static RslElement *SetElementRendererCB_Train(RslElement *element, void *data); // 0x2B8930
	static RslElement *SetElementRendererCB_Ferry(RslElement *element, void *data); // 0x2B8A10, name ours
	CVector &GetFrontSeatPosn()
	{
		if (m_vehicleType == VEHICLE_TYPE_BOAT)
			return m_positions[BOAT_POS_FRONTSEAT];
		return m_positions[CAR_POS_FRONTSEAT];
	}
	void SetElementRenderCallbacks();
	void ChooseVehicleColour(uint8 &col1, uint8 &col2);
	void AvoidSameVehicleColour(uint8 *col1, uint8 *col2);
	void SetVehicleColour(uint8 col1, uint8 col2);
	void GetWheelPosn(int32 n, CVector &pos);
	static RslElement *HideAllComponentsElementCB(RslElement *element, void *data);
	static RslObject *SetElementFlagCB(RslObject *object, void *data);
	static RslObject *ClearElementFlagCB(RslObject *object, void *data);
	int32 GetVehicleType() const { return m_vehicleType; }
};

struct ColNodeInfo {
	const char *name;
	int32 pedNode;
	uint8 pieceType;
	float x, z;
	float radius;
}; // size 0x18 ok
class CPedModelInfo : public CElementGroupModelInfo {
public: // from the ped code
	CPedModelInfo() : CElementGroupModelInfo(MITYPE_PED) { m_hitColModel = nil; }
	virtual ~CPedModelInfo() { delete m_hitColModel; } // 0x1D0960
	int32 m_animGroup; // 0x2C ok
	int32 m_pedType; // 0x30
	int32 m_pedStatType; // 0x34 ok
	uint32 m_carsCanDrive; // 0x38
	CColModel *m_hitColModel; // 0x3C ok
	int8 radio1, radio2; // 0x40 ok
	enum { NUM_PED_COL_NODES = 10 };
	static ColNodeInfo m_pColNodeInfos[NUM_PED_COL_NODES];
	virtual void DeleteRslObject();
	virtual void LoadModel(void *data, const void *chunk);
	bool CreateHitColModelSkinned(RslElementGroup *group);
	CColModel *AnimatePedColModelSkinned(RslElementGroup *group);
	CColModel *AnimatePedColModelSkinnedWorld(RslElementGroup *group);
};

class CModelInfo {
public:
	static CBaseModelInfo **ms_modelInfoPtrs;
	static int32 ms_numModelInfos; // name ours
	static C2dEffect *ms_2dEffects; // name ours
	static int32 GetNumModelInfos() { return ms_numModelInfos; } // name ours (GetModelFromName)
	static CBaseModelInfo *GetModelInfo(int id) { return id < ms_numModelInfos ? ms_modelInfoPtrs[id] : nil; }
	static CColModel *GetColModel(int id) { return ms_modelInfoPtrs[id]->GetColModel(); }
	static CBaseModelInfo *GetModelInfo(const char *name, int *id);
	static CBaseModelInfo *GetModelInfoFromHashKey(uint32 key, int *id);
	static void Load2dEffects(uint32 num, C2dEffect *effects);
	static bool IsBoatModel(int32 id);
	static bool IsCarModel(int32 id);
	static bool IsBikeModel(int32 id);
	static void Load(uint32 num, CBaseModelInfo **ptrs);
};

inline CColModel *
CEntity::GetColModel()
{
	return CModelInfo::GetColModel(m_modelIndex);
}
inline void
CEntity::GetBoundCentre(CVector &out)
{
	out = *this * GetColModel()->boundingSphere.center;
}
inline CVector
CEntity::GetBoundCentre()
{
	return *this * GetColModel()->boundingSphere.center;
}
inline float
CEntity::GetBoundRadius()
{
	return GetColModel()->boundingSphere.radius;
}
