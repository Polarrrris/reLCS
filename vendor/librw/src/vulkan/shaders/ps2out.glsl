// What the PS2's video output does with the finished picture, scaled to the window. For both renderers: output.frag
// (III, Vice City and games that do the GS's maths themselves) and ps2.frag (San Andreas). They have the sampler
// "scene" and say, as constants or macros:
// SOFTENING: 1 both read circuits, one line apart, blended; 2 and a television after it; 0 neither
// COLUMNS, LINES: the picture that the game sets the read circuits to
// BITS16: a dithered 16 bit frame buffer
// NEAREST: hard pixels, not on a television. With SOFTENING the sampler is linear, without it and BITS16 they are the sampler's
// SHOWN16: the original shows a 16 bit frame buffer. San Andreas does; III's and Vice City's have 32 bits
// BOTTOM_UP: the scene's first row is the bottom one

// DIMX that RW's PS2 driver sets, 0x6071243571603524
const int dimx[16] = int[16](
	-4,  2, -3,  3,
	 0, -2,  1, -1,
	-3,  3, -4,  2,
	 1, -1,  0, -2);

vec3
ps2Pixel(ivec2 p)
{
	ivec2 size = textureSize(scene, 0);
	p = clamp(p, ivec2(0), size - 1);
	ivec3 c = ivec3(texelFetch(scene, p, 0).rgb*255.0 + 0.5);
	int line = BOTTOM_UP ? size.y - 1 - p.y : p.y;	// from the top, as the GS counts
	c = clamp(c + dimx[(line & 3)*4 + (p.x & 3)], 0, 255) >> 3;
	return vec3(c << 3)/255.0;	// the video output puts nothing in the three bits below
}

vec3
ps2Line(vec2 uv)
{
	if(!BITS16){
		vec3 c = texture(scene, uv).rgb;
		// As dark as the 16 bits leave it on average: half a step lost, and half of 255 by the pattern
		return SHOWN16 ? max(c - 4.0/255.0, 0.0) : c;
	}
	vec2 p = uv*vec2(textureSize(scene, 0));
	if(NEAREST && SOFTENING != 2)
		return ps2Pixel(ivec2(floor(p)));
	p -= 0.5;
	ivec2 i = ivec2(floor(p));
	vec2 f = p - vec2(i);
	return mix(mix(ps2Pixel(i), ps2Pixel(i + ivec2(1, 0)), f.x),
		mix(ps2Pixel(i + ivec2(0, 1)), ps2Pixel(i + ivec2(1, 1)), f.x), f.y);
}

// B-splines as wide as four and three steps: sums of samples one step apart have the same width wherever the point lies
// between them, so a scale that isn't whole doesn't make lines sharp and soft in turns
float
ps2Cubic(float x)
{
	x = abs(x);
	return x < 1.0 ? 2.0/3.0 - x*x + x*x*x*0.5 : x < 2.0 ? (2.0 - x)*(2.0 - x)*(2.0 - x)/6.0 : 0.0;
}

float
ps2Quadratic(float x)
{
	x = abs(x);
	return x < 0.5 ? 0.75 - x*x : x < 1.5 ? 0.5*(1.5 - x)*(1.5 - x) : 0.0;
}

// The mean of two lines, as wide on the screen as the PS2's whatever the size of the scene
vec3
ps2TwoLines(vec2 uv, vec2 size)
{
	float s = max(size.y/float(LINES), 1.0);
	if(NEAREST)
		uv = (floor(uv*size) + 0.5)/size;
	float y = uv.y*size.y - 0.5;
	vec4 sum = vec4(0.0);
	// two rows with each read
	for(float i = ceil(y - 2.0*s); i < y + 2.0*s; i += 2.0){
		float a = ps2Cubic((i - y)/s), b = ps2Cubic((i + 1.0 - y)/s);
		float w = max(a + b, 1.0e-6);
		sum += w*vec4(ps2Line(vec2(uv.x, (i + b/w + 0.5)/size.y)), 1.0);
	}
	return sum.rgb/sum.a;
}

// A line on its way through the cable, which can't change faster than the PS2's pixels
vec3
ps2Signal(vec2 uv, vec2 size)
{
	float s = max(size.x/float(COLUMNS), 1.0);
	float x = uv.x*size.x - 0.5;
	vec4 sum = vec4(0.0);
	if(s < 4.0)
		for(float i = ceil(x - 2.0*s); i < x + 2.0*s; i += 2.0){
			float a = ps2Cubic((i - x)/s), b = ps2Cubic((i + 1.0 - x)/s);
			float w = max(a + b, 1.0e-6);
			sum += w*vec4(ps2Line(vec2((i + b/w + 0.5)/size.x, uv.y)), 1.0);
		}
	else
		for(float i = ceil((x - 2.0*s)/4.0)*4.0; i < x + 2.0*s; i += 4.0)
			sum += ps2Cubic((i + 0.5 - x)/s)*vec4(ps2Line(vec2((i + 1.0)/size.x, uv.y)), 1.0);
	return sum.rgb/sum.a;
}

// The PS2 blends two lines as numbers, the tube's beam spreads them as light: squares are near enough to its curve
vec3
ps2Television(vec2 uv, vec2 size)
{
	float lines = max(size.y/float(LINES), 1.0);
	float s = sqrt(2.0*lines*lines - 1.0);	// with the two rows of each read: the same width for every size
	float d = s < 2.0 ? 1.0 : s < 6.0 ? 2.0 : 4.0;
	float y = uv.y*size.y - 1.0;
	vec4 sum = vec4(0.0);
	for(float i = ceil((y - 1.5*s)/d)*d; i < y + 1.5*s; i += d){
		vec3 c = ps2Signal(vec2(uv.x, (i + 1.0)/size.y), size);
		sum += ps2Quadratic((i - y)/s)*vec4(c*c, 1.0);
	}
	return sqrt(sum.rgb/sum.a);
}

vec3
ps2Output(vec2 uv)
{
	vec2 size = vec2(textureSize(scene, 0));
	bool unscaled = abs(abs(dFdy(uv.y))*size.y - 1.0) < 0.001;
	if(SOFTENING == 0)
		return ps2Line(uv);
	if(SOFTENING == 2)
		return ps2Television(uv, size);
	if(size.y != float(LINES) || !(NEAREST || unscaled))
		return ps2TwoLines(uv, size);
	// The PS2's own lines, each shown as it is: exactly what the two circuits give
	if(NEAREST)
		uv = (floor(uv*size) + 0.5)/size;
	return (ps2Line(uv) + ps2Line(uv + vec2(0.0, (BOTTOM_UP ? -1.0 : 1.0)/size.y)))*0.5;
}
