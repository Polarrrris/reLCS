// RslElement.cpp : elements on rw::Atomic. Drawing: ModelPipeline.cpp
#include "rsllib.h"
#include "visibility.h"
#include "streaming.h"
#include "native.h"

rw::ObjPipeline *GetModelPipeline();	// ModelPipeline.cpp

RslElement *
RslElementCreate()
{
	RslElement *element = RslElement::create();
	element->object.object.flags = rslELEMENTRENDER;
	RslElementSetRenderCallBack(element, nil);
	element->pipeline = GetModelPipeline();
	GetElementPlugin(element)->place = HeapPlace(ELEMENT_PLACE);
	return element;
}

RslElement *
RslElementSetGeometry(RslElement *element, RslGeometry *geometry, uint32 flags)
{
	if(geometry != element->geometry)
		element->setGeometry(geometry, RslElement::SAMEBOUNDINGSPHERE);	// the node is not marked
	if(geometry)
		element->boundingSphere = *RslGeometryGetBoundingSphere(geometry);
	return element;
}

RslElement *
RslElementDuplicate(RslElement *source)	// render callback, flags, geometry, tree, model and visibility go along; group and node do not
{
	return source->clone();
}

bool
RslElementDestroy(RslElement *element)
{
	if(element->clump)
		RslElementGroupRemoveElement(element->clump, element);
	RslObjectHasNodeSetNode(element, nil);
	element->destroy();
	return true;
}

RslElement *
RslElementSetNode(RslElement *element, RslNode *node)
{
	RslObjectHasNodeSetNode(element, node);
	return element;
}

const RslSphere *RslElementGetBoundingSphere(RslElement *element) { return RslGeometryGetBoundingSphere(element->geometry); }
