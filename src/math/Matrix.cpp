#include "matrix.h"
CMatrix::CMatrix(const CMatrix &m)
{
	m_attachment = nil;
	m_hasRslMatrix = false;
	*this = m;
}

void
CMatrix::Scale(float scale)
{
	float *m = &f[0][0];
	for(int i = 0; i < 12; i += 4){
		m[i] *= scale;
		m[i + 1] *= scale;
		m[i + 2] *= scale;
	}
}

void
CMatrix::Scale(float sx, float sy, float sz)
{
	float *m = &f[0][0];
	for(int i = 0; i < 12; i += 4){
		m[i] *= sx;
		m[i + 1] *= sy;
		m[i + 2] *= sz;
	}
}

CMatrix &
CMatrix::operator*=(const CMatrix &rhs)
{
	return *this = *this * rhs;
}

void
CMatrix::Translate(float x, float y, float z)
{
	px += x;
	py += y;
	pz += z;
}

bool
CMatrix::operator==(const CMatrix &rhs) const
{
	if(rx != rhs.rx || ry != rhs.ry || rz != rhs.rz ||
	   fx != rhs.fx || fy != rhs.fy || fz != rhs.fz ||
	   ux != rhs.ux || uy != rhs.uy || uz != rhs.uz ||
	   px != rhs.px || py != rhs.py || pz != rhs.pz)
		return false;
	return true;
}

CMatrix &
CMatrix::operator=(const CMatrix &rhs)
{
	*(RslMatrix*)this = *(const RslMatrix*)&rhs;
	if(m_attachment)
		UpdateRW();
	return *this;
}

void
CMatrix::SetUnity()
{
	rx = 1.0f;
	ry = 0.0f;
	rz = 0.0f;
	fx = 0.0f;
	fy = 1.0f;
	fz = 0.0f;
	ux = 0.0f;
	uy = 0.0f;
	uz = 1.0f;
	px = 0.0f;
	py = 0.0f;
	pz = 0.0f;
}

void
CMatrix::ResetOrientation()
{
	rx = 1.0f;
	ry = 0.0f;
	rz = 0.0f;
	fx = 0.0f;
	fy = 1.0f;
	fz = 0.0f;
	ux = 0.0f;
	uy = 0.0f;
	uz = 1.0f;
}

void
CMatrix::SetScale(float s)
{
	rx = s;
	ry = 0.0f;
	rz = 0.0f;

	fx = 0.0f;
	fy = s;
	fz = 0.0f;

	ux = 0.0f;
	uy = 0.0f;
	uz = s;

	px = 0.0f;
	py = 0.0f;
	pz = 0.0f;
}

void
CMatrix::SetTranslate(float x, float y, float z)
{
	rx = 1.0f;
	ry = 0.0f;
	rz = 0.0f;

	fx = 0.0f;
	fy = 1.0f;
	fz = 0.0f;

	ux = 0.0f;
	uy = 0.0f;
	uz = 1.0f;

	px = x;
	py = y;
	pz = z;
}

void
CMatrix::SetRotateXOnly(float angle)
{
	float c = Cos(angle);
	float s = Sin(angle);

	rx = 1.0f;
	ry = 0.0f;
	rz = 0.0f;

	fx = 0.0f;
	fy = c;
	fz = s;

	ux = 0.0f;
	uy = -s;
	uz = c;
}

void
CMatrix::SetRotateYOnly(float angle)
{
	float c = Cos(angle);
	float s = Sin(angle);

	rx = c;
	ry = 0.0f;
	rz = -s;

	fx = 0.0f;
	fy = 1.0f;
	fz = 0.0f;

	ux = s;
	uy = 0.0f;
	uz = c;
}

void
CMatrix::SetRotateZOnly(float angle)
{
	float c = Cos(angle);
	float s = Sin(angle);

	rx = c;
	ry = s;
	rz = 0.0f;

	fx = -s;
	fy = c;
	fz = 0.0f;

	ux = 0.0f;
	uy = 0.0f;
	uz = 1.0f;
}

