// s_matherr.cpp: 0x364DE0, see fdlibm.h
#include "fdlibm.h"

int
matherr(struct exception *x)
{
	int n = 0;
	if (x->arg1 != x->arg1)
		return 0;
	return n;
}
