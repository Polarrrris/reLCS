#pragma once
#include "types.h"

// base::cColourQuantizer: finds the best 16 or 256 colours for a picture. The colours of the picture are counted in a
// tree, sorted along the main axis of their covariance and split where the variance gets smallest, box by box. Tool
// code: nothing in the released game calls it. The names of the class and of cTree16Node are from the table, the rest
// is ours
namespace base {

class cImage;

// A colour in the space the quantizer works in: x brightness, y blue against yellow, z red against cyan
struct sQuantColour {
	double x, y, z, a;

	sQuantColour() {}
	sQuantColour(double x, double y, double z, double a) : x(x), y(y), z(z), a(a) {}
	void Set(double x, double y, double z, double a)
	{
		this->x = x;
		this->y = y;
		this->z = z;
		this->a = a;
	}
	sQuantColour operator+(const sQuantColour &c) const { return sQuantColour(x + c.x, y + c.y, z + c.z, a + c.a); }
	sQuantColour operator-(const sQuantColour &c) const { return sQuantColour(x - c.x, y - c.y, z - c.z, a - c.a); }
	sQuantColour operator*(const sQuantColour &c) const { return sQuantColour(x * c.x, y * c.y, z * c.z, a * c.a); }
	sQuantColour operator*(double f) const { return sQuantColour(x * f, y * f, z * f, a * f); }
	sQuantColour operator/(double f) const
	{
		double inv = 1.0 / f;
		return sQuantColour(x * inv, y * inv, z * inv, a * inv);
	}
	void operator+=(const sQuantColour &c)
	{
		x += c.x;
		y += c.y;
		z += c.z;
		a += c.a;
	}
	void operator-=(const sQuantColour &c)
	{
		x -= c.x;
		y -= c.y;
		z -= c.z;
		a -= c.a;
	}
	void operator/=(double f)
	{
		double inv = 1.0 / f;
		x *= inv;
		y *= inv;
		z *= inv;
		a *= inv;
	}
	double DistanceSquared(const sQuantColour &c) const
	{
		double dy = y - c.y;
		double dz = z - c.z;
		double dx = x - c.x;
		double da = a - c.a;
		return dy * dy + dz * dz + dx * dx + da * da;
	}
	sQuantColour Square() const { return sQuantColour(x * x, y * y, z * z, a * a); }
	double Sum() const { return x + y + z + a; }

	void FromRGB(float alpha, float red, float green, float blue, float gamma); // 0x2E9720
	void ToRGB(float gamma, float &alpha, float &red, float &green, float &blue) const; // 0x2E9C40
};

class cTree16NodeBase {
public:
	int32 unk_0; // 0x00: not used
	uint32 m_index : 4; // 0x04: in the parent
	cTree16NodeBase *m_parent; // 0x08
	cTree16NodeBase *m_children[16]; // 0x0C
	// 0x4C: virtual table

	cTree16NodeBase() : m_parent(nil)
	{
		for (int32 i = 0; i < 16; i++)
			m_children[i] = nil;
	}
	virtual ~cTree16NodeBase() // 0x253B48
	{
		if (m_parent) {
			m_parent->m_children[m_index] = nil;
			m_parent = nil;
		}
	}
	void SetChild(int32 i, cTree16NodeBase *child)
	{
		m_children[i] = child;
		child->m_parent = this;
		child->m_index = i;
	}
};

template<class T> class cTree16Node : public cTree16NodeBase {
public:
	T m_data; // 0x50

	virtual ~cTree16Node() {} // 0x253BA0
	cTree16Node *GetChild(int32 i) { return (cTree16Node *)m_children[i]; }
	cTree16Node *FindOrAdd(int32 a, int32 b, int32 c, int32 d, int32 depth); // 0x253640
};

struct cColourQuantizerTally {
	int32 m_count;
	cColourQuantizerTally() : m_count(0) {}
};

struct sQuantizerEntry {
	sQuantColour m_colour; // 0x00
	int32 m_alpha, m_red, m_green, m_blue; // 0x20
};

class cColourQuantizer {
public:
	int32 m_depth; // 0x00: levels of the tree
	int32 m_alphaBits, m_redBits, m_greenBits, m_blueBits; // 0x04
	float m_gammaIn; // 0x14
	float m_gammaOut; // 0x18
	int32 m_numUsedColours; // 0x1C
	int32 m_numColours; // 0x20
	sQuantizerEntry m_colours[256]; // 0x28
	// 0x3028: for each cell the colours that can be the nearest one, ends with -1; made on first use
	int16 *m_nearest[32][32][32];
	cTree16Node<cColourQuantizerTally> m_tree; // 0x23028

	void ClearTable(); // 0x250678
	// 0x250730
	void AddColour(int32 alpha, int32 red, int32 green, int32 blue, int32 count);
	void AddImage(const cImage &image); // 0x250798
	void Build(int32 numColours); // 0x2524F8
	int32 Find(int32 alpha, int32 red, int32 green, int32 blue); // 0x252ED0
	int32 FindNearest(const sQuantColour &colour); // 0x253028
};

}
