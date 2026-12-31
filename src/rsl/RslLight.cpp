// RslLight (0x320938-0x3209bc), as RpLight of RenderWare
#include "types.h"
#include "vector.h"
#include "lights.h"

RslNode *RslNodeUpdateObjects(RslNode *node);

RslLight::RslLight(int type) : object(3) // the type is not used
{
	object.flags = 3;
	radius = 0.0f;
	color.red = color.green = color.blue = color.alpha = 1.0f;
}

void
RslLight::SetRadius(float radius)
{
	this->radius = radius;
	if (object.parent)
		RslNodeUpdateObjects(object.parent);
}
