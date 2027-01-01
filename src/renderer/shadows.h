// CShadows
#pragma once
#include "vector.h"
class CEntity;
class CPed;
class CVehicle;
class CPtrList;
struct CSphere;
struct sVertexLong {
	float u, v, x, y, z;
}; // 0x14 ok
enum { MAX_STOREDSHADOWS = 48, MAX_STATICSHADOWS = 48, MAX_PERMAMENTSHADOWS = 48 };
enum VEH_SHD_TYPE {
	VEH_SHD_TYPE_CAR,
	VEH_SHD_TYPE_BIKE,
	VEH_SHD_TYPE_HELI,
	VEH_SHD_TYPE_SEAPLANE,
	VEH_SHD_TYPE_RCPLANE
};
enum { SHADOWTYPE_NONE, SHADOWTYPE_DARK, SHADOWTYPE_ADDITIVE, SHADOWTYPE_INVCOLOR };
enum {
	SHADOWTEX_NONE,
	SHADOWTEX_CAR,
	SHADOWTEX_PED,
	SHADOWTEX_EXPLOSION,
	SHADOWTEX_HELI,
	SHADOWTEX_HEADLIGHTS,
	SHADOWTEX_BLOOD
};

struct CStoredShadow { // 0x40
	CVector m_vecPos; // 0x00
	CVector2D m_vecFront; // 0x10
	CVector2D m_vecSide; // 0x18
	float m_fZDistance; // 0x20
	float m_fScale;  // 0x24
	float unk_28;  // 0x28 last argument of FinishStoringShadowAndRender
	RslTexture *m_pTexture; // 0x2C
	int16 m_nIntensity; // 0x30
	uint8 m_ShadowType; // 0x32
	uint8 m_nRed, m_nGreen, m_nBlue; // 0x33
	uint8 bDrawOnWater : 1, bRendered : 1;
	uint32 bDrawOnBuildings : 1; // 0x36
	uint8 unk_37;
	CStoredShadow() {}
};
struct CPermanentShadow { // 0x40
	CVector m_vecPos; // 0x00
	CVector2D m_vecFront; // 0x10
	CVector2D m_vecSide; // 0x18
	float m_fZDistance; // 0x20
	float m_fScale;  // 0x24, never set
	uint32 m_nTimeCreated; // 0x28
	uint32 m_nLifeTime; // 0x2C
	RslTexture *m_pTexture; // 0x30
	int16 m_nIntensity; // 0x34
	uint8 m_nType;  // 0x36
	uint8 m_nRed, m_nGreen, m_nBlue; // 0x37
	CPermanentShadow() {}
};
struct CStaticShadow { // 0x80
	uintptr m_nId;  // 0x00 an address
	sVertexLong *m_pVertices; // 0x04 one triangle strip, new[]
	uint32 m_nNumVertices; // 0x08
	uint32 m_nTimeCreated; // 0x0C
	RslV4 m_BoundingSphere; // 0x10 passed as CSphere
	CVector m_vecBase; // 0x20 the vertices are relative to this point
	CVector m_vecPosn; // 0x30
	CVector2D m_vecFront; // 0x40
	CVector2D m_vecSide; // 0x48
	float m_fZDistance; // 0x50
	float m_fScale;  // 0x54
	RslTexture *m_pTexture; // 0x58
	int16 m_nIntensity; // 0x5C
	uint8 m_nType;  // 0x5E
	uint8 m_nRed, m_nGreen, m_nBlue; // 0x5F
	uint8 m_bJustCreated; // 0x62
	float unk_64;  // last argument of RenderShadow
	bool m_bRendered; // 0x68
	bool m_bTemp;  // 0x6C
	bool unk_70;  // last bool of RenderShadow
	CStaticShadow() {}
	void Free();
};

// The part that collects and draws the triangle strips; stands before CShadows in the game, in a file of its own
extern sVertexLong *gpFirstStoredVert, *gpNextStoredVert;
void StartStoringShadow(const CVector &base);
void StoreShadowVert(const CVector &texture, const CVector &pos);
void FinishStoringShadow(CStaticShadow *shadow);
void FinishStoringShadowAndRender(uint32 colour, float scale, bool unk1, float unk2);
void RenderShadow(CVector *base, sVertexLong *vertices, uint32 numVertices, uint32 colour, const CSphere &sphere,
	float scale, bool unk1, bool unk2, float unk3);
