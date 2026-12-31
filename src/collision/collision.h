// Collision models and CCollision
#pragma once
#include "matrix.h"
#include "linklist.h"
struct CColSurface {
	uint8 type, piece;
}; // copied as one 2-byte struct
struct CSphere {
	RslV3 center;
	float radius;
	void Set(float radius, const CVector &center);
} __attribute__((aligned(16)));
struct CColSphere : public CSphere {
	CColSurface surface;
	void Set(float radius, const CVector &center, uint8 surf, uint8 piece);
	bool IntersectRay(const CVector &from, const CVector &dir, CVector &entry, CVector &exit) const;
};
struct CBox {
	CVector min, max;
	const CVector &GetMin() const { return min; }
	const CVector &GetMax() const { return max; }
	void Set(const CVector &min, const CVector &max);
};
struct CColBox : public CBox {
	CColSurface surface;
	void Set(const CVector &min, const CVector &max, uint8 surf, uint8 piece);
	CColBox &operator=(const CColBox &other);
};
struct CColLine {
	CVector p0, p1;
	CColLine() {}
	CColLine(const CVector &p0, const CVector &p1);
};
struct CColPoint {
	CVector point;
	CVector unk_10;
	CVector normal;
	CColSurface surfaceA, surfaceB;
	float depth;
	const CVector &GetPoint() const { return point; }
	void SetPoint(const CVector &p) { point = p; }
	void SetSurfaceB(uint8 surf) { surfaceB.type = surf; }
	CVector &GetNormal() { return normal; }
	void SetNormal(const CVector &n) { normal = n; }
	uint8 GetSurfaceB() { return surfaceB.type; }
	uint8 GetPieceB() { return surfaceB.piece; }
	void SetSurfaceA(uint8 surf) { surfaceA.type = surf; }
	float GetDepth() { return unk_10.x; }
	CColPoint &operator=(const CColPoint &other);
};
struct CompressedVector {
	int16 x, y, z;
	CompressedVector() {}
	uint128 Unpack() const
	{
		uint128 q;
		UNPACK_3_INT16(q, this);
		return q;
	}
	void Get(CVector &v) const
	{
		v.x = x * (1.0f / 128);
		v.y = y * (1.0f / 128);
		v.z = z * (1.0f / 128);
	}
};
struct CColTriangle {
	uint16 a, b, c;
	uint8 surface;
	uint16 GetA() const { return a; }
	uint16 GetB() const { return b; }
	uint16 GetC() const { return c; }
}; // a, b, c: byte offsets into the vertex array; names of the methods ours (CCollision::ProcessColModels)
inline const CompressedVector &
GetVertex(const CompressedVector *verts, uint16 offset)
{
	return *(const CompressedVector *)((const uint8 *)verts + offset);
}
struct CColTrianglePlane {
	struct {
		int16 x, y, z;
	} normal;
	int16 dist;
	uint8 dir;
	uint128 Unpack() const
	{
		uint128 q;
		UNPACK_4_INT16(q, this);
		return q;
	}
	void GetNormal(CVector &n) const
	{
		n.x = normal.x * (1.0f / 4096);
		n.y = normal.y * (1.0f / 4096);
		n.z = normal.z * (1.0f / 4096);
	}
	float CalcPoint(const CVector &v, const CVector &n) const { return DotProduct(v, n) - dist * (1.0f / 128); }
	void Set(const CompressedVector *v, CColTriangle &tri);
};
struct CColDisk {
	CVector min, max;
	int16 firstTriangle, lastTriangle;
}; // name taken from SA's collision format. In fact a bounding box around a run of triangles (last one included), ok:
																			// used by CShadows::CastShadowEntityXY
