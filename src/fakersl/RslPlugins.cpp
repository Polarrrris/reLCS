// RslPlugins.cpp : the fields that librw does not have, and the plugins of librw that the game needs
#include "rsllib.h"
#include "visibility.h"
#include "../rw/gfx.h"
#include "native.h"
#include "replay.h"
#include "gameside.h"

int32 gNodePluginOffset, gElementPluginOffset, gElementGroupPluginOffset, gGeometryPluginOffset, gTexListPluginOffset;
enum { ID_LCS = 0x4C4353 }; // 'LCS', names of ours

template<class T> static void *
Construct(void *object, rw::int32 offset, rw::int32 size)
{
	memset(PLUGINOFFSET(T, object, offset), 0, sizeof(T));
	return object;
}
template<class T> static void *
Copy(void *to, void *from, rw::int32 offset, rw::int32 size)
{
	*PLUGINOFFSET(T, to, offset) = *PLUGINOFFSET(T, from, offset);
	return to;
}
int32 gLoadingChunk;
void *MainMemoryAllocate(uint32 size);
namespace base {
class cMemoryManager;
}
void *
HeapPlace(uint32 size)
{
	return gLoadingChunk ? nil : MainMemoryAllocate(size);
}
void
FreeHeapPlace(void *place)
{
	if (place)
		FreeGameMemory(place);
}

void
ReserveHeapOfDisplay() // measured in pc-ref: number and mean size of the blocks. Programs of the vector unit, their
						// chains and tables, the queue of the textures, camera, lights
{
	static const struct {
		uint16 num, size;
	} blocks[] = { { 9, 8 }, { 18, 30 }, { 18, 16 }, { 5, 48 }, { 5, 128 }, { 9, 32 }, { 18, 68 }, { 1, 32 },
		{ 1, 28688 }, { 1, 144 }, { 5, 40 } };
	for (uint32 i = 0; i < ARRAY_SIZE(blocks); i++)
		for (uint32 k = 0; k < blocks[i].num; k++)
			MainMemoryAllocate(blocks[i].size);
}

template<class T, uint32 SIZE> static void *
CopyWithPlace(void *to, void *from, rw::int32 offset, rw::int32 size)
{
	T *plugin = PLUGINOFFSET(T, to, offset);
	Copy<T>(to, from, offset, size);
	plugin->place = HeapPlace(SIZE);
	return to;
}

template<class T> static void *
DestructWithPlace(void *object, rw::int32 offset, rw::int32 size)
{
	T *plugin = PLUGINOFFSET(T, object, offset);
	FreeHeapPlace(plugin->place);
	plugin->place = nil;
	return object;
}

static void *
CopyNode(void *to, void *from, rw::int32 offset, rw::int32 size)
{
	CopyWithPlace<sNodePlugin, NODE_PLACE>(to, from, offset, size);
	memset(PLUGINOFFSET(sNodePlugin, to, offset)->treePlace, 0, sizeof(sNodePlugin::treePlace));
	return to;
}

static void *
DestructNode(void *object, rw::int32 offset, rw::int32 size)
{
	for (int32 i = 0; i < 3; i++)
		FreeHeapPlace(PLUGINOFFSET(sNodePlugin, object, offset)->treePlace[i]);
	return DestructWithPlace<sNodePlugin>(object, offset, size);
}

static void *
Destruct(void *object, rw::int32 offset, rw::int32 size)
{
	return object;
}

static void *
ConstructElement(void *object, rw::int32 offset, rw::int32 size)
{
	PLUGINOFFSET(sElementPlugin, object, offset)->modelId = -1;
	PLUGINOFFSET(sElementPlugin, object, offset)->visibilityFlags = 0;
	PLUGINOFFSET(sElementPlugin, object, offset)->place = nil;
	PLUGINOFFSET(sElementPlugin, object, offset)->lowered = 0;
	return object;
}

static void *
DestructGeometry(void *object, rw::int32 offset, rw::int32 size)
{
	RslGeometry *geometry = (RslGeometry *)object;
	delete[] PLUGINOFFSET(sGeometryPlugin, object, offset)->meshes;
	if (geometry->instData) { // made by gfx::CreateMesh
		LaterDestroyMesh((gfx::Mesh *)geometry->instData);
		geometry->instData = nil;
	}
	return object;
}

void
RegisterRslPlugins()
{
	rw::registerSkinPlugin();
	rw::registerHAnimPlugin();
	rw::registerMatFXPlugin();
	gNodePluginOffset =
		RslNode::registerPlugin(sizeof(sNodePlugin), ID_LCS, Construct<sNodePlugin>, DestructNode, CopyNode);
	gElementPluginOffset = RslElement::registerPlugin(sizeof(sElementPlugin), ID_LCS, ConstructElement,
		DestructWithPlace<sElementPlugin>, CopyWithPlace<sElementPlugin, ELEMENT_PLACE>);
	gElementGroupPluginOffset = RslElementGroup::registerPlugin(sizeof(sElementGroupPlugin), ID_LCS,
		Construct<sElementGroupPlugin>, DestructWithPlace<sElementGroupPlugin>, nil);
	gGeometryPluginOffset =
		RslGeometry::registerPlugin(sizeof(sGeometryPlugin), ID_LCS, Construct<sGeometryPlugin>, DestructGeometry, nil);
	gTexListPluginOffset =
		RslTexList::registerPlugin(sizeof(sTexListPlugin), ID_LCS, Construct<sTexListPlugin>, Destruct, nil);
}
