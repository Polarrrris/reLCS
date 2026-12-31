#include "collision.h"
#include "general.h"
#include "streaming.h"
#include "heap.h"
#include "colstore.h"
enum { DIR_X_POS, DIR_X_NEG, DIR_Y_POS, DIR_Y_NEG, DIR_Z_POS, DIR_Z_NEG };

extern int32 gUnk3D9E10; // never read, defined at the end
static int32 gUnk3D9E14; // the same

void
CCollision::Init()
{
	gUnk3D9E10 = 0;
	gUnk3D9E14 = 0;
	ms_colModelCache.Init(50);
	ms_collisionInMemory = 0;
	CColStore::Initialise();
}

void
CCollision::CalculateTrianglePlanes(CColModel *model)
{
	CLink<CColModel *> *link;
	if (model->numTriangles == 0)
		return;
	if (model->trianglePlanes) {
		// move to the front so that it is not thrown out soon
		link = model->GetLinkPtr();
		link->Remove();
		ms_colModelCache.head.Insert(link);
	} else {
		link = ms_colModelCache.Insert(model);
		if (link == 0) {
			// cache full: drop the last one
			link = ms_colModelCache.tail.prev;
			link->item->RemoveTrianglePlanes();
			CStreaming::UnregisterPointer(link, 0);
			ms_colModelCache.Remove(link);
			link = ms_colModelCache.Insert(model);
		}
		CStreaming::RegisterPointer(link, 0, true);
		model->CalculateTrianglePlanes();
		model->SetLinkPtr(link);
	}
}

void
CCollision::RemoveTrianglePlanes(CColModel *model)
{
	if (model->trianglePlanes) {
		CLink<CColModel *> *link = model->GetLinkPtr();
		CStreaming::UnregisterPointer(link, 0);
		ms_colModelCache.Remove(link);
		model->RemoveTrianglePlanes();
	}
}

bool
CCollision::ProcessSphereSphere(const CColSphere &s1, const CColSphere &s2, CColPoint &point, float &mindistsq)
{
	CVector dist = CVector(s1.center) - CVector(s2.center);
	if (dist.x == 0.0f && dist.y == 0.0f && dist.z == 0.0f)
		return false;
	float d = dist.Magnitude() - s2.radius; // distance from s1's centre to s2
	float depth = s1.radius - d;
	if (d < 0.0f)
		d = 0.0f;
	float distsq = d * d;
	if (distsq < mindistsq && d < s1.radius) {
		dist.Normalise();
		point.point = CVector(s1.center) - dist * d;
		point.normal = dist;
		point.surfaceA = s1.surface;
		point.surfaceB = s2.surface;
		point.unk_10.x = depth;
		mindistsq = distsq;
		return true;
	}
	return false;
}

