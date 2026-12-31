// Skins of the renderer library (0x3332c0-0x333858), as RpSkin of RenderWare
#include "rsllib.h"

struct RslSkin {
	int32 numBones;
	uint8 unk_4[8];
	RslMatrix *skinToBoneMatrices;
}; // only the start

RslSkin *
RslSkinGeometryGetSkin(RslGeometry *geometry)
{
	return geometry->skin;
}
int32
RslSkinGetNumBones(RslSkin *skin)
{
	return skin->numBones;
}
RslMatrix *
RslSkinGetSkinToBoneMatrices(RslSkin *skin)
{
	return skin->skinToBoneMatrices;
}
RslTAnimTree *
RslSkinElementGetTAnimTree(const RslElement *element)
{
	return element->animTree;
}
