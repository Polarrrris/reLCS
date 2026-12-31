// RslElementGroup.cpp : element groups on rw::Clump. New elements stand at the head of the list, as in the original
// (librw appends)
#include "rsllib.h"
#include "visibility.h"
#include "native.h"

bool DefaultElementGroupVisibilityCB(RslElementGroup *group);
#include "gameside.h"

RslElementGroup *
RslElementGroupCreate()
{
	RslElementGroup *group = RslElementGroup::create();
	sElementGroupPlugin *plugin = GetElementGroupPlugin(group);
	plugin->visibilityCallback = DefaultElementGroupVisibilityCB;
	plugin->alpha = 255;
	plugin->animBlend = nil;
	plugin->place = HeapPlace(GROUP_PLACE);
	return group;
}

bool
RslElementGroupDestroy(RslElementGroup *group)
{
	if (RslElementGroupGetAnimBlend(group)) {
		RslAnimBlendElementGroupRemoveAllAssociations(group);
		RslElementGroupGetAnimBlend(group)->~CAnimBlendElementGroupData(); // made by the game, so it goes back to its
																		   // heap (platform.h, LCS_SYSTEM_NEW)
		FreeGameMemory(RslElementGroupGetAnimBlend(group));
	}
	FORLIST(link, group->atomics)
	RslElementDestroy(RslElement::fromClump(link));
	RslNode *node = RslElementGroupGetNode(group);
	if (node)
		RslNodeDestroyTree(node);
	group->object.parent = nil;
	group->destroy();
	return true;
}

RslElementGroup *
RslElementGroupForAllElements(RslElementGroup *group, RslElement *(*callback)(RslElement *, void *), void *data)
{
	FORLIST(link, group->atomics)
	if (callback(RslElement::fromClump(link), data) == nil)
		return group;
	return group;
}

void
RslElementGroupRender(RslElementGroup *group)
{
	FORLIST(link, group->atomics)
	{
		RslElement *element = RslElement::fromClump(link);
		if (RslElementGetFlags(element) & rslELEMENTRENDER) {
			RslNodeGetLTM(RslElementGetNode(element));
			RslElementRender(element);
		}
	}
}

RslElementGroup *
RslElementGroupAddElement(RslElementGroup *group, RslElement *element)
{
	group->atomics.add(&element->inClump);
	element->clump = group;
	return group;
}

RslElementGroup *
RslElementGroupRemoveElement(RslElementGroup *group, RslElement *element)
{
	element->inClump.remove();
	element->clump = nil;
	return group;
}

RslElementGroup *
#ifndef GTA_VCS
RslElementGroupDuplicate(
	RslElementGroup *source) // rw::Clump::clone would keep the order of the elements, the original turns it round
#else /* GTA_VCS */
RslElementGroupDuplicate(RslElementGroup *source,
	bool copyGeometry) // rw::Clump::clone would keep the order of the elements, the original turns it round
#endif /* GTA_VCS */
{
	RslElementGroup *group = RslElementGroupCreate();
	group->object.parent = Rsl_NodeDuplicateAndLinkDuplicates(RslElementGroupGetNode(source));
	FORLIST(link, source->atomics)
	{
		RslElement *from = RslElement::fromClump(link);
		if (RslElementGetNode(from) == nil)
			break;
#ifndef GTA_VCS
		RslElement *element = RslElementDuplicate(from);
#else /* GTA_VCS */
		RslElement *element = RslElementDuplicate(from, copyGeometry);
#endif /* GTA_VCS */
		RslElementSetNode(element, RslElementGetNode(from)->root); // for the moment the node that was made from it
		RslElementGroupAddElement(group, element);
	}
	Rsl_NodePurgeDuplicate(RslElementGroupGetNode(source));
	GetElementGroupPlugin(group)->visibilityCallback = GetElementGroupPlugin(source)->visibilityCallback;
	return group;
}
