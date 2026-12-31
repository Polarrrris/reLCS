// NativeModel.cpp : 'mdl' chunks -> objects of librw. The structures of the file are those of the original's library
// (game/rsl.h, RslElement.cpp); here they are read by offset, because in `pc` the names belong to librw. Pointers of
// the file are 32 bits wide and have been relocated by Fixup.
#include "rsllib.h"
#include "visibility.h"
#include "render.h"
#include "native.h"
#include "../rw/gfx.h"
#include "../rw/mesh.h"

inline uint32
Get32(const uint8 *p, int32 offset)
{
	return *(const uint32 *)(p + offset);
}
inline uint16
Get16(const uint8 *p, int32 offset)
{
	return *(const uint16 *)(p + offset);
}
inline float
GetF(const uint8 *p, int32 offset)
{
	return *(const float *)(p + offset);
}
inline const uint8 *
GetP(const uint8 *p, int32 offset)
{
	return FromDisc(Get32(p, offset));
}

// Names of nodes belong to nobody: each is kept once, for ever
struct sKeptName {
	sKeptName *next;
	char name[1];
};
static const char *
KeepName(const char *name)
{
	static sKeptName *names[256];
	if (name == nil)
		return nil;
	uint32 key = 0;
	for (const char *s = name; *s; s++)
		key = key * 33 + (uint8)*s;
	sKeptName **list = &names[key & 255];
	for (sKeptName *n = *list; n; n = n->next)
		if (strcmp(n->name, name) == 0)
			return n->name;
	sKeptName *n = (sKeptName *)rwMalloc(sizeof(sKeptName) + strlen(name), 0);
	strcpy(n->name, name);
	n->next = *list;
	*list = n;
	return n->name;
}

cNativeReader::cNativeReader(const void *data, RslTexture *(*findTexture)(const void *))
{
	m_data = (const uint8 *)data;
	m_findTexture = findTexture;
	m_entries = nil;
	m_num = m_space = 0;
}
cNativeReader::~cNativeReader() { rwFree(m_entries); }

void *
cNativeReader::Find(const void *from)
{
	for (int32 i = 0; i < m_num; i++)
		if (m_entries[i].from == from)
			return m_entries[i].to;
	return nil;
}

void
cNativeReader::Add(const void *from, void *to)
{
	if (m_num == m_space)
		m_entries = rwResizeT(sEntry, m_entries, m_space += 64, 0);
	m_entries[m_num].from = from;
	m_entries[m_num++].to = to;
}

