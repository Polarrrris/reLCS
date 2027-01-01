#include "render.h"
#include "sprite2d.h"
#include "frontend.h"
#include "font.h"
#include "keysigns.h"
#include "keyrows.h"
#include "../fakersl/gameside.h"

static const float LETTERS = 0.62f; // the size of the letters on a key
static const float GAP = 0.12f, CORNER = 0.16f; // parts of the height
static const float TOP = 3.0f, HEIGHT = 17.0f; // of a sign in its line, before the scale of the font
static const float LETTER_MIDDLE = 10.0f; // of a capital letter below the top of its line
static const CRGBA gEdge(205, 210, 220, 255), gFace(38, 42, 52, 255), gLight(0, 190, 245, 255),
	gLetter(255, 255, 255, 255);

extern CFontRenderState RenderState;

uint16 *
AddKeySign(uint16 *text, int32 key)
{
	*text++ = key < FIRST_KEY_SIGN ? FIRST_KEY_SIGN + key : key;
	*text = 0;
	return text;
}

static bool
IsMouse(uint16 sign)
{
	return sign > FIRST_KEY_SIGN + KEY_MOUSE;
}
static bool
IsArrow(uint16 sign, float *x, float *y) // which way
{
	static const char *const names[] = { "Left", "Right", "Up", "Down" };
	for (int32 i = 0; i < 4; i++)
		if (sign == FIRST_KEY_SIGN + KeysNamed(names[i])) {
			*x = i == 0 ? -1.0f : i == 1 ? 1.0f : 0.0f;
			*y = i == 2 ? -1.0f : i == 3 ? 1.0f : 0.0f;
			return true;
		}
	return false;
}

static void
Label(uint16 sign, char *name, int32 size)
{
	KeyName(sign - FIRST_KEY_SIGN, KeyLanguage(GameLanguage()), name, size);
}

static float
LabelWidth(const char *name, int16 style, bool half, float scaleX)
{
	float width = 0.0f;
	for (; *name; name++)
		width += LetterWidth(GameLetter((uint8)*name) - ' ', style, half);
	return width * scaleX * LETTERS;
}

// How wide the picture is for each unit of its height: a letter is as wide for the eye with every layout
static float
WidthOfUnit(float scaleY)
{
	return scaleY * (WIDE_LAYOUT(CMenuManager::m_PrefsFogLightEffects) ? 0.9f : 1.0f);
}

static float
SignWidth(uint16 sign, int16 style, bool half, float scaleX, float scaleY) // without the gap
{
	const float height = HEIGHT * WidthOfUnit(scaleY);
	float x, y;
	if (IsMouse(sign))
		return height * (sign == SIGN_MOUSE ? 1.3f : sign >= FIRST_KEY_SIGN + KEY_WHEEL_UP ? 1.12f : 0.68f);
	if (IsArrow(sign, &x, &y))
		return height * 0.9f;
	char name[40];
	Label(sign, name, sizeof(name));
	return Max(height * 0.9f, LabelWidth(name, style, half, scaleX) + height * 0.5f);
}

float
GetKeySignWidth(uint16 sign, int16 style, bool half, float scaleX, float scaleY)
{
	return SignWidth(sign, style, half, scaleX, scaleY) + HEIGHT * WidthOfUnit(scaleY) * GAP * 2.0f;
}

// ----- the shapes. A sign is as high as 1, its place and size on the screen are kept here
struct sSignPlace {
	float x, y, width, height; // of 1
	uint8 alpha;

	void Shape(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, const CRGBA &c) const
	{
		// Without a texture the PS2 shows half of a colour: the other half is added. Not 255, which means no blending
		for (int32 half = 0; half < 2; half++) {
			RslRenderStateSet(
				rslRENDERSTATEDESTBLEND, (void *)(uintptr)(half == 0 ? rslBLENDINVSRCALPHA : rslBLENDONE));
			CSprite2d::Draw2DPolygon(x + x1 * width, y + y1 * height, x + x2 * width, y + y2 * height, x + x3 * width,
				y + y3 * height, x + x4 * width, y + y4 * height, CRGBA(c.r, c.g, c.b, Min((int32)alpha, 254)));
		}
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	}
	void Box(float left, float top, float right, float bottom, const CRGBA &c) const
	{
		Shape(left, top, right, top, left, bottom, right, bottom, c);
	}
	void Round(float left, float top, float right, float bottom, float corner, const CRGBA &c) const
	{
		const float some = corner * 0.3f;
		Shape(left + corner, top, right - corner, top, left + some, top + some, right - some, top + some, c);
		Shape(left + some, top + some, right - some, top + some, left, top + corner, right, top + corner, c);
		Box(left, top + corner, right, bottom - corner, c);
		Shape(
			left, bottom - corner, right, bottom - corner, left + some, bottom - some, right - some, bottom - some, c);
		Shape(
			left + some, bottom - some, right - some, bottom - some, left + corner, bottom, right - corner, bottom, c);
	}
	void Arrow(float middleX, float middleY, float size, float toX, float toY, const CRGBA &c) const
	{
		const float backX = middleX - toX * size * 0.5f, backY = middleY - toY * size * 0.5f;
		const float tipX = middleX + toX * size * 0.5f, tipY = middleY + toY * size * 0.5f;
		Shape(backX - toY * size * 0.7f, backY - toX * size * 0.7f, tipX, tipY, backX + toY * size * 0.7f,
			backY + toX * size * 0.7f, tipX, tipY, c);
	}
};

