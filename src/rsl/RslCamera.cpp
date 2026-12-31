// Cameras of the renderer library (0x100000-0x100810), as RwCamera of RenderWare
#include "rsllib.h"
#include "matrix.h"
#include "display.h"
#include "render.h"

struct RslCamera { // size 0x90
	RslObject object; // 0x00
	uint8 unk_8[0x18];
	RslMatrix viewMatrix; // 0x20
	RslV2 viewWindow; // 0x60
	RslV2 recipViewWindow; // 0x68
	RslV2 viewOffset; // 0x70
	float nearPlane, farPlane, fogPlane; // 0x78
	RslCamera() : object(4) {}
} __attribute__((aligned(16)));

static RslCamera *gpCurrentCamera = nil; // 0x3CEF04
static float gMipmapBiasScale = 1.0f;  // 0x3CEF18
static float gMipmapBiasScaleOpaque = 1.0f; // 0x3CEF1C
static float gProjectionFarPlane = 2000.0f; // 0x3CEF20
extern int32 gVideoMemoryStart;  // 0x3D9404, names ours; counted in words
extern int32 gClutMemory;  // 0x3D9408
extern float gMipmapBias, gMipmapBiasOpaque; // 0x3D940C
float gMipmapBiasTransparent;  // 0x3D9414
int32 gFreeTextureMemory;  // 0x3D9418
extern uint32 gFogColour;  // 0x3D96C8
extern bool gbInitialisingLanguage;
void gpuReleaseReferences();  // 0x31EBA0
void SetEnvironmentVectors();  // 0x2E8248
void SetPositionRange(float x, float y, float z); // 0x2A1A58
void UpdateViewProjection();  // 0x2A17E0
void EnablePicture(int32 on);  // 0x2D9A60
void PrepareNonBuildingProjMatrix(RslCamera *camera);
float RslCameraGetFogDistance(const RslCamera *camera);

void
SetViewOffset(const CVector &offset) // 0x100000
{
	RslCamera *camera = Scene.camera;
	CVuVector position;
	CVuVector axes[3];
	RslMatrix *matrix = RslNodeGetLTM(RslCameraGetNode(camera));
	position.x = matrix->pos.x + offset.x;
	position.y = matrix->pos.y + offset.y;
	position.z = matrix->pos.z + offset.z;
	position.w = 1.0f;
	axes[0].x = -matrix->right.x;
	axes[0].y = -matrix->right.y;
	axes[0].z = -matrix->right.z;
	axes[0].w = 0.0f;
	axes[1].x = matrix->up.x;
	axes[1].y = matrix->up.y;
	axes[1].z = matrix->up.z;
	axes[1].w = 0.0f;
	axes[2].x = matrix->at.x;
	axes[2].y = matrix->at.y;
	axes[2].z = matrix->at.z;
	axes[2].w = 0.0f;
	SetViewMatrix(axes, &position);
	UpdateViewProjection();
}

RslCamera *
RslCameraBeginUpdate(RslCamera *camera)
{
	gpCurrentCamera = camera;
	if (camera->nearPlane < 0.1f)
		camera->nearPlane = 0.1f;
	PrepareNonBuildingProjMatrix(camera);
	float fog = RslCameraGetFogDistance(camera);
	CVuVector right(1.0f, 0.0f, 0.0f, 0.0f);
	CVuVector up(0.0f, 1.0f, 0.0f, 0.0f);
	CVuVector at(0.0f, 0.0f, 1.0f, 0.0f);
	CVuVector position(0.0f, 0.0f, 0.0f, 0.0f);
	sDisplayRect rect;
	rect.x = 0.0f;
	rect.y = 0.0f;
	rect.w = 640.0f;
	rect.h = 448.0f;
	GetTimeInSeconds();
	gDisplayList.BeginFrame();
	gpuReleaseReferences();
	gDisplayList.SelectBuffer();

	// what is behind the pictures in the memory of the GS is for textures
	int32 textures[2], cluts[2], cluts2[2], smallTextures[2];
	int32 address = GetFreeVideoMemory() << 11;
	gVideoMemoryStart = address;
	address += 0x2000;
	smallTextures[0] = address;
	smallTextures[1] = address;
	address += 0x400;
	cluts[0] = address;
	cluts[1] = address;
	address += 0x100;
	gClutMemory = cluts[1];
	cluts2[0] = address;
	cluts2[1] = address;
	address += 0x100;
	textures[0] = address;
	textures[1] = address;
	gFreeTextureMemory = (0xFAAB0 - address) << 2;
	SetDrawBuffers(textures, cluts, smallTextures, cluts2);

	EnableAlphaBlending(1);
	gGSDevice.Flush();
	SetEnvironmentVectors();
	BeginBatch();
	SetPositionRange(1.0f, 1.0f, 1.0f);
	SetClipping(true);
	SetMinFilter(0, 5);
	SetMagFilter(0, 1);
	if (!gbInitialisingLanguage) {
		SetMinFilter(1, 5);
		SetMagFilter(1, 1);
	}
	SetViewport(&rect, 24, 1728.0f, 1824.0f);
	SetProjection(camera->viewWindow.x, camera->viewWindow.x / camera->viewWindow.y, camera->nearPlane, 2000.0f);
	gCurrentViewOffs = CVector(0.0f, 0.0f, 0.0f);
	SetViewOffset(gCurrentViewOffs);
	uint32 colour = gFogColour;
	SetFogColour((colour & 0xFF) << 16 | (colour & 0xFF00) | (colour >> 16 & 0xFF));
	SetFogRange(fog, camera->farPlane);
	float scale = gMipmapBiasScale / 640.0f;
	float scaleOpaque = gMipmapBiasScaleOpaque / 640.0f;
	gMipmapBias = camera->viewWindow.x * scale;
	gMipmapBiasOpaque = camera->viewWindow.x * scaleOpaque;
	gMipmapBiasTransparent = camera->viewWindow.x * scale;
	gGSDevice.Flush();
	EnablePicture(1);
	gGSDevice.SetWrap(0, 0);
	return camera;
}

