// Creation and size of a camera (0x113478-0x113538), as camera.cpp of the skeleton of RenderWare
#include "types.h"
#include "rsl.h"
#include "skeleton.h"
RslCamera *RslCameraCreate();
RslCamera *RslCameraSetNode(RslCamera *camera, RslNode *node);
RslCamera *RslCameraSetViewWindow(RslCamera *camera, const RslV2 *window);
struct RslRect {
	int32 x, y, w, h;
};

void
CameraSize(RslCamera *camera, void *r, float viewWindow, float aspectRatio)
{
	RslRect *rect = (RslRect *)r;
	if (camera) {
		RslV2 window;
		RslRect r;
		if (rect == nil) {
			r.w = 640;
			r.h = 448;
			r.y = 0;
			r.x = 0;
			rect = &r;
		}
		REPLAY(if (aspectRatio > 16.0f / 9.0f + 0.01f) viewWindow *=
			aspectRatio * (9.0f / 16.0f);) // wider than the game knows: more at the sides, not less above
		window.x = viewWindow;
		window.y = viewWindow / aspectRatio;
		RslCameraSetViewWindow(camera, &window);
		RslGlobal.maximumWidth = rect->w;
		RslGlobal.maximumHeight = rect->h;
	}
}

RslCamera *
CameraCreate(int32 width, int32 height, int32 depth)
{
	RslCamera *camera = RslCameraCreate();
	RslCameraSetNode(camera, RslNodeCreate());
	return camera;
}