struct VuTriangleData {
	uint128 v0, v1, v2, plane;
}; // 16-bit coordinates, one per word
struct VuTriangle : VuTriangleData {
	uint128 unk_40[2];
}; // the last 32 bytes are never touched, but all stack frames except that of TestSphereTriangle have them
struct CStoredCollPoly {
	CVector vert0, vert1, vert2;
	bool valid;
}; // no array: copied member by member in the original
class CColModel {
public:
	CSphere boundingSphere;
	CBox boundingBox;
	int16 numSpheres, numBoxes, numTriangles;
	int8 numLines;
	uint8 numDisks;
	uint8 level; // level: collision store slot
	CColSphere *spheres;
	CColLine *lines;
	CColBox *boxes;
	CColDisk *disks;
	CompressedVector *vertices;
	CColTriangle *triangles;
	CColTrianglePlane *trianglePlanes;
	float GetWidth() const { return boundingBox.max.x - boundingBox.min.x; }
	float GetLength() const { return boundingBox.max.y - boundingBox.min.y; }
	float GetHeight() const { return boundingBox.max.z - boundingBox.min.z; }
	CColModel();
	~CColModel();
	CColModel &operator=(const CColModel &other);
	CSphere &GetBoundSphere() { return boundingSphere; }
	CBox &GetBoundBox() { return boundingBox; }
	CColSphere &GetSphere(int32 i) { return spheres[i]; }
	CColTrianglePlane *GetTrianglePlanes() { return trianglePlanes; }
	void CalculateTrianglePlanes();
	void RemoveTrianglePlanes();
	void SetLinkPtr(CLink<CColModel *> *lptr);
	CLink<CColModel *> *GetLinkPtr();
	CLink<CColModel *> **GetLinkPos()
	{
		uintptr p = (uintptr)&trianglePlanes[numTriangles];
		p = (p + sizeof(void *) - 1) & ~(uintptr)(sizeof(void *) - 1);
		return (CLink<CColModel *> **)p;
	}
	void RemoveCollisionVolumes();
};
struct CCollision {
	static int32 ms_collisionInMemory; // 3d9e18
	static void Init();
	static CLinkList<CColModel *> ms_colModelCache;
	static void CalculateTrianglePlanes(CColModel *model);
	static void RemoveTrianglePlanes(CColModel *model);
	static bool TestLineOfSight(
		const CColLine &line, const CMatrix &matrix, CColModel &model, bool ignoreSeeThrough, bool ignoreShootThrough);
	static bool ProcessLineOfSight(const CColLine &line, const CMatrix &matrix, CColModel &model, CColPoint &point,
		float &mindist, bool ignoreSeeThrough, bool ignoreShootThrough);
	static bool ProcessVerticalLine(const CColLine &line, const CMatrix &matrix, CColModel &model, CColPoint &point,
		float &mindist, bool ignoreSeeThrough, bool ignoreShootThrough, CStoredCollPoly *poly);
	static bool IsStoredPolyStillValidVerticalLine(
		const CVector &pos, float z, CColPoint &point, CStoredCollPoly *poly);
	static bool ProcessSphereSphere(const CColSphere &s1, const CColSphere &s2, CColPoint &point, float &mindistsq);
	static bool ProcessSphereBox(const CColSphere &sph, const CColBox &box, CColPoint &point, float &mindistsq);
	static bool TestLineSphere(const CColLine &line, const CColSphere &sph);
	static bool ProcessLineSphere(const CColLine &line, const CColSphere &sphere, CColPoint &point, float &mindist);
	static float DistToLine(const CVector *l0, const CVector *l1, const CVector *point);
	static bool TestLineBox(const CColLine &line, const CBox &box);
	static bool ProcessLineBox(const CColLine &line, const CColBox &box, CColPoint &point, float &mindist);
	static bool TestSphereTriangle(const CColSphere &sphere, const CompressedVector *verts, const CColTriangle &tri,
		const CColTrianglePlane &plane); // 26fbd8, VU0 code
	static bool TestLineTriangle(
		const CColLine &line, const CompressedVector *verts, const CColTriangle &tri, const CColTrianglePlane &plane);
	static bool ProcessLineTriangle(const CColLine &line, const CompressedVector *verts, const CColTriangle &tri,
		const CColTrianglePlane &plane, CColPoint &point, float &mindist);
	static int32 ProcessColModels(const CMatrix &matrixA, CColModel &modelA, const CMatrix &matrixB, CColModel &modelB,
		CColPoint *spherepoints, CColPoint *linepoints, float *linedists);
};
extern CColModel nullCollision;
