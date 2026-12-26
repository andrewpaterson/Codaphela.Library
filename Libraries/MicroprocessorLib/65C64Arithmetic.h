/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __65C64_ARITHMETIC_H__
#define __65C64_ARITHMETIC_H__
#include "BaseLib/Define.h"
#include "BaseLib/PrimitiveTypes.h"
#include "65C64.h"


//Design page: Docs/libraries/microprocessorlib/simulators.md
//What C65C64 and CFast65C64 both work out, from values alone.  TestFast65C64 compares the two, so it can't see a mistake in
//here: the tests of the 65C64's instructions check the answers against ones worked out by hand.


//////////////////////////////////////////////////////////////////////////
//
// The width code of a number of bytes, rounded up to 1, 2, 4 or 8.
//
//////////////////////////////////////////////////////////////////////////
static inline uint8 BytesToWidthCode65(uint64 uiBytes)
{
	if (uiBytes <= 1)
	{
		return WIDTH65_8;
	}
	else if (uiBytes == 2)
	{
		return WIDTH65_16;
	}
	else if (uiBytes <= 4)
	{
		return WIDTH65_32;
	}
	return WIDTH65_64;
}


//////////////////////////////////////////////////////////////////////////
//
// The number of aligned words the bytes uiAddress ... uiAddress+uiBytes-1 touch.
//
//////////////////////////////////////////////////////////////////////////
static inline uint8 CountWords65(uint32 uiAddress, uint8 uiBytes)
{
	return (uint8)(((uiAddress & 1) + uiBytes + 1) / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// The status register uiP with the width of A, B, X or Y set.  Another register's width can't be.
//
//////////////////////////////////////////////////////////////////////////
static inline uint16 SetWidthCode65(uint16 uiP, E65Register eRegister, uint8 uiWidthCode)
{
	int	iShift;

	switch (eRegister)
	{
	case R65_A:
		iShift = STATUS65_WIDTH_A_SHIFT;
		break;
	case R65_B:
		iShift = STATUS65_WIDTH_B_SHIFT;
		break;
	case R65_X:
		iShift = STATUS65_WIDTH_X_SHIFT;
		break;
	case R65_Y:
		iShift = STATUS65_WIDTH_Y_SHIFT;
		break;
	default:
		return uiP;
	}
	return (uint16)((uiP & ~(3 << iShift)) | ((uiWidthCode & 3) << iShift));
}


//////////////////////////////////////////////////////////////////////////
//
// scp's and scb's copy: uiDestination with uiCount units, of 8 bits or 1, copied into it from uiSource.  Source bits past
// bit 63 read as 0, destination bits past bit 63 are dropped.
//
//////////////////////////////////////////////////////////////////////////
static inline uint64 SubcopyUnits65(uint64 uiDestination, uint64 uiDestinationIndex, uint64 uiSource, uint64 uiSourceIndex, uint64 uiCount, uint32 uiUnit)
{
	uint64	uiUnitMask;
	uint64	uiUnits;
	uint64	uiValue;
	uint64	i;

	uiUnitMask = (uiUnit == 1) ? 1 : 0xFF;
	uiUnits = 64 / uiUnit;
	for (i = 0; (i < uiCount) && (uiDestinationIndex + i < uiUnits); i++)
	{
		if (uiSourceIndex + i < uiUnits)
		{
			uiValue = (uiSource >> ((uiSourceIndex + i) * uiUnit)) & uiUnitMask;
		}
		else
		{
			uiValue = 0;
		}
		uiDestination &= ~(uiUnitMask << ((uiDestinationIndex + i) * uiUnit));
		uiDestination |= uiValue << ((uiDestinationIndex + i) * uiUnit);
	}
	return uiDestination;
}


//////////////////////////////////////////////////////////////////////////
//
// A block instruction's answer, not masked to its width: the element at V and the register.  The "pre" ones give the same
// as those without, and differ in where n and z come from.
//
//////////////////////////////////////////////////////////////////////////
static inline uint64 BlockData65(E65Instruction eInstruction, uint64 uiMemory, uint64 uiRegister)
{
	switch (eInstruction)
	{
	case I65_Band:
	case I65_Btst:
	case I65_Bpand:
		return uiMemory & uiRegister;
	case I65_Bor:
	case I65_Bpor:
		return uiMemory | uiRegister;
	case I65_Bxor:
	case I65_Bpxor:
		return uiMemory ^ uiRegister;
	case I65_Badd:
		return uiMemory + uiRegister;
	case I65_Bsub:
	case I65_Bcmp:
		return uiMemory - uiRegister;
	default:
		//bcpy and bpcpy.
		return uiRegister;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A vector instruction's answer, not masked to its width: the elements at V and W.  The "pre" ones give the same as those
// without, and differ in where n and z come from.
//
//////////////////////////////////////////////////////////////////////////
static inline uint64 VectorData65(E65Instruction eInstruction, uint64 uiV, uint64 uiW)
{
	switch (eInstruction)
	{
	case I65_Vnot:
		return ~uiW;
	case I65_Vand:
	case I65_Vtst:
	case I65_Vpand:
		return uiV & uiW;
	case I65_Vor:
	case I65_Vpor:
		return uiV | uiW;
	case I65_Vxor:
	case I65_Vpxor:
		return uiV ^ uiW;
	case I65_Vadd:
		return uiV + uiW;
	case I65_Vsub:
	case I65_Vcmp:
		return uiV - uiW;
	default:
		//vcpy and vpcpy.
		return uiW;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a vector instruction's n and z come from the element at V as it was, and not from the answer.
//
//////////////////////////////////////////////////////////////////////////
static inline bool IsVectorPre65(E65Instruction eInstruction)
{
	return (eInstruction >= I65_Vpcpy) && (eInstruction <= I65_Vpxor);
}


//////////////////////////////////////////////////////////////////////////
//
// A step of base 16 long division: uiY's top nybble moves into the remainder and the largest multiple of uiA that fits, at
// most 15, is taken from it.  Returns the multiple, the quotient's nybble, 15 for a uiA of 0.
//
//////////////////////////////////////////////////////////////////////////
static inline uint64 DivideNybble65(uint64* puiRemainder, uint64 uiY, uint8 uiYBytes, uint64 uiA)
{
	uint64	uiRemainder;
	uint64	uiRemainderHigh;
	uint64	uiQuotient;

	//The remainder is 68 bits after the shift: the top 4 bits are kept apart.
	uiRemainder = *puiRemainder;
	uiRemainderHigh = uiRemainder >> 60;
	uiRemainder = (uiRemainder << 4) | ((uiY >> (8 * uiYBytes - 4)) & 0xF);

	if (uiA == 0)
	{
		uiQuotient = 15;
	}
	else
	{
		uiQuotient = 0;
		while ((uiQuotient < 15) && ((uiRemainderHigh != 0) || (uiRemainder >= uiA)))
		{
			if (uiRemainder < uiA)
			{
				uiRemainderHigh--;
			}
			uiRemainder -= uiA;
			uiQuotient++;
		}
	}
	*puiRemainder = uiRemainder;
	return uiQuotient;
}


#endif // __65C64_ARITHMETIC_H__

