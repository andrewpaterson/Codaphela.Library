#ifndef __ARRAY_BASE_H__
#define __ARRAY_BASE_H__
#include "PointerRemapper.h"
#include "Mallocator.h"
#include "FileIO.h"
#include "Malloc.h"
#include "ArrayElementNotFound.h"
#include "DataCompare.h"
#include "StringHelper.h"
#include "Memory32.h"


#define ARRAY_READ_BYTES		2048	//An array read from a file takes memory for this many bytes at first.

//Arrays of pointers write this, the size of a pointer in a 32 bit build, as their element size so the file is the same
//in 32 and 64 bit builds.
#define ARRAY_FILE_POINTER_SIZE	4


//The size policy of the arrays counted in size.
struct SArrayNaturalSize
{
	typedef size		Count;

	static const size	Max = MAX_SIZE;
	static const size	NotFound = ARRAY_ELEMENT_NOT_FOUND;
#if defined(SIZE_16)
	static const bool	CheckSize = true;
#else
	static const bool	CheckSize = false;
#endif // SIZE_16

	static void*	Copy(void* pvDest, const void* pvSource, size uiBytes)	{ return memcpy(pvDest, pvSource, uiBytes); }
	static void*	Move(void* pvDest, const void* pvSource, size uiBytes)	{ return memmove(pvDest, pvSource, uiBytes); }
	static void*	Set(void* pvDest, int iValue, size uiBytes)				{ return memset(pvDest, iValue, uiBytes); }
	static int		Compare(const void* pv1, const void* pv2, size uiBytes)	{ return memcmp(pv1, pv2, uiBytes); }
	static void		Swap(const void* pv1, const void* pv2, size uiBytes)	{ MemSwp(pv1, pv2, uiBytes); }
};


//The size policy of the arrays counted in lsize, which can pass 64KB.
struct SArrayLargeSize
{
	typedef lsize		Count;

	static const lsize	Max = MAX_LSIZE;
	static const lsize	NotFound = ARRAY_LARGE_ELEMENT_NOT_FOUND;
	static const bool	CheckSize = false;

	//A large array can pass 64KB: the 32 suffixed functions (Memory32.h).
	static void*	Copy(void* pvDest, const void* pvSource, lsize uiBytes)	{ return memcpy32(pvDest, pvSource, uiBytes); }
	static void*	Move(void* pvDest, const void* pvSource, lsize uiBytes)	{ return memmove32(pvDest, pvSource, uiBytes); }
	static void*	Set(void* pvDest, int iValue, lsize uiBytes)			{ return memset32(pvDest, iValue, uiBytes); }
	static int		Compare(const void* pv1, const void* pv2, lsize uiBytes)	{ return memcmp32(pv1, pv2, uiBytes); }
	static void		Swap(const void* pv1, const void* pv2, lsize uiBytes)	{ MemSwp32(pv1, pv2, uiBytes); }
};


//An array's element size, element count and chunk size, as a file keeps them.
template<class SIZE>
struct SArrayHeaderBase
{
	typedef typename SIZE::Count	Count;

	Count	miElementSize;
	Count	miUsedElements;
	Count	miChunkSize;

	bool	Write(CFileWriter* pcFileWriter);
	bool	Read(CFileReader* pcFileReader);
};

class CRandom;
//An array of elements of one size, kept in order in one block of memory.
template<class SIZE>
class CArrayBlockBase : public CMalloc, protected SArrayHeaderBase<SIZE>
{
public:
	typedef SIZE					SizePolicy;		//The arrays deriving from it are written with these.
	typedef typename SIZE::Count	Count;

protected:
	using SArrayHeaderBase<SIZE>::miElementSize;
	using SArrayHeaderBase<SIZE>::miUsedElements;
	using SArrayHeaderBase<SIZE>::miChunkSize;

	Count	miNumElements;
	void*	mpvArray;

public:
	void	_Init(void);
	void	Init(Count iElementSize);
	void	Init(CMallocator* pcMalloc, Count iElementSize);
	void	Init(CMallocator* pcMalloc, Count iElementSize, Count iChunkSize);
	void	Init(CMallocator* pcMalloc, Count iElementSize, void* pvData, Count uiNumData);
	void	ReInit(void);

