#include "BaseLib/ArrayBit.h"
#include "BaseLib/ArrayBlock.h"
#include "BaseLib/ArrayBlockSorted.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplateEmbedded.h"
#include "BaseLib/BufferedFile.h"
#include "BaseLib/Chars.h"
#include "BaseLib/CharsImmutable.h"
#include "BaseLib/ChunkFile.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/FreeListAllocator.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "BaseLib/HashMapTemplate.h"
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/LinkedListBlock.h"
#include "BaseLib/LinkedListBlockAligned.h"
#include "BaseLib/LinkedListTemplate.h"
#include "BaseLib/LocalMallocatorConstructors.h"
#include "BaseLib/Logger.h"
#include "BaseLib/Mallocators.h"
#include "BaseLib/MapBlock.h"
#include "BaseLib/MapIntInt.h"
#include "BaseLib/MapIntString.h"
#include "BaseLib/MapLongLong.h"
#include "BaseLib/MapStringInt.h"
#include "BaseLib/MapStringString.h"
#include "BaseLib/MemoryAllocator.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/ScratchPadAllocator.h"
#include "BaseLib/SetBlock.h"
#include "BaseLib/SetString.h"
#include "BaseLib/SetTemplate.h"
#include "BaseLib/SystemAllocator.h"
#include "BaseLib/TreeBlock.h"
#include "BaseLib/TreeTemplate.h"
#include "TestLib/Assert.h"
#ifdef LINUX_GNU
#include <stdio.h>
#include <sys/resource.h>
#include <unistd.h>
#endif // LINUX_GNU


#if defined(__SANITIZE_ADDRESS__)
//A damaged count can ask for more memory than there is: malloc gives NULL then, and so must AddressSanitizer's, which
//would end the program.  Nor does it mark out gigabytes for a file of a few bytes, which takes it seconds.
extern "C" const char* __asan_default_options(void)
{
	return "allocator_may_return_null=1:max_allocation_size_mb=256";
}
#endif // __SANITIZE_ADDRESS__


