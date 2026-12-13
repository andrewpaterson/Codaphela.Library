#ifndef __QUICK_SORT_H__
#define __QUICK_SORT_H__
#include "Define.h"
#include "PrimitiveTypes.h"
#include "DataCompare.h"


void QuickSort(DataCompare fCompare, void* pvArray, lsize uiStride, lsize uiNumElements);
void QuickSort(DataCompareContext fCompare, void* pvContext, void* pvArray, lsize uiStride, lsize uiNumElements);


#endif // __QUICK_SORT_H__