bool
CCollision::ProcessSphereBox(const CColSphere &sph, const CColBox &box, CColPoint &point, float &mindistsq)
{
	CVector p; // closest point of the box

	if (sph.center.x + sph.radius < box.min.x)
		return false;
	if (sph.center.x - sph.radius > box.max.x)
		return false;
	if (sph.center.x < box.min.x) {
		if (sph.center.y + sph.radius < box.min.y)
			return false;
		if (sph.center.y - sph.radius > box.max.y)
			return false;
		if (sph.center.y < box.min.y) {
			if (sph.center.z + sph.radius < box.min.z)
				return false;
			if (sph.center.z - sph.radius > box.max.z)
				return false;
			if (sph.center.z < box.min.z)
				p = CVector(box.min.x, box.min.y, box.min.z);
			else if (sph.center.z > box.max.z)
				p = CVector(box.min.x, box.min.y, box.max.z);
			else
				p = CVector(box.min.x, box.min.y, sph.center.z);
		} else if (sph.center.y > box.max.y) {
			if (sph.center.z + sph.radius < box.min.z)
				return false;
			if (sph.center.z - sph.radius > box.max.z)
				return false;
			if (sph.center.z < box.min.z)
				p = CVector(box.min.x, box.max.y, box.min.z);
			else if (sph.center.z > box.max.z)
				p = CVector(box.min.x, box.max.y, box.max.z);
			else
				p = CVector(box.min.x, box.max.y, sph.center.z);
		} else {
			if (sph.center.z + sph.radius < box.min.z)
				return false;
			if (sph.center.z - sph.radius > box.max.z)
				return false;
			if (sph.center.z < box.min.z)
				p = CVector(box.min.x, sph.center.y, box.min.z);
			else if (sph.center.z > box.max.z)
				p = CVector(box.min.x, sph.center.y, box.max.z);
			else
				p = CVector(box.min.x, sph.center.y, sph.center.z);
		}
	} else if (sph.center.x > box.max.x) {
		if (sph.center.y + sph.radius < box.min.y)
			return false;
		if (sph.center.y - sph.radius > box.max.y)
			return false;
		if (sph.center.y < box.min.y) {
			if (sph.center.z + sph.radius < box.min.z)
				return false;
			if (sph.center.z - sph.radius > box.max.z)
				return false;
			if (sph.center.z < box.min.z)
				p = CVector(box.max.x, box.min.y, box.min.z);
			else if (sph.center.z > box.max.z)
				p = CVector(box.max.x, box.min.y, box.max.z);
			else
				p = CVector(box.max.x, box.min.y, sph.center.z);
		} else if (sph.center.y > box.max.y) {
			if (sph.center.z + sph.radius < box.min.z)
				return false;
			if (sph.center.z - sph.radius > box.max.z)
				return false;
			if (sph.center.z < box.min.z)
				p = CVector(box.max.x, box.max.y, box.min.z);
			else if (sph.center.z > box.max.z)
				p = CVector(box.max.x, box.max.y, box.max.z);
			else
				p = CVector(box.max.x, box.max.y, sph.center.z);
		} else {
			if (sph.center.z + sph.radius < box.min.z)
				return false;
			if (sph.center.z - sph.radius > box.max.z)
				return false;
			if (sph.center.z < box.min.z)
				p = CVector(box.max.x, sph.center.y, box.min.z);
			else if (sph.center.z > box.max.z)
				p = CVector(box.max.x, sph.center.y, box.max.z);
			else
				p = CVector(box.max.x, sph.center.y, sph.center.z);
		}
	} else {
		if (sph.center.y + sph.radius < box.min.y)
			return false;
		if (sph.center.y - sph.radius > box.max.y)
			return false;
		if (sph.center.y < box.min.y) {
			if (sph.center.z + sph.radius < box.min.z)
				return false;
			if (sph.center.z - sph.radius > box.max.z)
				return false;
			if (sph.center.z < box.min.z)
				p = CVector(sph.center.x, box.min.y, box.min.z);
			else if (sph.center.z > box.max.z)
				p = CVector(sph.center.x, box.min.y, box.max.z);
			else
				p = CVector(sph.center.x, box.min.y, sph.center.z);
		} else if (sph.center.y > box.max.y) {
			if (sph.center.z + sph.radius < box.min.z)
				return false;
			if (sph.center.z - sph.radius > box.max.z)
				return false;
			if (sph.center.z < box.min.z)
				p = CVector(sph.center.x, box.max.y, box.min.z);
			else if (sph.center.z > box.max.z)
				p = CVector(sph.center.x, box.max.y, box.max.z);
			else
				p = CVector(sph.center.x, box.max.y, sph.center.z);
		} else {
			if (sph.center.z + sph.radius < box.min.z)
				return false;
			if (sph.center.z - sph.radius > box.max.z)
				return false;
			if (sph.center.z < box.min.z)
				p = CVector(sph.center.x, sph.center.y, box.min.z);
			else if (sph.center.z > box.max.z)
				p = CVector(sph.center.x, sph.center.y, box.max.z);
			else {
				// the sphere's centre is inside the box
				CVector dist = CVector(sph.center) - (box.max + box.min) / 2.0f;
				float dx = dist.x > 0.0f ? box.max.x - sph.center.x : sph.center.x - box.min.x;
				float dy = dist.y > 0.0f ? box.max.y - sph.center.y : sph.center.y - box.min.y;
				float dz = dist.z > 0.0f ? box.max.z - sph.center.z : sph.center.z - box.min.z;
				if (dx < dy && dx < dz) {
					if (dx * dx > mindistsq) {
						if (dist.x > 0.0f) {
							point.point = CVector(sph.center) - CVector(sph.radius, 0.0f, 0.0f);
							point.normal = CVector(1.0f, 0.0f, 0.0f);
						} else {
							point.point = CVector(sph.center) + CVector(sph.radius, 0.0f, 0.0f);
							point.normal = CVector(-1.0f, 0.0f, 0.0f);
						}
						point.unk_10.x = dx;
						point.surfaceA = sph.surface;
						point.surfaceB = box.surface;
						return true;
					}
					return false;
				} else if (dy < dx && dy < dz) {
					if (dy * dy > mindistsq) {
						if (dist.y > 0.0f) {
							point.point = CVector(sph.center) - CVector(0.0f, sph.radius, 0.0f);
							point.normal = CVector(0.0f, 1.0f, 0.0f);
						} else {
							point.point = CVector(sph.center) + CVector(0.0f, sph.radius, 0.0f);
							point.normal = CVector(0.0f, -1.0f, 0.0f);
						}
						point.unk_10.x = dy;
						point.surfaceA = sph.surface;
						point.surfaceB = box.surface;
						return true;
					}
					return false;
				}
				if (dz * dz > mindistsq) {
					if (dist.z > 0.0f) {
						point.point = CVector(sph.center) - CVector(0.0f, 0.0f, sph.radius);
						point.normal = CVector(0.0f, 0.0f, 1.0f);
					} else {
						point.point = CVector(sph.center) + CVector(0.0f, 0.0f, sph.radius);
						point.normal = CVector(0.0f, 0.0f, -1.0f);
					}
					point.unk_10.x = dz;
					point.surfaceA = sph.surface;
					point.surfaceB = box.surface;
					return true;
				}
				return false;
			}
		}
	}

	CVector dist = CVector(sph.center) - p;
	float lensq = dist.MagnitudeSqr();
	if (lensq < mindistsq) {
		float len = Sqrt(lensq);
		point.point = p;
		point.normal = dist * (1.0f / len);
		point.surfaceA = sph.surface;
		point.surfaceB = box.surface;
		point.unk_10.x = sph.radius - len;
		mindistsq = lensq;
		return true;
	}
	return false;
}

