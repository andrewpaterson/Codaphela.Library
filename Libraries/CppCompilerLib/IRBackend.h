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
#ifndef __I_R_BACKEND_H__
#define __I_R_BACKEND_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayChars.h"
#include "CPPErrors.h"
#include "IRModule.h"
#include "IRSourceMarkers.h"
#include "IRDebugPlaces.h"
#include "CPPCompileOptions.h"


//A phi's copy on a jump (ParallelCopy): the phi, the value it takes, its type, and whether it reads the saved value.
struct SIRCopy
{
	SIRReference	sDestination;
	SIRReference	sSource;		//IRNone once written.
	SIRType			sType;
	bool			bSaved;			//The source was saved to break a cycle: the copy reads the saved value.
};
typedef CArrayTemplate<SIRCopy>	CArrayIRCopies;


//A step of a parallel copy: a copy written (sDestination from sSource, or from the saved value), or a source saved.
struct SIRCopyStep
{
	bool			bSave;			//Save sSource (to break a cycle), else write the copy.
	SIRReference	sDestination;
	SIRReference	sSource;
	SIRType			sType;
	bool			bSaved;
};
typedef CArrayTemplate<SIRCopyStep>	CArrayIRCopySteps;


//The most signed digits (a multiplier's non-adjacent form, SignedDigits) a multiply by a constant is written with
//as shifts and adds (ExpandMultiplies).
#define IR_MAX_MULTIPLY_DIGITS	8


class CScratchPadAllocator;
class CAsmProfile;


//What a back end keeps about a function it wrote (TakeWritten), for FinishFunction: its own to make sense of (the
//W65C816's is the function's frame), and where each variable's slot (a named slot, CIRBackend::VariableSlotName) is in
//the frame, for the front end to tell a debugger (FindSlot).
class CIRWrittenFunction
{
protected:
	CArrayChars				maszSlots;
	CArrayTemplate<int32>	maiSlotOffsets;
	CArrayChars				maszEntries;	//Labels in its code that are entries of their own (a register body).

public:
	void			Init(void);
	virtual void	Kill(void);

	void			AddSlot(const char* szName, int32 iOffset);
	bool			FindSlot(const char* szName, int32* piOffset);
	void			AddEntry(const char* szLabel);
	size			NumEntries(void) const;
	const char*		GetEntry(size uiIndex);
};


//One argument of a call or parameter of a function (the hidden result pointer first) as register arguments place it
//(CIRBackend::AssignRegisters): the register units it takes (the W65C816's words; the 65C64's registers, one for 32
//bits or less) and the register of its first unit (0 the first register; its other units take the next ones), or -1
//when it is pushed.
struct SIRRegisterArgument
{
	int		iUnits;
	int		iRegister;
};


typedef CArrayTemplate<SIRRegisterArgument>	CArrayIRRegisterArguments;


//What the 65C64 (CIR65Backend) and W65C816 (CIRW65C816Backend) back ends share: the module and the label counter, the
//function being written and the text it goes to, its source markers, errors and block labels, the runtime routines
//its code calls, the order of the phis' copies on a jump (ParallelCopy), multiplies by constants as shifts and adds
//when the target says they cost less (ExpandMultiplies), the calls in tail position a back end may make jumps
//(NoteTailCall), and writing a module as sections (each function and global a section of its own), its globals'
//data, labels and errors.
class CIRBackend
{
protected:
	CIRModule*				mpcModule;
	int*					mpiLabels;
	CIRFunction*			mpcFunction;
	CChars*					mpszOut;
	uint32					muiSource;			//The source token + 1 of the last marker written (Source).
	bool					mbSourceMarkers;	//Source writes markers (SetSourceMarkers), for a listing.
	CIRLineMarkers			mcMarkers;			//The source and place markers, kept with the lines they are before.
	CIRDebugPlaces			mcDebugPlaces;		//Which value each variable holds as the code is written (DebugPlaces)...
	bool					mbDebugPlaces;		//...when the function has debug value markers...
	CArrayChars				maszDebugPlaces;	//...and per variable, the place its last place marker said...
	CArrayIRReferences		masDebugValues;		//...and the value it had then.
	CCPPErrors*				mpcErrors;
	bool					mbResult;
	bool					mbPastLimit;		//The error is that the function is past a limit of the target's (PastLimit).
	CArrayTemplate<int32>	maiBlockLabels;		//Per block index.
	CArrayChars				maszRuntime;		//The runtime routines' labels the code calls (UseRuntime), once each.
	CCPPCompileOptions*		mpcOptions;			//How the code is to be written where there is a choice (SetOptions); the defaults unless set.
	bool					mbTailCalls;		//The function may end in tail calls (BeginTailCalls)...
	CArrayChars				maszTailCallees;	//...and the callees, as the call names them, of the calls in tail position it has (NoteTailCall).

public:
	//A back end is made once for a unit (CCPPTarget::NewBackend) and, for each function, initialised, given its
	//options, asked for the function's code and killed.  pcArena, when there is one, is where its working memory for
	//the function may come from: the caller empties it between functions.
	virtual void	Init(CIRModule* pcModule, int* piLabels, CScratchPadAllocator* pcArena = NULL) = 0;
	virtual void	Kill(void);
	virtual void	SetOptions(CCPPCompileOptions* pcOptions);
	virtual bool	GenerateFunction(CIRFunction* pcFunction, const char* szLabel, CChars* pszDest, CCPPErrors* pcErrors) = 0;
	virtual CIRWrittenFunction*	TakeWritten(void);
	virtual void	FinishFunction(CChars* pszCode, const char* szLabel, CIRWrittenFunction* pcWritten, bool bRecursive, CAsmProfile* pcProfile);
	virtual void	DescribeFrame(CChars* pszCode, const char* szLabel, CIRWrittenFunction* pcWritten);

