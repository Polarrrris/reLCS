// The part of the shadows that collects and draws strips of triangles (0x2DAF88-0x2DB69C); a file of its own in the
// original
#include "render.h"
#include "rgba.h"
#include "collision.h"
#include "shadows.h"
#include "display.h"

bool Draw3DPrimitive(uint32 type);

static cVertex3D gShadowVertices3D[1024]; // 0x60E6D0, name ours
sVertexLong gShadowVertexBuffer[2048];  // 0x6199D0
static CSphere gShadowSphere;   // 0x6239D0, name ours; while vertices are stored the radius is squared
sVertexLong *gpFirstStoredVert, *gpNextStoredVert;

void
StartStoringShadow(const CVector &base)
{
	gpFirstStoredVert = gShadowVertexBuffer;
	gpNextStoredVert = gShadowVertexBuffer;
	gShadowSphere.center = base;
	gShadowSphere.radius = 0.0f;
}

void
StoreShadowVert(const CVector &texture, const CVector &pos)
{
	float distSqr = (pos - CVector(gShadowSphere.center)).MagnitudeSqr();
	gShadowSphere.radius = MaxF(distSqr, gShadowSphere.radius);
	gpNextStoredVert->u = texture.x;
	gpNextStoredVert->v = texture.y;
	gpNextStoredVert->x = pos.x + gCurrentViewOffs.x;
	gpNextStoredVert->y = pos.y + gCurrentViewOffs.y;
	gpNextStoredVert->z = pos.z + gCurrentViewOffs.z + 0.03f;
	gpNextStoredVert++;
}

void
FinishStoringShadow(CStaticShadow *shadow)
{
	if (gpNextStoredVert != gpFirstStoredVert) {
		gShadowSphere.radius = Sqrt(gShadowSphere.radius);
		*(CSphere *)&shadow->m_BoundingSphere = gShadowSphere;
		shadow->m_nNumVertices = gpNextStoredVert - gpFirstStoredVert;
		shadow->m_pVertices = new sVertexLong[shadow->m_nNumVertices];
		shadow->m_vecBase = gCurrentViewOffs;
		memcpy(shadow->m_pVertices, gpFirstStoredVert, (uint8 *)gpNextStoredVert - (uint8 *)gpFirstStoredVert);
	}
}

void
FinishStoringShadowAndRender(uint32 colour, float scale, bool unk1, float unk2)
{
	if (gpNextStoredVert != gpFirstStoredVert) {
		uint32 num = gpNextStoredVert - gpFirstStoredVert;
		gShadowSphere.radius = SqrtAsm(gShadowSphere.radius);
		RenderShadow(nil, gpFirstStoredVert, num, colour, gShadowSphere, scale, false, unk1, unk2);
	}
}

void
SetShadowRenderStates()
{
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
	RslRenderStateSet((RslRenderState)2, (void *)1);
}

void
RestoreShadowRenderStates()
{
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)TRUE);
	RslRenderStateSet((RslRenderState)2, (void *)0);
}

void
SetShadowViewOffset(const CVector &offset)
{
}

void
PrepareStaticShadow(CVector *base, sVertexLong **vertices, uint32 numVertices)
{
}

// as RwMatrixSetIdentityMacro
#define SETIDENTITY(m) \
	(m)->right.x = (m)->up.y = (m)->at.z = 1.0f; \
	(m)->right.y = (m)->right.z = (m)->up.x = 0.0f; \
	(m)->up.z = (m)->at.x = (m)->at.y = 0.0f; \
	(m)->pos.x = (m)->pos.y = (m)->pos.z = 0.0f

// base: the vertices are relative to it, nil for those of this frame. scale: of the texture. offset: moves the texture
// (9.9: does not); then a second layer with offset 0 can follow. sphere and unk1 are not used
void
RenderShadow(CVector *base, sVertexLong *vertices, uint32 numVertices, uint32 colour, const CSphere &sphere,
	float scale, bool unk1, bool secondLayer, float offset)
{
	static RslMatrix matrix; // 0x60E690
	if (numVertices == 0)
		return;
	SETIDENTITY(&matrix);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)FALSE);
	if (numVertices >= 1024)
		return;
	CVector offset3D; //! GUESS: unused, inferred from the size of the frame; type, number and place found by trying
	CRGBA full; //! GUESS: unused, inferred from the size of the frame; type, number and place found by trying
	CRGBA quarter;
	quarter.r = (uint8)colour >> 2;
	quarter.g = (uint8)(colour >> 8) >> 2;
	quarter.b = (uint8)(colour >> 16) >> 2;
	quarter.a = (uint8)(colour >> 24) >> 2;
	for (uint32 i = 0; i < numVertices; i++) {
		gShadowVertices3D[i].SetPos(vertices[i].x, vertices[i].y, vertices[i].z);
		gShadowVertices3D[i].u = vertices[i].u;
		gShadowVertices3D[i].v = vertices[i].v;
		gShadowVertices3D[i].SetRGBA(quarter.r, quarter.g, quarter.b, quarter.a);
	}
	if (base) {
		matrix.pos.x = gCurrentViewOffs.x - base->x;
		matrix.pos.y = gCurrentViewOffs.y - base->y;
		matrix.pos.z = gCurrentViewOffs.z - base->z;
	}
	matrix.pos.x -= gCurrentViewOffs.x;
	matrix.pos.y -= gCurrentViewOffs.y;
	matrix.pos.z -= gCurrentViewOffs.z;
	if (offset != 0.0f) {
		Draw3DBegin(gShadowVertices3D, numVertices, &matrix, 0);
		gGSDevice.SetWrap(1, 1);
		static cTextureMatrix textureMatrix; // 0x6166D0
		if (offset != 9.9f)
			textureMatrix.Set(scale, offset, 1.0f, 0.0f);
		else
			textureMatrix.Set(scale, 0.0f, 1.0f, 0.0f);
		Draw3DSetTextureMatrix(&textureMatrix);
		Draw3DPrimitive(4);
		Draw3DEnd();
		textureMatrix.Set(1.0f, 0.0f, 1.0f, 0.0f);
		if (secondLayer) {
			Draw3DBegin(gShadowVertices3D, numVertices, &matrix, 0);
			textureMatrix.Set(scale, 0.0f, 1.0f, 0.0f);
			Draw3DSetTextureMatrix(&textureMatrix);
			Draw3DPrimitive(4);
			Draw3DEnd();
		}
		gGSDevice.Flush();
		gGSDevice.SetWrap(0, 0);
		gGSDevice.SetTextureScale(1.0f, 1.0f);
	} else {
		gGSDevice.SetTextureScale(scale, scale);
		Draw3DBegin(gShadowVertices3D, numVertices, &matrix, 0);
		Draw3DPrimitive(4);
		Draw3DEnd();
		gGSDevice.Flush();
	}
}
