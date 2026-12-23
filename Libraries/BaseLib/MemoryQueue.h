#ifndef __MEMORY_QUEUE_H__
#define __MEMORY_QUEUE_H__
#include "CircularMemoryList.h"


//A first in, first out queue of variable-sized elements in one block of memory.
class CMemoryQueue : public CCircularMemoryList
{
public:
	void	Init(void* pvMemory, lsize uiByteSize);
	void	Kill(void);

	void*	Push(lsize uiDataSize);
	void*	Peek(lsize* puiDataSize);
	bool	Drop(void* pvHead);
	bool	Pop(void);

	void*	GetFirst(void);
	void*	GetLast(void);

protected:
	bool	FindOverlapping(SMemoryCacheDescriptor* pvCacheBasedNew, lsize uiNewSize);
};


#endif // __MEMORY_QUEUE_H__

