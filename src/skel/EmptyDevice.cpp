// The window with librw (Vulkan) and nothing in it. Stands in for rw/gfx.cpp until the render layer is there: see
// device.h
#include <rw.h>
#include <SDL.h>
#include <stdio.h>
#include "device.h"
using namespace rw;

static SDL_Window *gWindow;
static Camera *gCamera;

namespace gfx {
bool
Init(const InitParams &params)
{
	EngineOpenParams open = {};
	open.window = &gWindow;
	open.width = params.width;
	open.height = params.height;
	open.windowtitle = params.title;
	if (!Engine::init() || !Engine::open(&open) || !Engine::start()) {
		fprintf(stderr, "librw does not start: %s\n", SDL_GetError());
		return false;
	}
	gCamera = Camera::create();
	gCamera->setFrame(Frame::create());
	gCamera->frameBuffer = Raster::create(params.width, params.height, 0, Raster::CAMERA);
	gCamera->zBuffer = Raster::create(params.width, params.height, 0, Raster::ZBUFFER);
	return true;
}

void
EndFrame(Surface *)
{
	RGBA colour = makeRGBA(0, 32, 64, 255);
	gCamera->clear(&colour, Camera::CLEARIMAGE | Camera::CLEARZ);
	gCamera->beginUpdate();
	gCamera->endUpdate();
	gCamera->showRaster(0);
}

void
Shutdown()
{
	if (gCamera == nil)
		return;
	Frame *frame = gCamera->getFrame();
	gCamera->frameBuffer->destroy();
	gCamera->zBuffer->destroy();
	gCamera->frameBuffer = gCamera->zBuffer = nil;
	gCamera->setFrame(nil);
	frame->destroy();
	gCamera->destroy();
	gCamera = nil;
	Engine::stop();
	Engine::close();
	Engine::term();
}
}
