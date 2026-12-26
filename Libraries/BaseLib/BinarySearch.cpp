#include "BinarySearch.h"


//The elements fGet fetches, for BinarySearchSorted.
struct SBinarySearchFetched
{
	BinarySearchGet	fGet;

	void*	GetPtr(size iIndex) { return fGet(iIndex); }
};


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool BinarySearch(void* pvData, size iLeft, size iRight, DataCompare fCompare, size* piIndex, BinarySearchGet fGet)
{
	SBinarySearchFetched	sElements;

	sElements.fGet = fGet;
	return BinarySearchSorted(pvData, iLeft, iRight, fCompare, piIndex, &sElements);
}

