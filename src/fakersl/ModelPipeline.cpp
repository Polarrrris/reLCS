// ModelPipeline.cpp : draws an element. The state is that of ElementDefaultRenderCallBack of the original
// (RslElement.cpp there); the pipeline of the rw::Atomic draws the meshes of its geometry with it: Atomic::render and
// the callback both end in RenderModel.
#include "rsllib.h"
#include "matrix.h"
#include "camera.h"
#include "clock.h"
#include "timer.h"
#include "streaming.h"
#include "visibility.h"
#include "waterlevel.h"
#include "draw.h"
#ifdef GTA_VCS
#include "cutscenemgr.h"
#endif /* GTA_VCS */
#include "native.h"
#include "replay.h"

#include "gameside.h"
bool gbForceEnvOff = false, gGlassCarsCheat = false;
#ifdef GTA_VCS
bool gbUseDepthOffset =
	false; // set by CRenderer; the original never switches the offset off again here, the next user of it does
void PS2SetDepthOffset(float offset); // WorldStream.cpp
#endif /* GTA_VCS */
void gpuAddReference(CBaseModelInfo *mi); // keeps the model until the frame is drawn

static uint32 sEnvironmentFrame;
static CVector sEnvironmentRight(1.0f, 0.0f, 0.0f);
static CVector sEnvironmentUp(0.0f, 0.0f, -1.0f);

void
SetEnvironmentVectors() // once for each frame
{
	if (sEnvironmentFrame == CTimer::GetFrameCounter())
		return;
	sEnvironmentFrame = CTimer::GetFrameCounter();
	sEnvironmentRight = CrossProduct(sEnvironmentUp, TheCamera.GetForward());
	sEnvironmentRight.Normalise();
	GetDisplayState()->environment->SetVectors(
		CVuVector(sEnvironmentRight.x, sEnvironmentRight.y, sEnvironmentRight.z, 1.0f),
		CVuVector(sEnvironmentUp.x, sEnvironmentUp.y, sEnvironmentUp.z, 1.0f));
	if (!gbInitialisingLanguage)
		CWaterLevel::msWavyWaterModel->SetEnvMapUVVectors(
			CVuVector(-0.2266876f, 0.97396755f, 0.0f, 1.0f), CVuVector(0.0f, 0.0f, -1.0f, 1.0f));
}

void
SetHalfAlphaColour(uint32 colour) // 128 is 1.0 for the Graphics Synthesizer
{
	SetMaterialColour((colour & 0xFFFFFF) | ((colour >> 24) + 1) >> 1 << 24);
}

static int32
EnvironmentAlpha(RslMaterial *material)
{
	float coefficient = RslMaterialGetEnvMapCoefficient(material) * (CClock::ms_EnvMapTimeMultiplicator * 0.5f);
	int32 alpha = (int32)((coefficient < 0.0f ? 0.0f : Min(1.0f, coefficient)) * 255.0f);
#ifndef GTA_VCS
	alpha = (int32)(alpha * 1.05f);
#endif /* ! GTA_VCS */
	if (alpha > 255)
		alpha = 255;
	if (gbForceEnvOff)
		alpha = 0;
	if (gGlassCarsCheat)
		alpha = 255;
	return alpha;
}

// What cLightingStage sends with its data: the registers of the second context
static void
SetReflectionRegisters(const cLightingStage *stage)
{
	SetPrimitiveBits(1, PRIM_IIP | PRIM_TME | PRIM_ABE, 1);
	uint64 factor = stage->m_flags & 16 ? 0 : 2; // alpha of the texture or a fixed one
	uint64 b = stage->m_flags & 4 ? 2 : 1;  // picture + texture * factor, or mixed
	SetGSRegister((uint64)GS_ALPHA_2, (uint64)(stage->m_alpha >> 1 & 0xFF) << 32 | 1 << 6 | factor << 4 | b << 2);
	SetTextureFunction(1, stage->m_flags & 8 ? 0 : 1);
	SetGSRegister((uint64)GS_CLAMP_2, 0);
	if (stage->m_flags & 2)
		SetTextureInMemory(1, stage->m_format, 1 << (stage->m_logWidth - 6), stage->m_logWidth, stage->m_logHeight,
			false, stage->m_address);
}

