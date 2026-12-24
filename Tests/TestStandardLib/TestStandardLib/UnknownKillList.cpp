#include "UnknownKillList.h"


bool CKillList::Contains(CUnknownTestHelper* pcKilled)
{
	size					i;
	CUnknownTestHelper*		pcTest;

	for (i = 0; i < miUsedElements; i++)
	{
		pcTest = *Get(i);
		if (pcTest == pcKilled)
		{
			return true;
		}
	}
	return false;
}