void SetShadowRenderStates();  // these four names are ours
void RestoreShadowRenderStates();
void SetShadowViewOffset(const CVector &offset); // empty
void PrepareStaticShadow(CVector *base, sVertexLong **vertices, uint32 numVertices); // empty

class CShadows {
public:
	enum { SHADOWTYPE_DARK = 1, SHADOWTYPE_ADDITIVE = 2, SHADOWTYPE_INVCOLOR = 3 };
	static CStoredShadow asShadowsStored[MAX_STOREDSHADOWS];
	static CStaticShadow aStaticShadows[MAX_STATICSHADOWS];
	static CPermanentShadow aPermanentShadows[MAX_PERMAMENTSHADOWS];
	static uint16 ShadowsStoredToBeRendered;

	static void Init();
	static void AddPermanentShadow(uint8 type, RslTexture *tex, CVector *pos, float frontX, float frontY, float sideX,
		float sideY, int16 intensity, uint8 r, uint8 g, uint8 b, float z, uint32 time, float scale);
	static bool StoreStaticShadow(uintptr id, uint8 type, RslTexture *tex, CVector *pos, float frontX, float frontY,
		float sideX, float sideY, int16 intensity, uint8 r, uint8 g, uint8 b, float z, float scale, float drawDist,
		bool temporary, float upDist, bool unk1 = false, float unk2 = 0.0f);
	static void StoreShadowToBeRendered(uint8 texture, CVector *pos, float frontX, float frontY, float sideX,
		float sideY, int16 intensity, uint8 r, uint8 g, uint8 b);
	static void StoreShadowToBeRendered(uint8 type, RslTexture *tex, CVector *pos, float frontX, float frontY,
		float sideX, float sideY, int16 intensity, uint8 r, uint8 g, uint8 b, float z, bool drawOnWater, float scale,
		bool drawOnBuildings = false, bool unk2 = false, float unk3 = 0.0f);
	static void StoreShadowForVehicle(CVehicle *vehicle, VEH_SHD_TYPE type);
	static void StoreCarLightShadow(CVehicle *vehicle, uintptr id, RslTexture *tex, CVector *pos, float frontX,
		float frontY, float sideX, float sideY, uint8 r, uint8 g, uint8 b, float maxViewAngle, bool unk1, float unk2,
		float scale);
	static void StoreShadowForPed(
		CPed *ped, float displacementX, float displacementY, float frontX, float frontY, float sideX, float sideY);
	static void StoreShadowForPedObject(
		CEntity *ped, float displacementX, float displacementY, float frontX, float frontY, float sideX, float sideY);
	static void StoreShadowForPole(
		CEntity *entity, float offsetX, float offsetY, float offsetZ, float poleHeight, float poleWidth, uintptr id);
	static void SetRenderModeForShadowType(uint8 type);
	static void RenderStoredShadows();
#ifdef LCS_LIBRW
	static uint32 CastBetween(
		const CStoredShadow &from, const CStoredShadow &to, float a, const sVertexLong **vertices);
#endif
	static void RenderStaticShadows();
	static void GeneratePolysForStaticShadow(int16 id);
	static void CastShadowSectorList(CPtrList &list, float startX, float startY, float endX, float endY, CVector *pos,
		float frontX, float frontY, float sideX, float sideY, float z);
	static void CastPlayerShadowSectorList(CPtrList &list, float startX, float startY, float endX, float endY,
		CVector *pos, float frontX, float frontY, float sideX, float sideY, float z);
	static void CastShadowEntityXY(CEntity *entity, float startX, float startY, float endX, float endY, CVector *pos,
		float frontX, float frontY, float sideX, float sideY, float z);
	static void UpdateStaticShadows();
	static void UpdatePermanentShadows();
	static void CalcPedShadowValues(CVector sunPos, float *frontX, float *frontY, float *sideX, float *sideY,
		float *displacementX, float *displacementY);
	static void RenderExtraPlayerShadows();
	static void TidyUpShadows();
	static void RenderIndicatorShadow(uintptr id, uint8 type, RslTexture *tex, CVector *pos, float frontX, float frontY,
		float sideX, float sideY, int16 intensity);
};
extern RslTexture *gpShadowCarTex, *gpShadowPedTex, *gpShadowHeliTex, *gpShadowBikeTex, *gpShadowBaronTex,
	*gpShadowExplosionTex, *gpShadowHeadLightsTex;
extern RslTexture *gpOutline1Tex, *gpOutline2Tex, *gpOutline3Tex, *gpBloodPoolTex, *gpReflectionTex, *gpWalkDontTex,
	*gpPostShadowTex;
