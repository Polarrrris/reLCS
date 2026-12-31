// cDeviceManager (0x144e60-0x145080)
#include "devicemanager.h"

cDeviceManager::cDeviceManager()
{
	for (int32 i = 0; i < 2; i++)
		m_controllers[i] = new cJoyPad(i);
}

cDeviceManager::~cDeviceManager() { Close(); }

bool
cDeviceManager::Open()
{
	for (int32 i = 0; i < 2; i++)
		if (!m_controllers[i]->Open())
			return false;
	return true;
}

void
cDeviceManager::Close()
{
	for (int32 i = 0; i < 2; i++)
		m_controllers[i]->Close();
}

void
cDeviceManager::Refresh()
{
	for (int32 i = 0; i < 2; i++)
		m_controllers[i]->Poll();
}

namespace base {
template<> cDeviceManager *cSingleton<cDeviceManager>::mspInstance = nil;

template<> void
cSingleton<cDeviceManager>::CreateInstance()
{
	mspInstance = new cDeviceManager;
	cResidentList::Instance()->Add(mspInstance);
}
}