void
CMatrix::SetRotateX(float angle)
{
	px = 0.0f;
	py = 0.0f;
	pz = 0.0f;
	SetRotateXOnly(angle);
}

void
CMatrix::SetRotateY(float angle)
{
	px = 0.0f;
	py = 0.0f;
	pz = 0.0f;
	SetRotateYOnly(angle);
}

void
CMatrix::SetRotateZ(float angle)
{
	px = 0.0f;
	py = 0.0f;
	pz = 0.0f;
	SetRotateZOnly(angle);
}

void
CMatrix::SetRotate(float xAngle, float yAngle, float zAngle)
{
	float cX = Cos(xAngle);
	float sX = Sin(xAngle);
	float cY = Cos(yAngle);
	float sY = Sin(yAngle);
	float cZ = Cos(zAngle);
	float sZ = Sin(zAngle);

	rx = cZ * cY - (sZ * sX) * sY;
	ry = sZ * cY + (cZ * sX) * sY;
	rz = -cX * sY;

	fx = -sZ * cX;
	fy = cZ * cX;
	fz = sX;

	ux = cZ * sY + (sZ * sX) * cY;
	uy = sZ * sY - (cZ * sX) * cY;
	uz = cX * cY;

	px = 0.0f;
	py = 0.0f;
	pz = 0.0f;
}

void
CMatrix::RotateX(float x)
{
	float c = Cos(x);
	float s = Sin(x);
	float r[4][2];

	r[0][0] = c * ry - s * rz;
	r[0][1] = s * ry + c * rz;
	r[1][0] = c * fy - s * fz;
	r[1][1] = s * fy + c * fz;
	r[2][0] = c * uy - s * uz;
	r[2][1] = s * uy + c * uz;
	r[3][0] = c * py - s * pz;
	r[3][1] = s * py + c * pz;

	ry = r[0][0];
	rz = r[0][1];
	fy = r[1][0];
	fz = r[1][1];
	uy = r[2][0];
	uz = r[2][1];
	py = r[3][0];
	pz = r[3][1];
}

void
CMatrix::RotateY(float y)
{
	float c = Cos(y);
	float s = Sin(y);
	float r[4][2];

	r[0][0] = c * rx + s * rz;
	r[0][1] = -s * rx + c * rz;
	r[1][0] = c * fx + s * fz;
	r[1][1] = -s * fx + c * fz;
	r[2][0] = c * ux + s * uz;
	r[2][1] = -s * ux + c * uz;
	r[3][0] = c * px + s * pz;
	r[3][1] = -s * px + c * pz;

	rx = r[0][0];
	rz = r[0][1];
	fx = r[1][0];
	fz = r[1][1];
	ux = r[2][0];
	uz = r[2][1];
	px = r[3][0];
	pz = r[3][1];
}

void
CMatrix::RotateZ(float z)
{
	float c = Cos(z);
	float s = Sin(z);
	float r[4][2];

	r[0][0] = c * rx - s * ry;
	r[0][1] = s * rx + c * ry;
	r[1][0] = c * fx - s * fy;
	r[1][1] = s * fx + c * fy;
	r[2][0] = c * ux - s * uy;
	r[2][1] = s * ux + c * uy;
	r[3][0] = c * px - s * py;
	r[3][1] = s * px + c * py;

	rx = r[0][0];
	ry = r[0][1];
	fx = r[1][0];
	fy = r[1][1];
	ux = r[2][0];
	uy = r[2][1];
	px = r[3][0];
	py = r[3][1];
}

