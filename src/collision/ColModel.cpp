#include "collision.h"
#include "streaming.h"
#include "heap.h"

CColModel::CColModel()
{
	boundingSphere.Set(0.0001f, CVector(0.0f, 0.0f, 0.0f));
	boundingBox.Set(CVector(0.0f, 0.0f, 0.0f), CVector(0.0f, 0.0f, 0.0f));
	numDisks = 0;
	disks = 0;
	numSpheres = 0;
	spheres = 0;
	numLines = 0;
	lines = 0;
	numBoxes = 0;
	boxes = 0;
	numTriangles = 0;
	vertices = 0;
	triangles = 0;
	trianglePlanes = 0;
	level = 0;
}

CColModel::~CColModel()
{
	RemoveTrianglePlanes();
	RemoveCollisionVolumes();
}

CColModel &
CColModel::operator=(const CColModel &other)
{
	uint16 i;
	boundingSphere = other.boundingSphere;
	boundingBox = other.boundingBox;

	if (other.numDisks == 0) {
		numDisks = 0;
		delete[] disks;
		disks = 0;
	} else {
		if (numDisks != other.numDisks) {
			numDisks = other.numDisks;
			delete[] disks;
			disks = new CColDisk[numDisks];
		}
		for (i = 0; i < numDisks; i++)
			disks[i] = other.disks[i];
	}

	if (other.numSpheres == 0) {
		numSpheres = 0;
		delete[] spheres;
		spheres = 0;
	} else {
		if (numSpheres != other.numSpheres) {
			numSpheres = other.numSpheres;
			delete[] spheres;
			spheres = new CColSphere[numSpheres];
		}
		for (i = 0; i < numSpheres; i++)
			spheres[i] = other.spheres[i];
	}

	if (other.numLines == 0) {
		numLines = 0;
		delete[] lines;
		lines = 0;
	} else {
		if (numLines != other.numLines) {
			numLines = other.numLines;
			delete[] lines;
			lines = new CColLine[numLines];
		}
		for (i = 0; i < numLines; i++)
			lines[i] = other.lines[i];
	}

	if (other.numBoxes == 0) {
		numBoxes = 0;
		delete[] boxes;
		boxes = 0;
	} else {
		if (numBoxes != other.numBoxes) {
			numBoxes = other.numBoxes;
			delete[] boxes;
			boxes = new CColBox[numBoxes];
		}
		for (i = 0; i < numBoxes; i++)
			boxes[i] = other.boxes[i];
	}

	if (other.numTriangles == 0) {
		numTriangles = 0;
		delete[] triangles;
		triangles = 0;
		delete[] vertices;
		vertices = 0;
	} else {
		int32 numVerts = -1;
		for (i = 0; i < other.numTriangles; i++) {
			if (other.triangles[i].a > numVerts)
				numVerts = other.triangles[i].a;
			if (other.triangles[i].b > numVerts)
				numVerts = other.triangles[i].b;
			if (other.triangles[i].c > numVerts)
				numVerts = other.triangles[i].c;
		}
		numVerts++;
		delete[] vertices;
		if (numVerts > 0) {
			vertices = new CompressedVector[numVerts];
			for (i = 0; i < numVerts; i++)
				vertices[i] = other.vertices[i];
		}
		if (numTriangles != other.numTriangles) {
			numTriangles = other.numTriangles;
			delete[] triangles;
			triangles = new CColTriangle[numTriangles];
		}
		for (i = 0; i < numTriangles; i++)
			triangles[i] = other.triangles[i];
	}
	return *this;
}

void
CColModel::CalculateTrianglePlanes()
{
	gMainHeap.PushMemId(MEMID_COLLISION);
	// one more element than needed: the link pointer is stored there
	trianglePlanes = new CColTrianglePlane[numTriangles + sizeof(void *) / 4];
	gMainHeap.RegisterMemPointer(&trianglePlanes);
	for (int32 i = 0; i < numTriangles; i++)
		trianglePlanes[i].Set(vertices, triangles[i]);
	gMainHeap.PopMemId();
}

void
CColModel::RemoveTrianglePlanes()
{
	if (trianglePlanes) {
		delete[] trianglePlanes;
		trianglePlanes = 0;
	}
}

void
CColModel::SetLinkPtr(CLink<CColModel *> *lptr)
{
	*GetLinkPos() = lptr;
}

CLink<CColModel *> *
CColModel::GetLinkPtr()
{
	return *GetLinkPos();
}

void
CColModel::RemoveCollisionVolumes()
{
	CCollision::RemoveTrianglePlanes(this);
	numSpheres = 0;
	numDisks = 0;
	numLines = 0;
	numBoxes = 0;
	numTriangles = 0;
	spheres = 0;
	lines = 0;
	boxes = 0;
	vertices = 0;
	triangles = 0;
}
