#ifndef __MEMORY_BLOCK_H__
#define __MEMORY_BLOCK_H__
#include "Mallocator.h"
#include "Malloc.h"

//One block of memory from a mallocator, with its size, that can be resized.
class CMemoryBlock : public CMalloc
{
protected:
	void*			mpvMem;
	size			muiSize;

public:
	void	Init(void);
	void	Init(CMallocator* pcMalloc);
	void	Kill(void);
	void*	GetMemory(void) const;
	void*	Allocate(size uiSize);
	size	GetSize(void) const;

protected:
	void*	Malloc(lsize uiSize);
	void*	Realloc(void* pv, lsize uiSize);
	void	Free(void* pv);
};


#endif // __MEMORY_BLOCK_H__

