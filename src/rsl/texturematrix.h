// The matrix of the texture coordinates (LCS): RslMatrix with u, v, w. The name is in the Android library
#pragma once
class cTextureMatrix { public:
	float m[3][4];	// 0x00: rows of the matrix; row 2 is the translation (0x20: u, 0x24: v)
	cTextureMatrix();	// 0x338088
	~cTextureMatrix();	// 0x3380C0
	void Set(float scaleU, float offsetU, float scaleV, float offsetV);	// 0x3380E8
};