void
CMatrix::Rotate(float x, float y, float z)
{
	float cX = Cos(x);
	float sX = Sin(x);
	float cY = Cos(y);
	float sY = Sin(y);
	float cZ = Cos(z);
	float sZ = Sin(z);
	float m[3][3];
	float r[4][3];

	m[0][0] = cZ * cY - (sZ * sX) * sY;
	m[0][1] = sZ * cY + (cZ * sX) * sY;
	m[0][2] = -cX * sY;
	m[1][0] = -sZ * cX;
	m[1][1] = cZ * cX;
	m[1][2] = sX;
	m[2][0] = cZ * sY + (sZ * sX) * cY;
	m[2][1] = sZ * sY - (cZ * sX) * cY;
	m[2][2] = cX * cY;

	r[0][0] = m[0][0] * rx + m[1][0] * ry + m[2][0] * rz;
	r[0][1] = m[0][1] * rx + m[1][1] * ry + m[2][1] * rz;
	r[0][2] = m[0][2] * rx + m[1][2] * ry + m[2][2] * rz;
	r[1][0] = m[0][0] * fx + m[1][0] * fy + m[2][0] * fz;
	r[1][1] = m[0][1] * fx + m[1][1] * fy + m[2][1] * fz;
	r[1][2] = m[0][2] * fx + m[1][2] * fy + m[2][2] * fz;
	r[2][0] = m[0][0] * ux + m[1][0] * uy + m[2][0] * uz;
	r[2][1] = m[0][1] * ux + m[1][1] * uy + m[2][1] * uz;
	r[2][2] = m[0][2] * ux + m[1][2] * uy + m[2][2] * uz;
	r[3][0] = m[0][0] * px + m[1][0] * py + m[2][0] * pz;
	r[3][1] = m[0][1] * px + m[1][1] * py + m[2][1] * pz;
	r[3][2] = m[0][2] * px + m[1][2] * py + m[2][2] * pz;

	rx = r[0][0];
	ry = r[0][1];
	rz = r[0][2];
	fx = r[1][0];
	fy = r[1][1];
	fz = r[1][2];
	ux = r[2][0];
	uy = r[2][1];
	uz = r[2][2];
	px = r[3][0];
	py = r[3][1];
	pz = r[3][2];
}

void
CMatrix::Reorthogonalise()
{
	float u[3], r[3], f[3];

	u[0] = ry * fz - rz * fy;
	u[1] = -rx * fz + rz * fx;
	u[2] = rx * fy - ry * fx;
	float invsqrtU = u[0] * u[0] + u[1] * u[1] + u[2] * u[2];
	invsqrtU = 1.0f / __builtin_sqrtf(invsqrtU);
	u[0] *= invsqrtU;
	u[1] *= invsqrtU;
	u[2] *= invsqrtU;

	r[0] = -u[1] * fz + u[2] * fy;
	r[1] = u[0] * fz - u[2] * fx;
	r[2] = -u[0] * fy + u[1] * fx;
	float invsqrtR = r[0] * r[0];
	invsqrtR += r[1] * r[1];
	invsqrtR += r[2] * r[2];
	invsqrtR = 1.0f / __builtin_sqrtf(invsqrtR);
	r[0] *= invsqrtR;
	r[1] *= invsqrtR;
	r[2] *= invsqrtR;

	f[0] = u[1] * r[2] - u[2] * r[1];
	f[1] = -u[0] * r[2] + u[2] * r[0];
	f[2] = u[0] * r[1] - u[1] * r[0];

	fx = f[0];
	fy = f[1];
	fz = f[2];
	ux = u[0];
	uy = u[1];
	uz = u[2];
	rx = r[0];
	ry = r[1];
	rz = r[2];
}

CMatrix
Invert(const CMatrix &matrix)
{
	CMatrix inv;
	return Invert(matrix, inv);
}

