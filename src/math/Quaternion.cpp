#include "matrix.h"
void
CQuaternion::Set(CVector *axis, float angle)
{
	float halfCos = Cos(angle * 0.5f);
	float halfSin = Sin(angle * 0.5f);
	x = axis->x * halfSin;
	y = axis->y * halfSin;
	z = axis->z * halfSin;
	w = halfCos;
}

void
CQuaternion::Get(RslMatrix *matrix)
{
	float x2 = x + x;
	float y2 = y + y;
	float z2 = z + z;

	float x_2x = x * x2;
	float x_2y = x * y2;
	float x_2z = x * z2;
	float y_2y = y * y2;
	float y_2z = y * z2;
	float z_2z = z * z2;
	float w_2x = w * x2;
	float w_2y = w * y2;
	float w_2z = w * z2;

	matrix->right.x = 1.0f - (y_2y + z_2z);
	matrix->up.x = x_2y - w_2z;
	matrix->at.x = x_2z + w_2y;
	matrix->right.y = x_2y + w_2z;
	matrix->up.y = 1.0f - (x_2x + z_2z);
	matrix->at.y = y_2z - w_2x;
	matrix->right.z = x_2z - w_2y;
	matrix->up.z = y_2z + w_2x;
	matrix->at.z = 1.0f - (x_2x + y_2y);
}

void
CQuaternion::Slerp(const CQuaternion &q1, const CQuaternion &q2, float theta, float invSin, float t)
{
	if (theta == 0.0f)
		Copy(q2);
	else {
		float w1, w2;
		if (theta > PI / 2) {
			theta = PI - theta;
			w1 = Sin((1.0f - t) * theta) * invSin;
			w2 = -Sin(t * theta) * invSin;
		} else {
			w1 = Sin((1.0f - t) * theta) * invSin;
			w2 = Sin(t * theta) * invSin;
		}
		x = w1 * q1.x + w2 * q2.x;
		y = w1 * q1.y + w2 * q2.y;
		z = w1 * q1.z + w2 * q2.z;
		w = w1 * q1.w + w2 * q2.w;
	}
}

void
CQuaternion::Scale(float scale)
{
	x *= scale;
	y *= scale;
	z *= scale;
	w *= scale;
}

CQuaternion &
CQuaternion::operator=(const CQuaternion &q)
{
	Copy(q);
	return *this;
}

void
CQuaternion::Invert() // Conjugate would have been a better name
{
	x = -x;
	y = -y;
	z = -z;
}

float
CQuaternion::MagnitudeSqr() const
{
	return x * x + y * y + z * z + w * w;
}

void
CQuaternion::Normalise()
{
	if (MagnitudeSqr() == 0.0f)
		w = 1.0f;
	else {
		float invsqrt = RecipSqrt(MagnitudeSqr());
		x *= invsqrt;
		y *= invsqrt;
		z *= invsqrt;
		w *= invsqrt;
	}
}

const CQuaternion &
CQuaternion::operator+=(const CQuaternion &right)
{
	x += right.x;
	y += right.y;
	z += right.z;
	w += right.w;
	return *this;
}

const CQuaternion &
CQuaternion::operator-=(const CQuaternion &right)
{
	x -= right.x;
	y -= right.y;
	z -= right.z;
	w -= right.w;
	return *this;
}

float
DotProduct(const CQuaternion &q1, const CQuaternion &q2)
{
	return q1.x * q2.x + q1.y * q2.y + q1.z * q2.z + q1.w * q2.w;
}

// The instruction order here only comes out when the compiler does not know that this is a square root, so the original
// used an asm helper, RecipSqrtAsm (elsewhere it is the compiler's own rsqrt.s)

void
InitSlerp(const CQuaternion &q1, const CQuaternion &q2, float *theta, float *invSin)
{
	float c = DotProduct(q1, q2);
	c = MinF(1.0f, c);
	*theta = Acos(c);
	*invSin = RecipSqrtAsm(1.0f - c * c);
}

void
CQuaternion::Copy(const CQuaternion &q)
{
	x = q.x;
	y = q.y;
	z = q.z;
	w = q.w;
}
