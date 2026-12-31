// RslCamera.cpp : cameras on rw::Camera. Nothing of its own drawing is used: BeginUpdate sets the matrices and
// registers in the order of the original
#include "rsllib.h"
#include "matrix.h"
#include "display.h"
#include "render.h"
#include "draw.h"

static RslCamera *gpCurrentCamera = nil;
int32 gVideoMemoryStart, gVideoMemoryStart2, gClutMemory,
	gFreeTextureMemory; // of the GS; only game code that counts textures reads them
bool gTopsyTurvyCheat = false;
float gMipmapBias PC_NAME("gMipmapBias"), gMipmapBiasOpaque, gMipmapBiasTransparent;
uint32 gFogColour;
#include "gameside.h"
void gpuReleaseReferences();
void SetEnvironmentVectors();
void EnablePicture(int32 on);
RslCamera *RslCameraSetNode(RslCamera *camera, RslNode *node);
RslNode *RslCameraGetNode(const RslCamera *camera);
float RslCameraGetFogDistance(const RslCamera *camera);
int32 GetDrawnPictureAddress();
int32 GetScreenX();
void ResetGsContexts(uint32 picturePage, uint32 depthPage);
void UpdateViewProjection();

void
SetViewOffset(const CVector &offset)
{
	RslMatrix *m = RslNodeGetLTM(RslCameraGetNode(Scene.camera));
	CVuVector position(m->pos.x + offset.x, m->pos.y + offset.y, m->pos.z + offset.z, 1.0f);
	CVuVector axes[3] = { CVuVector(-m->right.x, -m->right.y, -m->right.z, 0.0f),
		CVuVector(m->up.x, m->up.y, m->up.z, 0.0f), CVuVector(m->at.x, m->at.y, m->at.z, 0.0f) };
#ifndef GTA_VCS
	SetViewMatrix(axes, &position, offset);
#else /* GTA_VCS */
	SetViewMatrix(axes, &position);
#endif /* GTA_VCS */
	UpdateViewProjection();
}

RslCamera *
RslCameraBeginUpdate(RslCamera *camera)
{
	gpCurrentCamera = camera;
	if (camera->nearPlane < 0.1f)
		camera->nearPlane = 0.1f;
	sDisplayRect rect = { 0.0f, 0.0f, 640.0f, 448.0f };
	GetTimeInSeconds();
	gDisplayList.BeginFrame();
	gpuReleaseReferences();
	gDisplayList.SelectBuffer();

	int32 address = GetFreeVideoMemory() << 11;
	gVideoMemoryStart = gVideoMemoryStart2 = address;
	gClutMemory = address + 0x2400;
	int32 textures[2] = { address + 0x2600, address + 0x2600 };
	gFreeTextureMemory = (0xFAAB0 - textures[0]) << 2;
	SetDrawBuffers(textures, nil, nil, nil);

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
	SetFogRange(RslCameraGetFogDistance(camera), camera->farPlane);
#ifndef GTA_VCS
	gMipmapBias = gMipmapBiasOpaque = gMipmapBiasTransparent = camera->viewWindow.x * (1.0f / 640.0f);
#else /* GTA_VCS */
	gMipmapBias = gMipmapBiasOpaque = gMipmapBiasTransparent =
		camera->viewWindow.x * (1.0f / 640.0f) * 0.6f; // 0.6 is new in VCS: larger pictures of the mipmaps
#endif /* GTA_VCS */
	gGSDevice.Flush();
	EnablePicture(1);
	gGSDevice.SetWrap(0, 0);
	return camera;
}

RslCamera *
RslCameraEndUpdate(RslCamera *camera)
{
	gpCurrentCamera = nil;
	EndBatch();
	return camera;
}

RslCamera *
RslCameraCreate()
{
	RslCamera *camera = RslCamera::create();
	camera->nearPlane = 0.05f;
	camera->farPlane = 10.0f;
	camera->fogPlane = 5.0f;
	camera->viewWindow.x = camera->viewWindow.y = 1.0f;
	camera->viewOffset.x = camera->viewOffset.y = 0.0f;
	RslMatrixSetIdentity(&camera->viewMatrix);
	return camera;
}

static void
UpdateNode(RslCamera *camera)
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
	UpdateNode(camera);
	return camera;
}

RslCamera *
RslCameraSetNode(RslCamera *camera, RslNode *node)
{
	camera->object.object.parent = node; // the original does not put it into the list of the node either
	return camera;
}

RslCamera *
RslCameraSetNearClipPlane(RslCamera *camera, float clip)
{
	camera->nearPlane = clip;
	UpdateNode(camera);
	return camera;
}

RslCamera *
RslCameraSetFarClipPlane(RslCamera *camera, float clip)
{
	camera->farPlane = clip;
	UpdateNode(camera);
	return camera;
}

RslMatrix *
RslCameraGetViewMatrix(RslCamera *camera)
{
	return (RslMatrix *)&camera->viewMatrix;
}
RslNode *
RslCameraGetNode(const RslCamera *camera)
{
	return camera->getFrame();
}
float
RslCameraGetNearClipPlane(const RslCamera *camera)
{
	return camera->nearPlane;
}
float
RslCameraGetFarClipPlane(const RslCamera *camera)
{
	return camera->farPlane;
}
const RslV2 *
RslCameraGetViewWindow(const RslCamera *camera)
{
	return &camera->viewWindow;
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
RslCamera *
RslCameraGetCurrent()
{
	return gpCurrentCamera;
}
RslCamera *
RslCameraClear(RslCamera *camera, void *colour, int32 mode)
{
	return camera;
}

RslCamera *
RslCameraShowPixelData(RslCamera *camera, void *window, uint32 flags)
{
	GetTimeInSeconds();
	gDisplayList.EndFrame();
	gpuReleaseReferences();
	return camera;
}

void
RslObjectInitialize(RslObject *object, int32 type)
{
	object->type = type;
	object->parent = nil;
	object->privateFlags = 0;
	object->flags = 0;
}

void
RsSetScreenOffset(int32 x, int32 y)
{
	SetPictureOffset(x, y);
}
