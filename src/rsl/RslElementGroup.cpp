// Element groups of the renderer library (0x31e700-0x31ea98), as RpClump of RenderWare
#include "rsllib.h"
#include "visibility.h"

bool DefaultElementGroupVisibilityCB(RslElementGroup *group); // 2d7a10, name ours

RslElementGroup *
RslElementGroupCreate()
{
	RslElementGroup *group = new RslElementGroup;
	RslObjectInit(&group->object, RSL_ELEMENTGROUP);
	RslLinkListInitialize(&group->elements);
	group->visibilityCallback = DefaultElementGroupVisibilityCB;
	group->alpha = 255;
	group->animBlend = nil;
	return group;
}

static RslElement *
DestroyElement(RslElement *element, void *data) // 31e778, name ours
{
	RslElementDestroy(element);
	return element;
}

bool
RslElementGroupDestroy(RslElementGroup *group)
{
	if (group->animBlend) {
		RslAnimBlendElementGroupRemoveAllAssociations(group);
		delete group->animBlend;
	}
	RslElementGroupForAllElements(group, DestroyElement, nil);
	if (group->object.parent)
		RslNodeDestroyTree(group->object.parent);
	delete group;
	return true;
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline RslElement *
ElementFromLink(RslLLLink *link)
{
	return (RslElement *)((uint8 *)link - 0x1C);
} // name ours

RslElementGroup *
RslElementGroupForAllElements(RslElementGroup *group, RslElement *(*callback)(RslElement *, void *), void *data)
{
	RslLLLink *link = group->elements.link.next;
	const RslLLLink *end = &group->elements.link;
	while (link != end) {
		RslLLLink *next = link->next;
		if (callback(ElementFromLink(link), data) == nil)
			return group;
		link = next;
	}
	return group;
}

void
RslElementGroupRender(RslElementGroup *group)
{
	const RslLLLink *end = &group->elements.link;
	for (RslLLLink *link = group->elements.link.next; link != end; link = link->next) {
		RslElement *element = ElementFromLink(link);
		if (element->object.flags & rslELEMENTRENDER) {
			RslNodeGetLTM(element->object.parent);
			RslElementRender(element);
		}
	}
}

RslElementGroup *
RslElementGroupAddElement(RslElementGroup *group, RslElement *element)
{
	RslLinkListAddLink(&group->elements, &element->link);
	element->group = group;
	return group;
}

RslElementGroup *
RslElementGroupRemoveElement(RslElementGroup *group, RslElement *element)
{
	RslLinkListRemoveLLLink(&element->link);
	element->group = nil;
	return group;
}

struct sDuplicateGroup {
	RslElementGroup *source, *group;
	bool ok;
}; // name ours

RslElement *
ElementGroupElementDuplicateAndAttach(RslElement *source, void *data)
{
	sDuplicateGroup *duplicate = (sDuplicateGroup *)data;
	RslElement *element = RslElementDuplicate(source);
	//! MAYBE: one return at the end is needed for the match
	RslElement *result;
	if (element == nil) {
		duplicate->ok = false;
		result = nil;
	} else if (source->object.parent == nil) {
		RslElementDestroy(element);
		result = nil;
	} else {
		RslElementSetNode(element, source->object.parent->root); // for the moment the node that was made from it
		RslElementGroupAddElement(duplicate->group, element);
		result = source;
	}
	return result;
}

RslElementGroup *
RslElementGroupDuplicate(RslElementGroup *source)
{
	sDuplicateGroup duplicate;
	duplicate.source = source;
	duplicate.group = RslElementGroupCreate();
	if (duplicate.group == nil)
		return nil;
	duplicate.group->object.parent = Rsl_NodeDuplicateAndLinkDuplicates(duplicate.source->object.parent);
	if (duplicate.group->object.parent == nil) {
		RslElementGroupDestroy(duplicate.group);
		return nil;
	}
	duplicate.ok = true;
	RslElementGroupForAllElements(duplicate.source, ElementGroupElementDuplicateAndAttach, &duplicate);
	Rsl_NodePurgeDuplicate(duplicate.source->object.parent);
	if (!duplicate.ok) {
		RslElementGroupDestroy(duplicate.group);
		return nil;
	}
	duplicate.group->visibilityCallback = duplicate.source->visibilityCallback;
	return duplicate.group;
}
