// cVolatileRam
#include "volatileram.h"

cVolatileRam cVolatileRam::msInstance;

// 0x1FBF28
cVolatileRam::cVolatileRam() : m_lockWanted(false), m_locked(false) { m_unlockWanted = false; }

// 0x1FBF68
void
cVolatileRam::Lock(bool resume)
{
	m_unlockWanted = false;
	m_lockWanted = false;
	m_locked = true;
	DebugPrintf("[--- LOCKED VOLATILE RAM OK : %p %i k ---]\n", (void *)nil, 0);
	for (_STL::vector<cVolatileCallbackRef>::iterator it = m_callbacks.begin(); it != m_callbacks.end(); ++it) {
		if (resume)
			(*it->m_callback)(VOLATILE_RESUME);
		else
			(*it->m_callback)(VOLATILE_SUSPEND);
	}
}

// 0x1FC030
void
cVolatileRam::Unlock(bool)
{
}

int32
cVolatileRam::IsLocked()
{
	return m_locked;
} // 0x205558
