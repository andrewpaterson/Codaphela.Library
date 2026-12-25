/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __ARRAY_EMBEDDED_H__
#define __ARRAY_EMBEDDED_H__
#include "PrimitiveTypes.h"
#include "ArrayTemplate.h"
#include "IntegerHelper.h"
#include "ConstructorCall.h"
#include "QuickSort.h"
#include "BubbleSort.h"


#define ARRAY_EMBEDDED_FLAG_EMBEDDED	0x01
#define ARRAY_EMBEDDED_FLAG_ARRAY		0x02
#define ARRAY_EMBEDDED_FLAG_UNUSED_MASK	0xFC

#define ARRAY_EMBEDDED_SIZE_UNUSED		0xFF


//Up to I elements held inside the object, and an array past that.
//Design page: Docs/libraries/baselib/collections.md
template<class M, int8 I>
class CArrayTemplateEmbedded : protected CPostMalloc<M>
{
protected:
	using CPostMalloc<M>::PostMalloc;

	uint8		muiUsedElements;
	uint8		muiFlags;

	union
	{
		CArrayTemplate<M>	mcArray;
		M					mam[I];
	};

protected:
	bool	BecomeArray(size iUsedElements);
	void	BecomeEmbedded(size iUsedElements);

public:
	//Appease the constructor gods.
	//Shouldn't you use the using keyword?  What you doing?
	CArrayTemplateEmbedded() {}
	CArrayTemplateEmbedded(CArrayTemplateEmbedded &&) {}
	CArrayTemplateEmbedded(const CArrayTemplateEmbedded&) = default;
	CArrayTemplateEmbedded& operator = (const CArrayTemplateEmbedded&) = default;

public:
						void	Init(void);
						void	Kill(void);
						void	ReInit(void);

						M*		Add(void);
						M*		Add(M* pvData);
						void	AddPtr(void* pv);

						size	ByteSize(void) const;

						M*		Get(size iIndex);
						M*		GetData(void);
						M*		SafeGet(size iIndex);
						M*		Tail(void);

						size	GetIndex(M* pvElement);

						size	Find(M* pvElement);

						void	Set(size iIndex, M* pvData);
						void	SafeSet(size iIndex, M* pvData);

						size	AddNum(size iNumElements);

						M*		InsertAt(size iIndex);
						M*		InsertAt(M* pvData, size iIndex);

						size	Resize(size iNumElements);

						bool	IsEmpty(void) const;
						bool	IsNotEmpty(void) const;
						bool	IsEmbedded(void) const;
						bool	IsArray(void) const;

						size	NumElements(void) const;

						bool	Remove(M* pvElement, bool bPreserveOrder = true);
						void	RemoveAt(size iIndex, bool bPreserveOrder = true);
						bool	RemoveTail(void);
						bool	RemoveFirst(void);

	template<int8 J>	void	Copy(CArrayTemplateEmbedded<M, J>* pcArrayTemplateEmbedded);
						bool	TestInternalConsistency(void);
						void	Zero(void);

						bool	Write(CFileWriter* pcFileWriter);
						bool	Read(CFileReader* pcFileReader);

						void	Swap(size iIndex1, size iIndex2);

						void	QuickSort(DataCompare fCompare);
						void	BubbleSort(DataCompare fCompare);
						bool	FindInSorted(M* pvData, DataCompare fCompare, size* piIndex);