	bool			GenerateModule(CChars* pszDest, CCPPErrors* pcErrors);
	void			GenerateGlobal(CIRGlobal* pcGlobal, CChars* pszDest);
	void			SetSourceMarkers(bool bSourceMarkers);
	CArrayChars*	GetRuntime(void);
	bool			IsPastLimit(void) const;

	static void		AppendSoftFloatName(CChars* psz, SIRInstruction* psInstruction, SIRType sFrom);
	static int		FloatCompareValues(uint16 uiOpcode, int* aiValues, bool* pbNot);
	static bool		SameOperands(SIRInstruction* psFirst, SIRInstruction* psSecond);
	static int		SignedDigits(uint64 ulliMultiplier, int iBits, int* aiPlaces, int* aiSigns);
	static int		AssignRegisters(CArrayIRRegisterArguments* pasArguments, int iRegisters, int iMostUnits);
	static void		AppendRegisterSuffix(CChars* psz, CArrayIRRegisterArguments* pasArguments, const char* szLetters);

protected:
	char*			VariableSlotName(SIRInstruction* psInstruction);
	void			AddVariableSlots(CIRWrittenFunction* pcWritten);
	virtual int32	VariableSlotPlace(SIRInstruction* psSlot) = 0;
	void			InitBackend(CIRModule* pcModule, int* piLabels, CMallocator* pcMallocator);

	void			BeginDebugPlaces(CIRDominators* pcDominators, CIRLiveness* pcLiveness = NULL);
	void			DebugPlaces(CIRBlock* pcBlock, size uiInstruction, size uiLast);
	void			EndDebugPlaces(void);
	void			DebugPlaceMarker(size uiSlot, const char* szPlace);
	virtual bool	DebugPlace(SIRReference sValue, CChars* pszPlace);

	void			Binding(const char* szName, uint32 uiAttributes, CChars* pszDest);
	bool			Error(const char* szMessage, const char* szDetail = NULL);
	void			PastLimit(const char* szMessage, const char* szDetail = NULL);
	void			Source(uint32 uiSource);
	virtual void	MarkerLine(const char* szMarker);
	int32			NewLabel(void);
	void			UseRuntime(const char* szName);
	void			BeginTailCalls(CIRFunction* pcFunction, bool bAllowed);
	void			NoteTailCall(CIRBlock* pcBlock, size uiCall, int32 iPushed, const char* szCallee);
	bool			IsTailCallee(const char* szCallee, size uiLength);
	SIRInstruction*	BranchComparison(CIRBlock* pcBlock);
	bool			IsRegisterCall(SIRReference sCallee);
	void			ParallelCopy(CArrayIRCopies* pasCopies, CArrayIRCopySteps* pasSteps);
	void			ExpandMultiplies(void);
	SIRReference	InsertBefore(CIRBlock* pcBlock, size* puiIndex, uint16 uiOpcode, SIRType sType, SIRReference sFirst, SIRReference sSecond);

	virtual int		MultiplyCost(SIRType sType, uint64 ulliMultiplier) = 0;
	virtual int		ShiftAddCost(SIRType sType, int* aiPlaces, int* aiSigns, int iDigits) = 0;

	virtual bool	CopyOverlaps(SIRReference sSource, SIRReference sDestination) = 0;
	virtual bool	CopySamePlace(SIRReference sValue1, SIRReference sValue2) = 0;
	void			Label(int32 iLabel);
};


#endif // __I_R_BACKEND_H__

