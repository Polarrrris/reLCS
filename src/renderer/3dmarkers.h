// C3dMarkers
#pragma once
#include "matrix.h"
#include "rgba.h"
static const uint8 SphereMarkerColour[4] = { 255, 255, 128,
	255 }; // name ours; every file that uses it has its own copy (0x3CF7C8, 0x3D5870, 0x3D7900)
#define SPHERE_MARKER_A 228
#define SPHERE_MARKER_PULSE_PERIOD 2048
#define NUM3DMARKERS 32
enum {
	MARKERTYPE_0,
	MARKERTYPE_ARROW,
	MARKERTYPE_ARROW2 /* name ours */,
	MARKERTYPE_3,
	MARKERTYPE_4,
	MARKERTYPE_CYLINDER,
	MARKERTYPE_INVALID = 257
};
class C3dMarker {
public: // size 0x90 ok
	CMatrix m_Matrix; // 0x00
	RslElement *m_pElement; // 0x50
	RslMaterial *m_pMaterial; // 0x54
	uint16 m_nType; // 0x58
	bool4 m_bIsUsed; // 0x5C
	bool4 m_bFindZOnNextPlacement; // 0x60
	uintptr m_nIdentifier; // 0x64
	RslRGBA m_Color; // 0x68
	uint16 m_nPulsePeriod; // 0x6C
	int16 m_nRotateRate; // 0x6E
	uint32 m_nStartTime; // 0x70
	float m_fPulseFraction; // 0x74
	float m_fStdSize; // 0x78
	float m_fSize; // 0x7C
	float m_fBrightness; // 0x80
	float m_fCameraRange; // 0x84
	float m_fSizeZ; // 0x88, name ours: scale of the z axis, otherwise m_fSize
	bool4 m_bFadeOut; // 0x8C, name ours: stays without being placed again and fades away
	bool AddMarker(uintptr identifier, uint16 type, float size, uint8 r, uint8 g, uint8 b, uint8 a, uint16 pulsePeriod,
		float pulseFraction, int16 rotateRate);
	void DeleteMarkerObject();
	void Render();
};
class C3dMarkers {
public:
	static C3dMarker m_aMarkerArray[NUM3DMARKERS];
	static int32 NumActiveMarkers;
	static RslElementGroup **m_pRslElementGroupArray;
	static void Init(void *data);
	static void Shutdown();
	static void Render();
	static C3dMarker *PlaceMarker(uintptr id, uint16 type, CVector pos, float size, uint8 r, uint8 g, uint8 b, uint8 a,
		uint16 pulsePeriod, float pulseFraction, int16 rotateRate, const CVector *target, float sizeZ, uint8 movePos,
		uint8 fadeOut); // names of the last four ours
	static C3dMarker *PlaceMarkerSet(uintptr id, uint16 type, CVector &pos, float size, uint8 r, uint8 g, uint8 b,
		uint8 a, uint16 pulsePeriod, float pulseFraction, int16 rotateRate);
	static C3dMarker *CopyMarker(uintptr id, uintptr newId, uint8 movePos, uint8 fadeOut);
};