static void
DrawMouse(const sSignPlace &p, uint16 sign)
{
	const int32 key = sign - FIRST_KEY_SIGN;
	const bool moves = sign == SIGN_MOUSE;
	const float left = moves ? 0.31f : 0.0f, right = left + 0.68f, middle = left + 0.34f;
	const float line = 0.06f, top = 0.02f, bottom = 0.98f, buttons = 0.46f;
	p.Round(left, top, right, bottom, 0.26f, gEdge);
	p.Round(left + line, top + line, right - line, bottom - line, 0.22f, gFace);
	if (key == KEY_MOUSE_LEFT)
		p.Shape(left + 0.22f, top + line, middle, top + line, left + line, top + 0.24f, middle, top + 0.24f, gLight);
	if (key == KEY_MOUSE_RIGHT)
		p.Shape(middle, top + line, right - 0.22f, top + line, middle, top + 0.24f, right - line, top + 0.24f, gLight);
	if (key == KEY_MOUSE_LEFT)
		p.Box(left + line, top + 0.24f, middle, buttons, gLight);
	if (key == KEY_MOUSE_RIGHT)
		p.Box(middle, top + 0.24f, right - line, buttons, gLight);
	p.Box(left + line, buttons, right - line, buttons + line * 0.8f, gEdge);
	p.Box(middle - line * 0.4f, top + line, middle + line * 0.4f, buttons, gEdge);
	const bool wheel = key == KEY_MOUSE_MIDDLE || sign == SIGN_WHEEL || key == KEY_WHEEL_UP || key == KEY_WHEEL_DOWN;
	p.Box(middle - 0.08f, top + 0.12f, middle + 0.08f, buttons - 0.06f, gEdge);
	if (wheel)
		p.Box(middle - 0.08f + line * 0.5f, top + 0.15f, middle + 0.08f - line * 0.5f, buttons - 0.09f, gLight);
	if (moves) {
		p.Arrow(0.14f, 0.5f, 0.32f, -1.0f, 0.0f, gLetter);
		p.Arrow(1.16f, 0.5f, 0.32f, 1.0f, 0.0f, gLetter);
	}
	if (key == KEY_WHEEL_UP || sign == SIGN_WHEEL)
		p.Arrow(right + 0.23f, 0.27f, 0.36f, 0.0f, -1.0f, gLetter);
	if (key == KEY_WHEEL_DOWN || sign == SIGN_WHEEL)
		p.Arrow(right + 0.23f, 0.73f, 0.36f, 0.0f, 1.0f, gLetter);
}

void
DrawKeySign(uint16 sign, float x, float y)
{
	const CFontRenderState state = RenderState;
	if (state.bIsShadow || state.outlineOn) // the letters have them, a key has an edge
		return;
	const bool half = state.bFontHalfTexture != 0;
	const float unit = HEIGHT * WidthOfUnit(state.scaleY), high = HEIGHT * state.scaleY;
	const float width = SignWidth(sign, state.style, half, state.scaleX, state.scaleY) / unit;
	CSprite2d::RenderVertexBuffer(); // the letters before it
	const sSignPlace p = { x + GAP * unit, y + TOP * state.scaleY, unit, high, state.color.a };
	float toX, toY;
	char name[40] = "";
	if (IsMouse(sign)) {
		DrawMouse(p, sign);
		if (sign == FIRST_KEY_SIGN + KEY_MOUSE_4 || sign == FIRST_KEY_SIGN + KEY_MOUSE_5)
			name[0] = '4' + sign - FIRST_KEY_SIGN - KEY_MOUSE_4;
	} else {
		p.Round(0.0f, 0.02f, width, 0.98f, CORNER, gEdge);
		p.Round(0.05f, 0.06f, width - 0.05f, 0.86f, CORNER * 0.8f, gFace);
		if (IsArrow(sign, &toX, &toY))
			p.Arrow(width * 0.5f, 0.47f, 0.4f, toX, toY, gLetter);
		else
			Label(sign, name, sizeof(name));
	}
	CFont::Sprite[state.style].SetRenderState();
	if (name[0] == 0)
		return;
	const bool onMouse = IsMouse(sign);
	const float size = onMouse ? 0.8f : 1.0f;
	RenderState.scaleX = state.scaleX * LETTERS * size;
	RenderState.scaleY = state.scaleY * LETTERS * size;
	RenderState.color = CRGBA(gLetter.r, gLetter.g, gLetter.b, state.color.a);
	float at = p.x + (width * unit - LabelWidth(name, state.style, half, state.scaleX) * size) * 0.5f;
	const float top = p.y + high * (onMouse ? 0.5f : 0.46f) - LETTER_MIDDLE * RenderState.scaleY;
	for (const char *c = name; *c; c++) {
		const uint16 letter = GameLetter((uint8)*c) - ' ';
		CFont::PrintChar(at, top, half ? CFont::FindNewCharacter(letter) : letter);
		at += LetterWidth(letter, state.style, half) * RenderState.scaleX;
	}
	CSprite2d::RenderVertexBuffer();
	RenderState = state;
}
