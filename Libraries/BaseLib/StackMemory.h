#ifndef __STACK_MEMORY_H__
#define __STACK_MEMORY_H__
#include "PointerFunctions.h"
#include "PrimitiveTypes.h"
#include "Numbers.h"


//A buffer on the stack that is allocated instead when it must be larger.
//Facility: Memory kept from use to use
template<size I = 512>
class CStackMemory
{
private:
	union
	{
		uint8	mauiOnStack[I];
		uint8*	mpuiOffStack;
	} u;
	uint16	muiSize;

public:
	void*	Init(void);
	void*	Init(lsize iSize);
	void	Kill(void);
	size	GetStackSize(void) const;
	void*	GetStackData(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<size I>
void* CStackMemory<I>::Init(void)
{
	u.mpuiOffStack = NULL;
	muiSize = (uint16)I;
	return u.mauiOnStack;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<size I>
void* CStackMemory<I>::Init(lsize iSize)
{
	if (iSize > I)
	{
		muiSize = I + 1;
		u.mpuiOffStack = (uint8*)malloc(iSize);
		return u.mpuiOffStack;
	}
	else
	{
		muiSize = (uint16)iSize;
		u.mpuiOffStack = NULL;
		return u.mauiOnStack;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<size I>
void CStackMemory<I>::Kill(void)
{
	if (muiSize == I + 1)
	{
		SafeFree(u.mpuiOffStack);
	}
	muiSize = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<size I>
size CStackMemory<I>::GetStackSize(void) const
{
	return I;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<size I>
void* CStackMemory<I>::GetStackData(void)
{
	if (muiSize == I + 1)
	{
		return u.mpuiOffStack;
	}
	else
	{
		return u.mauiOnStack;
	}
}


#endif // __STACK_MEMORY_H__

