#ifndef __MAP_BLOCK_H__
#define __MAP_BLOCK_H__
#include "Malloc.h"
#include "DataCompare.h"
#include "DataFree.h"
#include "DataIO.h"
#include "MapNode.h"
#include "ArrayBlockSorted.h"


//Where a walk of a CMapBlock, or of a map over it, has got to.
struct SMapIterator : SArraySortedIterator
{
};


//The sorted map under the CMap classes: keys and values of any size.
//Design page: Docs/libraries/baselib/collections.md
class CMapBlock : public CMalloc, public CDataIO
{
friend struct SMNode;
protected:
	CArrayBlockSorted	mapArray;  //All that is stored in this array is the SMNode*.
	size				miLargestKeySize;
	bool				mbOverwrite;
	CDataFree*			mpcDataFree;
	CDataIO*			mpcDataIO;
	DataCompare			mfKeyCompare;

public:
	void				_Init(void);
	void				Init(bool bOverwrite = true);
	void				Init(CMallocator* pcMalloc, bool bOverwrite = true);
	void				Init(DataCompare fKeyCompare, bool bOverwrite = true);
	void				Init(CMallocator* pcMalloc, DataCompare fKeyCompare, bool bOverwrite = true);
	void				Init(CMallocator* pcMalloc, DataCompare fKeyCompare, DataCompare fNodeCompare, bool bOverwrite);
	void				Kill(void);
	void				ReInit(void);

	bool				Get(const void* pvKey, size iKeySize, void** ppvData, size* piDataSize);
	void*				Get(const void* pvKey, size iKeySize);
	SMNode*				GetNode(const void* pvKey, size iKeySize);
	SMNode*				GetNode(SMapIterator* psIterator);

	void*				Put(const void* pvKey, size iKeySize, size iDataSize);
	bool				Put(const void* pvKey, size iKeySize, const void* pvData, size iDataSize);

	bool				Remove(const void* pvKey, size iKeySize);

	size				DataSize(void* pvKey, size iKeySize);

	bool				HasKey(const void* pvKey, size iKeySize);

	size				NumElements(void);
	size				GetSortedSize(void) const;
	size				GetHoldingSize(void);

	CArrayBlockSorted*	GetArray(void);
	void				SetDataFreeCallback(CDataFree* pcDataFree);
	void				SetDataIOCallback(CDataIO* pcDataIO);

	bool				StartIteration(SMapIterator* psIterator, void** ppvKey, size* piKeySize, void** ppvData, size* piDataSize);
	bool				Iterate(SMapIterator* psIterator, void** ppvKey, size* piKeySize, void** ppvData, size* piDataSize);

	bool				Write(CFileWriter* pcFileWriter);
	bool				Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife = NULL);
	bool				Read(CFileReader* pcFileReader, DataCompare fKeyCompare, CLifeInit<CMallocator>* pcMallocLife = NULL);
	bool				Read(CFileReader* pcFileReader, DataCompare fKeyCompare, CDataIO* pcDataIO, CDataFree* pcDataFree, CLifeInit<CMallocator>* pcMallocLife = NULL);
	bool				Read(CFileReader* pcFileReader, DataCompare fKeyCompare, CDataIO* pcDataIO, CDataFree* pcDataFree, size uiKeySize, size uiValueSize, CLifeInit<CMallocator>* pcMallocLife = NULL);

	bool				WriteMapBlockHeader(CFileWriter* pcFileWriter);
	bool				ReadMapBlockHeader(CFileReader* pcFileReader, DataCompare fKeyCompare, CDataIO* pcDataIO, CDataFree* pcDataFree, size* puiNumElements, CLifeInit<CMallocator>* pcMallocLife = NULL);
	bool				WriteMapBlockElements(CFileWriter* pcFileWriter);
	bool				ReadMapBlockElements(CFileReader* pcFileReader, size uiNumElements, size uiKeySize, size uiValueSize);

	lsize				ByteSize(void);
	void				Dump(void);
	void				Pack(void);

public:
	SMNode*				WriteSizes(CFileWriter* pcFileWriter, size iIndex);
	SMNode*				ReadSizes(CFileReader* pcFileReader, size uiKeySize, size uiValueSize);

	void*				GetValue(SMNode* psNode);
	void*				GetKey(SMNode* psNode);
	static void			RemapKeyAndData(SMNode* psNode, void** ppvKey, void** ppvData);
	size				Sort(void);
	bool				IsSorted(void);

	SMNode*				AllocateNode(size iKeySize, size iDataSize);
	void				FreeNode(SMNode* psNode);
	bool				GetInSorted(size iIndex, void** ppvKey, void** ppvData);
	bool				PutInSorted(size iIndex, void** ppvKey, size uiKeySize, void** ppvData, size uiValueSize);
	bool				RemoveInSorted(size iIndex);

protected:
	void				InsertHoldingIntoSorted(void);
	bool				GetIterated(SMNode** ppsNode, void** ppvKey, size* piKeySize, void** ppvData, size* piDataSize);
	bool				CheckTextValues(void);
	void*				PrivatePut(const void* pvKey, size iKeySize, const void* pvData, size iDataSize);

	bool				WriteData(CFileWriter* pcFileWriter, void* pvData) override;
	bool				ReadData(CFileReader* pcFileReader, void* pvData) override;
};


#endif // __MAP_BLOCK_H__

