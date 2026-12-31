// Objects that exist once (new in LCS). They are kept in a list (cResidentList, 0x330030: singletons of the world, the
// drawing and the user tracks)
#pragma once
#include "types.h"
namespace base {
class cResident {
public:
	uint32 unk_0;
	cResident *next;
	virtual ~cResident() {}
}; // name ours
template<class T> class cSingleton : public cResident {
public:
	virtual ~cSingleton() { mspInstance = nil; }
	static T *mspInstance;
	static void CreateInstance();
	static T *Instance()
	{
		if (mspInstance == nil)
			CreateInstance();
		return mspInstance;
	}
}; // functions: names ours
}
struct sResidentQueue { // name ours
	uint32 unk_0;
	base::cResident *first, *last;
	sResidentQueue()
	{
		first = nil;
		last = nil;
	}
	void Add(base::cResident *p)
	{
		p->next = first;
		if (first == nil)
			last = p;
		first = p;
	}
};
class cResidentList {
public: // 0x10 bytes
	uint32 unk_0;
	sResidentQueue list;
	static cResidentList *mspInstance; // 0x3D8990
	static cResidentList *Instance(); // 330030
	void Add(base::cResident *p); // 330070, the tables call it OS_HasVibrator
};
namespace base {
template<class T> void
cSingleton<T>::CreateInstance()
{
	mspInstance = new T;
	cResidentList::Instance()->Add(mspInstance);
}
template<class T> T *cSingleton<T>::mspInstance = nil;
}
