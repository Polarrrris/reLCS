// An object without a use; a file of its own in the original, behind the scripts. All names ours
#include "tostring.h"
#include "types.h"

//! GUESS: an object of which only the constructor is left
struct sUnk42C028 {
	int32 unk_0;
	float x, y, z, w;
	sUnk42C028(float a, float b, float c, float d)
	{
		x = a;
		y = b;
		z = c;
		w = d;
	}
} gUnk42C028(0.0f, 0.0f, 0.0f, 1.0f);