// The original draws each batch of vertices with the texture and then with the reflection; here the mesh as a whole.
// The colour that gets weaker with the distance belongs to the reflection (water)
void
DrawMeshPart(gfx::Mesh *mesh, uint32 part)
{
	gfx::Constants constants;
	sShaderStages stages = GetShaderStages(GetCurrentShader());
	FillConstants(&constants, stages);
	SubmitMesh(MakeGfxState(0, GetPrimitiveBits(0)), stages.bits & ~(gfx::STAGE_REFLECTION | gfx::STAGE_FADE),
		constants, mesh, part);
	if (stages.environment) {
		SetReflectionRegisters(stages.environment);
		SubmitMesh(MakeGfxState(1, GetPrimitiveBits(1)), stages.bits, constants, mesh, part);
	}
}

static void
DrawElementMesh(RslGeometry *geometry, uint32 i, int32 times)
{
	gfx::Mesh *mesh = (gfx::Mesh *)geometry->instData;
	RslMaterial *material = mesh->inst[i].material;
	const sGeometryMeshInfo *info = &GetGeometryPlugin(geometry)->meshes[i];
	SetHalfAlphaColour(*(const uint32 *)&material->color);
	if (material->texture && material->texture->raster) {
		RslRaster *raster = material->texture->raster;
		gGSDevice.SetShaderConstantArrayVec4F(info->mipmapBias + gfx::GetTextureInfo(raster)->logWidth * 16);
		gGSDevice.SetTextureScale(info->uvScale[0] * 2.0f, info->uvScale[1] * 2.0f);
		SetTexture((C_Texture *)raster, 1.0f);
		EnableTextureMapping(1);
		while (times--)
			DrawMeshPart(mesh, i);
	} else {
		EnableTextureMapping(0);
		DrawMeshPart(mesh, i);
	}
}

