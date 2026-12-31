// WaterBlock (0x153af0-0x1545f0)
// Most of what it calls belongs to the renderer; names of those functions and types are ours, the addresses are in
// extra_symbols.txt
#include "types.h"
#include "waterlevel.h"
#include "matrix.h"

void *operator new[](size_t size);

#include "display.h"
#include "vertexformats.h"
#include "vertexlist.h"

extern uint8 StageLitPosition, StagePosition, StageUV, StageLit1, StageLit2, StageLit3, StageLit4;

WaterBlock::WaterBlock(uint32 numX, uint32 numY, uint32 maxInstances, bool lit)
{
	m_nNumX = numX;
	m_nNumY = numY;
	m_bLit = lit;
	if (m_bLit) {
		m_pLighting = new cLightingStage(0);
		m_pFade = new cFadeStage;
		m_pLighting->SetMode(0);
		m_pLighting->SetType(4);
		m_pLighting->SetFlags(16);
	} else {
		m_pLighting = nil;
		m_pFade = nil;
	}
	m_pStages = new cStageList;
	if (m_bLit) {
		m_pLighting->Attach(m_pStages, 1);
		m_pFade->Attach(m_pStages);
		m_pStages->SetLit(true);
	} else
		m_pStages->SetLit(false);
	m_pShader = new cShader(m_pStages);
	m_pShader->Begin();
	if (m_bLit)
		m_pShader->AddStage(&StageLitPosition);
	m_pShader->AddStage(&StagePosition);
	m_pShader->AddStage(&StageUV);
	if (m_bLit) {
		m_pShader->AddStage(&StageLit1);
		m_pShader->AddStage(&StageLit2);
		m_pShader->AddStage(&StageLit3);
		m_pShader->AddStage(&StageLit4);
	}
	m_pShader->End();

	int32 num = (numX - 1) * numY - 2;
	uint32 numPairs = num + numX;
	cVertexFormat layout;
	if (m_bLit)
		layout.Create(m_pStages->m_pVertexProgram, VERTEXFORMAT_LIT, 1);
	else
		layout.Create(m_pStages->m_pVertexProgram, VERTEX_POSITIONS | VERTEX_UVS, 1);
	for (uint32 i = 0; i < 2; i++) {
		tVertexStreams streams;
		streams.positions = nil;
		streams.normals = nil;
		streams.unk_8 = nil;
		streams.uvs = nil;
		streams.unk_10 = nil;
		streams.unk_14 = nil;
		m_apPositions[i] = new tWaterVertexPair[numPairs];
		if (m_bLit)
			m_apNormals[i] = new tWaterVertexPair[numPairs];
		else
			m_apNormals[i] = nil;
		m_apUVs[i] = new tWaterVertexPair[numPairs];
		streams.positions = m_apPositions[i];
		if (m_bLit)
			streams.normals = m_apNormals[i];
		else
			streams.normals = nil;
		streams.uvs = m_apUVs[i];
		if (m_bLit)
			m_apVertexLists[i] = CreateVertexList(&streams, numPairs * 2, 7, &layout);
		else
			m_apVertexLists[i] = CreateVertexList(&streams, numPairs * 2, 5, &layout);
	}
	m_nCurrent = 0;
	m_nNumInside = 0;
	m_nNumClipped = 0;
	m_apInside = new cMatrixState *[maxInstances];
	m_apClipped = new cMatrixState *[maxInstances];
	m_nMaxInstances = maxInstances;
	SetAlphaValue(255);
	SetColour(0xFFFFFFFF);
}

void
WaterBlock::Open()
{
}

// The grid is one strip: numX - 1 rows of numY pairs with two more vertices between them
void
WaterBlock::SetVertex(uint32 x, uint32 y)
{
	// Both buffers have the same layout, so get the vertex indices from the first one.
	if (x == 0) {
		m_nNumSelected = 1;
		const tWaterVertexPair *positions = m_apPositions[0];
		const CVuVector *vertex = &positions[y].first;
		m_aSelected[0] = ((uintptr)vertex - (uintptr)positions) / sizeof(CVuVector);
	} else if (x == m_nNumX - 1) {
		m_nNumSelected = 1;
		const tWaterVertexPair *positions = m_apPositions[0];
		const CVuVector *vertex = &positions[(m_nNumY + 1) * (m_nNumX - 2) + y].second;
		m_aSelected[0] = ((uintptr)vertex - (uintptr)positions) / sizeof(CVuVector);
	} else {
		m_nNumSelected = 2;
		const tWaterVertexPair *positions = m_apPositions[0];
		const CVuVector *second = &positions[(m_nNumY + 1) * (x - 1) + y].second;
		m_aSelected[1] = ((uintptr)second - (uintptr)positions) / sizeof(CVuVector);
		const CVuVector *first = &positions[(m_nNumY + 1) * x + y].first;
		m_aSelected[0] = ((uintptr)first - (uintptr)positions) / sizeof(CVuVector);
	}
}

void
WaterBlock::SetPosition(float x, float y, float z)
{
	for (uint32 i = 0; i < m_nNumSelected; i++) {
		CVuVector *v = &((CVuVector *)m_apPositions[m_nCurrent])[m_aSelected[i]];
		v->x = x;
		v->y = y;
		v->z = z;
	}
}

