#include "GlobalMemory.h"
#include "Chars.h"
#include "Logger.h"
#include "ArrayBlockSorted.h"
#include "ErrorTypes.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayBlockSorted::_Init(void)
{
	maSortedArray._Init();
	maaHoldingArrays._Init();
	mfCompare = NULL;
	mpuiInsertionIndices = NULL;
	miElementSize = 0;
	miHoldingBufferSize = 0;
	mbOverwrite = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayBlockSorted::Init(size iElementSize, DataCompare fCompare)
{
	Init(&gcSystemAllocator, iElementSize, 256, 4, fCompare);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayBlockSorted::Init(size iElementSize, size iHoldingBufferSize, size iHoldingBuffers, DataCompare fCompare)
{
	Init(&gcSystemAllocator, iElementSize, iHoldingBufferSize, iHoldingBuffers, fCompare);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//False if the holding arrays couldn't be allocated: it has none then.
bool CArrayBlockSorted::Init(CMallocator* pcMalloc, size iElementSize, size iHoldingBufferSize, size iHoldingBuffers, DataCompare fCompare)
{
	CArrayBlock*	paHoldingArray;
	size			i;

	CMalloc::Init(pcMalloc);
	miHoldingBufferSize = iHoldingBufferSize;
	miElementSize = iElementSize;
	mfCompare = fCompare;
	mbOverwrite = false;

	maSortedArray.Init(pcMalloc, miElementSize);
	maaHoldingArrays.Init(pcMalloc);
	//Made when first needed (CalculateInsertionIndices): an array nothing is added to stays small.
	mpuiInsertionIndices = NULL;
	//Holding arrays of no elements would always be full: there are none then.
	if ((iHoldingBuffers > 0) && (iHoldingBufferSize > 0))
	{
		maaHoldingArrays.Resize(iHoldingBuffers);
		if (maaHoldingArrays.NumElements() != iHoldingBuffers)
		{
			return false;
		}
		for (i = 0; i < iHoldingBuffers; i++)
		{
			paHoldingArray = maaHoldingArrays.Get(i);
			paHoldingArray->Init(pcMalloc, miElementSize);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// NO_INLINE: the reads call it wherever they can fail.
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE void CArrayBlockSorted::Kill(void)
{
	CArrayBlock*	paHoldingArray;
	size			i;
	size			iNumElements;

	iNumElements = maaHoldingArrays.NumElements();
	if (mpuiInsertionIndices)
	{
		mpcMalloc->Free(mpuiInsertionIndices);
		mpuiInsertionIndices = NULL;
	}
	for (i = 0; i < iNumElements; i++)
	{
		paHoldingArray = maaHoldingArrays.Get(i);
		paHoldingArray->Kill();
	}
	maaHoldingArrays.Kill();
	maSortedArray.Kill();
	CMalloc::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBlockSorted::Add(void* pv)
{
	bool	bUpdateSortedArray;
	bool	bAdded;

	if (maaHoldingArrays.NumElements() > 0)
	{
		//They are only full here if there was no memory to merge them when the last filled.
		if ((maaHoldingArrays.Tail()->NumElements() >= miHoldingBufferSize) && (InsertHoldingIntoSorted() == 0))
		{
			return false;
		}
		bAdded = AddIntoHoldingArrays(pv, &bUpdateSortedArray);
		if (bUpdateSortedArray)
		{
			InsertHoldingIntoSorted();
		}
		return bAdded;
	}
	else
	{
		return InsertIntoArrayBlock(&maSortedArray, pv);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBlockSorted::AddIntoHoldingArrays(void* pv, bool* pbUpdateSortedArray)
{
	bool			bAdded;
	CArrayBlock*	paHoldingArray;
	size			i;
	size			iNumElements;

	iNumElements = maaHoldingArrays.NumElements();
	for (i = 0; i < iNumElements; i++)
	{
		paHoldingArray = maaHoldingArrays.Get(i);
		if (paHoldingArray->NumElements() < miHoldingBufferSize)
		{
			bAdded = InsertIntoArrayBlock(paHoldingArray, pv);
			if (bAdded)
			{
				if ((paHoldingArray->NumElements() == miHoldingBufferSize) && (i == maaHoldingArrays.NumElements() - 1))
				{
					*pbUpdateSortedArray = true;
				}
				else
				{
					*pbUpdateSortedArray = false;
				}
				return true;
			}
			else
			{
				*pbUpdateSortedArray = false;
				return false;
			}
		}
	}

	*pbUpdateSortedArray = false;
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBlockSorted::InsertIntoArrayBlock(CArrayBlock* paBlock, void* pv)
{
	size	iIndex;
	bool	bFound;

	bFound = paBlock->FindInSorted(pv, mfCompare, &iIndex);
	if (!bFound)
	{
		return paBlock->InsertAt(pv, iIndex) != NULL;
	}
	else
	{
		if (mbOverwrite)
		{
			paBlock->Set(iIndex, pv);
			return true;
		}
		else
		{
			return false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CArrayBlockSorted::InsertHoldingIntoSorted(void)
{
	CArrayBlock		aMergedHoldingArrays;
	size			uiInserted;

	aMergedHoldingArrays.Init(mpcMalloc, miElementSize);
	uiInserted = 0;
	if (MergeHoldingArrays(&aMergedHoldingArrays) && aMergedHoldingArrays.IsNotEmpty() && InsertMergedIntoSorted(&aMergedHoldingArrays))
	{
		uiInserted = aMergedHoldingArrays.NumElements();
		ClearHoldingArrays();
	}
	aMergedHoldingArrays.Kill();

	return uiInserted;
}


//////////////////////////////////////////////////////////////////////////
//
// False, with the big array as it was, if there isn't the memory.
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBlockSorted::InsertMergedIntoSorted(CArrayBlock* paMergedHoldingArrays)
{
	size*	paiInsertionIndices;
	size	uiOldLength;

	if (maSortedArray.IsEmpty())
	{
		maSortedArray.Copy(paMergedHoldingArrays);
		return maSortedArray.NumElements() == paMergedHoldingArrays->NumElements();
	}

	paiInsertionIndices = CalculateInsertionIndices(paMergedHoldingArrays);
	if (paiInsertionIndices == NULL)
	{
		return false;
	}
	uiOldLength = maSortedArray.NumElements();
	if (maSortedArray.InsertArrayAfterEnd(paMergedHoldingArrays) == NULL)
	{
		return false;
	}
	InsertHoldingIntoSorted(paiInsertionIndices, uiOldLength, paMergedHoldingArrays);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayBlockSorted::ClearHoldingArrays(void)
{
	CArrayBlock*	paHoldingArray;
	size			i;
	size			iNumElements;

	iNumElements = maaHoldingArrays.NumElements();
	for (i = 0; i < iNumElements; i++)
	{
		paHoldingArray = maaHoldingArrays.Get(i);
		paHoldingArray->ReInit();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBlockSorted::MergeHoldingArrays(CArrayBlock* paMergedArray)
{
	if (maaHoldingArrays.NumElements() == 1)
	{
		paMergedArray->Copy(maaHoldingArrays.Get(0));
		return paMergedArray->NumElements() == maaHoldingArrays.Get(0)->NumElements();
	}
	else
	{
		return SortMerge(paMergedArray);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: RemoveFromHoldingArrays looks for one element; only the walk of the arrays is shared.
bool CArrayBlockSorted::SortMerge(CArrayBlock* paMergedArray)
{
	CArrayBlock*	paHoldingArray;
	size			i;
	size			iNumElements;

	iNumElements = maaHoldingArrays.NumElements();
	for (i = 0; i < iNumElements; i++)
	{
		paHoldingArray = maaHoldingArrays.Get(i);
		if (paHoldingArray->IsNotEmpty() && (paMergedArray->InsertArrayAfterEnd(paHoldingArray) == NULL))
		{
			return false;
		}
	}

	paMergedArray->QuickSort(mfCompare);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayBlockSorted::InsertHoldingIntoSorted(size* paiInsertionIndices, size uiLength, CArrayBlock* paSourceArray)
{
	void*	pvSortedArrayElementData;

	size	indexIndex;
	size	sortedIndex;
	size	destIndex;
	size	startIndex;
	size	nextSortedIndex;
	size	length;
	void*	pvOther;

	pvSortedArrayElementData = maSortedArray.GetData();

	indexIndex = ARRAY_ELEMENT_NOT_FOUND;
	sortedIndex = 0;
	destIndex = 0;
	startIndex = paSourceArray->NumElements() - 1;
	nextSortedIndex = uiLength;

	for (;;)
	{
		for (indexIndex = startIndex; indexIndex != ARRAY_ELEMENT_NOT_FOUND; indexIndex--)
		{
			sortedIndex = paiInsertionIndices[indexIndex];
			destIndex = sortedIndex + indexIndex;
			if (sortedIndex >= nextSortedIndex)
			{
				pvOther = paSourceArray->Get(indexIndex);
				maSortedArray.Set(destIndex, pvOther);
			}
			else
			{
				break;
			}
		}

		if (indexIndex != ARRAY_ELEMENT_NOT_FOUND)
		{
			length = nextSortedIndex - sortedIndex;
			startIndex = indexIndex;
			nextSortedIndex = nextSortedIndex - length;
			memmove(RemapSinglePointer(pvSortedArrayElementData, (size)((destIndex + 1) * miElementSize)), RemapSinglePointer(pvSortedArrayElementData, (size)(sortedIndex * miElementSize)), (size)(length * miElementSize));
		}
		else
		{
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size* CArrayBlockSorted::CalculateInsertionIndices(CArrayBlock* paMergedHoldingArrays)
{
	size	iIndex;
	void*	pv;
	size	i;
	size	iNumElements;

	if (!mpuiInsertionIndices)
	{
		mpuiInsertionIndices = (size*)mpcMalloc->Malloc((lsize)miHoldingBufferSize * maaHoldingArrays.NumElements() * sizeof(size));
		if (mpuiInsertionIndices == NULL)
		{
			return NULL;
		}
	}

	iNumElements = paMergedHoldingArrays->NumElements();
	for (i = 0; i < iNumElements; i++)
	{
		pv = paMergedHoldingArrays->Get(i);
		maSortedArray.FindInSorted(pv, mfCompare, &iIndex);
		mpuiInsertionIndices[i] = iIndex;
	}

	return mpuiInsertionIndices;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBlockSorted::Contains(void* pv)
{
	void*	pvFound;

	pvFound = Get(pv);
	if (pvFound)
	{
		return true;
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBlockSorted::Remove(void* pv)
{
	bool	bRemoved;

	bRemoved = RemoveFromSortedArray(pv);
	if (bRemoved)
	{
		return true;
	}

	bRemoved = RemoveFromHoldingArrays(pv);
	return bRemoved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CArrayBlockSorted::Get(void* pv)
{
	void*	pvFound;

	pvFound = FindInSortedArray(pv);
	if (pvFound)
	{
		return pvFound;
	}
	else
	{
		pvFound = FindInHoldingArrays(pv);
		if (pvFound)
		{
			return pvFound;
		}
		else
		{
			return NULL;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CArrayBlockSorted::FindInHoldingArrays(void* pv)
{
	bool			bFound;
	size			iIndex;
	CArrayBlock*	paHoldingArray;
	size			i;
	void*			pvData;
	size			iNumElements;

	iNumElements = maaHoldingArrays.NumElements();
	for (i = 0; i < iNumElements; i++)
	{
		paHoldingArray = maaHoldingArrays.Get(i);
		bFound = paHoldingArray->FindInSorted(pv, mfCompare, &iIndex);
		if (bFound)
		{
			pvData = paHoldingArray->Get(iIndex);
			return pvData;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CArrayBlockSorted::FindInSortedArray(void* pv)
{
	size	iIndex;
	bool	bFound;
	void*	pvData;

	bFound = maSortedArray.FindInSorted(pv, mfCompare, &iIndex);
	if (bFound)
	{
		pvData = maSortedArray.Get(iIndex);
		return pvData;

	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBlockSorted::RemoveFromHoldingArrays(void* pv)
{
	bool			bFound;
	size			iIndex;
	CArrayBlock*	paHoldingArray;
	size			i;
	size			uiNumElements;

	uiNumElements = maaHoldingArrays.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		paHoldingArray = maaHoldingArrays.Get(i);
		bFound = paHoldingArray->FindInSorted(pv, mfCompare, &iIndex);
		if (bFound)
		{
			paHoldingArray->RemoveAt(iIndex);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBlockSorted::RemoveFromSortedArray(void* pv)
{
	size	iIndex;
	bool	bFound;

	bFound = maSortedArray.FindInSorted(pv, mfCompare, &iIndex);
	if (bFound)
	{
		maSortedArray.RemoveAt(iIndex);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CArrayBlockSorted::StartIteration(SArraySortedIterator* psIter)
{
	psIter->iArrayBlock = 0;
	psIter->iIndex = 0;
	return IterateFromCurrent(psIter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CArrayBlockSorted::Iterate(SArraySortedIterator* psIter)
{
	if (GetArrayBlock(psIter->iArrayBlock) == NULL)
	{
		return NULL;
	}

	psIter->iIndex++;
	return IterateFromCurrent(psIter);
}


//////////////////////////////////////////////////////////////////////////
//
// The element at the iterator, or if its array has no more the first in
// the next array that isn't empty.  Holding arrays can be empty with
// ones after them that aren't: removing empties them.
//
//////////////////////////////////////////////////////////////////////////
void* CArrayBlockSorted::IterateFromCurrent(SArraySortedIterator* psIter)
{
	CArrayBlock*	paArray;

	for (;;)
	{
		paArray = GetArrayBlock(psIter->iArrayBlock);
		if (paArray == NULL)
		{
			return NULL;
		}
		if (psIter->iIndex < paArray->NumElements())
		{
			return paArray->Get(psIter->iIndex);
		}
		psIter->iArrayBlock++;
		psIter->iIndex = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CArrayBlockSorted::GetIterated(SArraySortedIterator* psIter)
{
	CArrayBlock*	paHoldingArray;

	paHoldingArray = GetArrayBlock(psIter->iArrayBlock);
	if (paHoldingArray)
	{
		return paHoldingArray->SafeGet(psIter->iIndex);
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBlockSorted::WriteHeader(CFileWriter* pcFileWriter)
{
	return WriteHeader(pcFileWriter, miElementSize);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
//uiFileElementSize is written in place of the element size.
bool CArrayBlockSorted::WriteHeader(CFileWriter* pcFileWriter, size uiFileElementSize)
{
	ReturnOnFalse(pcFileWriter->WriteSize(miHoldingBufferSize));
	ReturnOnFalse(pcFileWriter->WriteSize(uiFileElementSize));
	ReturnOnFalse(pcFileWriter->WriteSize(maaHoldingArrays.NumElements()));
	ReturnOnFalse(pcFileWriter->WriteBool(mbOverwrite));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBlockSorted::Write(CFileWriter* pcFileWriter)
{
	bool	bResult;

	bResult = WriteMallocator(pcFileWriter, mpcMalloc);
	if (!bResult)
	{
		return false;
	}

	bResult = WriteHeader(pcFileWriter);
	if (!bResult)
	{
		return false;
	}

	InsertHoldingIntoSorted();
	if (GetHoldingSize() != 0)
	{
		return gcLogger.Error2(__METHOD__, " There is no memory to merge the array's elements.", NULL);
	}
	return maSortedArray.Write(pcFileWriter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBlockSorted::ReadHeader(CMallocator* pcMalloc, CFileReader* pcFileReader, DataCompare fCompare)
{
	return ReadHeader(pcMalloc, pcFileReader, fCompare, MAX_SIZE, MAX_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
//The element size in the file must be uiFileElementSize and the elements are uiElementSize in memory.  MAX_SIZE for
//both uses the element size in the file.
bool CArrayBlockSorted::ReadHeader(CMallocator* pcMalloc, CFileReader* pcFileReader, DataCompare fCompare, size uiFileElementSize, size uiElementSize)
{
	size			iHoldingBufferSize;
	size			iElementSize;
	size			iHoldingBuffers;
	bool			bOverwrite;

	ReturnOnFalse(pcFileReader->ReadSize(&iHoldingBufferSize));
	ReturnOnFalse(pcFileReader->ReadSize(&iElementSize));
	ReturnOnFalse(pcFileReader->ReadSize(&iHoldingBuffers));
	ReturnOnFalse(pcFileReader->ReadBool(&bOverwrite));

	if (uiFileElementSize != MAX_SIZE)
	{
		if (iElementSize != uiFileElementSize)
		{
			return false;
		}
		iElementSize = uiElementSize;
	}

	//The counts are the file's: the insertion indices' size, all the holding arrays' elements, mustn't wrap round.
	if ((iElementSize == 0) || (iHoldingBuffers > MAX_HOLDING_ARRAYS) || ((iHoldingBuffers != 0) && ((iHoldingBufferSize == 0) || (iHoldingBufferSize > MAX_LSIZE / sizeof(size) / iHoldingBuffers))))
	{
		return false;
	}

	if (!Init(pcMalloc, iElementSize, iHoldingBufferSize, iHoldingBuffers, fCompare))
	{
		Kill();
		return false;
	}
	mbOverwrite = bOverwrite;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The sorted array's own header, how many elements the file says follow it
// handed back.  No room is made for them: the count is the file's, and may
// be damaged.
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBlockSorted::ReadSortedHeader(CFileReader* pcFileReader, size uiFileElementSize, size* puiNumElements)
{
	SArrayHeaderBase<SArrayNaturalSize>	sHeader;

	if (!sHeader.Read(pcFileReader) || (sHeader.miElementSize != uiFileElementSize))
	{
		return false;
	}
	*puiNumElements = sHeader.miUsedElements;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBlockSorted::Read(CFileReader* pcFileReader, DataCompare fCompare, CLifeInit<CMallocator>* pcMallocLife)
{
	CMallocator*			pcMalloc;
	CLifeInit<CMallocator>	cSorted;
	size					uiNumElements;
	bool					bResult;

	pcMalloc = ReadMallocator(pcFileReader, pcMallocLife);
	if (pcMalloc == NULL)
	{
		return MallocLifeFailed(pcMallocLife);
	}

	if (!ReadHeader(pcMalloc, pcFileReader, fCompare))
	{
		return MallocLifeFailed(pcMallocLife);
	}

	//The big array names the mallocator again.  It has this array's, as when it was written, so a second local one isn't kept.
	bResult = ReadMallocator(pcFileReader, &cSorted) != NULL;
	cSorted.Kill();
	bResult = bResult && maSortedArray.ReadHeader(pcFileReader, pcMalloc, miElementSize, miElementSize, &uiNumElements);
	bResult = bResult && maSortedArray.ReadElements(pcFileReader, uiNumElements);
	if (!bResult)
	{
		Kill();
		return MallocLifeFailed(pcMallocLife);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayBlockSorted::SetOverwrite(bool bOverwrite)
{
	mbOverwrite = bOverwrite;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CArrayBlock* CArrayBlockSorted::GetArrayBlock(size iIndex)
{
	CArrayBlock*	paHoldingArray;

	if (maSortedArray.NumElements() > 0)
	{
		if (iIndex == 0)
		{
			return &maSortedArray;
		}
		else
		{
			paHoldingArray = maaHoldingArrays.SafeGet(iIndex - 1);
			return paHoldingArray;
		}
	}
	else
	{
		paHoldingArray = maaHoldingArrays.SafeGet(iIndex);
		return paHoldingArray;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CArrayBlock* CArrayBlockSorted::GetSortedArray(void)
{
	return &maSortedArray;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CArrayBlockSorted::NumElements(void)
{
	return GetSortedSize() + GetHoldingSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CArrayBlockSorted::GetSortedSize(void) const
{
	return maSortedArray.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CArrayBlockSorted::GetHoldingSize(void)
{
	size			iSize;
	CArrayBlock*	paHoldingArray;
	size			i;
	size			uiNumElements;

	iSize = 0;
	uiNumElements = maaHoldingArrays.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		paHoldingArray = maaHoldingArrays.Get(i);

		iSize += paHoldingArray->NumElements();
	}
	return iSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CArrayBlockSorted::GetInSorted(size iIndex)
{
	return maSortedArray.SafeGet(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CArrayBlockSorted::GetInHolding(size iArray, size iIndex)
{
	CArrayBlock*	paHoldingArray;

	paHoldingArray = maaHoldingArrays.SafeGet(iArray);
	if (!paHoldingArray)
	{
		return NULL;
	}

	return paHoldingArray->SafeGet(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CArrayBlockSorted::ByteSize(void)
{
	lsize			uiSize;
	CArrayBlock*	paHoldingArray;
	size			i;
	size			uiNumElements;

	uiSize = 0;
	uiNumElements = maaHoldingArrays.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		paHoldingArray = maaHoldingArrays.Get(i);

		uiSize += paHoldingArray->ByteSize();
	}
	uiSize += maaHoldingArrays.ByteSize();
	uiSize += maSortedArray.ByteSize();
	if (mpuiInsertionIndices)
	{
		uiSize += (lsize)miHoldingBufferSize * maaHoldingArrays.NumElements() * sizeof(size);
	}
	return uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayBlockSorted::Print(CChars* psz)
{
	CArrayBlock*	paHoldingArray;
	size			i;
	size			uiNumElements;

	uiNumElements = maaHoldingArrays.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		paHoldingArray = maaHoldingArrays.Get(i);

		psz->Append("Holding Array [")->Append(i)->Append("] Elements [")->Append(paHoldingArray->NumElements())->Append("]")->AppendNewLine();
	}
	psz->Append("Main Array Elements [")->Append(maSortedArray.NumElements())->Append("]")->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayBlockSorted::Dump(void)
{
	CChars sz;

	sz.Init();
	Print(&sz);
	sz.DumpKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CArrayBlockSorted::Sort(void)
{
	maSortedArray.QuickSort(mfCompare);

	CArrayBlock*	paHoldingArray;
	size			i;
	size			uiNumElements;

	uiNumElements = maaHoldingArrays.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		paHoldingArray = maaHoldingArrays.Get(i);
		paHoldingArray->QuickSort(mfCompare);
	}

	return InsertHoldingIntoSorted();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBlockSorted::IsSorted(void)
{
	if (!maSortedArray.IsSorted(mfCompare))
	{
		return false;
	}

	CArrayBlock*	paHoldingArray;
	size			i;
	size			uiNumElements;

	uiNumElements = maaHoldingArrays.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		paHoldingArray = maaHoldingArrays.Get(i);
		if (!paHoldingArray->IsSorted(mfCompare))
		{
			return false;
		}
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
DataCompare CArrayBlockSorted::GetCompare(void) const
{
	return mfCompare;
}