bool
CCollision::TestLineSphere(const CColLine &line, const CColSphere &sph)
{
	CVector v01 = line.p1 - line.p0;
	CVector v0c = CVector(sph.center) - line.p0;
	CVector center = sph.center;
	float len = v01.Magnitude();
	float projline = -2.0f * DotProduct(v0c, v01);
	float linesq = len * len;
	float tansq = 4.0f * linesq *
		(center.MagnitudeSqr() + line.p0.MagnitudeSqr() - 2.0f * DotProduct(center, line.p0) - sph.radius * sph.radius);
	float diffsq = projline * projline - tansq;
	if (diffsq < 0.0f)
		return false;
	float f = (-projline - Sqrt(diffsq)) / (2.0f * linesq);
	if (f < 0.0f || f > 1.0f)
		return false;
	return true;
}

float
CCollision::DistToLine(const CVector *l0, const CVector *l1, const CVector *point)
{
	CVector v01 = *l1 - *l0;
	CVector v0p = *point - *l0;
	float dot = DotProduct(v0p, v01);
	if (dot <= 0.0f)
		return (*point - *l0).Magnitude();
	float lensq = v01.MagnitudeSqr();
	if (dot >= lensq)
		return (*point - *l1).Magnitude();
	float distsq = v0p.MagnitudeSqr() - dot * dot / lensq;
	if (distsq <= 0.0f)
		return 0.0f;
	return Sqrt(distsq);
}

