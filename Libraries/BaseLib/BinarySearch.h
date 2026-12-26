#ifndef __BINARY_SEARCH_H__
#define __BINARY_SEARCH_H__
#include "PrimitiveTypes.h"
#include "DataCompare.h"


typedef void*	(*BinarySearchGet)(size iIndex);

bool BinarySearch(void* pvData, size iLeft, size iRight, DataCompare fCompare, size* piIndex, BinarySearchGet fGet);


//Elements one after another in memory, for BinarySearchSorted.
template<class COUNT>
struct SBinarySearchBlock
{
	char*	pcArray;
	COUNT	iElementSize;

	void*	GetPtr(COUNT iIndex) { return &pcArray[(COUNT)(iElementSize * iIndex)]; }
};


//Looks from iLeft to iRight, both included, for an element that compares equal to pvData, in fCompare's order.
//psElements->GetPtr(iIndex) is what fCompare is given for an element.  *piIndex is the element's index, or where pvData
//would be inserted to keep the order.  Every sorted array's search is this one.
template<class COUNT, class ELEMENTS>
inline bool BinarySearchSorted(const void* pvData, COUNT iLeft, COUNT iRight, DataCompare fCompare, COUNT* piIndex, ELEMENTS* psElements)
{
	COUNT	iMiddle;
	int		iResultMiddle;

	iResultMiddle = 0;
	iMiddle = 0;
	while (iLeft <= iRight)
	{
		iMiddle = (iLeft + iRight) >> 1; //Divide by 2
		iResultMiddle = fCompare(pvData, psElements->GetPtr(iMiddle));
		if (iResultMiddle == 0)
		{
			*piIndex = iMiddle;
			return true;
		}
		else if (iResultMiddle < 0)
		{
			if (iMiddle == 0)
			{
				break;
			}
			iRight = iMiddle - 1;
		}
		else
		{
			iLeft = iMiddle + 1;
		}
	}

	if (iResultMiddle > 0)
	{
		*piIndex = (iMiddle + 1);
	}
	else
	{
		*piIndex = iMiddle;
	}
	return false;
}


#endif // __BINARY_SEARCH_H__

