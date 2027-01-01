// shaders.cpp : GLSL. The numbers are those of the original: colours 0 to 255 with 0x80 = 1.0, cut off and not rounded,
// coordinates in 1/16
#include "shaders.h"
namespace gfx {
// ----- pixels: what the GS does with one, in its order (GS User's Manual, chapter 3). Only for what the short shader
// below cannot do
const char *gFragmentSource =
	"#define S_FUNCTION u_pixel[0].x\n" // TFX: 0 modulate, 1 decal, 2 highlight, 3 highlight 2
	"#define S_TEXALPHA u_pixel[0].y\n" // TCC
	"#define S_TEXTURED u_pixel[0].z\n"
	"#define S_FOG u_pixel[0].w\n"
	"#define S_SIZE u_pixel[1].xy\n"
	"#define S_WRAP u_pixel[1].zw\n" // WMS, WMT
	"#define S_REGION u_pixel[2]\n" // MINU, MAXU, MINV, MAXV
	"#define S_LOD u_pixel[3]\n" // 1 << L, K / 16, MXL, fixed
	"#define S_FILTER u_pixel[4].xy\n" // MMAG, MMIN
	"#define S_ALPHASCALE u_pixel[4].z\n" // alpha of the texture: 255, or 128 for pictures; 0: picture with 16 bits a
										  // pixel
	"#define S_CUT u_pixel[4].w\n" // 1: cut at the near and the far plane
	"#define S_TEST u_pixel[5]\n" // ATST, AREF, 0 all pixels / 1 those that pass / 2 those that fail, 1: only alpha >=
								  // 0x80 / 2: only below
	"#define S_FOGCOLOUR u_pixel[6].xyz\n"
	"#define S_BLEND u_pixel[7]\n" // 0 plain, 1 colour * factor, 2 factor in alpha, 3 factor as colour; 1: the card
								   // filters; factor is alpha: 1, fixed: 0; FIX
	"#define S_SCISSOR u_pixel[8]\n"
	"#define S_PLANES u_pixel[9].xy\n"
	"#define S_NEARFOG u_pixel[9].z\n" // at the near plane
	"#define S_EXACT u_pixel[10]\n" // EXACT: A, B, C, D of the register ALPHA
	"#define S_SCALE u_pixel[11].xy\n" // pixels of the target for one of the game
	"#define S_SHIFT u_pixel[11].zw\n" // of the texels, when the texture is a picture with a scale
	"uniform vec4 u_pixel[12];\n"
	"uniform sampler2D tex0;\n"
	"#ifdef EXACT\n"
	"uniform sampler2D tex1;\n" // the target before this draw
	"#endif\n"
	"layout(location = 0) out vec4 fragColor;\n"
	"layout(location = 0) in vec3 v_stq;\n"
	"layout(location = 1) in vec4 v_colour;\n"
	"layout(location = 2) in vec4 v_front;\n" // see Colour
	"layout(location = 3) in vec4 v_sums;\n" // w, 1; -; > 0: a corner is behind the near plane
	"layout(location = 4) in float v_fog;\n"
	"int Wrap(int v, int mode, int size, int low, int high, int level){\n"
	"	if(mode == 0) return v & (size - 1);\n"
	"	if(mode == 1) return clamp(v, 0, size - 1);\n"
	"	if(mode == 2) return max(low >> level, min(high >> level, v));\n"
	"	return (v & (low >> level)) | (high >> level);\n"
	"}\n"
	"ivec4 Texel(ivec2 c, int level){\n"
	"	ivec2 size = max(ivec2(S_SIZE) >> level, ivec2(1));\n"
	"	ivec4 r = ivec4(S_REGION);\n"
	"	c.x = Wrap(c.x, int(S_WRAP.x), size.x, r.x, r.y, level); c.y = Wrap(c.y, int(S_WRAP.y), size.y, r.z, r.w, level);\n"
	"	c = clamp(c, ivec2(0), textureSize(tex0, level) - 1);\n"
	"	vec4 t = texelFetch(tex0, c, level);\n"
	"	if(S_ALPHASCALE == 0.0) return ivec4(ivec3(t.rgb * 255.0 + 0.5) & 0xF8, t.a > 0.998 ? 128 : 0);\n"
	"	return ivec4(t * vec4(255.0, 255.0, 255.0, S_ALPHASCALE) + 0.5);\n"
	"}\n"
	// uv in texels of the level; the weights have 4 bits
	"ivec4 Filter(vec2 uv, int level, bool smoothly){\n"
	"	if(!smoothly) return Texel(ivec2(floor(uv)), level);\n"
	"	ivec2 i = ivec2(floor((uv - 0.5) * 16.0 + 1.0 / 32.0)), f = i & 15;\n"
	"	i >>= 4;\n"
	"	return (Texel(i, level) * ((16 - f.x) * (16 - f.y)) + Texel(i + ivec2(1, 0), level) * (f.x * (16 - f.y)) + Texel(i + ivec2(0, 1), level) * ((16 - f.x) * f.y) + Texel(i + ivec2(1, 1), level) * (f.x * f.y)) >> 8;\n"
	"}\n"
	"ivec4 Sample(){\n"
	"	float q = v_stq.z == 0.0 ? 1e-30 : v_stq.z;\n"
	"	vec2 uv = clamp(v_stq.xy / q * S_SIZE - S_SHIFT, vec2(-1e5), vec2(1e5));\n"
	"	float lod = S_LOD.y;\n"
	"	if(S_LOD.w == 0.0) lod -= log2(abs(q * gl_FragCoord.w)) * S_LOD.x;\n"
	"	if(S_BLEND.y != 0.0) return ivec4(textureLod(tex0, uv / vec2(textureSize(tex0, 0)), S_FILTER.y == 1.0 ? 0.0 : S_FILTER.y == 4.0 ? min(floor(lod + 0.5), S_LOD.z) : min(lod, S_LOD.z)) * vec4(255.0, 255.0, 255.0, S_ALPHASCALE) + 0.5);\n"
	"	uv = floor(uv * 16.0 + 1.0 / 32.0) / 16.0;\n"
	"	int mode = int(S_FILTER.y), last = int(S_LOD.z);\n"
	"	if(!(lod > 0.0)) return Filter(uv, 0, S_FILTER.x != 0.0);\n"
	"	if(mode < 2 || last == 0) return Filter(uv, 0, mode == 1 || mode >= 4);\n"
	"	bool smoothly = mode >= 4;\n"
	"	if(mode == 2 || mode == 4){ int level = min(int(lod + 0.5), last); return Filter(uv / float(1 << level), level, smoothly); }\n"
	"	if(lod >= float(last)) return Filter(uv / float(1 << last), last, smoothly);\n"
	"	int level = int(lod), w = int((lod - float(level)) * 16.0);\n"
	"	ivec4 a = Filter(uv / float(1 << level), level, smoothly), b = Filter(uv / float(2 << level), level + 1, smoothly);\n"
	"	return a + ((b - a) * w >> 4);\n"
	"}\n"
	"bool Compare(int how, int a, int b){\n"
	"	if(how == 0) return false; if(how == 1) return true; if(how == 2) return a < b; if(how == 3) return a <= b;\n"
	"	if(how == 4) return a == b; if(how == 5) return a >= b; if(how == 6) return a > b; return a != b;\n"
	"}\n"
	// Colour and fog are linear on the screen, not in space. The original cuts a triangle at the near plane first: the
	// new corners get the colour that the edge has there and the fog of their distance. The card cuts too, but what it
	// does with noperspective values is not the same everywhere (and GLES has none of them). So the corners in front
	// give (w, w * colour, w * fog, 1), those behind 0: with the weights 1 / w of the interpolation the sums are shares
	// on the screen, and the quotients the mean of the corners in front. From there to the near plane the colour goes
	// over into the one in space with the factor near / w. Exact for triangles that are not cut or have two corners
	// behind the plane, and on the edges of those with one
	"vec4 Colour(){\n"
	"	vec4 c = v_front / v_sums.x;\n"
	"	return v_sums.w > 0.0 ? mix(c, v_colour, min(S_PLANES.x * gl_FragCoord.w, 1.0)) : c;\n"
	"}\n"
	"float Fog(){\n"
	"	float f = v_fog / v_sums.x;\n"
	"	if(!(v_sums.w > 0.0)) return f;\n"
	"	float n = 1.0 / S_PLANES.x, d = n - v_sums.y / v_sums.x;\n"
	"	return d > 1e-6 ? mix(S_NEARFOG, f, clamp((n - gl_FragCoord.w) / d, 0.0, 1.0)) : f;\n"
	"}\n"
	"void main(void){\n"
	"	vec2 at = floor(gl_FragCoord.xy / S_SCALE);\n"
	"	if(at.x < S_SCISSOR.x || at.y < S_SCISSOR.y || at.x > S_SCISSOR.z || at.y > S_SCISSOR.w) discard;\n"
	"	if(S_CUT != 0.0){ float w = 1.0 / gl_FragCoord.w; if(w < S_PLANES.x || w > S_PLANES.y) discard; }\n"
	"	ivec4 c = clamp(ivec4(Colour() + 1.0 / 256.0), 0, 255);\n"
	"	if(S_TEXTURED != 0.0){\n"
	"		ivec4 t = Sample();\n"
	"		int f = int(S_FUNCTION), a = c.a;\n"
	"		if(f == 0){ c.rgb = min(t.rgb * c.rgb >> 7, 255); if(S_TEXALPHA != 0.0) c.a = min(t.a * a >> 7, 255); }\n"
	"		else if(f == 1){ c.rgb = t.rgb; if(S_TEXALPHA != 0.0) c.a = t.a; }\n"
	"		else{ c.rgb = min((t.rgb * c.rgb >> 7) + a, 255); if(S_TEXALPHA != 0.0) c.a = f == 2 ? min(t.a + a, 255) : t.a; }\n"
	"	}\n"
	"	if(S_FOG != 0.0){ int k = clamp(int(Fog() + 1.0 / 256.0), 0, 255); c.rgb = (c.rgb * k + ivec3(S_FOGCOLOUR) * (255 - k)) >> 8; }\n"
	"	if(S_TEST.z != 0.0 && Compare(int(S_TEST.x), c.a, int(S_TEST.y)) != (S_TEST.z == 1.0)) discard;\n"
	"	if(S_TEST.w != 0.0 && (c.a >= 128) != (S_TEST.w == 1.0)) discard;\n"
	"#ifdef EXACT\n" // the whole blending here, cut off as the GS does; the card only writes
	"	ivec4 d = ivec4(texelFetch(tex1, ivec2(gl_FragCoord.xy), 0) * vec4(255.0, 255.0, 255.0, 128.0) + 0.5);\n"
	"	ivec4 e = ivec4(S_EXACT);\n"
	"	ivec3 A = e.x == 0 ? c.rgb : e.x == 1 ? d.rgb : ivec3(0), B = e.y == 0 ? c.rgb : e.y == 1 ? d.rgb : ivec3(0), D = e.w == 0 ? c.rgb : e.w == 1 ? d.rgb : ivec3(0);\n"
	"	int C = e.z == 0 ? c.a : e.z == 1 ? d.a : int(S_BLEND.w);\n"
	"	fragColor = vec4(vec3(clamp(((A - B) * C >> 7) + D, 0, 255)) / 255.0, min(float(c.a) / 128.0, 1.0));\n"
	"	return;\n"
	"#endif\n"
	"	int factor = S_BLEND.z != 0.0 ? c.a : int(S_BLEND.w), kind = int(S_BLEND.x);\n"
	"	float alpha = float(c.a) / 128.0;\n"
	"	if(kind == 1) c.rgb = min(c.rgb * factor >> 7, 255);\n"
	"	else if(kind == 2) alpha = float(factor) / 128.0;\n"
	"	vec3 colour = vec3(c.rgb);\n"
	// The GS cuts off after the multiplication of the blending, the card rounds: up to 1 of 255 more for each layer,
	// 0.5 on average. Subtracting half a step from the source does not help reliably, the precision of the blend unit
	// is too small and different from card to card (tmp/rw/blend.cpp)
	"	fragColor = vec4(kind == 3 ? vec3(float(factor) / 128.0) : colour / 255.0, min(alpha, 1.0));\n"
	"}\n";

// ----- vertices in coordinates of the screen
// A pixel of the GS lies at whole coordinates, one of the card at 0.5
const char *gScreenVertexSource =
	"#ifdef SIMPLE\n"
	"uniform vec4 u_place;\n"
	"#endif\n"
	"uniform vec4 u_target;\n" // 2 / width, 2 / height, half a pixel of the target (0.5: the target has the pixels of
							   // the game)
	"VSIN(0) vec4 in_pos;\n"
	"VSIN(1) vec3 in_stq;\n"
	"VSIN(2) uvec4 in_colour;\n"
	"#ifdef FLAT\n"
	"layout(location = 0) out vec2 v_uv;\n"
	"#else\n"
	"layout(location = 0) out vec3 v_stq;\n"
	"#endif\n"
	"#ifdef FLAT\n"
	"layout(location = 1) out mediump vec4 v_colour;\n"
	"#elif defined(SIMPLE)\n"
	"layout(location = 1) out mediump vec4 v_colour;\n"
	"layout(location = 2) out mediump float v_fog;\n"
	"#else\n"
	"layout(location = 1) out vec4 v_colour;\n"
	"layout(location = 2) out vec4 v_front;\n"
	"layout(location = 3) out vec4 v_sums;\n"
	"layout(location = 4) out float v_fog;\n"
	"#endif\n"
	"invariant gl_Position;\n"
	"void main(void){\n"
	"	vec2 p = u_target.zw == vec2(0.5) ? floor(in_pos.xy * 16.0 + 1.0 / 64.0) / 16.0 + 0.5 : in_pos.xy + u_target.zw;\n"
	// the depth, as in the shader of the models. Above 2^20 are only things on the screen: near 2^24 each step counts,
	// the mask of the radar is one before the map
	"	float z = 1.01893939 - in_pos.z * (1.89393939 / 1048576.0), t = 16777216.0 - in_pos.z;\n"
	"	if(in_pos.z >= 1048576.0) z = min(t, 65536.0) * (0.0625 / 65536.0) + max(t - 65536.0, 0.0) * (0.0625 / 15663104.0) - 1.0;\n"
	"	gl_Position = vec4(p.x * u_target.x - 1.0, 1.0 - p.y * u_target.y, clamp(z, -1.0, 1.0), 1.0);\n"
	"#ifdef FLAT\n"
	"	v_uv = in_stq.xy * u_place.xy + u_place.zw; v_colour = vec4(in_colour) / 128.0;\n"
	"#elif defined(SIMPLE)\n"
	"	v_stq = vec3(in_stq.xy * u_place.xy + in_stq.z * u_place.zw, in_stq.z); v_colour = vec4(in_colour) / 128.0; v_fog = in_pos.w / 255.0;\n"
	"#else\n"
	"	v_stq = in_stq; v_colour = v_front = vec4(in_colour); v_fog = in_pos.w; v_sums = vec4(1.0, 1.0, 0.0, 0.0);\n"
	"#endif\n"
	"}\n";

// ----- vertices of models: the programs of vector unit 1
const char *gMeshVertexSource =
	"#ifdef SIMPLE\n"
	"uniform vec4 u_place;\n"
	"#endif\n"
	"#ifdef SHINE\n"
	"uniform vec4 u_shine[3];\n"
	"layout(location = 3) out highp vec2 v_shine;\n"
	"#endif\n"
	"uniform vec4 u_target;\n"
	"#if defined(LIGHTS) || defined(REFLECTION) || defined(FADE)\n"
	"uniform vec4 u_vertex[28];\n"
	"#else\n"
	"uniform vec4 u_vertex[14];\n" // less to copy for each draw
	"#endif\n"
	"#ifdef SKIN\n"
	"uniform mat4 u_bones[64];\n"
	"VSIN(4) vec4 in_weights;\n"
	"VSIN(5) uvec4 in_bones;\n"
	"#endif\n"
	"#ifdef WATER\n"
	"VSIN(0) vec3 in_pos;\n"
	"VSIN(1) vec2 in_uv;\n"
	"VSIN(3) vec3 in_normal;\n"
	"#else\n"
	"#ifdef WORLD\n"
	"VSIN(0) vec3 in_pos;\n"
	"#else\n"
	"VSIN(0) ivec4 in_pos;\n"
	"#endif\n"
	"#ifdef PLAIN\n"
	"VSIN(1) vec2 in_uv;\n"
	"#else\n"
	"VSIN(1) uvec2 in_uv;\n"
	"#endif\n"
	"VSIN(2) uvec4 in_colour;\n"
	"#ifndef WORLD\n"
	"VSIN(3) ivec4 in_normal;\n"
	"#endif\n"
	"#endif\n"
	"layout(location = 0) out vec3 v_stq;\n"
	"#ifdef SIMPLE\n"
	"layout(location = 1) out mediump vec4 v_colour;\n"
	"layout(location = 2) out mediump float v_fog;\n"
	"#ifdef FINE\n"
	"layout(location = 4) out highp vec4 v_front;\n"
	"layout(location = 5) out highp vec4 v_sums;\n"
	"#endif\n"
	"#else\n"
	"layout(location = 1) out vec4 v_colour;\n"
	"layout(location = 2) out vec4 v_front;\n"
	"layout(location = 3) out vec4 v_sums;\n"
	"layout(location = 4) out float v_fog;\n"
	"#endif\n"
	"invariant gl_Position;\n"
	"void main(void){\n"
	"#ifdef WORLD\n"
	"	vec4 pos = vec4(in_pos, 1.0);\n"
	"	vec3 normal = vec3(0.0);\n"
	"#else\n"
	"	vec4 pos = vec4(vec3(in_pos.xyz) * u_vertex[4].xyz + u_vertex[5].xyz, 1.0);\n"
	"	vec3 normal = vec3(in_normal.xyz);\n"
	"#endif\n"
	"	vec2 uv = vec2(in_uv) / 255.0;\n"
	"#ifdef WATER\n"
	"	pos.xyz = in_pos; normal *= 128.0; uv = in_uv;\n"
	"#endif\n"
	"#ifdef SKIN\n"
	"	mat4 bone = u_bones[in_bones.x] * in_weights.x + u_bones[in_bones.y] * in_weights.y + u_bones[in_bones.z] * in_weights.z + u_bones[in_bones.w] * in_weights.w;\n"
	"	pos = vec4((bone * pos).xyz, 1.0);\n"
	"	normal = mat3(bone) * normal;\n"
	"#endif\n"
	"	vec4 p = mat4(u_vertex[0], u_vertex[1], u_vertex[2], u_vertex[3]) * pos;\n"
	"	vec3 s = p.xyz;\n"
	"	if(p.w > 0.0 && u_target.zw == vec2(0.5)) s = vec3(floor(p.xy / p.w * 16.0) / 16.0, floor(p.z / p.w)) * p.w;\n" // FTOI4
	"	s.xy += u_target.zw * p.w;\n"
	// The depth of the game goes from 0.01 * 2^20 (far plane, gDepthFar in Display.cpp) to 0.99 * 2^20 (near): the GS
	// has 24 bits, but the game leaves 4 of them unused. With the near plane at 0.11 m a step is 7 cm in a distance of
	// 90 m, and the front and the back of a road sign flickered. Here 2^20 steps become 15/16 of the depth buffer, the
	// rest is for what lies in front of everything. The far plane is at the end, so the card cuts there, as the
	// original does (hills and buildings behind it would stand in the sky).
	// s.z / p.w first: the compiler of Mali (g29p1) puts the terms in another order otherwise and the depth comes out
	// wrong: far things covered near ones
	"	gl_Position = vec4(s.x * u_target.x - p.w, p.w - s.y * u_target.y, p.w * 1.01893939 - s.z * (1.89393939 / 1048576.0), p.w);\n"
	"	if(p.w != 0.0) gl_Position.z = p.w * (1.01893939 - s.z / p.w * (1.89393939 / 1048576.0));\n"
	"#ifdef PLAIN\n"
	"	v_stq = vec3(in_uv, 1.0);\n"
	"#else\n"
	"	v_stq = vec3(u_vertex[6].xy * uv.x + u_vertex[7].xy * uv.y + u_vertex[8].xy, 1.0);\n"
	"#endif\n"
	"	vec4 colour = u_vertex[10];\n"
	"#ifdef COLOUR\n"
	"	colour = floor(min(vec4(in_colour) * u_vertex[11] + u_vertex[12], u_vertex[13]));\n"
	"#endif\n"
	"#ifdef LIGHTS\n"
	"	vec4 b = max(u_vertex[14] * normal.x + u_vertex[15] * normal.y + u_vertex[16] * normal.z, 0.0);\n"
	"	colour.rgb = floor(min(u_vertex[17] * b.x + u_vertex[18] * b.y + u_vertex[19] * b.z + u_vertex[20] * b.w + u_vertex[21], u_vertex[22]).rgb);\n"
	"#endif\n"
	"#ifdef FADE\n"
	"	colour = vec4(u_vertex[26].rgb, floor(min(max(p.w * u_vertex[27].x + u_vertex[27].y, u_vertex[27].z), u_vertex[27].w)));\n"
	"#endif\n"
	"#ifdef SHINE\n" // base and reflection in one
	"	v_shine = (u_vertex[23].xy * normal.x + u_vertex[24].xy * normal.y + u_vertex[25].xy * normal.z + 0.5) * u_shine[0].xy + u_shine[0].zw;\n"
	"#elif defined(REFLECTION)\n"
	"	v_stq.xy = u_vertex[23].xy * normal.x + u_vertex[24].xy * normal.y + u_vertex[25].xy * normal.z + 0.5;\n"
	"#endif\n"
	"#ifdef SIMPLE\n"
	"	v_stq.xy = v_stq.xy * u_place.xy + u_place.zw;\n"
	"	v_colour = colour / 128.0;\n"
	"	if(u_vertex[9].w != 0.0) v_colour.rgb = vec3(1.0);\n" // only the texture (TFX decal)
	"	v_fog = clamp(p.w * u_vertex[9].x + u_vertex[9].y, 0.0, 255.0) / 255.0;\n"
	"#ifdef FINE\n"
	"	v_front = p.w > u_vertex[9].z ? v_colour * p.w : vec4(0.0);\n"
	"	v_sums = p.w > u_vertex[9].z ? vec4(p.w, p.w * v_fog, 0.0, u_vertex[9].z) : vec4(0.0, 0.0, 1.0, u_vertex[9].z);\n"
	"#endif\n"
	"#else\n"
	"	bool front = p.w > u_vertex[9].z;\n"
	"	v_colour = colour;\n"
	"	v_front = front ? colour * p.w : vec4(0.0);\n"
	"	v_fog = front ? p.w * clamp(p.w * u_vertex[9].x + u_vertex[9].y, 0.0, 255.0) : 0.0;\n"
	"	v_sums = front ? vec4(p.w, 1.0, 0.0, 0.0) : vec4(0.0, 0.0, 0.0, 1.0);\n"
	"#endif\n"
	"}\n";

// ----- the usual cases (with the one above the Mali-G31 of the R36S needs 140 ms for a picture). Not the last
// bit of the PS2: the card filters, short floats. No discard without a test of alpha, so that hidden pixels are not
// calculated. Numbers: 1.0 is 255 for colours, 128 for alpha and factors. FINE, left out on handhelds: colours and fog
// of models are linear on the screen (see Colour above; in space a large piece of ground with a bright end is a sixth
// brighter), and each step cuts off as the GS does. The card would round when it writes, half a step more for each
// layer, and the light of the lamps on a street at night is twenty of them
const char *gSimpleFragmentSource =
	"uniform highp vec4 u_simple[4];\n"
	"#ifdef SHINE\n" // the reflection on a car, as the shader matfx_env of reVC. 0: place of the texture; 1: factor, no
					 // fog, not times the colour; 2: alpha x + y * a
	"uniform highp vec4 u_shine[3];\n"
	"layout(location = 3) in highp vec2 v_shine;\n"
	"uniform mediump sampler2D tex1;\n"
	"#endif\n"
	"#define S_FACTOR u_simple[0]\n" // colour * (x + y * alpha), alpha: z + w * alpha
	"#define S_ALPHA u_simple[1].xy\n" // of the texture: x + y * a
	"#define S_NOFOG u_simple[1].z\n"
	"#define S_REFERENCE u_simple[1].w\n"
	"#define S_LEVEL u_simple[2]\n" // x + y * log2(distance), at most z; w: 1 those with at least the reference pass,
									// -1 the others
	"#define S_FOGCOLOUR u_simple[3].xyz\n"
	"#define S_STEPS u_simple[3].w\n" // with fog the GS divides by 256 what was times 255
	"#ifdef FINE\n"
	"mediump vec3 Cut(mediump vec3 c, mediump float steps){ return floor(c * steps + 1.0 / 16.0) * (1.0 / 255.0); }\n"
	"#ifndef SCREEN\n"
	"layout(location = 4) in highp vec4 v_front;\n"
	"layout(location = 5) in highp vec4 v_sums;\n" // w, w * fog; > 0: a corner is behind the near plane; near
	"#endif\n"
	"#else\n"
	"#define Cut(c, steps) (c)\n"
	"#endif\n"
	"layout(location = 0) out mediump vec4 fragColor;\n"
	// With multisampling a pixel at the edge is drawn although its middle lies outside. A letter would show the edge of
	// the next one in the texture there, so take the values from where the pixel is covered
	"#ifdef SCREEN\n"
	"#define INSIDE centroid\n"
	"#else\n"
	"#define INSIDE\n"
	"#endif\n"
	"layout(location = 0) INSIDE in highp vec3 v_stq;\n"
	"layout(location = 1) INSIDE in mediump vec4 v_colour;\n"
	"layout(location = 2) in mediump float v_fog;\n"
	"#ifdef TEXTURED\n"
	"uniform mediump sampler2D tex0;\n"
	"#endif\n"
	"void main(void){\n"
	"	mediump vec4 c = v_colour;\n"
	"	mediump float fog = v_fog;\n"
	"#if defined(FINE) && !defined(SCREEN)\n"
	"	highp vec4 front = v_front / v_sums.x;\n"
	"	if(v_sums.z > 0.0) front = mix(front, v_colour, min(v_sums.w * gl_FragCoord.w, 1.0));\n"
	"	else fog = v_sums.y / v_sums.x;\n"
	"	c = floor(front * 128.0 + 1.0 / 256.0) * (1.0 / 128.0);\n"
	"#endif\n"
	"#ifdef TEXTURED\n"
	"#ifdef SCREEN\n"
	"	highp vec2 uv = v_stq.xy / v_stq.z;\n"
	"	highp float distance = 1.0 / abs(v_stq.z);\n"
	"	mediump vec4 t = textureLod(tex0, uv, min(S_LEVEL.x + S_LEVEL.y * log2(distance), S_LEVEL.z));\n"
	"#else\n" // models: the card finds the level
	"	mediump vec4 t = texture(tex0, v_stq.xy);\n"
	"#endif\n"
	"	c = vec4(Cut(t.rgb, 255.0) * c.rgb, (S_ALPHA.x + S_ALPHA.y * t.a) * c.a);\n"
	"#else\n"
	"	c.rgb *= 128.0 / 255.0;\n"
	"#endif\n"
	"#ifdef TEST\n"
	"	if((c.a - S_REFERENCE) * S_LEVEL.w < 0.0) discard;\n"
	"#endif\n"
	// colour * 1 + 0, alpha as it is: what lies above 1.0 is cut off when it is written. The same as the shader of reVC
	"#ifdef DIRECT\n"
	"	fragColor = vec4(Cut(mix(S_FOGCOLOUR, clamp(c.rgb, 0.0, 1.0), max(fog, S_NOFOG)), S_STEPS), c.a);\n"
	"#ifdef SHINE\n"
	"	mediump vec4 r = texture(tex1, v_shine);\n"
	"	r = vec4(r.rgb * mix(v_colour.rgb, vec3(1.0), u_shine[1].z), (u_shine[2].x + u_shine[2].y * r.a) * v_colour.a);\n"
	"	r.rgb = mix(S_FOGCOLOUR, min(r.rgb, vec3(1.0)), max(fog, u_shine[1].y)) * u_shine[1].x;\n"
	"	fragColor = vec4(fragColor.rgb + Cut(r.rgb, 255.0), r.a);\n"
	"#endif\n"
	"#else\n"
	"	mediump vec3 colour = Cut(mix(S_FOGCOLOUR, min(c.rgb, vec3(1.0)), max(fog, S_NOFOG)), S_STEPS);\n"
	"	c.a = min(c.a, 255.0 / 128.0);\n"
	"	fragColor = vec4(min(Cut(colour * (S_FACTOR.x + S_FACTOR.y * c.a), 255.0), vec3(1.0)), min(S_FACTOR.z + S_FACTOR.w * c.a, 1.0));\n"
	"#endif\n"
	"}\n";

// ----- pictures on the screen as they are, clouds most of all: they lie over each other many times, so this has only
// what the 2D shader of reVC has
const char *gFlatFragmentSource =
	"uniform highp vec4 u_simple[4];\n"
	"uniform mediump sampler2D tex0;\n"
	"layout(location = 0) out mediump vec4 fragColor;\n"
	"layout(location = 0) centroid in highp vec2 v_uv;\n" // see gSimpleFragmentSource
	"layout(location = 1) centroid in mediump vec4 v_colour;\n"
	"void main(void){\n"
	"	mediump vec4 t = textureLod(tex0, v_uv, 0.0);\n"
	"	fragColor = vec4(t.rgb * v_colour.rgb, (u_simple[1].x + u_simple[1].y * t.a) * v_colour.a);\n"
	"#ifdef FINE\n"
	"	fragColor.rgb = floor(fragColor.rgb * 255.0 + 1.0 / 16.0) * (1.0 / 255.0);\n"
	"#endif\n"
	"}\n";

// ----- a picture as it is, over the whole target
const char *gCopyVertexSource = "VSIN(0) vec4 in_pos;\n"
								"layout(location = 0) out vec2 v_uv;\n"
								"void main(void){ gl_Position = vec4(in_pos.xy, 0.0, 1.0); v_uv = in_pos.zw; }\n";
const char *gCopyFragmentSource =
	"uniform vec4 u_copy;\n" // x: 1 alpha of 0x80 or more only (marks the stencil); 2: alpha is 1
	"uniform sampler2D tex0;\n"
	"layout(location = 0) out vec4 fragColor;\n"
	"layout(location = 0) in vec2 v_uv;\n"
	"void main(void){ vec4 c = textureLod(tex0, v_uv, 0.0); if(u_copy.x == 1.0 && c.a < 0.999) discard; if(u_copy.x == 2.0) c.a = 1.0; fragColor = c; }\n";
}