bool
CCollision::ProcessLineSphere(const CColLine &line, const CColSphere &sphere, CColPoint &point, float &mindist)
{
	CVector v01 = line.p1 - line.p0;
	CVector v0c = CVector(sphere.center) - line.p0;
	float linesq = v01.MagnitudeSqr();
	float projline = -DotProduct(v0c, v01);
	float tansq = v0c.MagnitudeSqr() - sphere.radius * sphere.radius;
	float diffsq = projline * projline - linesq * tansq;
	if (diffsq < 0.0f)
		return false;
	float t = (-projline - Sqrt(diffsq)) / linesq;
	if (t < 0.0f || t > 1.0f)
		return false;
	if (t < mindist) {
		CVector p = line.p0 + (line.p1 - line.p0) * t;
		CVector normal = p - CVector(sphere.center);
		normal.Normalise();
		point.point = p;
		point.normal = normal;
		point.surfaceB = sphere.surface;
		point.surfaceA.type = 0;
		point.surfaceA.piece = 0;
		mindist = t;
		return true;
	}
	return false;
}

bool
CCollision::TestLineBox(const CColLine &line, const CBox &box)
{
	float d0, d1;
	// either end inside the box
	if (line.p0.x > box.min.x && line.p0.y > box.min.y && line.p0.z > box.min.z && line.p0.x < box.max.x &&
		line.p0.y < box.max.y && line.p0.z < box.max.z)
		return true;
	if (line.p1.x > box.min.x && line.p1.y > box.min.y && line.p1.z > box.min.z && line.p1.x < box.max.x &&
		line.p1.y < box.max.y && line.p1.z < box.max.z)
		return true;

	// min x plane
	{
		d0 = box.min.x - line.p0.x;
		d1 = box.min.x - line.p1.x;
		if (d0 * d1 < 0.0f) {
			float t = d0 / (d0 - d1);
			float y = (line.p1.y - line.p0.y) * t + line.p0.y;
			float z = (line.p1.z - line.p0.z) * t + line.p0.z;
			if (y > box.min.y && y < box.max.y && z > box.min.z && z < box.max.z)
				return true;
		}
	}

	// max x plane
	{
		d0 = line.p0.x - box.max.x;
		d1 = line.p1.x - box.max.x;
		if (d0 * d1 < 0.0f) {
			float t = d0 / (d0 - d1);
			float y = (line.p1.y - line.p0.y) * t + line.p0.y;
			float z = (line.p1.z - line.p0.z) * t + line.p0.z;
			if (y > box.min.y && y < box.max.y && z > box.min.z && z < box.max.z)
				return true;
		}
	}

	// min y plane
	{
		d0 = box.min.y - line.p0.y;
		d1 = box.min.y - line.p1.y;
		if (d0 * d1 < 0.0f) {
			float t = d0 / (d0 - d1);
			float x = (line.p1.x - line.p0.x) * t + line.p0.x;
			float z = (line.p1.z - line.p0.z) * t + line.p0.z;
			if (x > box.min.x && x < box.max.x && z > box.min.z && z < box.max.z)
				return true;
		}
	}

	// max y plane
	{
		d0 = line.p0.y - box.max.y;
		d1 = line.p1.y - box.max.y;
		if (d0 * d1 < 0.0f) {
			float t = d0 / (d0 - d1);
			float x = (line.p1.x - line.p0.x) * t + line.p0.x;
			float z = (line.p1.z - line.p0.z) * t + line.p0.z;
			if (x > box.min.x && x < box.max.x && z > box.min.z && z < box.max.z)
				return true;
		}
	}

	// min z plane
	{
		d0 = box.min.z - line.p0.z;
		d1 = box.min.z - line.p1.z;
		if (d0 * d1 < 0.0f) {
			float t = d0 / (d0 - d1);
			float x = (line.p1.x - line.p0.x) * t + line.p0.x;
			float y = (line.p1.y - line.p0.y) * t + line.p0.y;
			if (x > box.min.x && x < box.max.x && y > box.min.y && y < box.max.y)
				return true;
		}
	}

	// max z plane
	{
		d0 = line.p0.z - box.max.z;
		d1 = line.p1.z - box.max.z;
		if (d0 * d1 < 0.0f) {
			float t = d0 / (d0 - d1);
			float x = (line.p1.x - line.p0.x) * t + line.p0.x;
			float y = (line.p1.y - line.p0.y) * t + line.p0.y;
			if (x > box.min.x && x < box.max.x && y > box.min.y && y < box.max.y)
				return true;
		}
	}

	return false;
}

