// Products of vectors and matrices (0x2D7F40)
#include "matrix.h"

CVector
CrossProduct(const CVector &a, const CVector &b) // 0x2D7F40
{
	CVector r;
	r.x = a.y * b.z - a.z * b.y;
	r.y = -a.x * b.z + a.z * b.x;
	r.z = a.x * b.y - a.y * b.x;
	return r;
}

CVector
Multiply3x3(const CMatrix &m, const CVector &v) // 0x2D7FB0
{
	CVector r;
	r.x = m.rx * v.x + m.fx * v.y + m.ux * v.z;
	r.y = m.ry * v.x + m.fy * v.y + m.uy * v.z;
	r.z = m.rz * v.x + m.fz * v.y + m.uz * v.z;
	return r;
}

CVector
Multiply3x3(const CVector &v, const CMatrix &m) // 0x2D8050
{
	CVector r;
	r.x = m.rx * v.x + m.ry * v.y + m.rz * v.z;
	r.y = m.fx * v.x + m.fy * v.y + m.fz * v.z;
	r.z = m.ux * v.x + m.uy * v.y + m.uz * v.z;
	return r;
}

CVector
operator*(const CMatrix &m, const CVector &v) // 0x2D80F0
{
	CVector r;
	r.x = m.rx * v.x + m.fx * v.y + m.ux * v.z + m.px;
	r.y = m.ry * v.x + m.fy * v.y + m.uy * v.z + m.py;
	r.z = m.rz * v.x + m.fz * v.y + m.uz * v.z + m.pz;
	return r;
}
