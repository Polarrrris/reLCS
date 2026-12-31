// Textures and texture lists of the renderer library (0x2bb320-0x2bb5d0), as RwTexture and RwTexDictionary of
// RenderWare
#include "rsllib.h"
#include "texlist.h"
#include "modelinfo.h"
#include "pools.h"

static RslTexList *gCurrentTexList = nil; // 3d74b0, name ours
extern RslLinkList gTexLists; // 3d9a00, name ours

RslTexList *
RslTexListGetCurrent()
{
	return gCurrentTexList;
}

RslTexList *
RslTexListSetCurrent(RslTexList *list)
{
	gCurrentTexList = list;
	return list;
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline RslTexture *
TextureFromLink(RslLLLink *link)
{
	return (RslTexture *)((uint8 *)link - 8);
} // name ours

const RslTexList *
RslTexListForAllTextures(const RslTexList *list, RslTexture *(*callback)(RslTexture *, void *), void *data)
{
	RslLLLink *link = list->textures.link.next;
	while (link != &list->textures.link) {
		RslLLLink *next = link->next;
		if (callback(TextureFromLink(link), data) == nil)
			break;
		link = next;
	}
	return list;
}

RslTexture *
RslTexListFindNamedTexture(RslTexList *list, const char *name)
{
	const RslLLLink *end = &list->textures.link;
	for (RslLLLink *link = list->textures.link.next; link != end; link = link->next) {
		RslTexture *texture = TextureFromLink(link);
		if (texture->name && strcasecmp(texture->name, name) == 0)
			return texture;
	}
	return nil;
}

RslTexture *
RslTexListFindHashNamedTexture(RslTexList *list, uint32 key)
{
	const RslLLLink *end = &list->textures.link;
	for (RslLLLink *link = list->textures.link.next; link != end; link = link->next) {
		RslTexture *texture = TextureFromLink(link);
		if (texture->name && CKeyGen::GetUppercaseKey(texture->name) == key)
			return texture;
	}
	return nil;
}

RslTexture *
TextureDefaultFind(const char *name)
{
	if (gCurrentTexList) {
		RslTexture *texture = RslTexListFindNamedTexture(gCurrentTexList, name);
		if (texture == nil) {
			int32 slot = CTexListStore::FindTexListSlot("generic");
			if (slot != -1)
				texture = RslTexListFindNamedTexture(CTexListStore::ms_pTexListPool->GetSlot(slot)->texList, name);
		}
		return texture;
	}
	for (RslLLLink *link = gTexLists.link.next; link != &gTexLists.link; link = link->next) {
		RslTexture *texture = RslTexListFindNamedTexture((RslTexList *)((uint8 *)link - 0x10), name);
		if (texture)
			return texture;
	}
	return nil;
}

RslTexture *
RslTextureRead(const char *name, const char *mask)
{
	RslTexture *texture = TextureDefaultFind(name);
	if (texture) {
		texture->refCount++;
		return texture;
	}
	return nil;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
RslLinkList gTexLists; // 0x3D9A00