bool
CCollision::ProcessLineBox(const CColLine &line, const CColBox &box, CColPoint &point, float &mindist)
{
	float mint = 1.0f;
	CVector p, normal;

	// min x plane
	{
		float d0 = box.min.x - line.p0.x;
		float d1 = box.min.x - line.p1.x;
		if (d0 * d1 < 0.0f) {
			float t = d0 / (d0 - d1);
			float y = (line.p1.y - line.p0.y) * t + line.p0.y;
			float z = (line.p1.z - line.p0.z) * t + line.p0.z;
			if (y > box.min.y && y < box.max.y && z > box.min.z && z < box.max.z)
				if (t < mint) {
					mint = t;
					p = CVector(box.min.x, y, z);
					normal = CVector(-1.0f, 0.0f, 0.0f);
				}
		}
	}

	// max x plane
	{
		float d0 = line.p0.x - box.max.x;
		float d1 = line.p1.x - box.max.x;
		if (d0 * d1 < 0.0f) {
			float t = d0 / (d0 - d1);
			float y = (line.p1.y - line.p0.y) * t + line.p0.y;
			float z = (line.p1.z - line.p0.z) * t + line.p0.z;
			if (y > box.min.y && y < box.max.y && z > box.min.z && z < box.max.z)
				if (t < mint) {
					mint = t;
					p = CVector(box.max.x, y, z);
					normal = CVector(1.0f, 0.0f, 0.0f);
				}
		}
	}

	// min y plane
	{
		float d0 = box.min.y - line.p0.y;
		float d1 = box.min.y - line.p1.y;
		if (d0 * d1 < 0.0f) {
			float t = d0 / (d0 - d1);
			float x = (line.p1.x - line.p0.x) * t + line.p0.x;
			float z = (line.p1.z - line.p0.z) * t + line.p0.z;
			if (x > box.min.x && x < box.max.x && z > box.min.z && z < box.max.z)
				if (t < mint) {
					mint = t;
					p = CVector(x, box.min.y, z);
					normal = CVector(0.0f, -1.0f, 0.0f);
				}
		}
	}

	// max y plane
	{
		float d0 = line.p0.y - box.max.y;
		float d1 = line.p1.y - box.max.y;
		if (d0 * d1 < 0.0f) {
			float t = d0 / (d0 - d1);
			float x = (line.p1.x - line.p0.x) * t + line.p0.x;
			float z = (line.p1.z - line.p0.z) * t + line.p0.z;
			if (x > box.min.x && x < box.max.x && z > box.min.z && z < box.max.z)
				if (t < mint) {
					mint = t;
					p = CVector(x, box.max.y, z);
					normal = CVector(0.0f, 1.0f, 0.0f);
				}
		}
	}

	// min z plane
	{
		float d0 = box.min.z - line.p0.z;
		float d1 = box.min.z - line.p1.z;
		if (d0 * d1 < 0.0f) {
			float t = d0 / (d0 - d1);
			float x = (line.p1.x - line.p0.x) * t + line.p0.x;
			float y = (line.p1.y - line.p0.y) * t + line.p0.y;
			if (x > box.min.x && x < box.max.x && y > box.min.y && y < box.max.y)
				if (t < mint) {
					mint = t;
					p = CVector(x, y, box.min.z);
					normal = CVector(0.0f, 0.0f, -1.0f);
				}
		}
	}

	// max z plane
	{
		float d0 = line.p0.z - box.max.z;
		float d1 = line.p1.z - box.max.z;
		if (d0 * d1 < 0.0f) {
			float t = d0 / (d0 - d1);
			float x = (line.p1.x - line.p0.x) * t + line.p0.x;
			float y = (line.p1.y - line.p0.y) * t + line.p0.y;
			if (x > box.min.x && x < box.max.x && y > box.min.y && y < box.max.y)
				if (t < mint) {
					mint = t;
					p = CVector(x, y, box.max.z);
					normal = CVector(0.0f, 0.0f, 1.0f);
				}
		}
	}

	if (mint < mindist) {
		point.point = p;
		point.normal = normal;
		point.surfaceB = box.surface;
		point.surfaceA.type = 0;
		point.surfaceA.piece = 0;
		mindist = mint;
		return true;
	} else
		return false;
}

