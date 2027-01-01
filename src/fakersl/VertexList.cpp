// VertexList.cpp : the water (WaterBlock.cpp): vertices that stay in the memory of the game and change there, drawn at
// several places. Only strips with positions, texture coordinates and perhaps normals, all as floats. The original
// makes chains for the DMA controller that name the streams; here a vertex list remembers them, and what is in them
// goes to the card when the first instance is drawn
#include "matrix.h"
#include "stages.h"
#include "vertexlist.h"
#include "draw.h"
#include "replay.h"
#include <vector>

struct sPart {
	const CVuVector *positions, *normals, *uvs;
	uint32 numVertices;
}; // cVertexList::m_buffer; there is one part

void *MainMemoryAllocate(uint32 size);

cVertexList::cVertexList(uint32 numParts, void *buffer)
{
	m_numParts = numParts;
	m_parts = nil;
	m_buffer = buffer;
}

uint32
cVertexList::GetNumParts()
{
	return m_numParts;
}
void *
cVertexList::GetPart(uint32)
{
	return m_buffer;
}

cVertexList *
CreateVertexList(tVertexStreams *streams, uint32 numVertices, int32 format, cVertexFormat *)
{
	// the heap of the game stays as full as in the original, because the streaming works with what is left: its chains,
	// the list and the table of the chains. A chain has 94 or 106 vertices (what fits into the vector unit with and
	// without normals) and repeats two
	const uint32 most = format & 2 ? 94 : 106, numChains = numVertices <= most ? 1 : (numVertices - 3) / (most - 2) + 1;
	const uint32 numTags = 9 + (format & 1) + (format >> 1 & 1) + (format >> 2 & 1);
	MainMemoryAllocate(numTags * numChains * 16);
	MainMemoryAllocate(12);
	MainMemoryAllocate(4 * numChains);

	sPart *part = new sPart;
	part->positions = (const CVuVector *)streams->positions;
	part->normals = format & 2 ? (const CVuVector *)streams->normals : nil;
	part->uvs = (const CVuVector *)streams->uvs;
	part->numVertices = numVertices;
	return new cVertexList(1, part);
}

void
cMatrixState::Init()
{
}

void
cMatrixState::SetModelMatrix(CMatrix &matrix)
{
	for (uint32 i = 0; i < 16; i++)
		m_matrix[i] = ((float *)&matrix)[i];
}

static gfx::Mesh *gMesh; // of the part that is set
// or this one: drawn at all of its places at once, in world space (without reflection)
static const sPart *gJoinedPart;
static std::vector<gfx::WaterVertex> gJoinedVertices;

gfx::Mesh *
MakeWaterMesh(const gfx::WaterVertex *vertices, uint32 num) // one strip
{
	static std::vector<gfx::Half> indices;
	indices.clear();
	for (uint32 i = 2; i < num; i++)
		for (uint32 k = i - 2; k <= i; k++)
			indices.push_back(k);
	gfx::Part all = { 0, (gfx::Word)indices.size(), nil };
	return gfx::CreateMesh(vertices, num, &indices[0], indices.size(), &all, 1);
}

static gfx::Mesh *
MakeMesh(const sPart *part)
{
	static std::vector<gfx::WaterVertex> vertices;
	vertices.resize(part->numVertices);
	for (uint32 i = 0; i < part->numVertices; i++) {
		gfx::WaterVertex &v = vertices[i];
		v.position[0] = part->positions[i].x;
		v.position[1] = part->positions[i].y;
		v.position[2] = part->positions[i].z;
		v.uv[0] = part->uvs[i].x;
		v.uv[1] = part->uvs[i].y;
		v.normal[0] = v.normal[1] = v.normal[2] = 0.0f;
		if (part->normals) {
			v.normal[0] = part->normals[i].x;
			v.normal[1] = part->normals[i].y;
			v.normal[2] = part->normals[i].z;
		}
	}
	gfx::Mesh *mesh = MakeWaterMesh(&vertices[0], part->numVertices);
	KeepWater(mesh, &vertices[0], part->numVertices);
	return mesh;
}

static void
DrawJoinedParts()
{
	if (gJoinedPart && !gJoinedVertices.empty()) {
		static std::vector<gfx::Half> indices;
		indices.clear();
		for (uint32 first = 0; first < gJoinedVertices.size(); first += gJoinedPart->numVertices)
			for (uint32 i = 2; i < gJoinedPart->numVertices; i++)
				for (uint32 k = i - 2; k <= i; k++)
					indices.push_back(first + k);
		gfx::Part all = { 0, (gfx::Word)indices.size(), nil };
		gfx::Mesh *mesh =
			gfx::CreateMesh(&gJoinedVertices[0], gJoinedVertices.size(), &indices[0], indices.size(), &all, 1);
		cVuMatrix world; // not CMatrix::SetUnity: that leaves the 4th number of each row as it was, and all 16 are used
		world.SetIdentity();
		SetWorldMatrix2((CMatrix &)world);
		DrawMeshPart(mesh, 0);
		LaterDestroyMesh(mesh);
		gJoinedVertices.clear();
	}
}

void
BeginParts()
{
}

void
SetPart(void *part)
{
	DrawJoinedParts();
	LaterDestroyMesh(gMesh);
	gMesh = nil;
	gJoinedPart = nil;
	if (((sPart *)part)->numVertices <= 2)
		return;
	if (((sPart *)part)->normals == nil)
		gJoinedPart = (sPart *)part;
	else
		gMesh = MakeMesh((sPart *)part);
}

void
DrawPart(cMatrixState *matrix)
{
	if (gJoinedPart) {
		const float *m = matrix->m_matrix;
		if (gJoinedVertices.size() + gJoinedPart->numVertices > 0xFFFF)
			DrawJoinedParts();
		for (uint32 i = 0; i < gJoinedPart->numVertices; i++) {
			const CVuVector &p = gJoinedPart->positions[i];
			gfx::WaterVertex v;
			for (uint32 k = 0; k < 3; k++)
				v.position[k] = m[k] * p.x + m[4 + k] * p.y + m[8 + k] * p.z + m[12 + k];
			v.uv[0] = gJoinedPart->uvs[i].x;
			v.uv[1] = gJoinedPart->uvs[i].y;
			v.normal[0] = v.normal[1] = v.normal[2] = 0.0f;
			gJoinedVertices.push_back(v);
		}
		return;
	}
	if (gMesh == nil)
		return;
	SetWorldMatrix2(*(CMatrix *)matrix->m_matrix);
	DrawMeshPart(gMesh, 0);
}

void
EndParts()
{
	DrawJoinedParts();
	gJoinedPart = nil;
	LaterDestroyMesh(gMesh);
	gMesh = nil;
}