void
WaterBlock::SetPositionComponent(float value, uint32 component)
{
	for (uint32 i = 0; i < m_nNumSelected; i++) {
		float *pos = (float *)&((CVuVector *)m_apPositions[m_nCurrent])[m_aSelected[i]];
		pos[component] = value;
	}
}

void
WaterBlock::SetUV(float u, float v)
{
	for (uint32 i = 0; i < m_nNumSelected; i++) {
		CVuVector *uv = &((CVuVector *)m_apUVs[m_nCurrent])[m_aSelected[i]];
		uv->x = u;
		uv->y = v;
	}
}

void
WaterBlock::SetNormal(float x, float y, float z)
{
	if (m_bLit) {
		for (uint32 i = 0; i < m_nNumSelected; i++) {
			CVuVector *v = &((CVuVector *)m_apNormals[m_nCurrent])[m_aSelected[i]];
			v->x = x;
			v->y = y;
			v->z = z;
		}
	}
}

// the pair between two rows: the last vertex of one and the first of the next
void
WaterBlock::Close()
{
	tWaterVertexPair *positions = m_apPositions[m_nCurrent] + m_nNumY;
	tWaterVertexPair *uvs = m_apUVs[m_nCurrent] + m_nNumY;
	tWaterVertexPair *normals = nil;
	if (m_bLit)
		normals = m_apNormals[m_nCurrent] + m_nNumY;
	for (uint32 i = 0; i < m_nNumX - 2; i++) {
		positions->first = positions[-1].second;
		positions->second = positions[1].first;
		uvs->first = uvs[-1].second;
		uvs->second = uvs[1].first;
		if (m_bLit) {
			normals->first = normals[-1].second;
			normals->second = normals[1].first;
		}
		positions += m_nNumY + 1;
		uvs += m_nNumY + 1;
		if (m_bLit)
			normals += m_nNumY + 1;
	}
}

void
WaterBlock::SetBoundingBox(CVector &min, CVector &max)
{
	m_vecMin = (CVuVector &)min;
	m_vecMax = (CVuVector &)max;
}

void
WaterBlock::Begin()
{
	BeginBatch();
}

// one more place where the block is drawn; those that are not completely inside the view are drawn with clipping
void
WaterBlock::RegisterInstance(CMatrix &matrix)
{
	SetWorldMatrix2(matrix);
	switch (TestBound((RslV4 *)&m_vecMin, 1)) {
	case 0: break;
	case 1:
		if (m_nNumInside < m_nMaxInstances) {
			m_apInside[m_nNumInside] = (cMatrixState *)gDisplayList.AllocFromEnd(sizeof(cMatrixState));
			m_apInside[m_nNumInside]->Init();
			m_apInside[m_nNumInside]->SetModelMatrix(matrix);
			m_nNumInside++;
		}
		break;
	default:
		if (m_nNumClipped < m_nMaxInstances) {
			m_apClipped[m_nNumClipped] = (cMatrixState *)gDisplayList.AllocFromEnd(sizeof(cMatrixState));
			m_apClipped[m_nNumClipped]->Init();
			m_apClipped[m_nNumClipped]->SetModelMatrix(matrix);
			m_nNumClipped++;
		}
		break;
	}
}

void
WaterBlock::End()
{
	EndBatch();
	SetShader(m_pShader);
	SetBatchMode(3);
	if (m_bLit)
		SetVertexFormat(7);
	else
		SetVertexFormat(5);
	SetGSRegister(GS_ALPHA_1, PackAlpha(0, 1, 2, 1, m_nAlphaRef >> 1));
	SetMaterialColour(m_nColour);
	BeginParts();
	for (uint32 i = 0; i < m_apVertexLists[m_nCurrent]->GetNumParts(); i++) {
		SetPart(m_apVertexLists[m_nCurrent]->GetPart(i));
		SetClipping(false);
		for (uint32 j = 0; j < m_nNumInside; j++)
			DrawPart(m_apInside[j]);
		SetClipping(true);
		for (uint32 j = 0; j < m_nNumClipped; j++)
			DrawPart(m_apClipped[j]);
	}
	EndParts();
	m_nNumInside = 0;
	m_nNumClipped = 0;
	SetBatchMode(0);
}

void
WaterBlock::FlipBuffers()
{
	m_nCurrent ^= 1;
}

void
WaterBlock::SetColour(uint32 colour)
{
	m_nColour = colour;
}

void
WaterBlock::SetAlphaValue(uint8 value)
{
	m_nAlphaRef = value;
}

void
WaterBlock::SetEnvMapColour(uint32 colour)
{
	if (m_pFade)
		m_pFade->SetColour((int32)colour << 24 >> 24, (int32)colour << 16 >> 24, (int32)colour << 8 >> 24);
}

void
WaterBlock::SetEnvMapFade(float a, float b, float c)
{
	if (m_pFade) {
		m_pFade->SetRange(b, a, c, 0.0f);
		m_pFade->SetTimes(0.0f, a);
	}
}

void
WaterBlock::SetEnvMapUVVectors(const CVuVector &right, const CVuVector &up)
{
	if (m_pLighting)
		m_pLighting->SetVectors(right, up);
}