//Reads one kind of collection from the file and kills it if it was read.  Whether it was.
typedef bool(*DamagedRead)(CFileReader* pcFile);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedFileRead(DamagedRead fRead, void* pvFile, size uiSize)
{
	CFileBasic	cFile;
	SLogConfig	sLogConfig;
	bool		bResult;

	cFile.Init(MemoryFile(pvFile, uiSize));
	cFile.Open(EFM_Read);
	sLogConfig = gcLogger.SetSilent();
	bResult = fRead(&cFile);
	gcLogger.SetConfig(&sLogConfig);
	cFile.Close();
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads the file whole, then cut short at each length, then with each of its
// bytes' places holding a number a count or size mustn't be.  Whether it is
// read or refused the memory it uses must be its own: that is for
// AddressSanitizer and the leak check to say.
//
//////////////////////////////////////////////////////////////////////////
void DamageFile(DamagedRead fRead, CMemoryFile* pcFile)
{
	static const uint32		auiDamage[] = { 0, 1, 0x7f, 0x401, 0x7fffffff, 0x80000000, 0xaaaaaaab, 0xfffffff0, 0xfffffff9, 0xffffffff };

	uint8*	puiDamaged;
	size	uiSize;
	size	uiPos;
	size	i;

	uiSize = (size)pcFile->GetBufferSize();
	AssertTrue(DamagedFileRead(fRead, pcFile->GetBufferPointer(), uiSize));

	for (uiPos = 0; uiPos < uiSize; uiPos++)
	{
		AssertFalse(DamagedFileRead(fRead, pcFile->GetBufferPointer(), uiPos));
	}

	puiDamaged = (uint8*)malloc(uiSize);
	for (uiPos = 0; uiPos + sizeof(uint32) <= uiSize; uiPos++)
	{
		for (i = 0; i < sizeof(auiDamage) / sizeof(uint32); i++)
		{
			memcpy(puiDamaged, pcFile->GetBufferPointer(), uiSize);
			memcpy(&puiDamaged[uiPos], &auiDamage[i], sizeof(uint32));
			DamagedFileRead(fRead, puiDamaged, uiSize);
		}
	}
	free(puiDamaged);
	Pass();
}


//////////////////////////////////////////////////////////////////////////
//
// A file to write an undamaged collection to, which DamagedFileEnd damages.
//
//////////////////////////////////////////////////////////////////////////
CMemoryFile* DamagedFileBegin(CFileBasic* pcFile)
{
	CMemoryFile*	pcMemory;

	pcMemory = MemoryFile();
	pcFile->Init(pcMemory);
	pcFile->Open(EFM_Write_Create);
	return pcMemory;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DamagedFileEnd(DamagedRead fRead, CMemoryFile* pcMemory, CFileBasic* pcFile)
{
	pcFile->Close();
	DamageFile(fRead, pcMemory);
	pcFile->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadArrayBit(CFileReader* pcFile)
{
	CArrayBit	cArray;

	if (!cArray.Read(pcFile))
	{
		return false;
	}
	if (cArray.NumElements() != 0)
	{
		cArray.Set(cArray.NumElements() - 1, true);
	}
	cArray.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedArrayBit(void)
{
	CArrayBit		cArray;
	CFileBasic		cFile;
	CMemoryFile*	pcMemory;
	int				i;

	cArray.Init();
	for (i = 0; i < 130; i++)
	{
		cArray.Add((i % 3) == 0);
	}
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cArray.Write(&cFile));
	cArray.Kill();
	DamagedFileEnd(&DamagedReadArrayBit, pcMemory, &cFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadArrayInt(CFileReader* pcFile)
{
	CArrayInt	cArray;

	if (!cArray.Read(pcFile))
	{
		return false;
	}
	if (cArray.NumElements() != 0)
	{
		cArray.SetValue(cArray.NumElements() - 1, 77);
	}
	cArray.Add(78);
	cArray.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedArray(void)
{
	CArrayInt		cArray;
	CFileBasic		cFile;
	CMemoryFile*	pcMemory;
	int				i;

	cArray.Init();
	for (i = 0; i < 9; i++)
	{
		cArray.Add(i);
	}
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cArray.Write(&cFile));
	cArray.Kill();
	DamagedFileEnd(&DamagedReadArrayInt, pcMemory, &cFile);
}


//////////////////////////////////////////////////////////////////////////
//
// An array of a type isn't read from a file of elements of another size.
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedArrayElementSize(void)
{
	CArrayBlock		cArray;
	CArrayInt		cArrayIn;
	CFileBasic		cFile;
	int16			i;

	cArray.Init(sizeof(int16));
	for (i = 0; i < 9; i++)
	{
		cArray.Add(&i);
	}
	cFile.Init(MemoryFile());
	cFile.Open(EFM_Write_Create);
	AssertTrue(cArray.Write(&cFile));
	cArray.Kill();
	cFile.Close();

	cFile.Open(EFM_Read);
#ifndef __W65C816__
	AssertFalse(cArrayIn.Read(&cFile));
#else
	AssertTrue(cArrayIn.Read(&cFile));
	cArrayIn.Kill();
#endif // __W65C816__
	cFile.Close();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadArraySorted(CFileReader* pcFile)
{
	CArrayBlockSorted	cArray;

	if (!cArray.Read(pcFile, &CompareInt))
	{
		return false;
	}
	cArray.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedArraySorted(void)
{
	CArrayBlockSorted	cArray;
	CFileBasic			cFile;
	CMemoryFile*		pcMemory;
	int					i;

	cArray.Init(sizeof(int), 4, 2, &CompareInt);
	for (i = 0; i < 10; i++)
	{
		AssertTrue(cArray.Add(&i));
	}
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cArray.Write(&cFile));
	cArray.Kill();
	DamagedFileEnd(&DamagedReadArraySorted, pcMemory, &cFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadMap(CFileReader* pcFile)
{
	CMapBlock	cMap;

	cMap._Init();
	if (!cMap.Read(pcFile, &CompareInt))
	{
		//Killing it again does no harm.
		cMap.Kill();
		return false;
	}
	cMap.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedMap(void)
{
	CMapBlock		cMap;
	CFileBasic		cFile;
	CMemoryFile*	pcMemory;
	int				i;

	cMap.Init(&CompareInt);
	for (i = 0; i < 4; i++)
	{
		AssertTrue(cMap.Put(&i, sizeof(int), "Value", 6));
	}
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cMap.Write(&cFile));
	cMap.Kill();
	DamagedFileEnd(&DamagedReadMap, pcMemory, &cFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadSet(CFileReader* pcFile)
{
	CSetBlock	cSet;

	cSet._Init();
	if (!cSet.Read(pcFile, &CompareInt))
	{
		cSet.Kill();
		return false;
	}
	cSet.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedSet(void)
{
	CSetBlock		cSet;
	CFileBasic		cFile;
	CMemoryFile*	pcMemory;
	int				i;

	cSet.Init(&CompareInt);
	for (i = 0; i < 5; i++)
	{
		AssertTrue(cSet.Put(&i, sizeof(int)));
	}
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cSet.Write(&cFile));
	cSet.Kill();
	DamagedFileEnd(&DamagedReadSet, pcMemory, &cFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadMapString(CFileReader* pcFile)
{
	//noinspection NotForNewCode: the map this tests.
	CMapStringInt	cMap;
	bool			bResult;

	cMap._Init();
	bResult = cMap.Read(pcFile);
	if (bResult)
	{
		//Each key is compared with.
		cMap.Get("");
		cMap.Get("Three");
		cMap.Get("~");
	}
	cMap.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadSetString(CFileReader* pcFile)
{
	//noinspection NotForNewCode: the set this tests.
	CSetString	cSet;
	bool		bResult;

	cSet._Init();
	bResult = cSet.Read(pcFile);
	if (bResult)
	{
		cSet.Has("");
		cSet.Has("Three");
		cSet.Has("~");
	}
	cSet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A map and a set of text, whose texts are written with uiExtra bytes of
// "Key" and what is after it: 1 is its zero.
//
//////////////////////////////////////////////////////////////////////////
bool DamagedTextRead(DamagedRead fRead, bool bSet, size uiExtra)
{
	static const char	szText[] = "Key\0More";

	CMapStringBlock		cMap;
	//noinspection NotForNewCode: the set this tests.
	CSetString			cSet;
	CFileBasic			cFile;
	CMemoryFile*		pcMemory;
	bool				bResult;

	pcMemory = DamagedFileBegin(&cFile);
	if (bSet)
	{
		cSet.Init();
		AssertNotNull(((CSetBlock*)&cSet)->Put((void*)szText, 3 + uiExtra));
		AssertTrue(cSet.Write(&cFile));
		cSet.Kill();
	}
	else
	{
		cMap.Init();
		AssertTrue(((CMapBlock*)&cMap)->Put((void*)szText, 3 + uiExtra, "Five", sizeof(int32)));
		AssertTrue(cMap.Write(&cFile));
		cMap.Kill();
	}
	cFile.Close();
	bResult = DamagedFileRead(fRead, pcMemory->GetBufferPointer(), (size)pcMemory->GetBufferSize());
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Only a text with its zero at its end, and none before, is read.
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedTexts(void)
{
	//noinspection NotForNewCode: the map this tests.
	CMapStringInt	cMap;
	//noinspection NotForNewCode: the set this tests.
	CSetString		cSet;
	CFileBasic		cFile;
	CMemoryFile*	pcMemory;

	AssertFalse(DamagedTextRead(&DamagedReadMapString, false, 0));
	AssertTrue(DamagedTextRead(&DamagedReadMapString, false, 1));
	AssertFalse(DamagedTextRead(&DamagedReadMapString, false, 3));
	AssertFalse(DamagedTextRead(&DamagedReadSetString, true, 0));
	AssertTrue(DamagedTextRead(&DamagedReadSetString, true, 1));
	AssertFalse(DamagedTextRead(&DamagedReadSetString, true, 3));

	cMap.Init();
	AssertTrue(cMap.Put("One", 5));
	AssertTrue(cMap.Put("Two", 5));
	AssertTrue(cMap.Put("Three", 5));
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cMap.Write(&cFile));
	cMap.Kill();
	DamagedFileEnd(&DamagedReadMapString, pcMemory, &cFile);

	cSet.Init();
	AssertNotNull((void*)cSet.Put("One"));
	AssertNotNull((void*)cSet.Put("Two"));
	AssertNotNull((void*)cSet.Put("Three"));
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cSet.Write(&cFile));
	cSet.Kill();
	DamagedFileEnd(&DamagedReadSetString, pcMemory, &cFile);
}


//The system allocator, keeping the most asked of it in one call.
class CDamagedAllocator : public CSystemAllocator
{
CONSTRUCTABLE(CDamagedAllocator)
public:
	lsize	muiLargest;

	void*		Malloc(lsize uiSize) override;
	void*		Realloc(void* pv, lsize uiSize) override;

	const char*	ShortName(void) override;
};


static CDamagedAllocator	gcDamagedAllocator;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CDamagedAllocator::Malloc(lsize uiSize)
{
	muiLargest = (uiSize > muiLargest) ? uiSize : muiLargest;
	return CSystemAllocator::Malloc(uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CDamagedAllocator::Realloc(void* pv, lsize uiSize)
{
	muiLargest = (uiSize > muiLargest) ? uiSize : muiLargest;
	return CSystemAllocator::Realloc(pv, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDamagedAllocator::ShortName(void)
{
	return "Damaged";
}


//////////////////////////////////////////////////////////////////////////
//
// The file is of an empty map or set, so it ends with the sorted array's
// count and chunk size, four bytes each.  Neither is a reason to take more
// memory than what is read needs.
//
//////////////////////////////////////////////////////////////////////////
void DamagedCountRead(DamagedRead fRead, CMemoryFile* pcMemory, CFileBasic* pcFile)
{
	static const uint32		auiDamage[] = { 1, 0x401, 0x100000, 0x1000000, 0x7fffffff, 0xfffffff0 };

	uint8*	puiFile;
	size	uiSize;
	size	uiEnd;
	size	i;
	uint32	uiWritten;

	pcFile->Close();
	puiFile = (uint8*)pcMemory->GetBufferPointer();
	uiSize = (size)pcMemory->GetBufferSize();
	AssertTrue(DamagedFileRead(fRead, puiFile, uiSize));

	gcDamagedAllocator.muiLargest = 0;
	for (uiEnd = 4; uiEnd <= 8; uiEnd += 4)
	{
		memcpy(&uiWritten, &puiFile[uiSize - uiEnd], sizeof(uint32));
		for (i = 0; i < sizeof(auiDamage) / sizeof(uint32); i++)
		{
			memcpy(&puiFile[uiSize - uiEnd], &auiDamage[i], sizeof(uint32));
			DamagedFileRead(fRead, puiFile, uiSize);
		}
		memcpy(&puiFile[uiSize - uiEnd], &uiWritten, sizeof(uint32));
	}
	AssertTrue(gcDamagedAllocator.muiLargest <= 4096);
	pcFile->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedCounts(void)
{
	CMapBlock		cMap;
	CSetBlock		cSet;
	CFileBasic		cFile;
	CMemoryFile*	pcMemory;

	AssertTrue(gcMallocators.Add(&gcDamagedAllocator));

	cMap.Init(&gcDamagedAllocator, &CompareInt);
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cMap.Write(&cFile));
	cMap.Kill();
	DamagedCountRead(&DamagedReadMap, pcMemory, &cFile);

	cSet.Init(&gcDamagedAllocator, &CompareInt);
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cSet.Write(&cFile));
	cSet.Kill();
	DamagedCountRead(&DamagedReadSet, pcMemory, &cFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class MAP>
bool DamagedReadTyped(CFileReader* pcFile)
{
	MAP		cMap;
	bool	bResult;

	cMap._Init();
	bResult = cMap.Read(pcFile);
	cMap.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadSetLong(CFileReader* pcFile)
{
	CSetTemplate<int64>		cSet;
	bool					bResult;

	cSet._Init();
	bResult = cSet.Read(pcFile, &CompareLong);
	cSet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether fRead reads a map of one key and value, or with no value a set of
// one key, whose sizes are as given.
//
//////////////////////////////////////////////////////////////////////////
bool DamagedSizesRead(DamagedRead fRead, const char* szKey, size uiKeySize, const char* szValue, size uiValueSize)
{
	CMapStringBlock		cText;
	CMapBlock			cMap;
	CSetBlock			cSet;
	CFileBasic			cFile;
	CMemoryFile*		pcMemory;
	bool				bResult;

	pcMemory = DamagedFileBegin(&cFile);
	if (szValue == NULL)
	{
		cSet.Init(&CompareLong);
		AssertNotNull(cSet.Put(szKey, uiKeySize));
		AssertTrue(cSet.Write(&cFile));
		cSet.Kill();
	}
	else if ((fRead == &DamagedReadTyped<CMapIntInt>) || (fRead == &DamagedReadTyped<CMapLongLong>))
	{
		cMap.Init(&CompareInt);
		AssertTrue(cMap.Put(szKey, uiKeySize, szValue, uiValueSize));
		AssertTrue(cMap.Write(&cFile));
		cMap.Kill();
	}
	else
	{
		cText.Init();
		AssertTrue(cText.Put(szKey, szValue, uiValueSize));
		AssertTrue(cText.Write(&cFile));
		cText.Kill();
	}
	cFile.Close();
	bResult = DamagedFileRead(fRead, pcMemory->GetBufferPointer(), (size)pcMemory->GetBufferSize());
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A map or set of a type is read only if each key and value is that type's
// size, and a map's texts only if each ends.
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedSizes(void)
{
	const char*		szBytes;

	szBytes = "Sixteen bytes...";
	AssertTrue(DamagedSizesRead(&DamagedReadTyped<CMapIntInt>, szBytes, sizeof(int), szBytes, sizeof(int)));
	AssertFalse(DamagedSizesRead(&DamagedReadTyped<CMapIntInt>, szBytes, sizeof(int), szBytes, 1));
	AssertFalse(DamagedSizesRead(&DamagedReadTyped<CMapIntInt>, szBytes, sizeof(int), szBytes, 16));
	AssertFalse(DamagedSizesRead(&DamagedReadTyped<CMapIntInt>, szBytes, 1, szBytes, sizeof(int)));

	AssertTrue(DamagedSizesRead(&DamagedReadTyped<CMapLongLong>, szBytes, 8, szBytes, 8));
	AssertFalse(DamagedSizesRead(&DamagedReadTyped<CMapLongLong>, szBytes, 8, szBytes, 4));
	AssertFalse(DamagedSizesRead(&DamagedReadTyped<CMapLongLong>, szBytes, 4, szBytes, 8));

	//noinspection NotForNewCode: the map this tests.
	AssertTrue(DamagedSizesRead(&DamagedReadTyped<CMapStringInt>, szBytes, 0, szBytes, 4));
	//noinspection NotForNewCode: the map this tests.
	AssertFalse(DamagedSizesRead(&DamagedReadTyped<CMapStringInt>, szBytes, 0, szBytes, 1));

	//noinspection NotForNewCode: the map this tests.
	AssertTrue(DamagedSizesRead(&DamagedReadTyped<CMapStringString>, szBytes, 0, szBytes, 17));
	//noinspection NotForNewCode: the map this tests.
	AssertFalse(DamagedSizesRead(&DamagedReadTyped<CMapStringString>, szBytes, 0, szBytes, 16));

	AssertTrue(DamagedSizesRead(&DamagedReadSetLong, szBytes, 8, NULL, 0));
	AssertFalse(DamagedSizesRead(&DamagedReadSetLong, szBytes, 4, NULL, 0));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadListBlock(CFileReader* pcFile)
{
	CLinkedListBlock	cList;

	if (!cList.Read(pcFile))
	{
		return false;
	}
	cList.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadListAligned(CFileReader* pcFile)
{
	CLinkedListBlockAligned	cList;

	if (!cList.Read(pcFile))
	{
		return false;
	}
	cList.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadListTemplate(CFileReader* pcFile)
{
	CLinkedListTemplate<int32>	cList;

	if (!cList.Read(pcFile))
	{
		return false;
	}
	cList.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedLists(void)
{
	CLinkedListBlock			cBlock;
	CLinkedListBlockAligned		cAligned;
	CLinkedListTemplate<int32>	cTemplate;
	CFileBasic					cFile;
	CMemoryFile*				pcMemory;
	size						i;

	cBlock.Init();
	cAligned.Init();
	cTemplate.Init();
	for (i = 0; i < 3; i++)
	{
		memset(cBlock.InsertAfterTail(7 + i), 'B', 7 + i);
		memset(cAligned.InsertAfterTail(7 + i, 8, 4), 'A', 7 + i);
		*cTemplate.InsertAfterTail() = (int32)i;
	}

	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cBlock.Write(&cFile));
	cBlock.Kill();
	DamagedFileEnd(&DamagedReadListBlock, pcMemory, &cFile);

	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cAligned.Write(&cFile));
	cAligned.Kill();
	DamagedFileEnd(&DamagedReadListAligned, pcMemory, &cFile);

	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cTemplate.Write(&cFile));
	cTemplate.Kill();
	DamagedFileEnd(&DamagedReadListTemplate, pcMemory, &cFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadTree(CFileReader* pcFile)
{
	CTreeTemplate<int32>	cTree;
	int32*					pi;

	if (!cTree.ReadTreeTemplate(pcFile))
	{
		return false;
	}
	for (pi = cTree.StartTraversal(); pi != NULL; pi = cTree.TraverseFrom(pi))
	{
		*pi = 5;
	}
	cTree.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadTreeBlock(CFileReader* pcFile)
{
	CTreeBlock	cTree;

	if (!cTree.ReadTreeUnknown(pcFile))
	{
		return false;
	}
	cTree.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedTrees(void)
{
	CTreeTemplate<int32>	cTree;
	CTreeBlock				cBlock;
	CFileBasic				cFile;
	CMemoryFile*			pcMemory;
	int32*					piRoot;
	int32*					piChild;
	void*					pvRoot;
	void*					pvChild;

	cTree.Init();
	piRoot = cTree.InsertRoot();
	*piRoot = 1;
	piChild = cTree.InsertOnRightOfChildren(piRoot);
	*piChild = 2;
	*cTree.InsertOnRightOfChildren(piChild) = 3;
	*cTree.InsertOnRightOfChildren(piChild) = 4;
	*cTree.InsertOnRightOfChildren(piRoot) = 5;
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cTree.WriteTreeTemplate(&cFile));
	cTree.Kill();
	DamagedFileEnd(&DamagedReadTree, pcMemory, &cFile);

	cBlock.Init();
	pvRoot = cBlock.InsertRoot(4);
	memset(pvRoot, 'R', 4);
	pvChild = cBlock.InsertOnRightOfChildren(pvRoot, 5);
	memset(pvChild, 'C', 5);
	memset(cBlock.InsertOnRightOfChildren(pvChild, 6), 'G', 6);
	memset(cBlock.InsertOnRightOfChildren(pvRoot, 7), 'D', 7);
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cBlock.WriteTreeUnknown(&cFile));
	cBlock.Kill();
	DamagedFileEnd(&DamagedReadTreeBlock, pcMemory, &cFile);
}


//////////////////////////////////////////////////////////////////////////
//
// A tree is read with the mallocator it was written with, a path as deep as
// a path can be, and not one deeper.
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedTreeDepth(void)
{
	CTreeTemplate<int32>	cTree;
	CTreeTemplate<int32>	cTreeIn;
	CFileBasic				cFile;
	CFileUtil				cFileUtil;
	int32*					pi;
	int32					i;

	cTree.Init(&gcMemoryAllocator);
	pi = cTree.InsertRoot();
	*pi = 0;
	for (i = 1; i < MAX_TREE_DEPTH; i++)
	{
		pi = cTree.InsertOnRightOfChildren(pi);
		*pi = i;
	}
	//The paths come to 2 MB.  A file in memory has that twice as it grows, which an HCP65 program may not have.  They're
	//half a million numbers, each a write and a read of its own, so they're buffered: a card's file is slow at that.
	cFileUtil.RemoveDir("Output" _FS_ "DamagedTreeDepth");
	AssertTrue(cFileUtil.MakeDir("Output" _FS_ "DamagedTreeDepth"));
	cFile.Init(BufferedFile(DiskFile("Output" _FS_ "DamagedTreeDepth" _FS_ "Tree.dat"), 16 KB));
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertTrue(cTree.WriteTreeTemplate(&cFile));
	cTree.Kill();
	AssertTrue(cFile.Close());	//It writes what's still in the buffer.

	AssertTrue(cFile.Open(EFM_Read));
	AssertTrue(cTreeIn.ReadTreeTemplate(&cFile));
	cFile.Close();
	cFile.Kill();
	AssertSize(MAX_TREE_DEPTH, cTreeIn.NumElements());
	AssertTrue(cTreeIn.IsMalloc(&gcMemoryAllocator));
	cTreeIn.Kill();
	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "DamagedTreeDepth"));

	cFile.Init(MemoryFile());
	cFile.Open(EFM_Write_Create);
	AssertTrue(WriteMallocator(&cFile, &gcSystemAllocator));
	AssertTrue(cFile.WriteSize((size)sizeof(int32)));
	AssertTrue(cFile.WriteInt32((uint32)0));
	AssertTrue(cFile.WriteInt32((uint32)0));
	AssertTrue(cFile.WriteSize((size)1));
	AssertTrue(cFile.WriteInt32((uint32)0));
	AssertTrue(cFile.WriteSize((size)(MAX_TREE_DEPTH * 3)));
	for (i = 0; i < MAX_TREE_DEPTH * 3 + 1; i++)
	{
		cFile.WriteInt32((uint32)0);
	}
	cFile.Close();
	cFile.Open(EFM_Read);
	AssertFalse(cTreeIn.ReadTreeTemplate(&cFile));
	cFile.Close();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A tree with a node deeper than a path can be isn't written, and no path is
// made longer than there is room for.
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedTreeTooDeep(void)
{
	CTreeTemplate<int32>	cTree;
	CTreeBlock				cBlock;
	CFileBasic				cFile;
	int32*					pi;
	void*					pv;
	int32					i;

	cTree.Init();
	cBlock.Init();
	pi = cTree.InsertRoot();
	*pi = 0;
	pv = cBlock.InsertRoot(1);
	memset(pv, 0, 1);
	for (i = 1; i < MAX_TREE_DEPTH + 64; i++)
	{
		pi = cTree.InsertOnRightOfChildren(pi);
		*pi = i;
		pv = cBlock.InsertOnRightOfChildren(pv, 1);
		memset(pv, 0, 1);
	}

	cFile.Init(MemoryFile());
	cFile.Open(EFM_Write_Create);
	AssertFalse(cTree.WriteTreeTemplate(&cFile));
	AssertFalse(cBlock.WriteTreeUnknown(&cFile));
	cFile.Close();
	cFile.Kill();
	cBlock.Kill();
	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadString(CFileReader* pcFile)
{
	CChars	sz;

	if (!sz.ReadString(pcFile))
	{
		return false;
	}
	AssertTrue(strlen(sz.Text()) <= sz.Length());
	sz.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadChars(CFileReader* pcFile)
{
	CChars	sz;

	if (!sz.ReadChars(pcFile))
	{
		return false;
	}
	AssertTrue(strlen(sz.Text()) <= sz.Length());
	sz.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadImmutable(CFileReader* pcFile)
{
	CCharsImmutable		sz;

	if (!sz.ReadString(pcFile))
	{
		return false;
	}
	AssertTrue(strlen(sz.Text()) <= sz.Length());
	sz.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedStrings(void)
{
	CChars			sz;
	CCharsImmutable	szImmutable;
	CChars			szEmpty;
	CFileBasic		cFile;
	CMemoryFile*	pcMemory;

	sz.Init("A text that is long enough to be allocated");
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(sz.WriteString(&cFile));
	DamagedFileEnd(&DamagedReadString, pcMemory, &cFile);

	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cFile.WriteString(sz.Text()));
	DamagedFileEnd(&DamagedReadChars, pcMemory, &cFile);

	szImmutable.Init(sz.Text());
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(szImmutable.WriteString(&cFile));
	szImmutable.Kill();
	DamagedFileEnd(&DamagedReadImmutable, pcMemory, &cFile);

	szImmutable.Init("Short");
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(szImmutable.WriteString(&cFile));
	szImmutable.Kill();
	DamagedFileEnd(&DamagedReadImmutable, pcMemory, &cFile);
	sz.Kill();

	//The zero every empty string shares is still one.
	szEmpty.Init();
	AssertString("", szEmpty.Text());
	szEmpty.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadMallocator(CFileReader* pcFile)
{
	CMallocator*			pcMalloc;
	CLifeInit<CMallocator>	cMalloc;
	size					i;
	void*					apv[64];

	cMalloc = gcMallocators.Read(pcFile);
	pcMalloc = cMalloc.GetLife();
	if (pcMalloc == NULL)
	{
		return false;
	}

	//What was read is used: a class whose elements don't fit its list would have them written over each other.
	for (i = 0; i < 64; i++)
	{
		apv[i] = pcMalloc->Malloc(i + 1);
		if (apv[i] != NULL)
		{
			memset(apv[i], (int)i, i + 1);
		}
	}
	for (i = 0; i < 64; i++)
	{
		if (apv[i] != NULL)
		{
			pcMalloc->Free(apv[i]);
		}
	}
	cMalloc.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadHashMap(CFileReader* pcFile)
{
	CHashMapTemplate<int32, int32>	cMap;
	bool							bResult;

	cMap.Init(&gcDamagedAllocator);
	bResult = cMap.Read(pcFile);
	cMap.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// An array's file ends with its count and chunk size too, a bit array's and a
// hash map's with their count, and an immutable text's starts with its length.
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedArrayCounts(void)
{
	static const uint32		auiDamage[] = { 0x401, 0x100000, 0x1000000, 0x7fffffff, 0xfffffff0 };

	CArrayInt						aiArray;
	CArrayBit						abArray;
	CHashMapTemplate<int32, int32>	cMap;
	CChars							sz;
	CCharsImmutable					szImmutable;
	CFileBasic						cFile;
	CMemoryFile*					pcMemory;
	uint8*							puiFile;
	size							uiSize;
	size							i;

	aiArray.Init(&gcDamagedAllocator);
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(aiArray.Write(&cFile));
	aiArray.Kill();
	DamagedCountRead(&DamagedReadArrayInt, pcMemory, &cFile);

	abArray.Init(&gcDamagedAllocator);
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(abArray.Write(&cFile));
	abArray.Kill();
	DamagedCountRead(&DamagedReadArrayBit, pcMemory, &cFile);

	cMap.Init(&gcDamagedAllocator);
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cMap.Write(&cFile));
	cMap.Kill();
	DamagedCountRead(&DamagedReadHashMap, pcMemory, &cFile);

	sz.Init(&gcDamagedAllocator);
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(sz.WriteString(&cFile));
	sz.Kill();
	cFile.Close();
	gcDamagedAllocator.muiLargest = 0;
	puiFile = (uint8*)pcMemory->GetBufferPointer();
	uiSize = (size)pcMemory->GetBufferSize();
	//The count is before the chunk size and the text's zero.
	for (i = 0; i < sizeof(auiDamage) / sizeof(uint32); i++)
	{
		memcpy(&puiFile[uiSize - 1 - 2 * sizeof(uint32)], &auiDamage[i], sizeof(uint32));
		AssertFalse(DamagedFileRead(&DamagedReadString, puiFile, uiSize));
	}
	AssertTrue(gcDamagedAllocator.muiLargest <= 4096);
	cFile.Kill();

	szImmutable.Init("Longer than is held in the object", &gcDamagedAllocator);
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(szImmutable.WriteString(&cFile));
	szImmutable.Kill();
	cFile.Close();
	gcDamagedAllocator.muiLargest = 0;
	puiFile = (uint8*)pcMemory->GetBufferPointer();
	uiSize = (size)pcMemory->GetBufferSize();
	for (i = 0; i < sizeof(auiDamage) / sizeof(uint32); i++)
	{
		memcpy(puiFile, &auiDamage[i], sizeof(uint32));
		AssertFalse(DamagedFileRead(&DamagedReadImmutable, puiFile, uiSize));
	}
	AssertTrue(gcDamagedAllocator.muiLargest <= 4096);
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// More than is read at once, so read in several parts, and under the 64KB
// an array can hold with a 16 bit size.
//
//////////////////////////////////////////////////////////////////////////
void TestReadLongArrays(void)
{
	CArrayInt		aiArray;
	CArrayInt		aiRead;
	CArrayBit		abArray;
	CArrayBit		abRead;
	CFileBasic		cFile;
	CMemoryFile*	pcMemory;
	int32			i;
	lsize			ui;
	bool			bSame;

	aiArray.Init();
	abArray.Init();
	for (i = 0; i < 12000; i++)
	{
		aiArray.Add((int)(i * 7));
	}
	for (i = 0; i < 100003; i++)
	{
		abArray.Add((i % 7) == 0);
	}
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(aiArray.Write(&cFile));
	AssertTrue(abArray.Write(&cFile));
	cFile.Close();
	AssertTrue(pcMemory->GetBufferSize() > 12000 * sizeof(int));

	cFile.Open(EFM_Read);
	AssertTrue(aiRead.Read(&cFile));
	AssertTrue(abRead.Read(&cFile));
	cFile.Close();
	cFile.Kill();
	AssertSize(12000, aiRead.NumElements());
	AssertInt(0, memcmp(aiArray.GetData(), aiRead.GetData(), 12000 * sizeof(int)));
	AssertLSize(100003, abRead.NumElements());
	bSame = true;
	for (ui = 0; ui < 100003; ui++)
	{
		bSame &= (abRead.Get(ui) == ((ui % 7) == 0));
	}
	AssertTrue(bSame);
	aiRead.Kill();
	abRead.Kill();
	aiArray.Kill();
	abArray.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedMallocators(void)
{
	CMemoryAllocator		cDefault;
	CMemoryAllocator		cMemory;
	CFreeListAllocator		cFreeList;
	CScratchPadAllocator	cScratchPad;
	CMallocator*			apcMallocators[4];
	CFileBasic				cFile;
	CMemoryFile*			pcMemory;
	size					i;

	LocalMallocatorsInit();

	cDefault.Init(8);
	cMemory.Init(8, false);
	cMemory.GetMemory()->GetFreeListParams()->AddParamBlock(24, 16, 64);
	cMemory.GetMemory()->GetFreeListParams()->AddParamBlock(40, 24, 64);
	cFreeList.Init(20, 8);
	cScratchPad.Init(4096);
	apcMallocators[0] = &cDefault;
	apcMallocators[1] = &cMemory;
	apcMallocators[2] = &cFreeList;
	apcMallocators[3] = &cScratchPad;

	for (i = 0; i < 4; i++)
	{
		pcMemory = DamagedFileBegin(&cFile);
		AssertTrue(gcMallocators.Write(&cFile, apcMallocators[i]));
		apcMallocators[i]->Kill();
		DamagedFileEnd(&DamagedReadMallocator, pcMemory, &cFile);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A chunk file read down to a chunk inside another, and closed whether or
// not it could be, which frees whatever had been begun.
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadChunkFile(CFileReader* pcFile)
{
	CChunkFile	cChunkFile;
	CFileBasic*	pcBasic;
	uint8*		puiFile;
	size		uiSize;
	int32		i;
	bool		bResult;

	pcBasic = (CFileBasic*)pcFile;
	uiSize = (size)pcBasic->Size();
	puiFile = (uint8*)malloc(uiSize + 1);
	bResult = (uiSize == 0) || pcFile->ReadData(puiFile, uiSize);
	AssertTrue(bResult);

	cChunkFile.Init(MemoryFile(puiFile, uiSize));
	bResult = cChunkFile.ReadOpen();
	bResult = bResult && cChunkFile.ReadChunkBegin("Outer") && cChunkFile.ReadChunkBegin("Inner") && cChunkFile.ReadInt32(&i);
	cChunkFile.ReadClose();
	cChunkFile.Kill();
	free(puiFile);
	return bResult;
}


void TestDamagedChunkFile(void)
{
	CChunkFile		cChunkFile;
	CMemoryFile*	pcMemory;

	pcMemory = MemoryFile();
	cChunkFile.Init(pcMemory);
	AssertTrue(cChunkFile.WriteOpen());
	AssertTrue(cChunkFile.WriteChunkBegin());
	AssertTrue(cChunkFile.WriteChunkBegin());
	AssertTrue(cChunkFile.WriteInt32((int32)7));
	AssertTrue(cChunkFile.WriteChunkEnd("Inner"));
	AssertTrue(cChunkFile.WriteChunkEnd("Outer"));
	AssertTrue(cChunkFile.WriteClose());

	DamageFile(&DamagedReadChunkFile, pcMemory);
	cChunkFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A damaged count can ask for gigabytes, which a map's or a set's reader clears before it finds the file too short.
// The memory the program may take is limited to DAMAGED_MEMORY more than it has: past that malloc gives NULL.
//
//////////////////////////////////////////////////////////////////////////
#if defined(LINUX_GNU) && !defined(__SANITIZE_ADDRESS__)
#define DAMAGED_MEMORY		((rlim_t)256 * 1024 * 1024)

static void DamagedMemoryLimit(struct rlimit* psOld)
{
	FILE*			pfStatM;
	unsigned long	uiPages;
	struct rlimit	sLimit;

	getrlimit(RLIMIT_AS, psOld);
	pfStatM = fopen("/proc/self/statm", "r");
	if (!pfStatM)
	{
		return;
	}
	if (fscanf(pfStatM, "%lu", &uiPages) == 1)
	{
		sLimit = *psOld;
		sLimit.rlim_cur = (rlim_t)uiPages * (rlim_t)sysconf(_SC_PAGESIZE) + DAMAGED_MEMORY;
		if (sLimit.rlim_cur < psOld->rlim_cur)
		{
			setrlimit(RLIMIT_AS, &sLimit);
		}
	}
	fclose(pfStatM);
}
#endif // LINUX_GNU


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DamagedReadMapIntString(CFileReader* pcFile)
{
	CMapIntString	cMap;
	char*			szText;

	if (!cMap.Read(pcFile))
	{
		return false;
	}
	szText = cMap.Get(2);
	if (szText)
	{
		StrLen(szText);
	}
	cMap.Put(9, "Nine");
	cMap.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<int8 I>
bool DamagedReadArrayEmbedded(CFileReader* pcFile)
{
	CArrayTemplateEmbedded<int32, I>	cArray;
	bool								bResult;

	bResult = cArray.Read(pcFile);
	*cArray.Add() = 78;
	cArray.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedMapIntString(void)
{
	CMapIntString	cMap;
	CFileBasic		cFile;
	CMemoryFile*	pcMemory;

	cMap.Init();
	AssertTrue(cMap.Put(1, "One"));
	AssertTrue(cMap.Put(2, "Two"));
	AssertTrue(cMap.Put(3, ""));
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cMap.Write(&cFile));
	cMap.Kill();
	DamagedFileEnd(&DamagedReadMapIntString, pcMemory, &cFile);
}


//////////////////////////////////////////////////////////////////////////
//
// An array that can't be read is empty, and may be added to or killed.
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedArrayEmbedded(void)
{
	CArrayTemplateEmbedded<int32, 4>	cArray;
	CFileBasic							cFile;
	CMemoryFile*						pcMemory;
	int32								i;

	cArray.Init();
	for (i = 0; i < 6; i++)
	{
		*cArray.Add() = i;
	}
	pcMemory = DamagedFileBegin(&cFile);
	AssertTrue(cArray.Write(&cFile));
	cArray.Kill();
	DamageFile(&DamagedReadArrayEmbedded<8>, pcMemory);
	DamagedFileEnd(&DamagedReadArrayEmbedded<4>, pcMemory, &cFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDamagedFiles(void)
{
	lsize			uiMaxDebugAllocatorSize;
#ifdef DAMAGED_MEMORY
	struct rlimit	sOldLimit;
#endif // DAMAGED_MEMORY

	BeginTests();
	MemoryInit();

	//A damaged count can ask for any amount of memory, which a Debug build would break on.
	uiMaxDebugAllocatorSize = guiMaxDebugAllocatorSize;
	InitAllocatorDebug(MAX_LSIZE);
#ifdef DAMAGED_MEMORY
	DamagedMemoryLimit(&sOldLimit);
#endif // DAMAGED_MEMORY

	TestDamagedArrayBit();
	TestDamagedArray();
	TestDamagedArrayElementSize();
	TestDamagedArraySorted();
	TestDamagedMap();
	TestDamagedSet();
	TestDamagedTexts();
	TestDamagedCounts();
	TestDamagedArrayCounts();
	TestDamagedMapIntString();
	TestDamagedArrayEmbedded();
	TestReadLongArrays();
	TestDamagedSizes();
	TestDamagedLists();
	TestDamagedTrees();
	TestDamagedTreeDepth();
	TestDamagedTreeTooDeep();
	TestDamagedStrings();
	TestDamagedMallocators();
	TestDamagedChunkFile();

#ifdef DAMAGED_MEMORY
	setrlimit(RLIMIT_AS, &sOldLimit);
#endif // DAMAGED_MEMORY
	InitAllocatorDebug(uiMaxDebugAllocatorSize);
	MemoryKill();
	TestStatistics();
}
