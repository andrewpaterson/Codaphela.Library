#ifndef __DATA_MEMORY_ALLOCATOR_H__
#define __DATA_MEMORY_ALLOCATOR_H__
#include "MemoryFreeListParams.h"
#include "DataMemory.h"
#include "LocalMallocator.h"
#include "LifeCycle.h"


//A mallocator over a data memory of its own.
class CDataMemoryAllocator : public CLocalMallocator
{
CONSTRUCTABLE(CDataMemoryAllocator)
protected:
	CDataMemory				mcMemory;
	CMemoryFreeListParams	mcReadParams;	//The size classes Read read, which mcMemory then uses.

public:
	void			Init(void);
	void			Init(CMemoryFreeListParams* pcFreeListParams);
	void			Kill(void) override;

	void*			Malloc(lsize uiSize) override;
	void*			Malloc(lsize uiSize, char(**pacDebugName)[4]) override;
	void*			Realloc(void* pv, lsize uiSize) override;
	bool			Free(void* pv) override;
	size			FreeMultiple(CArrayVoidPtr* pav) override;

	const char*		GetName(void) const;

	bool			Read(CFileReader* pcFileReader) override;
	bool			Write(CFileWriter* pcFileWriter) override;

	CDataMemory*	GetMemory(void);
	size			SizeOffset(void) override;

public:
	static CLifeInit<CMallocator>	Create(void);
	static CLifeInit<CMallocator>	Create(CMemoryFreeListParams* pcFreeListParams);
};


#endif // __DATA_MEMORY_ALLOCATOR_H__

