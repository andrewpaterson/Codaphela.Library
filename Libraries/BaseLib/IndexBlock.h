#ifndef __INDEX_BLOCK_H__
#define __INDEX_BLOCK_H__
#include "BaseLib/PrimitiveTypes.h"
#include "Malloc.h"
#include "IndexTreeMemory.h"


//What CIndexBlock's trie keeps for a key: its value's block and its size.
struct SIndexBlockNode
{
	void*	pvData;
	size	iDataSize;
};


//A trie from keys of bytes to values of any size, each in a block of its own.
//Design page: Docs/libraries/baselib/collections.md
class CIndexBlock : public CDataIO, public CIndexTreeDataSize, public CDataFree
{
friend class CIndexBlockDataFree;
protected:
	CIndexTreeMemory	mcIndex;

public:
	void	Init(void);
	void	Init(CLifeInit<CMallocator> cMalloc);
	void	Init(CIndexTreeConfig* pcConfig);
	void	Kill(void);

	bool	Get(uint8* puiKey, size iKeySize, void** ppvData, size* piDataSize);
	void*	Get(uint8* puiKey, size iKeySize);

	bool	GetLongestPartial(uint8* puiKey, size iKeySize, void** ppvData, size* piDataSize);
	void*	GetLongestPartial(uint8* puiKey, size iKeySize);

	void*	Put(uint8* puiKey, size iKeySize, size iDataSize);
	bool	Put(uint8* puiKey, size iKeySize, const void* pvData, size iDataSize);

	bool	Remove(uint8* puiKey, size iKeySize);

	size	DataSize(uint8* puiKey, size iKeySize);

	bool	HasKey(uint8* puiKey, size iKeySize);

	size	NumElements(void) const;
	void	SetDataFreeCallback(CDataFree* pcDataFree);
	void	Dump(void);

	bool	StartIteration(SIndexTreeMemoryUnsafeIterator* psIterator, void** ppvData, size* puiDataSize, void* pvDestKey, size* puiKeySize, size uiMaxKeySize);
	bool	Iterate(SIndexTreeMemoryUnsafeIterator* psIterator, void** ppvData, size* puiDataSize, void* pvDestKey, size* puiKeySize, size uiMaxKeySize);
	bool	StartIteration(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void** ppvData, size* puiDataSize, size uiMaxDataSize);
	bool	Iterate(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void** ppvData, size* puiDataSize, size uiMaxDataSize);

	bool	Write(CFileWriter* pcFileWriter);
	bool	Read(CFileReader* pcFileReader);

	bool	WriteData(CFileWriter* pcFileWriter, void* pvData) override;
	bool	ReadData(CFileReader* pcFileReader, void* pvData) override;

	bool	ValidateIndexTree(void);

	size	AdjustDataSize(void* pvValue, size iValueSize) override;
	void	FreeData(void* pvData) override;

protected:
	void*	Malloc(lsize uiSize);
	void*	Realloc(void* pv, lsize iMemSize);
	void	Free(void* pv);
};


#endif // __INDEX_BLOCK_H__

