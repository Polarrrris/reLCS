// Lights of the scene
#pragma once
#include "vector.h"
enum { NUMEXTRADIRECTIONALS = 3 };
enum { rslLIGHTDIRECTIONAL = 0, rslLIGHTAMBIENT = 1 }; // argument of the constructor, which ignores it
enum { rslLIGHTLIGHTELEMENTS = 1 }; // name after RenderWare's rpLIGHTLIGHTATOMICS
struct RslRGBAReal {
	float red, green, blue, alpha;
};
#ifndef LCS_LIBRW
struct RslLight { // size 0x28
	RslObject object; // 0x00; type 3
	uint8 unk_8[0xC];
	float radius; // 0x14
	RslRGBAReal color; // 0x18
	RslLight(int type); // 0x320938
	void SetRadius(float radius); // 0x320990
	void SetColour(const RslRGBAReal *c) { color = *c; }
	void SetFlags(uint8 flags) { object.flags = flags; }
	void SetNode(RslNode *node) { object.parent = node; }
};
// The game code goes through these, see the end of rsl.h
inline RslLight *
RslLightCreate(int type)
{
	return new RslLight(type);
}
inline void
RslLightSetRadius(RslLight *light, float radius)
{
	light->SetRadius(radius);
}
inline void
RslLightSetColour(RslLight *light, const RslRGBAReal *c)
{
	light->SetColour(c);
}
inline void
RslLightSetFlags(RslLight *light, uint8 flags)
{
	light->SetFlags(flags);
}
inline void
RslLightSetNode(RslLight *light, RslNode *node)
{
	light->SetNode(node);
}
inline uint8
RslLightGetFlags(const RslLight *light)
{
	return light->object.flags;
}
inline RslNode *
RslLightGetNode(const RslLight *light)
{
	return light->object.parent;
}
inline const RslRGBAReal *
RslLightGetColour(const RslLight *light)
{
	return &light->color;
}
#else // rw::Light; the type is not used by the game's library
inline RslLight *
RslLightCreate(int type)
{
	RslLight *light = RslLight::create(type == rslLIGHTAMBIENT ? RslLight::AMBIENT : RslLight::DIRECTIONAL);
	light->setFlags(3);
	return light;
}
inline void
RslLightSetRadius(RslLight *light, float radius)
{
	light->radius = radius;
}
inline void
RslLightSetColour(RslLight *light, const RslRGBAReal *c)
{
	*(RslRGBAReal *)&light->color = *c;
}
inline void
RslLightSetFlags(RslLight *light, uint8 flags)
{
	light->setFlags(flags);
}
inline void
RslLightSetNode(RslLight *light, RslNode *node)
{
	light->object.object.parent = node;
} // the original does not put it into the list of the node either
inline uint8
RslLightGetFlags(RslLight *light)
{
	return light->getFlags();
}
inline RslNode *
RslLightGetNode(const RslLight *light)
{
	return light->getFrame();
}
inline const RslRGBAReal *
RslLightGetColour(const RslLight *light)
{
	return (const RslRGBAReal *)&light->color;
}
#endif
void SetLightsWithTimeOfDayColour();
void LightsCreate();
void WorldReplaceNormalLightsWithScorched(float l);
void AddAnExtraDirectionalLight(const CVector &dir, float red, float green, float blue);
void RemoveExtraDirectionalLights();
void SetAmbientAndDirectionalColours(float f);
void SetBrightMarkerColours(float f); // the tables give it a bool
void ReSetAmbientAndDirectionalColours();
void DeActivateDirectional();
void ActivateDirectional();
void SetFullAmbient();
void SetAmbientColours();
void SetAmbientColoursForPedsCarsAndObjects();
void AndysTurnOffTheLights();
void ApplyAmbientLight(const RslLight *light, bool unk);
void ApplyDirectionalLight(const RslLight *light, uint8 index, bool unk);
void PSPLightsForElement(RslElement *element, bool unk);

// Lights as the display library keeps them; member of the display state. Names ours except LightColourDiffuse, which is
// the table's name for SetDirection
struct tLightVector {
	float x, y, z, w;
} __attribute__((aligned(16)));
class cLightState {
public: // size 0xA0
	CVuVector m_dirs[3]; // 0x00: x of the four lights, y of the four lights, z
	CVuVector m_colours[4]; // 0x30
	CVuVector m_ambient; // 0x70
	CVuVector m_material; // 0x80, w is not set
	int32 m_changed; // 0x90
	cLightState(); // 0x355D58
	~cLightState(); // 0x355E50
	void SetDirection(int32 i, const tLightVector &dir); // 0x355E78
	void SetColour(int32 i, uint8 r, uint8 g, uint8 b); // 0x355F08
	void SetAmbient(uint8 r, uint8 g, uint8 b); // 0x355F80
	void SetMaterial(uint8 r, uint8 g, uint8 b); // 0x355FF0
	void Attach(class cStageList *stages, int32 oneLight); // 0x356030
};
class cShader;
class cStageList;
struct sMaterialState { // size 0x30, names ours
	float ambient[3], alpha; // 0x00
	float diffuse[4];  // 0x10
	float colour[4];  // 0x20
	sMaterialState();  // 0x23E2E8
	~sMaterialState();  // 0x23E360
	void SetAmbient(uint8 r, uint8 g, uint8 b, int32 brighter, int32 unk); // 0x23E388
	void SetDiffuse(uint8 r, uint8 g, uint8 b); // 0x23E428
	void SetAlpha(uint8 alpha); // 0x23E498
	void SetColour(uint8 r, uint8 g, uint8 b, uint8 a); // 0x23E4D8
	void Attach(cStageList *stages); // 0x23E540
};
class cLightingStage; // stages.h
struct sSkinState { // size 0x24, names ours
	uint32 maxMatrices; // 0x00
	RslMatrix *matrices[2]; // 0x04
	uint32 copy;  // 0x0C, bits: the list gets a copy of the matrices
	uint32 numMatrices; // 0x10
	uint32 mask;  // 0x14
	int32 changed;  // 0x18
	uint32 routines[2]; // 0x1C
	sSkinState(uint32 maxMatrices); // 0x23AAA8
	~sSkinState(); // 0x23AB10
	void Attach(cStageList *stages); // 0x23AB38
	void SetMatrices(RslMatrix *matrices, int32 numMatrices, bool copy); // 0x23ABB0
};
struct sDisplayState { // name ours, size 0x2C; made at the first call (0x20C598)
	cShader *shader; // 0x00, colour and texture
	cStageList *stages;
	sMaterialState *material;
	cShader *litShader; // 0x0C, with normals
	cLightState *lights;
	cStageList *litStages;
	cShader *environmentShader; // 0x18, texture coordinates from the normals
	cLightingStage *environment;
	sSkinState *skin; // 0x20
	cShader *skinShader;
	cStageList *skinStages;
	sDisplayState(); // 0x20C598
	~sDisplayState(); // 0x20C890
};
sDisplayState *GetDisplayState(); // 0x20C9A8