	void	Finalise(void);
	void	Fake(Count iElementSize, void* pvData, Count iNum, Count iChunkSize = 1);
	void	TakeFrom(CArrayBlockBase<SIZE>* pcSource);

	void	Kill(void);

	void	SetAllocateSize(Count iSize);
	void	FakeSetUsedElements(Count iUsedElements);

	Count	NumElements(void) const;
	bool	IsEmpty(void) const;
	bool	IsNotEmpty(void) const;
	Count	AllocatedElements(void) const;
	Count	ElementSize(void) const;

	void*	Add(void);
	void*	Add(void* pvData);
	void*	AddGetIndex(Count* piIndex);
	Count	AddExistingGetIndex(void* pvData);
	Count	AddIfUnique(void* pvData);
	Count	AddIfUniqueKey(void* pvData, Count iKeyOffset, Count iKeySize);

	void	Copy(CArrayBlockBase<SIZE>* pcOtherArray);

	void*	Get(Count iIndex);
	void*	SafeGet(Count iIndex);
	void*	GetData(void) const;
	void	GetHeader(SArrayHeaderBase<SIZE>* psHeader);
	Count	GetIndex(void* pvData);
	void*	Tail(void);

	void*	InsertArrayAfterEnd(CArrayBlockBase<SIZE>* pcOtherArray);
	void*	InsertArrayAt(CArrayBlockBase<SIZE>* pcOtherArray, Count iIndex);
	void*	InsertArrayBeforeStart(CArrayBlockBase<SIZE>* pcOtherArray);
	void*	InsertAt(Count iIndex);
	void*	InsertAt(void* pvData, Count iIndex);
	void*	InsertBlockAfterEnd(void* pvElements, Count iLength);
	void*	InsertBlockAt(void* pvElements, Count iLength, Count iIndex);
	void*	InsertBlockBeforeStart(void* pvElements, Count iLength);
	Count	InsertIntoSorted(DataCompare fCompare, void* pvData, bool bOverwriteExisting);
	void*	InsertNumAt(Count iNumElements, Count iIndex);
	void	InsertBatch(Count iFirstIndex, Count iNumInBatch, Count iNumBatches, Count iStrideToNextBatch);

	bool	Pop(void* pvDest);
	bool	Pop(void);
	void	Push(void* pvData);
	void*	Push(void);
	void*	PushCopy(void);
	bool	PopFirst(void* pvData);
	bool	PopFirst(void);

	Count	AddNum(Count iNumElements);
	Count	RemoveNum(Count iNumElements);
	void*	GrowToAtLeastNumElements(Count iNumElements, bool bClear = false, uint8  uiClear = 0);
	Count	Resize(Count iNumElements);

	void	Sort(DataCompare fCompare);
	void	BubbleSort(DataCompare fCompare);
	void	QuickSort(DataCompare fCompare);
	void	TimSort(DataCompare fCompare);
	void	QuickSort(DataCompareContext fCompare, void* pvContext);
	void	TimSort(DataCompareContext fCompare, void* pvContext);
	bool	IsSorted(DataCompare fCompare);

	void	Reverse(void);
	void	Shuffle(CRandom* pcRandom = NULL);

	bool	Contains(void* pvData);
	bool	Equals(CArrayBlockBase<SIZE>* pcOtherArray);
	Count	Find(void* pvData);
	bool	FindInSorted(void* pvData, DataCompare fCompare, Count* piIndex);
	Count	FindWithIntKey(int iKey);
	Count	FindWithIntKey(int iKey, Count iKeyOffset);
	Count	FindWithSizeKey(size iKey, Count iKeyOffset);
	Count	FindWithKey(void* pvData, Count iKeyOffset, Count iKeySize);

	void	RemoveAt(Count iIndex, bool bPreserveOrder = true);
	void	RemoveAt(Count* paiIndex, Count iNumElements, bool bPreserveOrder = true);
	void	RemoveRange(Count iStartIndex, Count iEndIndexExclusive, bool bPreserveOrder = true);
	bool	RemoveTail(void);
	bool	RemoveFirst(void);
	void	RemoveBatch(Count iFirstIndex, Count iNumInBatch, Count iNumBatches, Count iStrideToNextBatch);
	void	RemoveAll(void);
	bool	Remove(void* pvData, bool bPreserveOrder = true);
	Count	RemoveArray(CArrayBlockBase<SIZE>* pcOtherArray, bool bPreserveOrder = true);
	Count	RemoveArrayFromSorted(CArrayBlockBase<SIZE>* pcOtherArray, DataCompare fCompare);