RslTAnimTree *
cNativeReader::Tree(const uint8 *from)
{
	RslTAnimTree *tree = (RslTAnimTree *)Find(from);
	if (tree || from == nil)
		return tree;
	int32 num = Get32(from, 0x04);
#ifndef GTA_VCS
	tree = RslTAnimTreeCreate(num, nil, nil, (RslTAnimTreeFlag)Get32(from, 0x00), Get32(from, 0x38));
#else /* GTA_VCS */
	tree = RslTAnimTreeCreate(num, nil, nil, (RslTAnimTreeFlag)Get32(from, 0x00));
#endif /* GTA_VCS */
	Add(from, tree);
	if (tree->matrices)
		for (int32 i = 0; i < num; i++)
			RslMatrixSetIdentity(&tree->matrices[i]);
#ifndef GTA_VCS
	const uint8 *info = GetP(from, 0x30), *frame = from + 0x5C;
	for (int32 i = 0; i < num; i++, info += 8, frame += Get32(from, 0x3C)) {
#else /* GTA_VCS */
	const uint8 *info = GetP(from, 0x30), *frame = from + 0x38;
	for (int32 i = 0; i < num; i++, info += 8, frame += 0x24) {
#endif /* GTA_VCS */
		tree->nodeInfo[i].id = info[0];
		tree->nodeInfo[i].index = info[1];
		tree->nodeInfo[i].flags = info[2];
		tree->nodeInfo[i].frame = (RslNode *)Find(GetP(info, 4));
		memcpy(&RslTAnimTreeGetFrame(tree, i)->q, frame + 8, sizeof(RslQuat) + sizeof(RslV3));
	}
	tree->parentFrame = (RslNode *)Find(GetP(from, 0x34));
	return tree;
}

RslNode *
cNativeReader::NodeTree(const uint8 *from, RslNode *parent, RslNode *root)
{
	gLoadingChunk++;
	RslNode *node = RslNodeCreate();
	gLoadingChunk--;
	Add(from, node);
	memcpy(&node->matrix, from + 0x10, 64);
	memcpy(&node->ltm, from + 0x50, 64);
	if (from[3] & 1)
		node->object.privateFlags |= RslNode::HIERARCHYSYNCLTM;
	if (from[3] & 2)
		node->object.privateFlags |= RslNode::SUBTREESYNCLTM;
#ifndef GTA_VCS
	rw::HAnimData::get(node)->id = Get32(from, 0x9C);
	GetNodePlugin(node)->name = KeepName((const char *)GetP(from, 0xA4));
	GetNodePlugin(node)->treeId = Get32(from, 0xA8);
#else /* GTA_VCS */
	rw::HAnimData::get(node)->id = Get32(from, 0xA0);
	GetNodePlugin(node)->name = KeepName((const char *)GetP(from, 0xA8));
	GetNodePlugin(node)->treeId = Get32(from, 0xAC);
#endif /* GTA_VCS */
	node->object.parent = parent;
	node->root = root ? root : node;
	RslNode **last = &node->child;
	for (const uint8 *child = GetP(from, 0x90); child; child = GetP(child, 0x94)) { // the same order
		*last = NodeTree(child, node, node->root);
		last = &(*last)->next;
	}
	return node;
}

void
cNativeReader::Trees(const uint8 *from) // when all nodes are known
{
#ifndef GTA_VCS
	if (GetP(from, 0xA0))
		rw::HAnimData::get((RslNode *)Find(from))->hierarchy = Tree(GetP(from, 0xA0));
#else /* GTA_VCS */
	if (GetP(from, 0xA4))
		rw::HAnimData::get((RslNode *)Find(from))->hierarchy = Tree(GetP(from, 0xA4));
#endif /* GTA_VCS */
	for (const uint8 *child = GetP(from, 0x90); child; child = GetP(child, 0x94))
		Trees(child);
}

RslMaterial *
cNativeReader::Material(const void *material)
{
	return material ? (RslMaterial *)Find(material) : nil;
}

RslTexture *
cNativeReader::Texture(const uint8 *texture) // a name in most chunks: PatchElementTextures in the original
{
	if (texture == nil)
		return nil;
	RslTexture *t = m_findTexture ? m_findTexture(texture) : RslTextureRead((const char *)texture, nil);
	if (t == nil && m_findTexture == nil)
		DebugPrintf("ERROR FINDING TEXTURE %s\n", texture);
	return t;
}

RslGeometry *
cNativeReader::Geometry(const uint8 *from)
{
	RslGeometry *geometry = RslGeometry::create(0, 0, RslGeometry::NATIVE);
	Add(from, geometry);
	sGeometryPlugin *plugin = GetGeometryPlugin(geometry);
	const uint8 *data = from + 0x20; // sGeometryData
	uint32 num = Get32(data, 0x10) >> 20;
#ifdef GTA_VCS
	if (Get32(data, 0x14) ==
		0xAAAAAAAA) // "fingers.mdl" (GTA3PS2.IMG at 0x1731000): the exporter never wrote this part, the bytes are its
										// unused memory. The original only fails if it is drawn
		num = 0;
#endif /* GTA_VCS */
	plugin->flags = from[2];
	plugin->lightFlags = plugin->vertexFormat = Get32(data, 0x14); // two names of one field
	plugin->size = Get32(data, 0x10) & 0xFFFFF;
	plugin->numMeshes = num;
	memcpy(&plugin->boundingSphere, data, 16);
	memcpy(&plugin->scale, data + 0x28, 12);
	memcpy(&plugin->position, data + 0x34, 12);
	memcpy(&geometry->morphTargets[0].boundingSphere, data, 16);

	const uint8 *materials = GetP(from, 0x0C);
	for (uint32 i = 0; i < Get32(from, 0x10); i++) {
		const uint8 *m = GetP(materials, i * 4);
		RslMaterial *material = Material(m);
		if (material) {
			geometry->matList.appendMaterial(material);
			continue;
		}
		material = RslMaterial::create();
		Add(m, material);
		memcpy(&material->color, m + 4, 4);
		const uint8 *fx = GetP(m, 0x0C);
		if (fx) {
			RslMatFX::setEffects(material, RslMatFX::ENVMAP); // the only one in the files
			RslMatFX *matfx = RslMatFX::get(material);
			matfx->fx[0].env.coefficient = GetF(fx, 8);
			matfx->fx[0].env.tex = Texture(GetP(fx, 4));
			matfx->type = Get32(fx, 0x0C);
		}
		material->texture = Texture(GetP(m, 0));
		geometry->matList.appendMaterial(material);
		material->destroy(); // the list has it now
	}

	const uint8 *skin = GetP(from, 0x18);
	if (skin) {
		RslSkin *s = rwNewT(RslSkin, 1, 0);
		s->init(Get32(skin, 0), 0, 0);
		memcpy(s->inverseMatrices, GetP(skin, 0x0C), s->numBones * 64);
		RslSkin::set(geometry, s);
	}

	gfx::sWorkTime time(gfx::gWork.models);
	gfx::gWork.numModels++;
	// All lists of the geometry -> one buffer of vertices. The original cuts a model into lists because the memory of
	// the vector unit is small (a person: about twenty with the same material); lists that follow each other and look
	// the same become one part here. Not those of 0x47: they are drawn twice each
	const uint8 *lists = data + Get16(data, 0x1A);
	gfx::MeshData all, one;
	gfx::Part *parts = new gfx::Part[num]();
	plugin->meshes = new sGeometryMeshInfo[num];
	const uint32 numLists = num;
	num = 0;
	for (uint32 list = 0; list < numLists; list++) {
		const uint8 *mesh = data + 0x40 + list * 0x30;
		const uint32 i = num;
		plugin->meshes[i].uvScale[0] = GetF(mesh, 0x10);
		plugin->meshes[i].uvScale[1] = GetF(mesh, 0x14);
		plugin->meshes[i].mipmapBias = Get32(mesh, 0x18);
		parts[i].firstIndex = all.indices.size();
		parts[i].numIndices = 0;
		parts[i].material = geometry->matList.materials[Get16(mesh, 0x22)];
		if (!gfx::DecodeDisplayList(lists + Get32(mesh, 0x1C), &one)) {
			DebugPrintf("BAD DISPLAY LIST IN GEOMETRY, mesh %i\n", list);
			num++;
			continue;
		}
		uint32 first = all.vertices.size() + all.skinVertices.size();
		if (first + one.vertices.size() + one.skinVertices.size() > 0xFFFF) {
			DebugPrintf("TOO MANY VERTICES IN GEOMETRY\n");
			num++;
			continue;
		}
		all.vertices.insert(all.vertices.end(), one.vertices.begin(), one.vertices.end());
		all.skinVertices.insert(all.skinVertices.end(), one.skinVertices.begin(), one.skinVertices.end());
		for (uint32 j = 0; j < one.indices.size(); j++)
			all.indices.push_back(one.indices[j] + first);
		parts[i].numIndices = one.indices.size();
		if (i > 0 && plugin->vertexFormat != 0x47 && parts[i - 1].material == parts[i].material &&
			parts[i - 1].firstIndex + parts[i - 1].numIndices == parts[i].firstIndex &&
			memcmp(&plugin->meshes[i - 1], &plugin->meshes[i], sizeof(sGeometryMeshInfo)) == 0)
			parts[i - 1].numIndices += parts[i].numIndices;
		else
			num++;
	}
	plugin->numMeshes = num;
	if (!all.vertices.empty() && !all.skinVertices.empty())
		DebugPrintf("GEOMETRY WITH AND WITHOUT WEIGHTS\n");
	else if (!all.skinVertices.empty())
		geometry->instData = gfx::CreateMesh(
			&all.skinVertices[0], all.skinVertices.size(), &all.indices[0], all.indices.size(), parts, num);
	else if (!all.vertices.empty())
		geometry->instData =
			gfx::CreateMesh(&all.vertices[0], all.vertices.size(), &all.indices[0], all.indices.size(), parts, num);
	delete[] parts;
	return geometry;
}

RslElement *
cNativeReader::Element(const void *element)
{
	const uint8 *from = (const uint8 *)element;
	RslElement *to = (RslElement *)Find(from);
	if (to || from == nil)
		return to;
	gLoadingChunk++;
	to = RslElementCreate();
	gLoadingChunk--;
	Add(from, to);
	RslElementSetFlags(to, from[2]);
	RslElementSetRenderCallBack(to, (RslElementRenderCallBack)FunctionFromDisc(Get32(from, 0x24)));
	RslElementSetModelId(to, (int16)Get16(from, 0x28));
	RslElementSetVisibilityFlags(to, Get16(from, 0x2A));
	const uint8 *node = GetP(from, 0x04);
	if (node) {
		if (Find(node) == nil) { // an element without a group brings its own nodes
			const uint8 *root = node;
			while (GetP(root, 4))
				root = GetP(root, 4);
			NodeTree(root, nil, nil);
			Trees(root);
		}
		RslNode *n = (RslNode *)Find(node);
		int32 flags = n->object.privateFlags, rootFlags = n->root->object.privateFlags;
		RslElementSetNode(to, n);
		n->root->object.privateFlags = rootFlags; // the LTMs of the file stay valid
		n->object.privateFlags = flags;
	}
	RslElementSetTAnimTree(to, Tree(GetP(from, 0x2C)));
	const uint8 *geometry = GetP(from, 0x14);
	if (geometry) {
		RslGeometry *g = (RslGeometry *)Find(geometry);
		if (g)
			RslElementSetGeometry(to, g, 0);
		else {
			g = Geometry(geometry);
			RslElementSetGeometry(to, g, 0);
			g->destroy(); // only the elements hold it
		}
	}
	return to;
}

RslElementGroup *
cNativeReader::Group(const void *from)
{
	const uint8 *g = (const uint8 *)from;
	if (g == nil)
		return nil;
	gLoadingChunk++;
	RslElementGroup *group = RslElementGroupCreate();
	gLoadingChunk--;
	const uint8 *root = GetP(g, 4);
	if (root) {
		group->object.parent = NodeTree(root, nil, nil);
		Trees(root);
	}
	GetElementGroupPlugin(group)->alpha = Get32(g, 0x14);
	if (Get32(g, 0x10))
		GetElementGroupPlugin(group)->visibilityCallback =
			(bool (*)(RslElementGroup *))FunctionFromDisc(Get32(g, 0x10));
	const uint8 *head = g + 8;
	for (const uint8 *link = GetP(head, 0); link != head; link = GetP(link, 0)) { // the same order: at the end
		RslElement *element = Element(link - 0x1C);
		group->atomics.append(&element->inClump);
		element->clump = group;
	}
	return group;
}

RslElement **
NativeElements(const void *elements, int32 num, cNativeReader *reader)
{
	const uint32 *from = (const uint32 *)elements;
	RslElement **to = new RslElement *[num];
	cNativeReader own(elements);
	if (reader == nil)
		reader = &own;
	for (int32 i = 0; i < num; i++)
		to[i] = reader->Element(FromDisc(from[i]));
	return to;
}

void
DestroyNativeElements(RslElement **elements, int32 num, RslNode *keep)
{
	for (int32 i = 0; i < num; i++) {
		if (elements[i] == nil)
			continue;
		RslNode *node = RslElementGetNode(elements[i]);
		RslNode *root = node && node->root != keep ? node->root : nil;
		for (int32 j = i + 1; root && j < num; j++)
			if (elements[j] && RslElementGetNode(elements[j]) && RslElementGetNode(elements[j])->root == root)
				root = nil; // another one still needs it
		RslElementDestroy(elements[i]);
		if (root)
			RslNodeDestroyTree(root);
	}
	delete[] elements;
}
