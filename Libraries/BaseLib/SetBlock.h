#ifndef __SET_BLOCK_H__
#define __SET_BLOCK_H__
#include "Malloc.h"
#include "DataCompare.h"
#include "DataFree.h"
#include "DataIO.h"
#include "SetNode.h"
#include "ArrayBlockSorted.h"


//Where a walk of a CSetBlock is: which of its arrays, and the index in it.
struct SSetBlockIterator : SArraySortedIterator
{
};


//A sorted set of elements of any size, each copied into a node of its own.
//Design page: Docs/libraries/baselib/collections.md
class CSetBlock : public CMalloc, public CDataIO
{
friend struct SSNode;
protected:
	CArrayBlockSorted	mapArray;  //All that is stored in this array is the SSNode*.
	size				miLargestDataSize;
	bool				mbOverwrite;
	CDataFree*			mpcDataFree;
	CDataIO*			mpcDataIO;
	DataCompare			mfCompare;

public:
	void				_Init(void);
	void				Init(bool bOverwrite = true);
	void				Init(CMallocator* pcMalloc, bool bOverwrite = true);
	void				Init(DataCompare fCompare, bool bOverwrite = true);
	void				Init(CMallocator* pcMalloc, DataCompare fCompare, bool bOverwrite = true);
	void				Init(CMallocator* pcMalloc, DataCompare fCompare, DataCompare fNodeCompare, bool bOverwrite);
	void				Kill(void);
	void				ReInit(void);

	void*				Get(const void* pvData, size iDataSize);
	SSNode*				GetNode(const void* pvData, size iDataSize);
	SSNode*				GetNode(SSetBlockIterator* psIterator);

	void*				Put(const void* pvData, size iDataSize);

	bool				Remove(const void* pvData, size iDataSize);

	bool				Has(const void* pvData, size iDataSize);

	size				NumElements(void);
	size				GetSortedSize(void) const;
	size				GetHoldingSize(void);

	CArrayBlockSorted*	GetArray(void);
	void				SetDataFreeCallback(CDataFree* pcDataFree);
	void				SetDataIOCallback(CDataIO* pcDataIO);

	bool				StartIteration(SSetBlockIterator* psIterator, void** ppvData, size* piDataSize);
	bool				Iterate(SSetBlockIterator* psIterator, void** ppvData, size* piDataSize);

	bool				Write(CFileWriter* pcFileWriter);
	bool				Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife = NULL);
	bool				Read(CFileReader* pcFileReader, DataCompare fCompare, CLifeInit<CMallocator>* pcMallocLife = NULL);
	bool				Read(CFileReader* pcFileReader, DataCompare fCompare, CDataIO* pcDataIO, CDataFree* pcDataFree, CLifeInit<CMallocator>* pcMallocLife = NULL);
	bool				Read(CFileReader* pcFileReader, DataCompare fCompare, CDataIO* pcDataIO, CDataFree* pcDataFree, size uiDataSize, CLifeInit<CMallocator>* pcMallocLife = NULL);

	bool				WriteSetBlockHeader(CFileWriter* pcFileWriter);
	bool				ReadSetBlockHeader(CFileReader* pcFileReader, DataCompare fCompare, CDataIO* pcDataIO, CDataFree* pcDataFree, size* puiNumElements, CLifeInit<CMallocator>* pcMallocLife = NULL);
	bool				WriteSetBlockElements(CFileWriter* pcFileWriter);
	bool				ReadSetBlockElements(CFileReader* pcFileReader, size uiNumElements, size uiDataSize);

	lsize				ByteSize(void);
	void				Dump(void);
	void				Pack(void);

public:
	SSNode*				WriteSizes(CFileWriter* pcFileWriter, size iIndex);
	SSNode*				ReadSizes(CFileReader* pcFileReader, size uiDataSize);

	static void*		GetData(SSNode* psNode);
	size				Sort(void);
	bool				IsSorted(void);

	SSNode*				AllocateNode(size iDataSize);
	void				FreeNode(SSNode* psNode);
	bool				GetInSorted(size iIndex, void** ppvData);
	bool				PutInSorted(size iIndex, void** ppvData, size uiDataSize);

protected:
	bool				GetIterated(SSNode** ppsNode, void** ppvData, size* piDataSize);
	void				InsertHoldingIntoSorted(void);

	bool				WriteData(CFileWriter* pcFileWriter, void* pvData) override;
	bool				ReadData(CFileReader* pcFileReader, void* pvData) override;
};


#endif // __SET_BLOCK_H__

