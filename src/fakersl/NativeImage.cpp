// NativeImage.cpp : the resource image (GAME.DTZ) holds some objects of the renderer library ready to use, unlike the
// other chunks with their textures
#ifndef GTA_VCS
// linked instead of named: texture lists (hud, generic, particle, race_arrow), the models of the wheels, the groups of
// the 3d markers, and pointers from the lights among the 2d effects to textures (tmp/fk/dtz.py lists every pointer of
// the file to such an object). They are replaced where they stand
#else /* GTA_VCS */
// linked instead of named: texture lists (fsfonts, hud, generic, particle), the models of the wheels, the groups of the
// 3d markers, and pointers from the lights among the 2d effects to textures (tmp/dtz.py lists every pointer of the file
// to a texture: 1258 of lights, 32 of materials of the wheels and of the markers 1, 2, 3, 6, 7 and 8). They are
// replaced where they stand
#endif /* GTA_VCS */
#include "modelinfo.h"
#include "effect2d.h"
#include "pools.h"
#include "chunk.h"
#include "3dmarkers.h"
#include "native.h"

struct sTexturePair {
	const void *from;
	RslTexture *to;
};
static sTexturePair *gPairs;
static int32 gNumPairs;

static RslTexture *
FindTexture(const void *from)
{
	for (int32 i = 0; i < gNumPairs; i++)
		if (gPairs[i].from == from) {
			gPairs[i].to->addRef();
			return gPairs[i].to;
		}
	if (from)
		DebugPrintf("RESOURCE IMAGE: UNKNOWN TEXTURE\n");
	return nil;
}

static void
AddTexture(const void *from, RslTexture *to)
{
	if (gNumPairs % 64 == 0)
		gPairs = rwResizeT(sTexturePair, gPairs, gNumPairs + 64, 0);
	gPairs[gNumPairs].from = from;
	gPairs[gNumPairs++].to = to;
}

void
NativeResourceImage(CPool<TexListDef, TexListDef> *texLists, CBaseModelInfo **models, uint32 numModels,
	C2dEffect *effects, uint32 numEffects, void *markers)
{
	for (int32 i = 0; i < texLists->GetSize(); i++) {
		TexListDef *def = texLists->GetSlot(i);
		if (def && def->texList)
			def->texList = NativeTexList(def->texList, (base::sChunkHeader *)def->texList - 1, AddTexture);
	}
	cNativeReader reader(nil, FindTexture);
	for (uint32 i = 0; i < numModels; i++)
		if (models[i] && models[i]->IsSimple()) {
			CSimpleModelInfo *mi = (CSimpleModelInfo *)models[i];
			if (mi->m_elements)
				mi->m_elements = NativeElements(mi->m_elements, mi->m_numElements, &reader);
		}
	for (uint32 i = 0; i < numEffects; i++)
		if (effects[i].type == 0) { // light: corona and shadow, 0x30 and 0x34 of the file
			uint8 *light = (uint8 *)&effects[i];
			uint32 names[2];
			memcpy(names, light + 0x30, sizeof(names));
			RslTexture *textures[2] = { FindTexture(FromDisc(names[0])), FindTexture(FromDisc(names[1])) };
			memcpy(light + 0x30, textures,
				sizeof(textures)); // 64 bits: the second one then lies at 0x38, the type keeps its size
		}
	void **groups = (void **)markers; // C3dMarkers::m_pRslElementGroupArray
#ifndef GTA_VCS
	for (int32 i = 0; i <= MARKERTYPE_CYLINDER; i++)
#else /* GTA_VCS */
	for (int32 i = 0; i <= MARKERTYPE_8; i++)
#endif /* GTA_VCS */
		groups[i] = reader.Group(groups[i]);
	rwFree(gPairs);
	gPairs = nil;
	gNumPairs = 0;
}
