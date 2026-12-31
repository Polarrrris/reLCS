#include "collision.h"
enum { DIR_X_POS, DIR_X_NEG, DIR_Y_POS, DIR_Y_NEG, DIR_Z_POS, DIR_Z_NEG };
CVector CrossProduct(const CVector &a, const CVector &b);

void
CColTrianglePlane::Set(const CompressedVector *v, CColTriangle &tri)
{
	CVector norm;
	bool degenerate = false;
	CVector va, vb, vc;
	GetVertex(v, tri.a).Get(va);
	GetVertex(v, tri.b).Get(vb);
	GetVertex(v, tri.c).Get(vc);
	CVector v1 = vc - va;
	CVector v2 = vb - va;
	if (v1.x == 0.0f && v2.x == 0.0f && ((v1.y == 0.0f && v2.y == 0.0f) || (v1.z == 0.0f && v2.z == 0.0f))) {
		degenerate = true;
		norm.x = 0.0f;
		norm.y = -1.0f;
		norm.z = 0.0f;
	} else {
		norm = CrossProduct(v1, v2);
		norm.Normalise();
	}
	normal.x = (int16)(norm.x * 4096.0f + 0.5f);
	normal.y = (int16)(norm.y * 4096.0f + 0.5f);
	normal.z = (int16)(norm.z * 4096.0f + 0.5f);
	float d = degenerate ? -1000.0f : DotProduct(norm, va);
	dist = (int16)(d * 128.0f + 0.5f);
	// largest component and its sign
	if (Abs(norm.x) > Abs(norm.y) && Abs(norm.x) > Abs(norm.z)) {
		if (norm.x > 0.0f)
			dir = DIR_X_POS;
		else
			dir = DIR_X_NEG;
	} else if (Abs(norm.y) > Abs(norm.z)) {
		if (norm.y > 0.0f)
			dir = DIR_Y_POS;
		else
			dir = DIR_Y_NEG;
	} else {
		if (norm.z > 0.0f)
			dir = DIR_Z_POS;
		else
			dir = DIR_Z_NEG;
	}
}
