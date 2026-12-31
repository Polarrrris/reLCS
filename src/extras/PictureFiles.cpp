#include <rw.h>
#include <stdio.h>
#include <stdlib.h>
#include "gfx.h"
#include "picturefiles.h"
#include "window.h"

extern unsigned int gNumPictures; // Program.cpp

void
SavePicture(gfx::Surface *picture, int part)
{
	static const char *directory = getenv(GAME_ENV "PNG");
	if (directory == nullptr || *directory == 0)
		return;
	static const char *from = getenv(GAME_ENV "PNG_FROM"), *every = getenv(GAME_ENV "PNG_EVERY");
	const unsigned int first = from ? atoi(from) : 0, step = every && atoi(every) > 0 ? atoi(every) : 1,
					   now = gNumPictures +
		2; // + 1 is the number of this picture; the PS2 (and pc-ref) shows its list one picture later
	static const char *list = getenv(GAME_ENV "PNG_LIST");
	bool wanted = now >= first && (now - first) % step == 0;
	if (list) {
		wanted = false;
		for (const char *s = list; *s; s++)
			if ((s == list || s[-1] == ' ') && (unsigned int)atoi(s) == now)
				wanted = true;
	}
	if (!wanted)
		return;
	sNormalFloats normal;
	gfx::Word width, height;
	gfx::GetRasterSize(picture, &width, &height);
	rw::Image *image = rw::Image::create(width, height, 32);
	image->allocate();
	if (gfx::ReadSurface(picture, (gfx::Word *)image->pixels)) {
		static const char *smaller =
			getenv(GAME_ENV "PNG_SMALL"); // N: every picture in the order in which it is shown, N times smaller, .ppm.
										  // Fast enough for a handheld in real time
		if (smaller && atoi(smaller) > 0) {
			static unsigned int number;
			const gfx::Word n = atoi(smaller), w = width / n, h = height / n;
			char name[500];
			snprintf(name, sizeof(name), "%s/%07u-%u.ppm", directory, number++, now);
			if (FILE *file = fopen(name, "wb")) {
				fprintf(file, "P6 %u %u 255\n", w, h);
				for (gfx::Word y = 0; y < h; y++)
					for (gfx::Word x = 0; x < w; x++) {
						gfx::Word sum[3] = { 0, 0, 0 };
						for (gfx::Word k = 0; k < n * n; k++)
							for (int c = 0; c < 3; c++)
								sum[c] += image->pixels[((y * n + k / n) * width + x * n + k % n) * 4 + c];
						const unsigned char rgb[3] = { (unsigned char)(sum[0] / (n * n)),
							(unsigned char)(sum[1] / (n * n)), (unsigned char)(sum[2] / (n * n)) };
						fwrite(rgb, 1, 3, file);
					}
				fclose(file);
			}
			image->destroy();
			return;
		}
		for (gfx::Word i = 0; i < width * height; i++)
			image->pixels[i * 4 + 3] = 255; // the alpha of the GS means nothing to others
		char name[500];
		if (part >= 0)
			snprintf(name, sizeof(name), "%s/%07u-%d.png", directory, now, part);
		else
			snprintf(name, sizeof(name), "%s/%07u.png", directory, now);
		rw::writePNG(image, name);
	}
	image->destroy();
}
