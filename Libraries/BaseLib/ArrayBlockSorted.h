#ifndef __ARRAY_BLOCK_SORTED_H__
#define __ARRAY_BLOCK_SORTED_H__
#include "SystemAllocator.h"
#include "ArrayBlock.h"
#include "ArrayTemplate.h"
#include "Malloc.h"


//The most holding arrays one read from a file may have: each is made as it is read, and searched by every look-up.
#define MAX_HOLDING_ARRAYS	1024


typedef CArrayTemplate<CArrayBlock> CArrayArrayBlock;


//Where a walk of a CArrayBlockSorted is: which of its arrays, and where in it.
struct SArraySortedIterator
{
	size	iArrayBlock;
	size	iIndex;
};


class CChars;
//A sorted array whose adds go to small sorted holding arrays, merged in later.
//Design page: Docs/libraries/baselib/collections.md
class CArrayBlockSorted : public CMalloc
{
protected:
	CArrayBlock			maSortedArray;
	CArrayArrayBlock	maaHoldingArrays;
	DataCompare			mfCompare;
	size*				mpuiInsertionIndices;

	size				miElementSize;
	size				miHoldingBufferSize;
	bool				mbOverwrite;

public:
	void			_Init(void);
	void			Init(size iElementSize, DataCompare fCompare);
	void			Init(size iElementSize, size iHoldingBufferSize, size iHoldingBuffers, DataCompare fCompare);
	bool			Init(CMallocator* pcMalloc, size iElementSize, size iHoldingBufferSize, size iHoldingBuffers, DataCompare fCompare);
	void			Kill(void);

	bool			Add(void* pv);

	void*			Get(void* pv);

	bool			Contains(void* pv);

	bool			Remove(void* pv);

	void*			StartIteration(SArraySortedIterator* psIter);
	void*			Iterate(SArraySortedIterator* psIter);
	void*			GetIterated(SArraySortedIterator* psIter);

	lsize			ByteSize(void);

	bool			WriteHeader(CFileWriter* pcFileWriter);
	bool			WriteHeader(CFileWriter* pcFileWriter, size uiFileElementSize);
	bool			Write(CFileWriter* pcFileWriter);
	bool			ReadHeader(CMallocator* pcMalloc, CFileReader* pcFileReader, DataCompare fCompare);
	bool			ReadHeader(CMallocator* pcMalloc, CFileReader* pcFileReader, DataCompare fCompare, size uiFileElementSize, size uiElementSize);
	bool			ReadSortedHeader(CFileReader* pcFileReader, size uiFileElementSize, size* puiNumElements);
	bool			Read(CFileReader* pcFileReader, DataCompare fCompare, CLifeInit<CMallocator>* pcMallocLife = NULL);

	void			SetOverwrite(bool bOverwrite);

	size			NumElements(void);
	size			GetSortedSize(void) const;
	size			GetHoldingSize(void);
	void*			GetInSorted(size iIndex);
	void*			GetInHolding(size iArray, size iIndex);

	size			InsertHoldingIntoSorted(void);
	CArrayBlock*	GetSortedArray(void);

	void			Print(CChars* psz);
	void			Dump(void);
	size			Sort(void);
	bool			IsSorted(void);

	DataCompare		GetCompare(void) const;

protected:
	bool			AddIntoHoldingArrays(void* pv, bool* pbUpdateSortedArray);
	void			ClearHoldingArrays(void);
	bool			MergeHoldingArrays(CArrayBlock* paMergedArray);
	bool			SortMerge(CArrayBlock* paMergedArray);
	bool			InsertMergedIntoSorted(CArrayBlock* paMergedHoldingArrays);
	void			InsertHoldingIntoSorted(size* paiInsertionIndices, size uiLength, CArrayBlock* paSourceArray);
	size*			CalculateInsertionIndices(CArrayBlock* paMergedHoldingArrays);
	void*			FindInHoldingArrays(void* pv);
	void*			FindInSortedArray(void* pv);
	bool			RemoveFromHoldingArrays(void* pv);
	bool			RemoveFromSortedArray(void* pv);
	CArrayBlock*	GetArrayBlock(size iIndex);
	void*			IterateFromCurrent(SArraySortedIterator* psIter);
	bool			InsertIntoArrayBlock(CArrayBlock* paBlock, void* pv);
};


#endif // __ARRAY_BLOCK_SORTED_H__

