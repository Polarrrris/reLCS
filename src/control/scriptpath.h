// CScriptPath: objects that the script moves along a path (Vice City has this in Fluff)
#pragma once
#include "types.h"
#include "vector.h"
class CObject;
enum { SCRIPT_PATH_DISABLED = 0, SCRIPT_PATH_INITIALIZED, SCRIPT_PATH_ACTIVE };
struct CPlaneNode {
	float x, y, z;
	float t;
	bool4 bOnGround;
}; // size 0x14 ok
class CScriptPath {
public: // size 0x34 ok
	int32 m_numNodes; // 0x00
	CPlaneNode *m_pNode; // 0x04
	float m_fTotalLength; // 0x08
	float m_fSpeed; // 0x0C
	float m_fPosition; // 0x10
	float m_fObjectLength; // 0x14
	int32 m_state; // 0x18
	CObject *m_pObjects[6]; // 0x1C
	void Clear();
	void InitialiseOne(int32 numNodes, float length);
	void SetObjectToControl(CObject *pObj);
	void Update();
	void FindCoorsFromDistanceOnPath(float t, float *pX, float *pY, float *pZ);
};
class CScriptPaths {
public:
	static CScriptPath aArray[3]; // 64a008
	static void Init();
	static void Update();
};
