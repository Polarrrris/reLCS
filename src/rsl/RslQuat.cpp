// Quaternions of the renderer library (0x333090-0x3332c0), as RtQuat of RenderWare
#include "rsllib.h"
#include "matrix.h"

void
RslQuatConvertToMatrix(const RslQuat *quat, RslMatrix *matrix)
{
	CQuaternion q(quat->imag.x, quat->imag.y, quat->imag.z, quat->real);
	q.Get(matrix);
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
RslQuatMultiply(RslQuat *out, const RslQuat *a, const RslQuat *b)
{
	out->real = a->real * b->real - RslV3DotProduct(&a->imag, &b->imag);
	out->imag.x = a->imag.y * b->imag.z - a->imag.z * b->imag.y;
	out->imag.y = a->imag.z * b->imag.x - a->imag.x * b->imag.z;
	out->imag.z = a->imag.x * b->imag.y - a->imag.y * b->imag.x;
	out->imag.x += b->imag.x * a->real;
	out->imag.y += b->imag.y * a->real;
	out->imag.z += b->imag.z * a->real;
	out->imag.x += a->imag.x * b->real;
	out->imag.y += a->imag.y * b->real;
	out->imag.z += a->imag.z * b->real;
}

RslQuat *
RslQuatRotate(RslQuat *quat, const RslV3 *axis, float angle, RslOpCombineType op)
{
	RslQuat rotation;
	float halfAngle = angle * Quotient(PI, 360.0f);
	float cosine = cosf(halfAngle);
	float sine = sinf(halfAngle);
	rotation.imag.x = axis->x * sine;
	rotation.imag.y = axis->y * sine;
	rotation.imag.z = axis->z * sine;
	rotation.real = cosine;
	if (op == rslCOMBINEREPLACE)
		*quat = rotation;
	else if (op == rslCOMBINEPRECONCAT) {
		RslQuat old = *quat;
		RslQuatMultiply(quat, &old, &rotation);
	} else {
		RslQuat old = *quat;
		RslQuatMultiply(quat, &rotation, &old);
	}
	return quat;
}
