// DeviceState.cpp : is a slow picture the fault of the processor, of the graphics chip, or of the heat? For LCS_RATE
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "types.h"
#include "skel.h"

double
ThreadTime()
{
	timespec t;
	clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
	return t.tv_sec * 1e3 + t.tv_nsec * 1e-6;
}

// The names are those of the RK3326 (R36S). What is not there is left out
static struct {
	const char *name, *file;
	float factor;
	double sum;
	int num;
} gLooks[] = {
	{ "heat", "/sys/class/thermal/thermal_zone0/temp", 0.001f },
	{ "processor MHz", "/sys/devices/system/cpu/cpufreq/policy0/scaling_cur_freq", 0.001f },
	{ "limit", "/sys/devices/system/cpu/cpufreq/policy0/scaling_max_freq", 0.001f },
	{ "graphics MHz", "/sys/class/devfreq/ff400000.gpu/cur_freq", 0.000001f },
	{ "busy %", "/sys/class/devfreq/ff400000.gpu/load", 1.0f },
	{ "memory MHz", "/sys/class/devfreq/dmc/cur_freq", 0.000001f },
};

void
DeviceLook()
{
	for (auto &l : gLooks) {
		if (l.num < 0)
			continue;
		FILE *f = fopen(l.file, "r");
		float value;
		if (f && fscanf(f, "%f", &value) == 1) {
			l.sum += value * l.factor;
			l.num++;
		} else
			l.num = -1;
		if (f)
			fclose(f);
	}
}

const char *
DeviceState()
{
	static char text[200];
	int n = 0;
	text[0] = 0;
	for (auto &l : gLooks)
		if (l.num > 0) {
			n += snprintf(text + n, sizeof(text) - n, "%s%s %.0f", n ? ", " : "", l.name, l.sum / l.num);
			l.sum = 0.0;
			l.num = 0;
		}
	return text;
}
