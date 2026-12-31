// mesh.cpp : reads the lists as the unpacker (VIF1) would. A batch is a strip of triangles; it begins with a vector
// whose z is the number of its vertices and ends with MSCAL 6. The next batch repeats the last two vertices, so each
// batch stands for itself.
#include "mesh.h"
#include <string.h>
namespace gfx {
static Word
Read32(const Byte *p)
{
	return p[0] | p[1] << 8 | p[2] << 16 | (Word)p[3] << 24;
}

struct Batch {
	Word num;
	const Byte *positions, *uvs, *normals, *colours, *weights;
};

static bool
AddBatch(const Batch &b, MeshData *out)
{
	if (b.num < 3)
		return true; // too small for a triangle: nothing to draw
	if (!b.positions)
		return false;
	size_t first = out->vertices.size() + out->skinVertices.size();
	if (first + b.num > 0xFFFF)
		return false;
	for (Word i = 0; i < b.num; i++) {
		MeshVertex v;
		memset(&v, 0, sizeof(v));
		for (int k = 0; k < 3; k++)
			v.position[k] = (short)(b.positions[i * 6 + k * 2] | b.positions[i * 6 + k * 2 + 1] << 8);
		if (b.uvs) {
			v.uv[0] = b.uvs[i * 2];
			v.uv[1] = b.uvs[i * 2 + 1];
		}
		if (b.normals)
			for (int k = 0; k < 3; k++)
				v.normal[k] = (signed char)b.normals[i * 3 + k];
		if (b.colours) {
			Word c = b.colours[i * 2] | b.colours[i * 2 + 1] << 8;
			v.colour[0] = (c & 31) << 3;
			v.colour[1] = (c >> 5 & 31) << 3;
			v.colour[2] = (c >> 10 & 31) << 3;
			v.colour[3] = c >> 15 << 7;
		}
		if (b.weights) {
			SkinVertex s;
			s.v = v;
			for (int k = 0; k < 4; k++) { // the lowest byte is not a part of the weight but bone * 4
				Word w = Read32(b.weights + i * 16 + k * 4);
				s.bones[k] = (w & 0xFF) >> 2;
				memcpy(&s.weights[k], &w, 4);
			}
			out->skinVertices.push_back(s);
		} else
			out->vertices.push_back(v);
	}
	for (Word i = 2; i < b.num; i++) { // the GS does not know a front side; the order still alternates here
		Word a = first + i - 2, c = first + i - 1;
		out->indices.push_back((Half)(i & 1 ? c : a));
		out->indices.push_back((Half)(i & 1 ? a : c));
		out->indices.push_back((Half)(first + i));
	}
	out->batches.push_back(b.num);
	out->hasNormals |= b.normals != 0;
	out->hasColours |= b.colours != 0;
	return true;
}

bool
DecodeStrip(const void *data, Word size, MeshData *out)
{
	const Byte *p = (const Byte *)data, *end = p + size;
	Batch b;
	memset(&b, 0, sizeof(b));
	out->vertices.clear();
	out->skinVertices.clear();
	out->indices.clear();
	out->batches.clear();
	out->hasNormals = out->hasColours = false;
	while (end - p >= 4) {
		Word code = Read32(p), command = code >> 24 & 0x7F, num = code >> 16 & 0xFF;
		p += 4;
		if (command >= 0x60) {  // UNPACK
			if (num == 0)
				num = 256;
			Word n = (command >> 2 & 3) + 1, bits = 32 >> (command & 3), kind = command & 0xF;
			Word bytes = ((kind == 0xF ? num * 2 : num * n * bits / 8) + 3) & ~3;
			if ((Word)(end - p) < bytes)
				return false;
			if (kind == 0xC && num == 1 && !b.positions)
				b.num = Read32(p + 8) & 0x7FFF;  // the head of the batch
			else {
				if (num != b.num)
					return false;
				switch (kind) {
				case 0x9: b.positions = p; break; // three half words
				case 0x6: b.uvs = p; break;  // two bytes
				case 0xA: b.normals = p; break;  // three bytes
				case 0xF: b.colours = p; break;  // 5551
				case 0xC: b.weights = p; break;  // four words
				default: return false;
				}
			}
			p += bytes;
		} else if (command == 0x14) { // MSCAL
			if (!AddBatch(b, out))
				return false;
			memset(&b, 0, sizeof(b));
		} else if (command == 0x20)
			p += 4;   // STMASK
		else if (command == 0x30 || command == 0x31)
			p += 16; // STROW, STCOL
		else if (command == 0 || command == 1 || command == 5 || command == 0x10 || command == 0x11 || command == 0x13)
			; // NOP, STCYCL, STMOD, FLUSH
		else
			return false;
	}
	return out->vertices.empty() || out->skinVertices.empty();
}

bool
DecodeDisplayList(const void *list, MeshData *out)
{
	const Byte *p = (const Byte *)list;
	Word tag = Read32(p);
	if ((tag >> 28 & 7) != 6)
		return false;
	return DecodeStrip(p + 8, 8 + (tag & 0xFFFF) * 16, out); // the upper half of the tag goes to the VIF as well
}
}