						bool	Pop(M* pvDest);
						bool	Pop(void);
						void	Push(M* pvData);
						M*		Push(void);
						M*		PushCopy(void);
};


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
void CArrayTemplateEmbedded<M, I>::Init(void)
{
	muiUsedElements = 0;
	muiFlags = ARRAY_EMBEDDED_FLAG_EMBEDDED;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
void CArrayTemplateEmbedded<M, I>::Kill(void)
{
	if (IsArray())
	{
		mcArray.Kill();
	}
	muiUsedElements = ARRAY_EMBEDDED_SIZE_UNUSED;
	muiFlags = 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
void CArrayTemplateEmbedded<M, I>::ReInit(void)
{
	uint8	uiFlags;

	uiFlags = muiFlags;

	Kill();
	Init();

	muiFlags |= (uiFlags & ARRAY_EMBEDDED_FLAG_UNUSED_MASK);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
bool CArrayTemplateEmbedded<M, I>::IsEmbedded(void) const
{
	return muiFlags & ARRAY_EMBEDDED_FLAG_EMBEDDED;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
bool CArrayTemplateEmbedded<M, I>::IsArray(void) const
{
	return muiFlags & ARRAY_EMBEDDED_FLAG_ARRAY;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
bool CArrayTemplateEmbedded<M, I>::BecomeArray(size iUsedElements)
{
	M	am[I];  //Problem because slow and potentially calls constructors.

	memcpy(am, mam, (size)(muiUsedElements * sizeof(M)));
	mcArray.Init();
	mcArray.AddNum(iUsedElements);
	if (mcArray.NumElements() != iUsedElements)
	{
		mcArray.Kill();
		memcpy(mam, am, (size)(muiUsedElements * sizeof(M)));
		return false;
	}
	if (iUsedElements != 0)
	{
		memcpy(mcArray.GetData(), am, (size)(muiUsedElements * sizeof(M)));
	}
	muiUsedElements = ARRAY_EMBEDDED_SIZE_UNUSED;

	SetFlagByte(&muiFlags, ARRAY_EMBEDDED_FLAG_ARRAY, true);
	SetFlagByte(&muiFlags, ARRAY_EMBEDDED_FLAG_EMBEDDED, false);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
void CArrayTemplateEmbedded<M, I>::BecomeEmbedded(size iUsedElements)
{
	M	am[I];  //Problem.  Why problem?

	memcpy(am, mcArray.GetData(), (size)(iUsedElements * sizeof(M)));
	mcArray.Kill();

	memcpy(mam, am, (size)(iUsedElements * sizeof(M)));
	muiUsedElements = (uint8)iUsedElements;

	SetFlagByte(&muiFlags, ARRAY_EMBEDDED_FLAG_EMBEDDED, true);
	SetFlagByte(&muiFlags, ARRAY_EMBEDDED_FLAG_ARRAY, false);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
M* CArrayTemplateEmbedded<M, I>::Add(void)
{
	M*	pv;

	if (IsEmbedded())
	{
		if (muiUsedElements + 1 > I)
		{
			if (!BecomeArray(muiUsedElements + 1))
			{
				return NULL;
			}
			pv = mcArray.Tail();
		}
		else
		{
			muiUsedElements++;
			pv = &mam[muiUsedElements - 1];
		}
		return PostMalloc(pv);
	}
	else
	{
		return mcArray.Add();  //Which constructs it.
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
M* CArrayTemplateEmbedded<M, I>::Add(M* pvData)
{
	M*	pvAdded;

	pvAdded = Add();
	if (pvAdded)
	{
		memcpy(pvAdded, pvData, sizeof(M));
	}
	return pvAdded;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
void CArrayTemplateEmbedded<M, I>::AddPtr(void* pv)
{
	void** pvTemp;

	pvTemp = (void**)Add();
	if (pvTemp)
	{
		*pvTemp = pv;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
size CArrayTemplateEmbedded<M, I>::ByteSize(void) const
{
	return NumElements() * sizeof(M);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
M* CArrayTemplateEmbedded<M, I>::Get(size iIndex)
{
	if (IsEmbedded())
	{
		if (iIndex < muiUsedElements)
		{
			return &mam[iIndex];
		}
		return NULL;
	}
	else
	{
		return mcArray.SafeGet(iIndex);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
M* CArrayTemplateEmbedded<M, I>::GetData(void)
{
	if (IsEmbedded())
	{
		return mam;
	}
	else
	{
		return mcArray.GetData();
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
void CArrayTemplateEmbedded<M, I>::Set(size iIndex, M* pvData)
{
	M*	pvAdded;

	pvAdded = Get(iIndex);
	memcpy(pvAdded, pvData, sizeof(M));
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
void CArrayTemplateEmbedded<M, I>::SafeSet(size iIndex, M* pvData)
{
	if (iIndex < NumElements())
	{
		Set(iIndex, pvData);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
size CArrayTemplateEmbedded<M, I>::GetIndex(M* pvElement)
{
	size	uiIndex;
	size	tDifference;

	tDifference = (size)((ptr)pvElement - (ptr)GetData());

	//Make sure the element is correctly aligned.
	if (tDifference % sizeof(M) != 0)
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}

	//Make sure the element lies within the array.
	uiIndex = (tDifference / sizeof(M));
	if (uiIndex >= NumElements())
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}

	return uiIndex;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
size CArrayTemplateEmbedded<M, I>::Find(M* pvData)
{
	M*		pIndex;
	size	i;
	size	uiNumElements;

	if (IsEmbedded())
	{
		uiNumElements = muiUsedElements;
		for (i = 0; i < uiNumElements; i++)
		{
			pIndex = &mam[i];
			if (memcmp(pIndex, pvData, sizeof(M)) == 0)
			{
				return i;
			}
		}
	}
	else
	{
		return mcArray.Find(pvData);
	}

	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
size CArrayTemplateEmbedded<M, I>::AddNum(size iNumElements)
{
	size	iOldUsedElements;

	if (IsEmbedded())
	{
		iOldUsedElements = muiUsedElements;
		if ((size)iOldUsedElements + iNumElements > I)
		{
			if (!BecomeArray((size)iOldUsedElements + iNumElements))
			{
				return ARRAY_ELEMENT_NOT_FOUND;
			}
			return iOldUsedElements;
		}
		else
		{
			muiUsedElements += (uint8)iNumElements;
			return iOldUsedElements;
		}
	}
	else
	{
		return mcArray.AddNum(iNumElements);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
size CArrayTemplateEmbedded<M, I>::Resize(size iNumElements)
{
	size	iOldUsedElements;

	iOldUsedElements = NumElements();
	if (IsEmbedded())
	{
		if (iNumElements > I)
		{
			BecomeArray(iNumElements);
			return iOldUsedElements;
		}
		else
		{
			muiUsedElements = (uint8)iNumElements;
			return iOldUsedElements;
		}
	}
	else
	{
		if (iNumElements <= I)
		{
			BecomeEmbedded(iNumElements);
			return iOldUsedElements;
		}
		else
		{
			mcArray.Resize(iNumElements);
			return iOldUsedElements;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
M* CArrayTemplateEmbedded<M, I>::InsertAt(size iIndex)
{
	void*	pSource;
	void*	pDest;
	M*		pv;
	size	iOldUsedElements;

	if (IsEmbedded())
	{
		iOldUsedElements = muiUsedElements;
		if (iIndex > iOldUsedElements)
		{
			return NULL;
		}

		if (muiUsedElements + 1 > I)
		{
			if (!BecomeArray(iOldUsedElements + 1))
			{
				return NULL;
			}

			pSource = mcArray.Get(iIndex);
			pDest = RemapSinglePointer(pSource, sizeof(M));
			memmove(pDest, pSource, (size)(sizeof(M) * (iOldUsedElements - iIndex)));
			pv = (M*)pSource;
		}
		else
		{
			muiUsedElements++;
			pSource = &mam[iIndex];
			pDest = RemapSinglePointer(pSource, sizeof(M));
			memmove(pDest, pSource, (size)(sizeof(M) * (iOldUsedElements - iIndex)));
			pv = (M*)pSource;
		}
		return PostMalloc(pv);
	}
	else
	{
		return mcArray.InsertAt(iIndex);  //Which constructs it.
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
M* CArrayTemplateEmbedded<M, I>::InsertAt(M* pvData, size iIndex)
{
	M*	pvAdded;

	pvAdded = InsertAt(iIndex);
	if (pvAdded)
	{
		memcpy(pvAdded, pvData, sizeof(M));
	}
	return pvAdded;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
bool CArrayTemplateEmbedded<M, I>::IsEmpty(void) const
{
	return NumElements() == 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
bool CArrayTemplateEmbedded<M, I>::IsNotEmpty(void) const
{
	return NumElements() != 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
size CArrayTemplateEmbedded<M, I>::NumElements(void) const
{
	if (IsEmbedded())
	{
		return muiUsedElements;
	}
	else if (IsArray())
	{
		return mcArray.NumElements();
	}
	else
	{
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
bool CArrayTemplateEmbedded<M, I>::Remove(M* pvData, bool bPreserveOrder)
{
	size		iIndex;

	iIndex = Find(pvData);
	if (iIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		RemoveAt(iIndex, bPreserveOrder);
		return true;
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
void CArrayTemplateEmbedded<M, I>::RemoveAt(size iIndex, bool bPreserveOrder)
{
	void*	pvSource;
	void*	pvDest;
	size	iMove;

	if (IsEmbedded())
	{
		pvDest = Get(iIndex);
		if (pvDest)
		{
			pvSource = RemapSinglePointer(pvDest, sizeof(M));

			muiUsedElements--;

			iMove = (size)muiUsedElements - iIndex;
			if (iMove > 0)
			{
				memmove(pvDest, pvSource, (size)(sizeof(M) * iMove));
			}
		}
	}
	else
	{
		mcArray.RemoveAt(iIndex, bPreserveOrder);
		if (mcArray.NumElements() <= I)
		{
			BecomeEmbedded(mcArray.NumElements());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
M* CArrayTemplateEmbedded<M, I>::SafeGet(size iIndex)
{
	return Get(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
template<int8 J>
void CArrayTemplateEmbedded<M, I>::Copy(CArrayTemplateEmbedded<M, J>* pcArrayTemplateEmbedded)
{
	size	i;
	size	iNumElements;
	M*		pvData;

	iNumElements = pcArrayTemplateEmbedded->NumElements();
	for (i = 0; i < iNumElements; i++)
	{
		pvData = pcArrayTemplateEmbedded->Get(i);
		Add(pvData);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
bool CArrayTemplateEmbedded<M, I>::TestInternalConsistency(void)
{
	if (IsEmbedded())
	{
		if (muiFlags & ARRAY_EMBEDDED_FLAG_ARRAY)
		{
			return false;
		}
		return muiUsedElements <= I;
	}
	else if (IsArray())
	{
		if (muiFlags & ARRAY_EMBEDDED_FLAG_EMBEDDED)
		{
			return false;
		}

		if (muiUsedElements != ARRAY_EMBEDDED_SIZE_UNUSED)
		{
			return false;
		}

		if (sizeof(M) != mcArray.ElementSize())
		{
			return false;
		}
		return true;
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
void CArrayTemplateEmbedded<M, I>::Zero(void)
{
	if (IsEmbedded())
	{
		if (muiUsedElements != 0)
		{
			memset(mam, 0, muiUsedElements * sizeof(M));
		}
	}
	else
	{
		mcArray.Zero();
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
bool CArrayTemplateEmbedded<M, I>::Write(CFileWriter* pcFileWriter)
{
	size	uiNumElements;

	uiNumElements = NumElements();
	if (!pcFileWriter->WriteSize((size)sizeof(M)) || !pcFileWriter->WriteSize(uiNumElements))
	{
		return false;
	}
	return (uiNumElements == 0) || pcFileWriter->WriteData(GetData(), (lsize)uiNumElements * sizeof(M));
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
bool CArrayTemplateEmbedded<M, I>::Read(CFileReader* pcFileReader)
{
	//Do not call .Init() before Read().

	size	uiElementSize;
	size	uiNumElements;
	bool	bResult;

	Init();
	if (!pcFileReader->ReadSize(&uiElementSize) || (uiElementSize != sizeof(M)) || !pcFileReader->ReadSize(&uiNumElements))
	{
		return false;
	}

	if (uiNumElements <= I)
	{
		AddNum(uiNumElements);
		bResult = (uiNumElements == 0) || pcFileReader->ReadData(mam, (lsize)uiNumElements * sizeof(M));
	}
	else
	{
		//The count may be a damaged file's: the array grows as they are read.
		BecomeArray(0);
		bResult = mcArray.ReadElements(pcFileReader, uiNumElements);
	}
	if (!bResult)
	{
		//An array that can't be read holds nothing: its caller, which mustn't Init it, can't know to Kill it.
		ReInit();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
void CArrayTemplateEmbedded<M, I>::Swap(size iIndex1, size iIndex2)
{
	M*	pv1;
	M*	pv2;
	M	v;

	pv1 = Get(iIndex1);
	pv2 = Get(iIndex2);

	v = *pv1;
	*pv1 = *pv2;
	*pv2 = v;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
void CArrayTemplateEmbedded<M, I>::QuickSort(DataCompare fCompare)
{
	::QuickSort(fCompare, GetData(), sizeof(M), NumElements());
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
void CArrayTemplateEmbedded<M, I>::BubbleSort(DataCompare fCompare)
{
	::BubbleSort(fCompare, GetData(), sizeof(M), NumElements());
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
bool CArrayTemplateEmbedded<M, I>::FindInSorted(M* pvData, DataCompare fCompare, size* piIndex)
{
	size	iLeft;
	size	iRight;
	size	iMiddle;
	int		iResultMiddle;

	//If not found piIndex is where pvData would be inserted.
	if (NumElements() == 0)
	{
		*piIndex = 0;
		return false;
	}

	iLeft = 0;
	iRight = NumElements() - 1;
	iResultMiddle = 0;
	iMiddle = 0;
	while (iLeft <= iRight)
	{
		iMiddle = (iLeft + iRight) >> 1; //Divide by 2
		iResultMiddle = fCompare(pvData, Get(iMiddle));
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


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
void CArrayTemplateEmbedded<M, I>::Push(M* pvData)
{
	M*	pvDest;

	if (IsEmbedded())
	{
		//Add moves the elements into the array when the embedded ones are full.
		pvDest = Add();
		if (pvDest)
		{
			memcpy(pvDest, pvData, sizeof(M));
		}
	}
	else
	{
		mcArray.Push(pvData);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
M* CArrayTemplateEmbedded<M, I>::Push(void)
{
	return Add();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
M* CArrayTemplateEmbedded<M, I>::PushCopy(void)
{
	M*	pvDest;
	M*	pvSource;

	if (NumElements() > 0)
	{
		pvDest = Add();
		if (pvDest)
		{
			pvSource = Get(NumElements() - 2);
			memcpy(pvDest, pvSource, sizeof(M));
		}
		return pvDest;
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
bool CArrayTemplateEmbedded<M, I>::Pop(M* pvDest)
{
	void*	pvSource;
	size	iNumElements;

	iNumElements = NumElements();
	if (iNumElements != 0)
	{
		pvSource = Get(iNumElements - 1);
		memcpy(pvDest, pvSource, sizeof(M));
		RemoveAt(iNumElements - 1);
		return true;
	}
	else
	{
		memset(pvDest, 0, sizeof(M));
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
bool CArrayTemplateEmbedded<M, I>::Pop(void)
{
	return RemoveTail();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
M* CArrayTemplateEmbedded<M, I>::Tail(void)
{
	if (IsEmbedded())
	{
		return (muiUsedElements != 0) ? &mam[muiUsedElements - 1] : NULL;
	}
	return mcArray.Tail();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
bool CArrayTemplateEmbedded<M, I>::RemoveTail(void)
{
	size	iNumElements;

	iNumElements = NumElements();
	if (iNumElements != 0)
	{
		RemoveAt(iNumElements - 1);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, int8 I>
bool CArrayTemplateEmbedded<M, I>::RemoveFirst(void)
{
	size	iNumElements;

	iNumElements = NumElements();
	if (iNumElements != 0)
	{
		RemoveAt(0);
		return true;
	}
	return false;
}


#endif // __ARRAY_EMBEDDED_H__

