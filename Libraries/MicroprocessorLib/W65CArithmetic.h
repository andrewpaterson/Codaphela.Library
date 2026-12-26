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
#ifndef __W65C_ARITHMETIC_H__
#define __W65C_ARITHMETIC_H__
#include "BaseLib/Define.h"
#include "BaseLib/PrimitiveTypes.h"


//Design page: Docs/libraries/microprocessorlib/simulators.md
//What CW65CCore and CFastW65C816 both work out, from values alone.  Comparing the two can't find a mistake in here: the
//single step files, which record real chips, and TestW65C816Decimal check the answers.


//////////////////////////////////////////////////////////////////////////
//
// The sum, or difference, of iNibbles decimal digits, as ADC and SBC make it with D set.  Each nibble is added with the
// carry from the one below and adjusted, SBC adds the complement of the operand.  V comes from the result before the top
// nibble is adjusted.  Invalid BCD digits give the same results as the W65C816S.  *pbCarry is the carry in and out.
//
//////////////////////////////////////////////////////////////////////////
static inline uint16 AddDecimal65(int32 iNibbles, uint16 uiAccumulator, uint16 uiOperand, bool bSubtract, bool* pbCarry, bool* pbOverflow)
{
	int32	iAccumulator;
	int32	iOperand;
	int32	iResult;
	int32	iMask;
	int32	iShift;
	int32	iLimit;
	int32	iNibble;
	bool	bCarry;

	iMask = (1 << (iNibbles * 4)) - 1;
	iAccumulator = uiAccumulator & iMask;
	iOperand = uiOperand & iMask;
	if (bSubtract)
	{
		iOperand = ~iOperand & iMask;
	}
	bCarry = *pbCarry;

	iResult = 0;
	for (iNibble = 0; iNibble < iNibbles; iNibble++)
	{
		iShift = iNibble * 4;
		iResult = (iAccumulator & (0xf << iShift)) + (iOperand & (0xf << iShift)) + ((bCarry ? 1 : 0) << iShift) + (iResult & ((1 << iShift) - 1));
		if (iNibble < iNibbles - 1)
		{
			iLimit = (0x10 << iShift) - 1;
			if (!bSubtract && (iResult > (0xa << iShift) - 1))
			{
				iResult += 0x6 << iShift;
			}
			else if (bSubtract && (iResult <= iLimit))
			{
				iResult -= 0x6 << iShift;
			}
			bCarry = iResult > iLimit;
		}
	}

	iShift = (iNibbles - 1) * 4;
	*pbOverflow = (~(iAccumulator ^ iOperand) & (iAccumulator ^ iResult) & (0x8 << iShift)) != 0;
	if (!bSubtract && (iResult > (0xa << iShift) - 1))
	{
		iResult += 0x6 << iShift;
	}
	else if (bSubtract && (iResult <= iMask))
	{
		iResult -= 0x6 << iShift;
	}
	*pbCarry = iResult > iMask;
	return (uint16)(iResult & iMask);
}


#endif // __W65C_ARITHMETIC_H__

