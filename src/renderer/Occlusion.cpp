// COcclusion, COccluder, CActiveOccluder (0x275580-0x277490)
#include "types.h"
#include "occlusion.h"
#include "camera.h"
#include "game.h"
#include "render.h"

int16 COcclusion::FarAwayList = -1;
int16 COcclusion::NearbyList = -1;
int16 COcclusion::ListWalkThroughFA = -1;
int16 COcclusion::PreviousListWalkThroughFA = -1;
CActiveOccluder COcclusion::aActiveOccluders[NUMACTIVEOCCLUDERS];

extern float gMinXInOccluder;
extern float gMaxXInOccluder;
extern float gMinYInOccluder;
extern float gMaxYInOccluder;
CVector gOccluderCoors[8];  // 43ba60
CVector gCenterOnScreen;  // 43bae0
CVector gOccluderCoorsOnScreen[8]; // 43baf0
bool gOccluderCoorsValid[8];  // 43bb70

bool DoesInfiniteLineTouchScreen(float lineX, float lineY, float lineDX, float lineDY);

void
SetOccluders(void *num, void *occluders) // 0x275690; the first is a number, not a pointer
{
	COcclusion::NumOccludersOnMap = (intptr)num;
	COcclusion::aOccluders = (COccluder *)occluders;
	COcclusion::FarAwayList = -1;
	COcclusion::NearbyList = -1;
	COcclusion::ListWalkThroughFA = -1;
	COcclusion::PreviousListWalkThroughFA = -1;
}

int
IsPointInsideLine(float lineX, float lineY, float lineDX, float lineDY, float pX, float pY, float area)
{
	if ((pX - lineX) * lineDY - (pY - lineY) * lineDX < area)
		return false;
	return true;
}

void
COcclusion::ProcessBeforeRendering(void)
{
	NumActiveOccluders = 0;

	if (CGame::currArea != 0)
		return;

	if (ListWalkThroughFA == -1) {
		PreviousListWalkThroughFA = -1;
		ListWalkThroughFA = FarAwayList;
	}

	if (ListWalkThroughFA != -1)
		for (int i = 0; i < 16 && ListWalkThroughFA != -1; i++) {
			if (aOccluders[ListWalkThroughFA].NearCamera()) {
				int prevListWalkThroughFA = ListWalkThroughFA;

				if (PreviousListWalkThroughFA == -1) {
					FarAwayList = aOccluders[ListWalkThroughFA].listIndex;
				} else {
					aOccluders[PreviousListWalkThroughFA].listIndex = aOccluders[ListWalkThroughFA].listIndex;
				}

				ListWalkThroughFA = aOccluders[ListWalkThroughFA].listIndex;
				aOccluders[prevListWalkThroughFA].listIndex = NearbyList;
				NearbyList = prevListWalkThroughFA;
			} else {
				PreviousListWalkThroughFA = ListWalkThroughFA;
				ListWalkThroughFA = aOccluders[ListWalkThroughFA].listIndex;
			}
		}

	int prevNearbyList = -1;
	int tmpNearbyList = NearbyList;
	while (tmpNearbyList != -1) {
		if (NumActiveOccluders < NUMACTIVEOCCLUDERS &&
			aOccluders[tmpNearbyList].ProcessOneOccluder(&aActiveOccluders[NumActiveOccluders]))
			++NumActiveOccluders;

		if (!aOccluders[tmpNearbyList].NearCamera()) {
			int storeTmpNearbyList = tmpNearbyList;
			if (prevNearbyList == -1)
				NearbyList = aOccluders[tmpNearbyList].listIndex;
			else
				aOccluders[prevNearbyList].listIndex = aOccluders[tmpNearbyList].listIndex;
			tmpNearbyList = aOccluders[tmpNearbyList].listIndex;
			aOccluders[storeTmpNearbyList].listIndex = FarAwayList;
			FarAwayList = storeTmpNearbyList;
		} else {
			prevNearbyList = tmpNearbyList;
			tmpNearbyList = aOccluders[tmpNearbyList].listIndex;
		}
	}

	for (int i = 0; i < NumActiveOccluders; i++) {
		for (int j = 0; j < NumActiveOccluders; j++) {
			if (i != j && aActiveOccluders[j].radius < aActiveOccluders[i].radius) {
				if (OccluderHidesBehind(&aActiveOccluders[i], &aActiveOccluders[j])) {
					for (int k = i; k < NumActiveOccluders - 1; k++) {
						aActiveOccluders[k] = aActiveOccluders[k + 1];
					}
					NumActiveOccluders--;
					i--;
				}
			}
		}
	}
}

