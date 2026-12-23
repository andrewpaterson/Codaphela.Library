/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __NEW_FUNCTION_CALLER_H__
#define __NEW_FUNCTION_CALLER_H__
#include <string.h>
#include "PrimitiveTypes.h"
#include "Define.h"


//The stand-in class that pointers to single inheritance members are kept as.
class CFunctionCaller
{
public:
};


//The first of the two empty bases of the multiple inheritance stand-in.
class CFunctionCallerSuper1
{
public:
};


//The second of the two empty bases of the multiple inheritance stand-in.
class CFunctionCallerSuper2
{
public:
};


//The stand-in class that pointers to multiple inheritance members are kept as.
class CFunctionCallerMultipleInheritance : public CFunctionCallerSuper1, public CFunctionCallerSuper2
{
public:
};


#include "FunctionCaller_ThisCall.inl"
#include "FunctionCaller_ThisMultiCall.inl"
#include "FunctionCaller_C_Call.inl"


//A pointer to a C function or a member function, kept without its type.
struct SFunctionPointer
{
	union
	{
		ThisMultiCall_Void_Void		thisMultiCall;
		ThisCall_Void_Void			thisCall;
		CCall_Void_Void				cCall;
	};

	bool	IsNull(void) const;
	void	SetNull(void);
};


SFunctionPointer GetThisCallFunction(ThisCall_Void_Void function);
SFunctionPointer GetThisMultiCallFunction(ThisMultiCall_Void_Void function);
SFunctionPointer GetCCallFunction(CCall_Void_Void function);
SFunctionPointer GetNULLCallFunction(void);


//Converts a pointer to member function to another signature.  The bits are copied because
//casting between member function signatures is reported as an incompatible cast.
template<class M, class N>
M FunctionCast(N pfFunction)
{
	M	pfResult;

	static_assert(sizeof(M) == sizeof(N), "Member function pointers must be the same size.");
	memcpy(&pfResult, &pfFunction, sizeof(M));
	return pfResult;
}


#define GetThisCall(p) GetThisCallFunction(FunctionCast<ThisCall_Void_Void>(p))
#define GetThisMultiCall(p) GetThisMultiCallFunction(FunctionCast<ThisMultiCall_Void_Void>(p))
#define GetCCall(p) GetCCallFunction((CCall_Void_Void)p)
#define GetNULLCall GetNULLCallFunction()


#endif // __NEW_FUNCTION_CALLER_H__

