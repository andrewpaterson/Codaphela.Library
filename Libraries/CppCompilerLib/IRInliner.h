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
#ifndef __I_R_INLINER_H__
#define __I_R_INLINER_H__
#include "BaseLib/ArrayChars.h"
#include "IRModule.h"
#include "IRImports.h"
#include "IRBlockCopier.h"


//A return of the function being inlined: the copy of its block and the value it returns.
struct SIRInlineReturn
{
	CIRBlock*		pcBlock;
	SIRReference	sValue;
};


typedef CArrayTemplate<SIRInlineReturn>	CArrayIRInlineReturns;


#define IR_INLINE_CONSTANT_BONUS	8		//More instructions inlined for each constant argument the callee compares.
#define IR_INLINE_HOT_SAVING		30		//About the cycles a call costs that inlining it saves (a W65C816's jsl, frame and rtl)...
#define IR_INLINE_HOT_SHARE			2000	//...a call site is hot when that, times the calls, is 1/IR_INLINE_HOT_SHARE of the profiled run.
#define IR_INLINE_UNKNOWN			((uint64)-1)
#define IR_INLINE_THUNK_INSTRUCTIONS	2	//A callee no bigger than a forwarder (its arguments, a 'this' moved and the call, or a load).
#define IR_INLINE_MAX_CALLER		4096	//No function grows past this many instructions by inlining (a W65C816 function
//must fit in a 64KB bank).
#define IR_INLINE_RECURSIVE_SLOTS	256		//A callee with more bytes of slots than this isn't copied into a function that may call
//itself: every level of the recursion would carry them (CIRInliner::CanInline).


//How often calls were made, from a profile of the program (CAsmProfile): what a profile guided inliner asks.
class CIRInlineProfile
{
public:
	virtual uint64	CallCount(CIRFunction* pcCaller, SIRInstruction* psCall) =0;	//IR_INLINE_UNKNOWN if the profile doesn't say.
	virtual uint64	ProfileCycles(void) =0;
};


//Inlining (IR.txt Passes): a call of a small function of the same module is replaced by a copy of the function's
//blocks.  The block the call is in is split after it; the arguments become the copy's parameters, its returns
//jump to the rest of the block, and the call's result is a phi there of the values returned.  A function is
//small if it has at most muiMaxInstructions instructions (muiMaxLoopInstructions for a call in a loop, and
//IR_INLINE_CONSTANT_BONUS more for each constant argument whose parameter it compares or branches on), and if
//copies at all of the caller's calls of it, less the calls and arguments they replace, grow the caller by no more
//than that (GrowsWithin: a function called from many places in one function stays a call); variadic
//functions and calls of the function itself aren't inlined.  A callee that takes its parameters' addresses (argaddr:
//an object passed by value as pieces) gets a slot in the caller laid out as its parameters, with the arguments
//stored to it.  The copies' own calls are inlined too, up to muiMaxInlines in one caller.  The caller should be optimised
//again afterwards.  A callee with no body in the module may be another unit's, from SetImports' CIRImports.  With a
//profile (SetProfile) the hottest calls are inlined first, and a hot call (IR_INLINE_HOT_SHARE) may inline a callee
//of up to muiHotInstructions.  Where a function that only passes a call on is a jump (SetForwardersJump: the
//W65C816's CIRW65C816Backend::Forwarder), it takes only a callee no bigger than itself (IR_INLINE_THUNK_INSTRUCTIONS),
//unless the call is hot or passes a constant the callee compares: inlining another would save only the jump, and
//copy the work the layers share into each.
//How much the inliner may inline (CCPPTarget::GetInlineLimits): the most instructions a function inlined may have,
//or where the call is in a loop, or where it is hot by a profile, the most calls inlined into one function at a
//time, and whether a function that only passes a call on is a jump (SetForwardersJump).
struct SIRInlineLimits
{
	size	uiInstructions;
	size	uiLoopInstructions;
	size	uiHotInstructions;
	size	uiCalls;
	bool	bForwardersJump;
};


//A callee's instruction location and its copy's in the caller (CIRInliner::MapLocation).
struct SIRMappedLocation
{
	uint32	uiFrom;
	uint32	uiTo;
};


typedef CArrayTemplate<SIRMappedLocation>	CArrayIRMappedLocations;


#define IR_NO_INLINE	0xFFFFFFFF