bool
COcclusion::OccluderHidesBehind(CActiveOccluder *occl1, CActiveOccluder *occl2)
{
	for (int i = 0; i < occl1->linesCount; i++) {
		ActiveOccluderLine *line1 = &occl1->lines[i];
		for (int j = 0; j < occl2->linesCount; j++) {
			ActiveOccluderLine *line2 = &occl2->lines[j];
			if (!IsPointInsideLine(line2->origin.x, line2->origin.y, line2->direction.x, line2->direction.y,
					line1->origin.x, line1->origin.y, 0.0f))
				return false;
			if (!IsPointInsideLine(line2->origin.x, line2->origin.y, line2->direction.x, line2->direction.y,
					line1->origin.x + line1->direction.x * line1->length,
					line1->origin.y + line1->direction.y * line1->length, 0.0f))
				return false;
		}
	}
	return true;
}

#define EITHER(a, b) (((a) && !(b)) || (!(a) && (b))) // the original does not compare the two flags directly

bool
COccluder::ProcessOneOccluder(CActiveOccluder *occl)
{
	CVector vecLength, vecWidth, vecHeight;
	CVector pos;
	bool bFrontFace[6];
	float outX, outY;

	occl->linesCount = 0;

	pos = CVector(x, y, z);
	if (!CalcScreenCoors(pos, &gCenterOnScreen, &outX, &outY))
		return false;
	if (gCenterOnScreen.z < -150.0f || gCenterOnScreen.z > 300.0f)
		return false;

	occl->radius = gCenterOnScreen.z + Max(length, width) * 0.35f;

	float s = Sin(angle * (TWOPI / 65536.0f));
	float c = Cos(angle * (TWOPI / 65536.0f));
	s *= 0.5f;
	c *= 0.5f;
	vecLength = CVector(length * s, -length * c, 0.0f);
	vecWidth = CVector(width * c, width * s, 0.0f);
	vecHeight = CVector(0.0f, 0.0f, height * 0.5f);

	// Figure out if we see the front or back of a face
	bFrontFace[0] = DotProduct(pos + vecLength - TheCamera.GetPosition(), vecLength) < 0.0f;
	bFrontFace[1] = DotProduct(pos - vecLength - TheCamera.GetPosition(), -vecLength) < 0.0f;
	bFrontFace[2] = DotProduct(pos + vecWidth - TheCamera.GetPosition(), vecWidth) < 0.0f;
	bFrontFace[3] = DotProduct(pos - vecWidth - TheCamera.GetPosition(), -vecWidth) < 0.0f;
	bFrontFace[4] = DotProduct(pos + vecHeight - TheCamera.GetPosition(), vecHeight) < 0.0f;
	bFrontFace[5] = DotProduct(pos - vecHeight - TheCamera.GetPosition(), -vecHeight) < 0.0f;

	// the corners of the box
	gOccluderCoors[0] = pos + vecLength + vecWidth + vecHeight;
	gOccluderCoors[1] = pos - vecLength + vecWidth + vecHeight;
	gOccluderCoors[2] = pos + vecLength - vecWidth + vecHeight;
	gOccluderCoors[3] = pos - vecLength - vecWidth + vecHeight;
	gOccluderCoors[4] = pos + vecLength + vecWidth - vecHeight;
	gOccluderCoors[5] = pos - vecLength + vecWidth - vecHeight;
	gOccluderCoors[6] = pos + vecLength - vecWidth - vecHeight;
	gOccluderCoors[7] = pos - vecLength - vecWidth - vecHeight;

	for (int i = 0; i < 8; i++) {
		CVector corner = gOccluderCoors[i];
		gOccluderCoorsValid[i] = CalcScreenCoors(corner, &gOccluderCoorsOnScreen[i], &outX, &outY);
	}

	gMinXInOccluder = gMinYInOccluder = 999999.9f;
	gMaxXInOccluder = gMaxYInOccluder = -999999.9f;

	// Between two differently facing sides we see an edge, so process those
	if ((bFrontFace[0] ^ bFrontFace[2]) && ProcessLineSegment(0, 4, occl))
		return false;
	if ((bFrontFace[0] ^ bFrontFace[3]) && ProcessLineSegment(2, 6, occl))
		return false;
	if ((bFrontFace[0] ^ bFrontFace[4]) && ProcessLineSegment(0, 2, occl))
		return false;
	if ((bFrontFace[0] ^ bFrontFace[5]) && ProcessLineSegment(4, 6, occl))
		return false;
	if ((bFrontFace[1] ^ bFrontFace[2]) && ProcessLineSegment(1, 5, occl))
		return false;
	if ((bFrontFace[1] ^ bFrontFace[3]) && ProcessLineSegment(3, 7, occl))
		return false;
	if ((bFrontFace[1] ^ bFrontFace[4]) && ProcessLineSegment(1, 3, occl))
		return false;
	if ((bFrontFace[1] ^ bFrontFace[5]) && ProcessLineSegment(5, 7, occl))
		return false;
	if ((bFrontFace[2] ^ bFrontFace[4]) && ProcessLineSegment(0, 1, occl))
		return false;
	if ((bFrontFace[4] ^ bFrontFace[3]) && ProcessLineSegment(2, 3, occl))
		return false;
	if ((bFrontFace[3] ^ bFrontFace[5]) && ProcessLineSegment(6, 7, occl))
		return false;
	if ((bFrontFace[5] ^ bFrontFace[2]) && ProcessLineSegment(4, 5, occl))
		return false;

	if (gMaxXInOccluder - gMinXInOccluder < SCREEN_WIDTH * 0.1f ||
		gMaxYInOccluder - gMinYInOccluder < SCREEN_HEIGHT * 0.07f)
		return false;

	return true;
}