bool
CCollision::TestLineTriangle(
	const CColLine &line, const CompressedVector *verts, const CColTriangle &tri, const CColTrianglePlane &plane)
{
	CVector normal;
	plane.GetNormal(normal);

	float dist = plane.dist * (1.0f / 128);

	// both ends on the same side
	if ((DotProduct(line.p0, normal) - dist) * (DotProduct(line.p1, normal) - dist) < 0.0f) {
		CVector dir = line.p1 - line.p0;
		float t = (dist - line.p0.x * normal.x - line.p0.y * normal.y - line.p0.z * normal.z) / DotProduct(normal, dir);
		CVector p = line.p0 + dir * t;

		CVector va, vb, vc;
		GetVertex(verts, tri.a).Get(va);
		GetVertex(verts, tri.b).Get(vb);
		GetVertex(verts, tri.c).Get(vc);
		float x, y, x1, y1, x2, y2, x3, y3;
		// test in 2D, projected along the largest component of the normal
		switch (plane.dir) {
		case DIR_X_POS:
			x1 = va.y;
			y1 = va.z;
			x3 = vb.y;
			y3 = vb.z;
			x2 = vc.y;
			y2 = vc.z;
			x = p.y;
			y = p.z;
			break;
		case DIR_X_NEG:
			x1 = va.y;
			y1 = va.z;
			x2 = vb.y;
			y2 = vb.z;
			x3 = vc.y;
			y3 = vc.z;
			x = p.y;
			y = p.z;
			break;
		case DIR_Y_POS:
			x1 = va.z;
			y1 = va.x;
			x3 = vb.z;
			y3 = vb.x;
			x2 = vc.z;
			y2 = vc.x;
			x = p.z;
			y = p.x;
			break;
		case DIR_Y_NEG:
			x1 = va.z;
			y1 = va.x;
			x2 = vb.z;
			y2 = vb.x;
			x3 = vc.z;
			y3 = vc.x;
			x = p.z;
			y = p.x;
			break;
		case DIR_Z_POS:
			x1 = va.x;
			y1 = va.y;
			x3 = vb.x;
			y3 = vb.y;
			x2 = vc.x;
			y2 = vc.y;
			x = p.x;
			y = p.y;
			break;
		case DIR_Z_NEG:
			x1 = va.x;
			y1 = va.y;
			x2 = vb.x;
			y2 = vb.y;
			x3 = vc.x;
			y3 = vc.y;
			x = p.x;
			y = p.y;
			break;
		}
		if ((x2 - x1) * (y - y1) - (y2 - y1) * (x - x1) < 0.0f)
			return false;
		if ((x3 - x1) * (y - y1) - (y3 - y1) * (x - x1) > 0.0f)
			return false;
		if ((x3 - x2) * (y - y2) - (y3 - y2) * (x - x2) < 0.0f)
			return false;
		return true;
	}
	return false;
}

