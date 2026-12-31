// The list of the objects that exist once (0x330030-0x330090)
#include "singleton.h"

cResidentList *cResidentList::mspInstance = nil;

cResidentList *
cResidentList::Instance()
{
	if (mspInstance == nil)
		mspInstance = new cResidentList;
	return mspInstance;
}

void
cResidentList::Add(base::cResident *p)
{
	list.Add(p);
}
