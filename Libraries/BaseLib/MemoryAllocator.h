#ifndef __MEMORY_ALLOCATOR_H__
#define __MEMORY_ALLOCATOR_H__
#include "GeneralMemory.h"
#include "LocalMallocator.h"
#include "LifeCycle.h"


//A mallocator over a general memory of its own.
class CMemoryAllocator : public CLocalMallocator
{
CONSTRUCTABLE(CMemoryAllocator)
protected:
	CGeneralMemory		mcMemory;

public:
	void				Init(void);
	void				Init(int iDefaultAlignment, bool bDefaultFreeListParams = true);
	void				Kill(void) override;

	void*				Malloc(lsize uiSize) override;
	void*				Malloc(lsize uiSize, char(**pacDebugName)[4]) override;
	void*				Realloc(void* pv, lsize uiSize) override;
	bool				Free(void* pv) override;
	size				FreeMultiple(CArrayVoidPtr* pav) override;

	const char*			GetName(void) const;

	bool				Read(CFileReader* pcFileReader) override;
	bool				Write(CFileWriter* pcFileWriter) override;

	CGeneralMemory*		GetMemory(void);
	size				SizeOffset(void) override;

public:
	static CLifeInit<CMallocator>	Create(void);
	static CLifeInit<CMallocator>	Create(int iDefaultAlignment, bool bDefaultFreeListParams = true);
};


#endif // __MEMORY_ALLOCATOR_H__

