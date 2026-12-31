// RslTexture.cpp : textures and texture lists on rw::Texture and rw::TexDictionary
#include "rsllib.h"
#include "texlist.h"
#include "modelinfo.h"
#include "pools.h"
#include "native.h"
#include "../rw/gfx.h"
#include "replay.h"
#include "../skel/skel.h"

RslTexList *
RslTexListGetCurrent()
{
	return RslTexList::getCurrent();
}
RslTexList *
RslTexListSetCurrent(RslTexList *list)
{
	RslTexList::setCurrent(list);
	return list;
}

const RslTexList *
RslTexListForAllTextures(const RslTexList *list, RslTexture *(*callback)(RslTexture *, void *), void *data)
{
	FORLIST(link, const_cast<RslTexList *>(list)->textures)
	if (callback(RslTexture::fromDict(link), data) == nil)
		break;
	return list;
}

RslTexture *
RslTexListFindNamedTexture(RslTexList *list, const char *name)
{
	FORLIST(link, list->textures)
	{
		RslTexture *texture = RslTexture::fromDict(link);
		if (strcasecmp(texture->name, name) == 0)
			return texture;
	}
	return nil;
}

RslTexture *
RslTexListFindHashNamedTexture(RslTexList *list, uint32 key)
{
	FORLIST(link, list->textures)
	{
		RslTexture *texture = RslTexture::fromDict(link);
		if (CKeyGen::GetUppercaseKey(texture->name) == key)
			return texture;
	}
	return nil;
}

RslTexture *
TextureDefaultFind(const char *name)
{
	RslTexList *current = RslTexList::getCurrent();
	if (current == nil)
		return nil; // the original looks into a list of all lists then; nothing is ever put into it
	RslTexture *texture = RslTexListFindNamedTexture(current, name);
	if (texture == nil) {
		int32 slot = CTexListStore::FindTexListSlot("generic");
		if (slot != -1 && CTexListStore::ms_pTexListPool->GetSlot(slot)->texList)
			texture = RslTexListFindNamedTexture(CTexListStore::ms_pTexListPool->GetSlot(slot)->texList, name);
	}
	return texture;
}

RslTexture *
RslTextureRead(const char *name, const char *mask)
{
	RslTexture *texture = TextureDefaultFind(name);
	if (texture)
		texture->addRef();
	return texture;
}

// The textures leave the list; one that a material or a sprite still holds lives on until that lets go of it
void
RslTexListDestroy(RslTexList *list)
{
	FORLIST(link, list->textures)
	{
		RslTexture *texture = RslTexture::fromDict(link);
		if (texture->refCount == 1) { // goes now; what was drawn with it in this tick may still have to be shown
			LaterDestroyTexture(texture->raster);
			texture->raster = nil;
		}
	}
	list->destroy();
}

// ----- from the chunk; layouts of game/rsl.h and C_Texture in display.h
#ifndef GTA_VCS
struct sDiscTexture {
	uint32 data, flags;
};
#else /* GTA_VCS */
struct sDiscTexture {
	uint32 unk_0, unk_4, data, flags;
}; // VCS: two words in front; the second one says how the texture moves (sLevelTexture in WorldStream.cpp)
#endif /* GTA_VCS */
struct sDiscRslTexture {
	uint32 raster, list, next, prev;
	char name[32], mask[32];
	int32 refCount;
};

RslRaster *
NativeRaster(const void *pixels, uint32 flags)
{
	gfx::TextureData d;
	d.pixels = pixels;
	d.logWidth = flags & 63;
	d.logHeight = flags >> 6 & 63;
	d.depth = flags >> 12 & 63;
	d.numLevels = flags >> 20 & 15; // the large picture counts as well
	if (d.numLevels < 1)
		d.numLevels = 1;
	d.swizzled = flags >> 24;
	uint32 size = (d.depth << (d.logWidth + d.logHeight)) >> 3, all = 0;
	for (uint32 i = 0; i < d.numLevels; i++)
		all += size >> 2 * i;
	d.palette = (const uint8 *)pixels + all;
	gfx::sWorkTime time(gfx::gWork.textures);
	gfx::gWork.numTextures++;
	const uint64 from = StopClock();
	RslRaster *raster = gfx::CreateTexture(d);
	gStops.textures += StopClock() - from;
	gStops.numTextures++;
	gfx::TextureInfo *info = gfx::GetTextureInfo(raster);
	info->depth = d.depth;
	info->wrapU = flags >> 18 & 1;
	info->wrapV = flags >> 19 & 1;
	return raster;
}

RslTexList *
NativeTexList(const void *data, void *chunk, void (*callback)(const void *, RslTexture *))
{
	RslTexList *list = RslTexList::create();
	GetTexListPlugin(list)->chunk = chunk;
	const uint32 *head = (const uint32 *)((const uint8 *)data + 8); // RslTexList::textures
	for (const uint32 *link = (const uint32 *)FromDisc(*head); link != head; link = (const uint32 *)FromDisc(*link)) {
		const sDiscRslTexture *from = (const sDiscRslTexture *)((const uint8 *)link - 8);
		const sDiscTexture *raster = (const sDiscTexture *)FromDisc(from->raster);
		RslTexture *texture = RslTexture::create(raster ? NativeRaster(FromDisc(raster->data), raster->flags) : nil);
		memcpy(texture->name, from->name, sizeof(texture->name));
		memcpy(texture->mask, from->mask, sizeof(texture->mask));
		list->add(texture); // at the end: the order of the file
		if (callback)
			callback(from, texture);
	}
	return list;
}