void
RsSetScreenOffset(int32 x, int32 y)
{
	SetPictureOffset(x, y);
} // 0x100448

RslCamera *
RslCameraEndUpdate(RslCamera *camera)
{
	gpCurrentCamera = nil;
	EndBatch();
	unk_2A1920();
	ClearDrawDisplayListVerts();
	return camera;
}

RslCamera *
RslCameraCreate()
{
	RslCamera *camera = new RslCamera;
	RslObjectInit(&camera->object, 4);
	camera->nearPlane = 0.05f;
	camera->farPlane = 10.0f;
	camera->fogPlane = 5.0f;
	camera->viewWindow.x = camera->viewWindow.y = 1.0f;
	camera->recipViewWindow.x = camera->recipViewWindow.y = 1.0f;
	camera->viewOffset.x = camera->viewOffset.y = 0.0f;
	RslMatrixSetIdentity(&camera->viewMatrix);
	return camera;
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
UpdateNode(RslCamera *camera) // name ours
{
	RslNode *node = RslCameraGetNode(camera);
	if (node)
		RslNodeUpdateObjects(node);
}

RslCamera *
RslCameraSetViewWindow(RslCamera *camera, const RslV2 *window)
{
	camera->viewWindow = *window;
	if (camera->viewWindow.x == 0.0f)
		camera->viewWindow.x = 1.0f;
	if (camera->viewWindow.y == 0.0f)
		camera->viewWindow.y = 1.0f;
	camera->recipViewWindow.x = 1.0f / camera->viewWindow.x;
	camera->recipViewWindow.y = 1.0f / camera->viewWindow.y;
	UpdateNode(camera);
	return camera;
}

RslCamera *
RslCameraSetNode(RslCamera *camera, RslNode *node)
{
	camera->object.parent = node;
	return camera;
}

RslCamera *
RslCameraSetNearClipPlane(RslCamera *camera, float clip)
{
	camera->nearPlane = clip;
	UpdateNode(camera);
	return camera;
}

RslMatrix *
RslCameraGetViewMatrix(RslCamera *camera)
{
	return &camera->viewMatrix;
}
float
RslCameraGetFarClipPlane(const RslCamera *camera)
{
	return camera->farPlane;
}

RslCamera *
RslCameraSetFarClipPlane(RslCamera *camera, float clip)
{
	camera->farPlane = clip;
	UpdateNode(camera);
	return camera;
}

RslNode *
RslCameraGetNode(const RslCamera *camera)
{
	return camera->object.parent;
}
float
RslCameraGetNearClipPlane(const RslCamera *camera)
{
	return camera->nearPlane;
}

RslCamera *
RslCameraShowPixelData(RslCamera *camera, void *window, uint32 flags)
{
	sDisplayList *list = &gDisplayList;
	ClearDrawDisplayListVerts();
	GetTimeInSeconds();
	gDisplayList.EndFrame();
	gpuReleaseReferences();
	return camera;
}

RslCamera *
RslCameraClear(RslCamera *camera, void *colour, int32 mode)
{
	return camera;
}
RslCamera *
RslCameraSetFogDistance(RslCamera *camera, float distance)
{
	camera->fogPlane = distance;
	return camera;
}
float
RslCameraGetFogDistance(const RslCamera *camera)
{
	return camera->fogPlane;
}
const RslV2 *
RslCameraGetViewWindow(const RslCamera *camera)
{
	return &camera->viewWindow;
}
RslCamera *
RslCameraGetCurrent()
{
	return gpCurrentCamera;
}

void
PrepareNonBuildingProjMatrix(RslCamera *camera) // the result is not used
{
	float matrix[4][4];
	float farPlane = gProjectionFarPlane;
	float nearPlane = camera->nearPlane;
	float recip = 1.0f / (farPlane - nearPlane);
	matrix[0][0] = camera->recipViewWindow.x;
	matrix[0][1] = 0.0f;
	matrix[0][2] = 0.0f;
	matrix[0][3] = 0.0f;
	matrix[1][0] = 0.0f;
	matrix[1][1] = camera->recipViewWindow.y;
	matrix[1][2] = 0.0f;
	matrix[1][3] = 0.0f;
	matrix[2][0] = 0.0f;
	matrix[2][1] = 0.0f;
	matrix[2][2] = -((farPlane + nearPlane) * recip);
	matrix[2][3] = -1.0f;
	matrix[3][0] = 0.0f;
	matrix[3][1] = 0.0f;
	matrix[3][2] = -2.0f * farPlane * nearPlane * recip;
	matrix[3][3] = 0.0f;
}

void
RslObjectInitialize(RslObject *object, int32 type) // 0x100AE8
{
	object->type = type;
	object->privateFlags = 0;
	object->flags = 0;
	object->parent = nil;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
int32 gVideoMemoryStart; // 0x3D9404
int32 gClutMemory; // 0x3D9408
float gMipmapBias; // 0x3D940C
float gMipmapBiasOpaque; // 0x3D9410
uint32 gFogColour; // 0x3D96C8
