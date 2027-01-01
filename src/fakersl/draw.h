// draw.h : between the state (Display.cpp, Shader.cpp) and the drawing (ModelPipeline.cpp, DrawVertices.cpp) of
// fakersl. Not for game code
#pragma once
#include "vumath.h"
#include "fakersl.h"
#include "lights.h"

// The parts of the vertex program that a shader calls: bits of gfx::Stage, and the objects that hold their values
struct sShaderStages {
	uint32 bits;
	sMaterialState *material; // STAGE_COLOUR
	cLightState *lights;  // STAGE_LIGHTS
	cLightingStage *environment; // STAGE_REFLECTION
	cFadeStage *fade;  // STAGE_FADE
	sSkinState *skin;  // STAGE_SKIN
};
sShaderStages GetShaderStages(const cShader *shader); // Shader.cpp

cShader *GetCurrentShader();
void TakeGSRegisters();
uint32 GetPrimitiveBits(int32 context);  // PRIM_TME, PRIM_FGE, PRIM_ABE ... as SetPrimitive left them
const cVuMatrix &GetWorldMatrix();
cVuMatrix GetPictureMatrix(int32 context); // camera space -> x, y in pixels of the picture and z of the GS, all times w
gfx::State MakeGfxState(int32 context, uint32 primitive); // the registers and the pictures they name
void FillConstants(gfx::Constants *constants, const sShaderStages &stages); // all but what belongs to a second pass
void DrawWorldNow(const gfx::State &state, const gfx::Constants &constants, uint32 primitive, const cVertex3D *vertices,
	uint32 numVertices, const uint16 *indices, uint32 numIndices); // DrawVertices.cpp

// Where a draw is seen from, as it was set (Display.cpp); for pictures between two ticks (Replay.cpp)
struct sView {
	cVuMatrix viewport; // with XYOFFSET subtracted
	CVuVector axes[3], position; // of the camera; the position with the offset
	CVuVector offset; // see SetViewOffset
	float width, height, nearZ, farZ;
};
void SetViewMatrix(const CVuVector *axes, const CVuVector *position, const CVector &offset);
void GetView(sView *view);
void GetScreenMatrix(cVuMatrix *out, const sView &view); // times the matrix of the model: gfx::Constants::toScreen
void GetPointMatrix(cVuMatrix *toScreen, float *limit, float *factor,
	const sView
		&view); // for points without the offset, as CSprite projects them; z of the GS = limit + factor / distance
void RefreshCulling();
void DrawMeshPart(gfx::Mesh *mesh, uint32 part); // with the state that is set: CallDisplayList of the original