bool
COccluder::ProcessLineSegment(int corner1, int corner2, CActiveOccluder *occl)
{
	if (!gOccluderCoorsValid[corner1] && !gOccluderCoorsValid[corner2])
		return false;

	CVector clipped1, clipped2, p1, p2;
	float x, y, clipDist1, clipDist2, ratio;
	if (!gOccluderCoorsValid[corner1]) {
		clipDist1 = Abs((TheCamera.GetViewMatrix() * gOccluderCoors[corner1]).z - 1.1f);
		clipDist2 = Abs((TheCamera.GetViewMatrix() * gOccluderCoors[corner2]).z - 1.1f);
		ratio = clipDist2 / (clipDist1 + clipDist2);
		clipped1 = ratio * gOccluderCoors[corner1] + (1.0f - ratio) * gOccluderCoors[corner2];

		if (!CalcScreenCoors(clipped1, &p1, &x, &y))
			return true;
	} else {
		p1 = gOccluderCoorsOnScreen[corner1];
	}

	if (!gOccluderCoorsValid[corner2]) {
		clipDist1 = Abs((TheCamera.GetViewMatrix() * gOccluderCoors[corner1]).z - 1.1f);
		clipDist2 = Abs((TheCamera.GetViewMatrix() * gOccluderCoors[corner2]).z - 1.1f);
		ratio = clipDist1 / (clipDist1 + clipDist2);
		clipped2 = ratio * gOccluderCoors[corner1] + (1.0f - ratio) * gOccluderCoors[corner2];

		if (!CalcScreenCoors(clipped2, &p2, &x, &y))
			return true;
	} else {
		p2 = gOccluderCoorsOnScreen[corner2];
	}

	gMinXInOccluder = Min(Min(gMinXInOccluder, p1.x), p2.x);
	gMaxXInOccluder = Max(Max(gMaxXInOccluder, p1.x), p2.x);
	gMinYInOccluder = Min(Min(gMinYInOccluder, p1.y), p2.y);
	gMaxYInOccluder = Max(Max(gMaxYInOccluder, p1.y), p2.y);

	float originX = p1.x;
	float originY = p1.y;
	float directionX = p2.x - originX;
	float directionY = p2.y - originY;

	// Make sure lines are counter-clockwise around center
	if (!IsPointInsideLine(originX, originY, directionX, directionY, gCenterOnScreen.x, gCenterOnScreen.y, 0.0f)) {
		originX += directionX;
		originY += directionY;
		directionX = -directionX;
		directionY = -directionY;
	}

	occl->lines[occl->linesCount].length = Sqrt(directionX * directionX + directionY * directionY);
	directionX /= occl->lines[occl->linesCount].length;
	directionY /= occl->lines[occl->linesCount].length;
	occl->lines[occl->linesCount].origin.x = originX;
	occl->lines[occl->linesCount].origin.y = originY;
	occl->lines[occl->linesCount].direction.x = directionX;
	occl->lines[occl->linesCount].direction.y = directionY;

	if (!DoesInfiniteLineTouchScreen(originX, originY, directionX, directionY))
		return !IsPointInsideLine(
			originX, originY, directionX, directionY, SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f);

	occl->linesCount++;

	return false;
}

bool
COccluder::NearCamera()
{
	return (TheCamera.GetPosition() - CVector(x, y, z)).Magnitude() - (Max(length, width) / 2.0f) < 250.0f;
}

bool
CActiveOccluder::IsPointWithinOcclusionArea(float pX, float pY, float area)
{
	for (int i = 0; i < linesCount; i++) {
		if (!IsPointInsideLine(
				lines[i].origin.x, lines[i].origin.y, lines[i].direction.x, lines[i].direction.y, pX, pY, area))
			return false;
	}

	return true;
}

