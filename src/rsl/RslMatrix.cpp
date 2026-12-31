// Matrices of the renderer library (0x32f360-0x32fa90), as RwMatrix of RenderWare
#include "rsllib.h"

RslMatrix *
RslMatrixCreate()
{
	return new RslMatrix;
}

bool
RslMatrixDestroy(RslMatrix *matrix)
{
	delete matrix;
	return true;
}

RslMatrix *
RslMatrixScale(RslMatrix *matrix, const RslV3 *scale, RslOpCombineType op)
{
	switch (op) {
	case rslCOMBINEREPLACE:
		RslMatrixSetIdentity(matrix);
		matrix->right.x = scale->x;
		matrix->up.y = scale->y;
		matrix->at.z = scale->z;
		break;
	case rslCOMBINEPRECONCAT:
		RslV3Scale(&matrix->right, &matrix->right, scale->x);
		RslV3Scale(&matrix->up, &matrix->up, scale->y);
		RslV3Scale(&matrix->at, &matrix->at, scale->z);
		break;
	case rslCOMBINEPOSTCONCAT:
		matrix->right.x *= scale->x;
		matrix->right.y *= scale->y;
		matrix->right.z *= scale->z;
		matrix->up.x *= scale->x;
		matrix->up.y *= scale->y;
		matrix->up.z *= scale->z;
		matrix->at.x *= scale->x;
		matrix->at.y *= scale->y;
		matrix->at.z *= scale->z;
		matrix->pos.x *= scale->x;
		matrix->pos.y *= scale->y;
		matrix->pos.z *= scale->z;
		break;
	default: matrix = nil; break;
	}
	return matrix;
}

RslMatrix *
RslMatrixRotateOneMinusCosineSine(
	RslMatrix *matrix, const RslV3 *axis, float oneMinusCosine, float sine, RslOpCombineType op)
{
	RslV3 leading, crossed, scaled;
	RslMatrix rotation;

	rotation.pos.x = 0.0f;
	rotation.pos.y = 0.0f;
	rotation.pos.z = 0.0f;
	leading.x = 1.0f - axis->x * axis->x;
	leading.y = 1.0f - axis->y * axis->y;
	leading.z = 1.0f - axis->z * axis->z;
	RslV3Scale(&leading, &leading, oneMinusCosine);
	crossed.x = axis->y * axis->z;
	crossed.y = axis->z * axis->x;
	crossed.z = axis->x * axis->y;
	RslV3Scale(&crossed, &crossed, oneMinusCosine);
	RslV3Scale(&scaled, axis, sine);

	rotation.right.x = 1.0f - leading.x;
	rotation.right.y = crossed.z + scaled.z;
	rotation.right.z = crossed.y - scaled.y;
	rotation.up.x = crossed.z - scaled.z;
	rotation.up.y = 1.0f - leading.y;
	rotation.up.z = crossed.x + scaled.x;
	rotation.at.x = crossed.y + scaled.y;
	rotation.at.y = crossed.x - scaled.x;
	rotation.at.z = 1.0f - leading.z;

	switch (op) {
	case rslCOMBINEREPLACE: RslMatrixCopy(matrix, &rotation); break;
	case rslCOMBINEPRECONCAT: {
		RslMatrix result;
		RslMatrixMultiply(&result, &rotation, matrix);
		RslMatrixCopy(matrix, &result);
		break;
	}
	case rslCOMBINEPOSTCONCAT: {
		RslMatrix result;
		RslMatrixMultiply(&result, matrix, &rotation);
		RslMatrixCopy(matrix, &result);
		break;
	}
	default: matrix = nil; break;
	}
	return matrix;
}

RslMatrix *
RslMatrixRotate(RslMatrix *matrix, const RslV3 *axis, float angle, RslOpCombineType op)
{
	RslV3 dir;
	if (axis->x == 0.0f && axis->y == 0.0f && axis->z == 0.0f) {
		dir.x = 0.0f;
		dir.y = 1.0f;
		dir.z = 0.0f;
	} else {
		float recip = 1.0f / SqrtAsm(axis->x * axis->x + axis->y * axis->y + axis->z * axis->z);
		RslV3Scale(&dir, axis, recip);
	}
	float radians = DEGTORAD(angle);
	float sine = sinf(radians);
	RslMatrixRotateOneMinusCosineSine(matrix, &dir, 1.0f - cosf(radians), sine, op);
	return matrix;
}

RslMatrix *
RslMatrixTransform(RslMatrix *matrix, const RslMatrix *transform, RslOpCombineType op)
{
	RslMatrix result;
	switch (op) {
	case rslCOMBINEREPLACE: RslMatrixCopy(matrix, transform); break;
	case rslCOMBINEPRECONCAT:
		RslMatrixMultiply(&result, transform, matrix);
		RslMatrixCopy(matrix, &result);
		break;
	case rslCOMBINEPOSTCONCAT:
		RslMatrixMultiply(&result, matrix, transform);
		RslMatrixCopy(matrix, &result);
		break;
	default: matrix = nil; break;
	}
	return matrix;
}

RslMatrix *
RslMatrixMultiply(RslMatrix *dst, const RslMatrix *a, const RslMatrix *b)
{
	float xx = b->right.x, yx = b->up.x, xy = b->right.y, yy = b->up.y, xz = b->right.z, yz = b->up.z;
	float zx = b->at.x, zy = b->at.y, zz = b->at.z;
	float x, y, z;

	x = a->right.x;
	y = a->right.y;
	z = a->right.z;
	dst->right.x = x * xx + y * yx + z * zx;
	dst->right.y = x * xy + y * yy + z * zy;
	dst->right.z = x * xz + y * yz + z * zz;
	x = a->up.x;
	y = a->up.y;
	z = a->up.z;
	dst->up.x = x * xx + y * yx + z * zx;
	dst->up.y = x * xy + y * yy + z * zy;
	dst->up.z = x * xz + y * yz + z * zz;
	x = a->at.x;
	y = a->at.y;
	z = a->at.z;
	dst->at.x = x * xx + y * yx + z * zx;
	dst->at.y = x * xy + y * yy + z * zy;
	dst->at.z = x * xz + y * yz + z * zz;
	x = a->pos.x;
	y = a->pos.y;
	z = a->pos.z;
	dst->pos.x = x * xx + y * yx + z * zx + b->pos.x;
	dst->pos.y = x * xy + y * yy + z * zy + b->pos.y;
	dst->pos.z = x * xz + y * yz + z * zz + b->pos.z;
	return dst;
}
