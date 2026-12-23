#ifndef __INT_AND_POINTER_H__
#define __INT_AND_POINTER_H__
#include "PrimitiveTypes.h"


//A pointer and a number saying what it points at.
struct SIntAndPointer
{
	void*	pvData;
	uint	uiType;  //Arbitrary type values... no need to be a registered type.
};


//An SIntAndPointer with a name.
struct SNameIntAndPointer : SIntAndPointer
{
	char*	szName;
};


#endif // __INT_AND_POINTER_H__

