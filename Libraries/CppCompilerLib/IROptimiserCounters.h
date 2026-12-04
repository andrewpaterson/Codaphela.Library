/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela CppCompilerLib

Codaphela CppCompilerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela CppCompilerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela CppCompilerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __I_R_OPTIMISER_COUNTERS_H__
#define __I_R_OPTIMISER_COUNTERS_H__
#include "IRPasses.h"


//A divisor of a counter ReduceDivisions keeps a quotient and remainder for.
struct SIRCounterDivisor
{
	uint64			ulliDivisor;
	SIRReference	sQuotient;		//The quotient's phi, IRNone() until a udiv wants it.
	SIRReference	sRemainder;		//The remainder's phi (of the narrow type when the divisor fits it).
	SIRReference	sWideRemainder;	//...zero extended to the counter's type in the head, IRNone() until a urem wants it.
	SIRReference	sCarry;			//In the latch: 1 (of the counter's type) when the remainder passed the divisor this time round.
	bool			bDivide;		//A udiv of the counter by it is in the loop.
};


//What NarrowCounter finds of a loop's counter c and its test against N, and what checking it decides.
struct SIRNarrowCounter
{
	SIRInstruction*			psCompare;
	SIRLoopCounter			sLoopCounter;
	SIRPhi*					psCounter;
	SIRReference			sCompared;		//c, or c +/- 1.
	SIRReference			sBound;			//N.
	SIRReference			sCounter;
	SIRReference			sStepped;
	SIRReference			sInitial;		//c0.
	uint16					uiOpcode;		//As going round, the counter first.
	size					uiOutside;
	int64					lliStep;
	bool					bRoundOnTrue;
	bool					bUp;
	bool					bBoundFirst;
	bool					bRewritten;		//A test of c +/- 1 becomes one of c...
	CArrayIRExitArguments	asExits;		//...and the phi arguments after the loop that take c +/- 1 leaving through the test.
};


//The passes over loop counters: counters replaced and narrowed, multiplies and addresses strength reduced; and
//matching a counter and what guards its loop, for the loop passes.
class CIRCounterPasses : public CIRPasses
{
public:
	bool			ReplaceLoopCounters(void);
	bool			ReduceMultiplies(void);
	bool			ReduceDivisions(void);
	bool			LoopGuarded(size uiLoop, uint16 uiOpcode, SIRReference sInitial, SIRReference sBound);
	bool			ReduceStrength(void);
	bool			NarrowCounters(void);

protected:
	bool			StepsByOne(SIRReference sStepped, SIRReference sValue);
	SIRReference	ExtendedCounter(SIRReference sValue, SIRReference sCounter, bool bExtended, bool bSignExtends, bool bZeroExtends, uint16* puiExtend);
	bool			StepNoWrap(SIRLoopCounter* psCounter);
	bool			CounterUnwrapped(size uiLoop, CIRBlock* pcLatch, SIRLoopCounter* psCounter, uint64 ulliMask);
	bool			UnsignedMaximum(CIRBlock* pcBlock, CIRBlock* pcStay, SIRReference sValue, uint64 ulliMask, uint64* pulliMax, SIRReference* psBound, uint16* puiCompare);
	void			AddDivisorCounters(size uiLoop, CIRBlock* pcHead, CIRBlock* pcLatch, SIRType sType, SIRLoopCounter* psCounter, uint64 ulliMask, SIRCounterDivisor* pasDivisors, size uiDivisors);
	bool			FindMultiplyWeb(size uiLoop, SIRType sType, SIRReference sCounter, SIRReference* pasValues, size* puiValues);
	void			RewriteMultiplyWeb(size uiLoop, SIRType sType, SIRReference sFactor, SIRReference sResult, SIRReference* pasValues, size uiValues, bool bNoSignedWrap);
	bool			NarrowCounter(size uiLoop, CIRBlock* pcBlock);
	bool			FindNarrowCounter(size uiLoop, CIRBlock* pcBlock, SIRNarrowCounter* psNarrow);
	bool			CheckNarrowCounter(size uiLoop, CIRBlock* pcBlock, SIRNarrowCounter* psNarrow);
	void			RewriteNarrowCounter(size uiLoop, CIRBlock* pcBlock, SIRNarrowCounter* psNarrow);
	bool			NarrowLoopGuarded(size uiLoop, uint16 uiOpcode, SIRReference sInitial, SIRReference sBound);
	bool			SteppedExitUses(size uiLoop, CIRBlock* pcBlock, SIRPhi* psCounter, SIRInstruction* psCompare, SIRReference sStepped, CArrayIRExitArguments* papsExits);
	bool			NarrowGuardedAs(size uiLoop, uint16 uiOpcode, SIRReference sA, SIRReference sB);
};


#endif // __I_R_OPTIMISER_COUNTERS_H__