bool
CEntity::IsEntityOccluded()
{
	CVector coors;
	float width, height;

	if (COcclusion::NumActiveOccluders == 0)
		return false;

	CVector centre;
	GetBoundCentre(centre);
	if (CalcScreenCoors(centre, &coors, &width, &height)) {
		float area = Max(width, height) * GetBoundRadius() * 0.9f;

		for (int i = 0; i < COcclusion::NumActiveOccluders; i++) {
			if (coors.z - GetBoundRadius() * 0.85f > COcclusion::aActiveOccluders[i].radius) {
				if (COcclusion::aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, area))
					return true;
				if (COcclusion::aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, 0.0f)) {
					CVector min = *this * CModelInfo::GetColModel(m_modelIndex)->boundingBox.min;
					CVector max = *this * CModelInfo::GetColModel(m_modelIndex)->boundingBox.max;
					bool visible = false;
					// one corner outside the occluder is enough to see the entity
					if (CalcScreenCoors(min, &coors)) {
						visible = false;
						if (!COcclusion::aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, 0.0f))
							visible = true;
					}
					if (visible)
						continue;
					if (CalcScreenCoors(CVector(max.x, max.y, min.z), &coors)) {
						visible = false;
						if (!COcclusion::aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, 0.0f))
							visible = true;
					}
					if (visible)
						continue;
					if (CalcScreenCoors(CVector(max.x, min.y, max.z), &coors)) {
						visible = false;
						if (!COcclusion::aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, 0.0f))
							visible = true;
					}
					if (visible)
						continue;
					if (CalcScreenCoors(CVector(min.x, max.y, max.z), &coors)) {
						visible = false;
						if (!COcclusion::aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, 0.0f))
							visible = true;
					}
					if (visible)
						continue;
					return true;
				}
			}
		}
		return false;
	}
	return false;
}

bool
COcclusion::IsPositionOccluded(CVector pos, float side)
{
	CVector coors;
	float width, height;

	if (NumActiveOccluders == 0)
		return false;

	CVector centre = pos;
	if (CalcScreenCoors(centre, &coors, &width, &height)) {
		float area = Max(width, height) * side;
		for (int i = 0; i < NumActiveOccluders; i++) {
			if (coors.z - side * 0.85f > aActiveOccluders[i].radius) {
				if (aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, area))
					return true;
			}
		}
	}
	return false;
}

bool
COcclusion::IsAABoxOccluded(const CVector &pos, float width, float length, float height)
{
	CVector coors;
	float outW, outH;

	if (NumActiveOccluders == 0)
		return false;

	if (CalcScreenCoors(pos, &coors, &outW, &outH)) {
		float side = Sqrt(height * height + length * length + width * width) / 4.0f;
		float area = Max(outW, outH) * side;
		for (int i = 0; i < NumActiveOccluders; i++) {
			if (coors.z - side * 0.85f > aActiveOccluders[i].radius) {
				if (aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, area))
					return true;
				if (aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, 0.0f)) {
					bool visible = false;
					CVector min = pos - CVector(width / 2.0f, length / 2.0f, height / 2.0f);
					CVector max = pos + CVector(width / 2.0f, length / 2.0f, height / 2.0f);

					// one corner outside the occluder is enough to see the box
					if (CalcScreenCoors(min, &coors)) {
						visible = false;
						if (!aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, 0.0f))
							visible = true;
					}
					if (visible)
						continue;
					if (CalcScreenCoors(CVector(max.x, max.y, min.z), &coors)) {
						visible = false;
						if (!aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, 0.0f))
							visible = true;
					}
					if (visible)
						continue;
					if (CalcScreenCoors(CVector(max.x, min.y, max.z), &coors)) {
						visible = false;
						if (!aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, 0.0f))
							visible = true;
					}
					if (visible)
						continue;
					if (CalcScreenCoors(CVector(min.x, max.y, max.z), &coors, &outW, &outH)) {
						visible = false;
						if (!aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, 0.0f))
							visible = true;
					}
					if (visible)
						continue;
					return true;
				}
			}
		}
	}
	return false;
}

// defined here because the functions above reach them by absolute address
int32 COcclusion::NumOccludersOnMap = 0;
int32 COcclusion::NumActiveOccluders = 0;
COccluder *COcclusion::aOccluders = nil;
float gMinXInOccluder = 0.0f;
float gMaxXInOccluder = 0.0f;
float gMinYInOccluder = 0.0f;
float gMaxYInOccluder = 0.0f;