CMatrix &
Invert(const CMatrix &src, CMatrix &dst)
{
	dst.f[3][0] = 0.0f;
	dst.f[3][1] = 0.0f;
	dst.f[3][2] = 0.0f;
	dst.f[3][3] = 1.0f;

	dst.f[0][0] = src.f[0][0];
	dst.f[0][1] = src.f[1][0];
	dst.f[0][2] = src.f[2][0];
	dst.f[0][3] = 0.0f;

	dst.f[1][0] = src.f[0][1];
	dst.f[1][1] = src.f[1][1];
	dst.f[1][2] = src.f[2][1];
	dst.f[1][3] = 0.0f;

	dst.f[2][0] = src.f[0][2];
	dst.f[2][1] = src.f[1][2];
	dst.f[2][2] = src.f[2][2];
	dst.f[2][3] = 0.0f;

	dst.f[3][0] = dst.f[0][0] * src.f[3][0];
	dst.f[3][1] = dst.f[0][1] * src.f[3][0];
	dst.f[3][2] = dst.f[0][2] * src.f[3][0];

	dst.f[3][0] += dst.f[1][0] * src.f[3][1];
	dst.f[3][1] += dst.f[1][1] * src.f[3][1];
	dst.f[3][2] += dst.f[1][2] * src.f[3][1];

	dst.f[3][0] += dst.f[2][0] * src.f[3][2];
	dst.f[3][1] += dst.f[2][1] * src.f[3][2];
	dst.f[3][2] += dst.f[2][2] * src.f[3][2];

	dst.f[3][0] = -dst.f[3][0];
	dst.f[3][1] = -dst.f[3][1];
	dst.f[3][2] = -dst.f[3][2];
	dst.f[3][3] = 1.0f;

	return dst;
}

CMatrix
operator*(const CMatrix &m1, const CMatrix &m2)
{
	CMatrix out;
	out.rx = m1.rx * m2.rx + m1.fx * m2.ry + m1.ux * m2.rz;
	out.ry = m1.ry * m2.rx + m1.fy * m2.ry + m1.uy * m2.rz;
	out.rz = m1.rz * m2.rx + m1.fz * m2.ry + m1.uz * m2.rz;
	out.fx = m1.rx * m2.fx + m1.fx * m2.fy + m1.ux * m2.fz;
	out.fy = m1.ry * m2.fx + m1.fy * m2.fy + m1.uy * m2.fz;
	out.fz = m1.rz * m2.fx + m1.fz * m2.fy + m1.uz * m2.fz;
	out.ux = m1.rx * m2.ux + m1.fx * m2.uy + m1.ux * m2.uz;
	out.uy = m1.ry * m2.ux + m1.fy * m2.uy + m1.uy * m2.uz;
	out.uz = m1.rz * m2.ux + m1.fz * m2.uy + m1.uz * m2.uz;
	out.px = m1.rx * m2.px + m1.fx * m2.py + m1.ux * m2.pz + m1.px;
	out.py = m1.ry * m2.px + m1.fy * m2.py + m1.uy * m2.pz + m1.py;
	out.pz = m1.rz * m2.px + m1.fz * m2.py + m1.uz * m2.pz + m1.pz;
	return out;
}

void
CMatrix::UpdateRW()
{
	if(m_attachment){
		m_attachment->right.x = rx;
		m_attachment->right.y = ry;
		m_attachment->right.z = rz;
		m_attachment->up.x = fx;
		m_attachment->up.y = fy;
		m_attachment->up.z = fz;
		m_attachment->at.x = ux;
		m_attachment->at.y = uy;
		m_attachment->at.z = uz;
		m_attachment->pos.x = px;
		m_attachment->pos.y = py;
		m_attachment->pos.z = pz;
	}
}

void
CMatrix::Update()
{
	rx = m_attachment->right.x;
	ry = m_attachment->right.y;
	rz = m_attachment->right.z;
	fx = m_attachment->up.x;
	fy = m_attachment->up.y;
	fz = m_attachment->up.z;
	ux = m_attachment->at.x;
	uy = m_attachment->at.y;
	uz = m_attachment->at.z;
	px = m_attachment->pos.x;
	py = m_attachment->pos.y;
	pz = m_attachment->pos.z;
}
