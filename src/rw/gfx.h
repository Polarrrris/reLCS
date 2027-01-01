// gfx.h : what fakersl needs of the graphics card. Textures and meshes are objects of librw: a rw::Raster and the
// instance data of a rw::Geometry. The state is that of the Graphics Synthesizer: registers as the game writes them.
// gfx.cpp turns them into states of librw and constants of the shaders.
#pragma once
namespace rw {
struct Raster;
struct Material;
namespace gl3 {
struct InstanceDataHeader;
}
}
namespace gfx {
typedef unsigned char Byte;
typedef unsigned short Half;
typedef unsigned int Word;
typedef unsigned long long Long;

typedef rw::Raster Texture; // RslTexture::raster; what the GS wants to know of it is in TextureInfo
struct Surface;  // a picture that can be drawn to and used as texture
typedef rw::gl3::InstanceDataHeader Mesh; // RslGeometry::instData: vertices and indices that stay on the card, with one
										  // entry for each mesh of the geometry

// ----- where the time of a picture goes, for LCS_TIMES (Program.cpp writes it). In cycles of WindowClock
struct sWork {
	Long textures, models, show;
	Word numTextures, numModels;
};
extern sWork gWork;
struct sWorkTime {
	Long &sum, start;
	sWorkTime(Long &s);
	~sWorkTime();
}; // adds the time until the end of the block

// ----- textures (texture.cpp)
struct TextureData {
	const void *pixels; // the levels one after the other, each a quarter of the one before
	const Byte *palette; // RGBA, 16 or 256 colours; alpha 0x80 is 1.0
	Word logWidth, logHeight, depth; // depth: 4 or 8
	Word numLevels; // 1 to 7
	Word swizzled; // bit i: level i is stored in the order of the GS memory
};
// one level as 0xAABBGGRR; out: (width >> level) * (height >> level). Alpha as in the palette, 0 to 255
void DecodeTexture(const TextureData &data, Word level, Word *out);
Texture *CreateTexture(const TextureData &data);
Texture *CreateTexture(Word width, Word height, Word numLevels, const Word *const *levels); // decoded already
void DestroyTexture(Texture *texture);
struct TextureInfo {
	Byte logWidth, logHeight, depth, numLevels, wrapU, wrapV, minAlpha, soft;
}; // as in C_Texture; wrap: 0 repeat, 1 clamp; soft: percent of the pixels that are neither solid nor empty. A plugin
   // of rw::Raster
TextureInfo *GetTextureInfo(Texture *texture);

// ----- pictures that are drawn to
// half: the game has it with 16 bits a pixel; it is kept with 32, but read as 5551.
// rasterWidth, rasterHeight: pixels that it really has, 0: as many as the game thinks. Coordinates, scissor and texture
// coordinates stay those of the game
Surface *CreateSurface(
	Word width, Word height, bool half = false, Word rasterWidth = 0, Word rasterHeight = 0, Word samples = 1);
void DestroySurface(Surface *surface);
void GetSurfaceSize(const Surface *surface, Word *width, Word *height);
void GetRasterSize(const Surface *surface, Word *width, Word *height);
void GetSurfaceScale(const Surface *surface, float *x, float *y); // pixels for one of the game
bool ReadSurface(
	Surface *surface, Word *pixels); // GetRasterSize pixels, 0xAABBGGRR, upper line first; waits for the card
void ClearSurface(Surface *surface, Word colour, bool depth); // depth: to 0, the farthest
void ClearDepth(Surface *surface);
bool ShowSurface(Surface *drawn, Surface *shown); // shown gets what is in drawn, without a copy; false: not possible

// ----- state
struct State { // registers of one context of the GS, and the two that exist once
	Long test, alpha, zbuf, frame, clamp, tex0, tex1, scissor;
	Long fogColour;
	Word prim; // bits TME 0x10, FGE 0x20, ABE 0x40 count
	Texture *texture; // what tex0 means; both nil: white
	Surface *textureSurface;
	Surface *target;
};

// ----- drawing
enum Primitive {
	LINES,
	LINE_STRIP,
	TRIANGLES,
	TRIANGLE_STRIP,
	TRIANGLE_FAN,
	BLUR
}; // one round of the bloom in one draw: the whole target becomes the sum of seven layers of state.textureSurface. Four
   // vertices, one for each move: s, t: the move in pixels; colour[0]: brightness of a layer; z: what is taken off the
   // source first (0 to 255)
struct ScreenVertex {
	float x, y, z, fog;
	float s, t, q;
	Byte colour[4];
}; // x, y in pixels of the target, z of the GS: 0 far, 0xFFFFFF near; fog 255: none
void DrawScreen(const State &state, Primitive primitive, const ScreenVertex *vertices, Word numVertices,
	const Half *indices, Word numIndices);

// Vertices of models as they are on the disc (mesh.h decodes them)
struct MeshVertex {
	short position[4];
	Byte uv[4];
	Byte colour[4];
	signed char normal[4];
}; // the 4th of position: not used
struct SkinVertex {
	MeshVertex v;
	float weights[4];
	Byte bones[4];
};
struct WaterVertex {
	float position[3], uv[2], normal[3];
}; // normal: 1.0 is 1.0
struct PlainVertex {
	MeshVertex v;
	float uv[2];
}; // the real s, t: v.uv and the matrix of the constants are not used.
struct WorldVertex {
	float position[3], uv[2];
	Byte colour[4];
}; // of the city, all in one system of coordinates (CityPages.cpp)
struct Part {
	Word firstIndex, numIndices;
	rw::Material *material;
	Word group;
}; // triangles; the material is only kept, not counted. group: 0 or parts that lie one after the other and look the
   // same
Mesh *CreateMesh(const MeshVertex *vertices, Word numVertices, const Half *indices, Word numIndices, const Part *parts,
	Word numParts);
Mesh *CreateMesh(const SkinVertex *vertices, Word numVertices, const Half *indices, Word numIndices, const Part *parts,
	Word numParts);
Mesh *CreateMesh(const PlainVertex *vertices, Word numVertices, const Half *indices, Word numIndices, const Part *parts,
	Word numParts);
Mesh *CreateMesh(const WaterVertex *vertices, Word numVertices, const Half *indices, Word numIndices, const Part *parts,
	Word numParts);
void DestroyMesh(Mesh *mesh); // also when it was drawn in this picture

enum Stage { // parts of the vertex program, as in the lists of stages of the original
	STAGE_COLOUR = 1, // 0x2074C0: colour of the vertex * ambient + diffuse
	STAGE_LIGHTS = 2, // 0x272838, 0x272D28: normals and four lights
	STAGE_REFLECTION = 4, // 0x2E2C38: texture coordinates from the normal
	STAGE_FADE = 8, // 0x2D9BC0: one colour, alpha by the distance
	STAGE_SKIN = 0x10 // 0x1532E8
};
enum { MAX_BONES = 64 };
struct Constants { // matrices: four columns with x, y, z, w
	float toScreen[16]; // position -> x, y in pixels of the target and z of the GS, all times w
	float positionScale[4], positionOffset[4];
	float uv[3][4]; // rows of the texture matrix: u, v, 1 -> s, t
	float fogScale, fogOffset; // F = w * scale + offset, 0 to 255
	float nearZ, farZ; // w of the planes at which the original cuts
	float colour[4]; // SetMaterialColour, 0 to 255: used where no stage makes a colour
	float ambient[4], diffuse[4], maximum[4]; // STAGE_COLOUR
	float lightDirs[3][4]; // STAGE_LIGHTS: x, y, z of the normal (128 is 1.0) -> brightness of the four lights
	float lightColours[4][4], lightAmbient[4], lightMaximum[4]; // already times the colour of the material
	float reflection[3][4]; // STAGE_REFLECTION: normal -> x, y; 0.5 is added
	float fadeColour[4], fade[4]; // STAGE_FADE: slope, offset, smallest, largest
	const float *bones; // STAGE_SKIN: numBones matrices
	Word numBones;
};
void DrawMesh(const State &state, Word stages, const Constants &constants, Mesh *mesh, Word part);
// For lists that are drawn several times (Replay.cpp): several parts of a mesh as one draw
struct Range {
	Word firstIndex, numIndices, group;
	bool solid, full, layer;
	short low[3], high[3];
}; // low, high: box around the vertices, as they are stored
// layer: lies on another part of its mesh, at the same depth, so it has to come after that one
// solid: hides what is behind it, so the order with others does not matter; full: no alpha from the vertices
Range GetRange(State *state, Word stages, const Constants &constants, Mesh *mesh,
	Word part); // state: what is not needed is switched off
bool JoinRange(Range *range, const Range &next); // false: not possible
// The state of a draw of the city, worked out once and kept until its texture goes. -1: not possible, DrawMesh has to
// do it. The colour of the fog is not part of it
int MakeLook(const State &state, Word stages, const Constants &constants, const Mesh *mesh, bool full);
void StartLooks(); // before the first MakeLook of a tick
// The parts of a mesh remember their look, as reVC prepares its models when they are loaded. base: number of what the
// parts of a model have in common, all but the texture; -1: not possible
int FindBase(const State &state, Word stages, const Constants &constants);
bool FindPart(Mesh *mesh, Word part, int base, Texture *texture, int *look, Range *range);
void KeepPart(Mesh *mesh, Word part, int base, Texture *texture, int look, const Range &range);
enum { LOOK_ROWS = 10, CITY_ROWS = LOOK_ROWS + 1 }; // the last one: colour of the fog
void GetLookConstants(float (*rows)[4], const State &state,
	const Constants &constants); // CITY_ROWS: what of the constants counts there, without toScreen
void DrawLook(int look, const float *toScreen, const float (*rows)[4], Mesh *mesh, const Range &range);
// Vertices of many meshes in one buffer, and their indices written new for each picture: DrawLook for all parts with
// one look
Mesh *CreateWorldPage(Word numVertices);
void SetWorldVertices(Mesh *page, Word first, const WorldVertex *vertices, Word num);
void SetWorldIndices(const Half *indices,
	Word num); // for the draws after it, until the next call; those of the four calls before stay whole
Word LooksVersion(); // another one: some looks or bases are gone
void DrawLookOfPage(int look, const float *toScreen, const float (*rows)[4], Mesh *page, Word first, Word num);

// ----- the device (gfx.cpp)
enum Effect {
	EFFECT_BLOOM = 1,
	EFFECT_LAYERS = 2,
	EFFECT_TRAILS = 4
}; // drawn and switched by librw: PS2FX_... in rwgl3.h
bool HasEffect(Effect which);
void SetEffects(Word effects); // from the next draw on
// registerPlugins: plugins of the objects of librw, or nil; effects: Effect, what the player wants of the effects over
// the whole picture
struct InitParams {
	const char *title;
	Word width, height;
	void (*registerPlugins)();
	Word effects;
};
bool Init(const InitParams &params);
void Shutdown();
// How the finished picture gets into the window; without a call it fills the window. The softening and the 16 bit are
// those of librw (PS2 mode, only its output)
struct Output {
	Word shownWidth, shownHeight; // the part of the window that it fills, in the middle; 0: all of it
	Word width, height; // of the picture
	bool sharp; // scaled without smoothing
	int softening; // 1: neighbouring lines are blended as by the video output of the PS2, 2: and shown as on a
				   // television
	Word columns, lines; // of the picture on the PS2, the measure for the softening
	bool colours16; // dithered 16 bit
};
void SetOutput(const Output &output); // from the next EndFrame on
float GetScreenRate(); // pictures a second that the screen shows, 0: not known
void EndFrame(Surface *picture, bool vsync = false); // shows it. vsync: waits for the screen
void GetWindowSize(Word *width, Word *height); // in pixels
void SetFullscreen(bool on);
bool HasDesktop(); // false: there is no window, the program has the screen for itself
void GetDesktopSize(Word *width, Word *height); // what a window can have
void SetWindowSize(Word width, Word height); // in the middle of the screen
bool IsFullscreen();
struct Counters {
	Word draws, uploads, notSupported, copies, marks, targets, complete;
}; // copies: whole pictures; marks: MarkAlpha; targets: changes of the target; complete: draws that the short shaders
   // could not do
float PipelineTime(); // ms since Init
bool HasOwnMemory(); // the graphics card: a real card, not a part of the processor
extern Counters gCounters; // since Init
}
