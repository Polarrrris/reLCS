// The colours of the resource image: three bytes each. The vehicle colours start at 128. Names ours
#pragma once
#include "singleton.h"
#include "rgba.h"
class cColourPalette : public base::cSingleton<cColourPalette> {
public:
	struct tColour {
		uint8 r, g, b;
	};
	tColour *m_colours; // 0xC ok, set by LoadResourceImage
	void SetData(void *colours); // 0x154760
	CRGBA GetColour(int32 n)
	{
		tColour &c = m_colours[n];
		return CRGBA(c.r, c.g, c.b, 255);
	}
};