class CIRInliner : public CIRBlockCopier
{
protected:
	CIRModule*				mpcModule;
	CIRFunction*			mpcCaller;
	CIRFunction*			mpcCallee;					//The function being copied into the caller (InlineCall)...
	CIRBlock*				mpcRest;					//...and the block its returns go on to: the rest of the call's.
	size					muiMaxInstructions;
	size					muiMaxLoopInstructions;		//For a call in a loop.
	size					muiMaxInlines;
	CArrayIRReferences		masMap;						//Per callee temporary: what it is in the caller, IRNone until it is made.
	CArrayIRBlocks			mapcCopies;					//Per callee block index: its copy.
	CArrayIRInlineReturns	masReturns;
	CArrayIRInlineReturns	masThrows;					//The copies of the callee's blocks that end in throw, when the call is tested (sValue isn't used).
	bool					mbJoinThrows;				//The call being inlined has a thrown after it and the callee may throw: its throws go to mpcThrowsTo.
	CIRBlock*				mpcThrowsTo;				//Where: the caller's code for the exception, or the block with the test.
	CArrayTemplate<bool>	mabInLoop;					//Per caller block index.
	CIRImports*				mpcImports;					//Other units' functions, NULL for none.
	CArrayChars*			mpaszMissing;				//Named callees with no body here or in mpcImports, NULL to not keep.
	CIRImportsUse*			mpcImportsUse;				//What is taken from mpcImports, NULL to not keep.
	CIRModule*				mpcCalleeModule;			//The module of the callee being inlined when it isn't this one (its symbols are mapped by name).
	uint32					muiImportSource;			//The call's source token + 1 when the callee is another unit's: its sources are that unit's tokens.
	uint32					muiInline;					//The call being inlined, in the caller's inlines (CIRFunction::AddInline)...
	CArrayTemplate<uint32>	mauiInlines;				//...per callee inline, its copy in the caller (IR_NO_INLINE until made)...
	CArrayIRMappedLocations	masLocations;				//...the callee's locations met, with their copies (MapLocation)...
	CArrayTemplate<uint32>	mauiSlots;					//...and per callee debug slot, its copy in the caller (IR_NO_INLINE until made).
	SIRReference			msArguments;				//The slot the callee's parameters are in (argaddr), IRNone if it takes none's address.
	CArrayTemplate<int32>	maiArgumentOffsets;			//Per callee parameter: its offset in msArguments.
	CArrayIRReferences		masArguments;				//The call's arguments, in order.
	CIRInlineProfile*		mpcProfile;					//NULL for none.
	size					muiHotInstructions;
	bool					mbForwardersJump;			//A function that only passes a call on is a jump (SetForwardersJump).
	bool					mbCallerForwards;			//mbForwardersJump, and mpcCaller was a forwarder when its inlining began.
	CArrayTemplate<CIRFunction*>	mapcRecursiveCallers;	//A function that calls itself is inlined once into a caller: the
	CArrayTemplate<CIRFunction*>	mapcRecursiveCallees;	//callers and callees done (its copies' calls of it aren't).

public:
	void			Init(CIRModule* pcModule, size uiMaxInstructions, size uiMaxLoopInstructions, size uiMaxInlines);
	void			Kill(void);

	static size		NumInstructions(CIRFunction* pcFunction);
	static bool		CallsItself(CIRFunction* pcFunction);
	static size		SlotBytes(CIRFunction* pcFunction);
	bool			InlinedRecursive(CIRFunction* pcCallee);
	bool			CanInline(CIRFunction* pcCallee, bool bInLoop, CIRBlock* pcCallBlock = NULL, size uiCall = 0, size uiHotLimit = 0);
	bool			InlineCalls(CIRFunction* pcCaller);
	void			SetImports(CIRImports* pcImports, CArrayChars* paszMissing, CIRImportsUse* pcUse = NULL);
	void			SetProfile(CIRInlineProfile* pcProfile, size uiHotInstructions);
	void			SetForwardersJump(bool bForwardersJump);
	static bool		IsForwarder(CIRFunction* pcFunction);
	static bool		IsThunk(CIRFunction* pcFunction);
	static bool		IsParameter(CIRFunction* pcFunction, SIRReference sValue);

protected:
	bool			InlineCallsReading(CIRFunction* pcCaller);
	void			FindLoops(void);
	CIRFunction*	Callee(SIRReference sSymbol, bool bMissing);
	void			UseMarks(uint32 uiSymbol);
	size			NumComparedConstants(CIRFunction* pcCallee, CIRBlock* pcCallBlock, size uiCall);
	bool			GrowsWithin(CIRFunction* pcCallee, SIRReference sSymbol, size uiLimit);
	size			NumCallsOf(SIRReference sSymbol);
	bool			HasLoopCandidate(void);
	bool			InlineHottest(void);
	CIRFunction*	DirectCallee(SIRInstruction* psInstruction, bool bMissing = true);
	bool			InlineAt(size uiBlock, size uiInstruction, CIRFunction* pcCallee);
	size			HotLimit(uint64 ulliCount);
	SIRReference	CopyValue(SIRReference sValue) override;
	bool			CopiesDebugValues(void) override;
	uint32			CopyDebugSlot(uint32 uiSlot) override;
	CIRBlock*		CopyOf(CIRBlock* pcBlock) override;
	void			CopyOperands(SIRInstruction* psFrom, SIRInstruction* psCopy) override;
	uint32			MapLocation(uint32 uiSource);
	uint32			MapInline(uint32 uiInline);
	void			CopyReturn(CIRBlock* pcFrom, CIRBlock* pcCopy) override;
	void			CopyThrow(CIRBlock* pcFrom, CIRBlock* pcCopy) override;
	bool			InlineCall(CIRBlock* pcBlock, size uiCall, CIRFunction* pcCallee);
	bool			CalleeNeverThrows(CIRFunction* pcCallee);
	bool			TakesArgumentAddress(CIRFunction* pcCallee);
	void			StoreArguments(CIRBlock* pcBlock, CIRFunction* pcCallee);
	int32			TypeBytes(SIRType sType);
};


#endif // __I_R_INLINER_H__