	void	Set(Count iIndex, void* pvData);
	bool	SafeSet(Count iIndex, void* pvData);
	void	Swap(Count iIndex1, Count iIndex2);
	void	Zero(void);
	void	One(void);

	Count	ByteSize(void);
	Count	ChunkSize(void);
	Count	SetUsedElements(Count iNumElements);

	bool	SetChunkSize(Count iChunkSize);

	bool	Write(CFileWriter* pcFileWriter);
	bool	Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife = NULL);
	bool	Read(CFileReader* pcFileReader, Count uiElementSize, CLifeInit<CMallocator>* pcMallocLife = NULL);
	bool	WriteInts(CFileWriter* pcFileWriter);
	bool	ReadInts(CFileReader* pcFileReader, Count uiElementSize, CLifeInit<CMallocator>* pcMallocLife = NULL);

	bool	WriteAllocatorAndHeader(CFileWriter* pcFileWriter);
	bool	WriteAllocatorAndHeader(CFileWriter* pcFileWriter, Count uiFileElementSize);
	bool	WriteHeader(CFileWriter* pcFileWriter);
	bool	WriteHeader(CFileWriter* pcFileWriter, Count uiFileElementSize);
	bool	ReadAllocatorAndHeader(CFileReader* pcFileReader, Count* puiNumElements, CLifeInit<CMallocator>* pcMallocLife = NULL);
	bool	ReadAllocatorAndHeader(CFileReader* pcFileReader, Count uiFileElementSize, Count uiElementSize, Count* puiNumElements, CLifeInit<CMallocator>* pcMallocLife = NULL);
	bool	ReadHeader(CFileReader* pcFileReader, CMallocator* pcMalloc, Count* puiNumElements);
	bool	ReadHeader(CFileReader* pcFileReader, CMallocator* pcMalloc, Count uiFileElementSize, Count uiElementSize, Count* puiNumElements);
	bool	ReadElements(CFileReader* pcFileReader, Count uiNumElements);

protected:
	bool	BinarySearch(void* pvData, Count iLeft, Count iRight, DataCompare fCompare, Count* piIndex);
	void*	CopyArrayInto(CArrayBlockBase<SIZE>* pcOtherArray, Count iIndex);
	void*	CopyBlockInto(void* pvElements, Count iLength, Count iIndex);
	void	PrivateRemoveAt(Count iIndex, bool bPreserveOrder, Count iDataSize);
	void	PrivateRemoveRange(Count iStartIndex, Count iEndIndexExclusive, bool bPreserveOrder, Count iDataSize);
	Count	RemoveAtNoDeallocate(Count iIndex, bool bPreserveOrder, Count iDataSize);
	bool	SetArraySize(Count iNumElements);
	void	Overflowed(void);
};


//ArrayBlock.cpp instantiates them; no other unit compiles their functions.
extern template struct SArrayHeaderBase<SArrayNaturalSize>;
extern template struct SArrayHeaderBase<SArrayLargeSize>;
extern template class CArrayBlockBase<SArrayNaturalSize>;
extern template class CArrayBlockBase<SArrayLargeSize>;


//The header of an array counted in size.
struct SArrayTemplateHeader : public SArrayHeaderBase<SArrayNaturalSize> {};
//The header of an array counted in lsize.
struct SArrayLargeTemplateHeader : public SArrayHeaderBase<SArrayLargeSize> {};
//An untyped array counted in size: at most 64KB where size is 16 bits.
//Design page: Docs/libraries/baselib/collections.md
class CArrayBlock : public CArrayBlockBase<SArrayNaturalSize> {};
//An untyped array counted in lsize, to pass 64KB where size is 16 bits.
class CArrayLargeBlock : public CArrayBlockBase<SArrayLargeSize> {};


#endif // __ARRAY_BASE_H__