bool
CCollision::ProcessLineTriangle(const CColLine &line, const CompressedVector *verts, const CColTriangle &tri,
	const CColTrianglePlane &plane, CColPoint &point, float &mindist)
{
	CVector normal;
	plane.GetNormal(normal);

	float dist = plane.dist * (1.0f / 128);

	// both ends on the same side
	if ((DotProduct(line.p0, normal) - dist) * (DotProduct(line.p1, normal) - dist) < 0.0f) {
		CVector dir = line.p1 - line.p0;
		float t = (dist - line.p0.x * normal.x - line.p0.y * normal.y - line.p0.z * normal.z) / DotProduct(normal, dir);
		CVector p = line.p0 + dir * t;

		CVector va, vb, vc;
		GetVertex(verts, tri.a).Get(va);
		GetVertex(verts, tri.b).Get(vb);
		GetVertex(verts, tri.c).Get(vc);
		float x1, y1, x2, y2, x3, y3, x, y;
		// test in 2D, projected along the largest component of the normal
		switch (plane.dir) {
		case DIR_X_POS:
			x1 = va.y;
			y1 = va.z;
			x3 = vb.y;
			y3 = vb.z;
			x2 = vc.y;
			y2 = vc.z;
			x = p.y;
			y = p.z;
			break;
		case DIR_X_NEG:
			x1 = va.y;
			y1 = va.z;
			x2 = vb.y;
			y2 = vb.z;
			x3 = vc.y;
			y3 = vc.z;
			x = p.y;
			y = p.z;
			break;
		case DIR_Y_POS:
			x1 = va.z;
			y1 = va.x;
			x3 = vb.z;
			y3 = vb.x;
			x2 = vc.z;
			y2 = vc.x;
			x = p.z;
			y = p.x;
			break;
		case DIR_Y_NEG:
			x1 = va.z;
			y1 = va.x;
			x2 = vb.z;
			y2 = vb.x;
			x3 = vc.z;
			y3 = vc.x;
			x = p.z;
			y = p.x;
			break;
		case DIR_Z_POS:
			x1 = va.x;
			y1 = va.y;
			x3 = vb.x;
			y3 = vb.y;
			x2 = vc.x;
			y2 = vc.y;
			x = p.x;
			y = p.y;
			break;
		case DIR_Z_NEG:
			x1 = va.x;
			y1 = va.y;
			x2 = vb.x;
			y2 = vb.y;
			x3 = vc.x;
			y3 = vc.y;
			x = p.x;
			y = p.y;
			break;
		}
		if ((x2 - x1) * (y - y1) - (y2 - y1) * (x - x1) < 0.0f)
			return false;
		if ((x3 - x1) * (y - y1) - (y3 - y1) * (x - x1) > 0.0f)
			return false;
		if ((x3 - x2) * (y - y2) - (y3 - y2) * (x - x2) < 0.0f)
			return false;
		if (t < mindist) {
			point.point = line.p0 + (line.p1 - line.p0) * t;
			point.normal = normal;
			point.surfaceB.type = tri.surface;
			point.surfaceB.piece = 0;
			point.surfaceA.type = 0;
			point.surfaceA.piece = 0;
			mindist = t;
			return true;
		}
	}
	return false;
}

int32 gUnk3D9E10 = 0;

// Data that is declared elsewhere; values from the original executable (pc/data.py)
int32 CCollision::ms_collisionInMemory; // 0x3D9E18
//! GUESS: a list that nothing uses any more, only its constructor is left; of what is not known
CLinkList<CColModel *> gUnk42B468;
CLinkList<CColModel *> CCollision::ms_colModelCache; // 0x42B4A0