static void
DrawReflectingMeshes(RslGeometry *geometry)
{
	gfx::Mesh *mesh = (gfx::Mesh *)geometry->instData;
	bool shaderSet = false;
	for (uint32 i = 0; i < mesh->numMeshes; i++) {
		RslMaterial *material = mesh->inst[i].material;
		if ((RslMaterialGetEffects(material) & 2) == 0)
			continue;
#ifndef GTA_VCS
		if (!shaderSet) {
#else /* GTA_VCS */
		if (!shaderSet && !CCutsceneMgr::GetProcessing()) { // VCS: no reflections in cutscenes, the last shader stays
#endif /* GTA_VCS */
			shaderSet = true;
			SetShader(GetDisplayState()->environmentShader);
		}
		GetDisplayState()->environment->SetAlpha(EnvironmentAlpha(material));
		DrawElementMesh(geometry, i, 1);
	}
}

static void
DrawOtherMeshes(RslGeometry *geometry, cShader *shader, int32 times)
{
	gfx::Mesh *mesh = (gfx::Mesh *)geometry->instData;
	SetShader(shader);
	for (uint32 i = 0; i < mesh->numMeshes; i++)
		if ((RslMaterialGetEffects(mesh->inst[i].material) & 2) == 0)
			DrawElementMesh(geometry, i, times);
}

static void
SetBones(RslElement *element, RslSkin *skin, const sGeometryPlugin *data)
{
	static RslMatrix matrices[gfx::MAX_BONES];
	RslTAnimTree *tree = RslSkinElementGetTAnimTree(element);
	RslMatrix *bones = tree ? RslTAnimTreeGetMatrixArray(tree) : nil;
	RslMatrix *skinToBone = RslSkinGetSkinToBoneMatrices(skin);
	if (skinToBone == nil || bones == nil)
		return;
	SetSkinWorldMatrix();
	int32 numBones = RslSkinGetNumBones(skin);
	if (numBones > gfx::MAX_BONES)
		numBones = gfx::MAX_BONES;
	for (int32 i = 0; i < numBones; i++) {
		CMatrix bone;
		bone = *(CMatrix *)&bones[i] * *(CMatrix *)&skinToBone[i];
		bone.Translate(Multiply3x3(bone, *(const CVector *)&data->position));
		bone.GetRight() *= data->scale.x;
		bone.GetForward() *= data->scale.y;
		bone.GetUp() *= data->scale.z;
		bone.pw = 1.0f;
		bone.px += gCurrentViewOffs.x;
		bone.py += gCurrentViewOffs.y;
		bone.pz += gCurrentViewOffs.z;
		RslMatrixCopy(&matrices[i], (RslMatrix *)&bone);
	}
	GetDisplayState()->skin->SetMatrices(matrices, numBones, false);
}

static void
RenderModel(rw::ObjPipeline *, RslElement *element)
{
	RslGeometry *geometry = element->geometry;
	if (geometry == nil || geometry->instData == nil)
		return;
	const sGeometryPlugin *data = GetGeometryPlugin(geometry);
	RslSkin *skin = RslSkinGeometryGetSkin(geometry);
	sDisplayState *state = GetDisplayState();
	CMatrix matrix(RslNodeGetLTM(RslElementGetNode(element)), false);
#ifdef GTA_VCS
	if (GetElementPlugin(element)->lowered && matrix.pz < -180.0f && matrix.px > 0.0f)
		matrix.pz = -200.0f;
#endif /* GTA_VCS */
	matrix.GetPosition() += gCurrentViewOffs;
	matrix.rw = matrix.uw = matrix.fw = 0.0f;
	matrix.pw = 1.0f;
	SetWorldMatrix2(matrix);

	CVuVector sphere(data->boundingSphere.x, data->boundingSphere.y, data->boundingSphere.z, data->boundingSphere.w);
	int32 visible;
	if (skin && data->size == 0xE8B0) // one model is never left out
		visible = 2;
	else {
		if (skin)
			sphere.w *= 3.5f; // the bones may be anywhere
		visible = IsSphereInFrustum(&sphere, 1);
	}
	if (visible == 0)
		return;
	SetClipping(visible == 2);

	matrix.GetPosition() += Multiply3x3(matrix, *(const CVector *)&data->position);
	matrix.GetRight() *= data->scale.x;
	matrix.GetForward() *= data->scale.y;
	matrix.GetUp() *= data->scale.z;
	SetWorldMatrix2(matrix);

#ifdef GTA_VCS
	if (gbUseDepthOffset && data->vertexFormat != 0x47)
		PS2SetDepthOffset(3.0f);
#endif /* GTA_VCS */
	SetDrawnThing(element, &data->position.x, &data->scale.x);
	if (data->vertexFormat == 0x47) {
		PSPLightsForElement(element, true);
		DrawOtherMeshes(geometry, state->litShader, 2); // as in the original: twice
		DrawReflectingMeshes(geometry);
	} else {
		cShader *shader;
		switch (data->vertexFormat) {
		case 0x0D: shader = state->shader; break;
		case 0x07:
		case 0x27: shader = state->litShader; break;
		case 0x17: shader = state->skinShader; break;
		default: SetDrawnThing(nil); return;
		}
		PSPLightsForElement(element, shader == state->litShader);
		if (skin)
			SetBones(element, skin, data);
		DrawReflectingMeshes(geometry);
		DrawOtherMeshes(geometry, shader, 1);
	}
	SetDrawnThing(nil);
	EnableTextureMapping(1);
	AndysTurnOffTheLights();
	gGSDevice.SetTextureScale(1.0f, 1.0f);
}

rw::ObjPipeline *
GetModelPipeline()
{
	static rw::ObjPipeline *pipeline;
	if (pipeline == nil) {
		pipeline = rw::ObjPipeline::create();
		pipeline->impl.render = RenderModel;
	}
	return pipeline;
}

RslElement *
ElementDefaultRenderCallBack(RslElement *element)
{
	CBaseModelInfo *mi = CVisibilityComponents::GetElementModelInfo(element);
	if (mi)
		gpuAddReference(mi);
	element->getPipeline()->render(element);
	return element;
}
