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
#ifndef __NUMBER_CONTROL_H__
#define __NUMBER_CONTROL_H__
#include "ScratchPad.h"
#include "Numbers.h"
#include "Number.h"


#ifdef __W65C816__
#define NUMBER_CONTROL_SCRATCH_PAD_SIZE	(32 KB)		//Its scratch pad's chunks; the W65C816 has 16MB in all.
#else
#define NUMBER_CONTROL_SCRATCH_PAD_SIZE	(1 MB)
#endif // __W65C816__


//CNumber's scratch pad for working numbers, and its pi and e.
//Design page: Docs/libraries/baselib/numbers.md
class CNumberControl
{
protected:
	CMemoryStackExtended	mcScratchPad;
	CNumber					mc_pi;
	CNumber					mc_e;
	UNumber(1, 255)			mc_pi_lots;
	UNumber(1, 255)			mc_e_lots;

public:
	void		Init(lsize uiScratchPadSize);
	void		Kill(void);
	void		Pi(CNumber* pcDest, bool bPositive = true);
	void		Pi(CNumber* pcDest, int16 iMaxWholeNumbers, int16 iMaxDecimals, bool bPositive = true);
	void		E(CNumber* pcDest, bool bPositive = true);
	void		E(CNumber* pcDest, int16 iMaxWholeNumbers, int16 iMaxDecimals, bool bPositive = true);
	CNumber*	Add(void);
	CNumber*	Add(int16 iMaxWholeNumbers, int16 iMaxDecimals);
	void		Remove(void);
	void		Remove(int iNumToRemove);

	int			NumElements(void) const;
};


extern CNumberControl gcNumberControl;
extern bool gbNumberControl;

void NumberInit(lsize uiScratchPadSize = NUMBER_CONTROL_SCRATCH_PAD_SIZE);  //lsize: 1 MB is 0 in a 16 bit size.
void NumberKill(void);
bool IsNumberControlInitialised(void);
bool FailNumberControlInitialised(char* szMethod);


#endif // __NUMBER_CONTROL_H__

