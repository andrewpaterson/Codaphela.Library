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
#include "CPPUnit.h"
#include "CPP65IRFrontEnd.h"


//The IR front end's calls: of functions, through pointers, of members, operators and destructors, the builtins,
//and the runtime's routines.


#define IR65_MAX_BUILTIN_ARGUMENTS	4		//The most arguments a builtin passed on to a function takes (CallWithArguments).


//////////////////////////////////////////////////////////////////////////
//
// Calls of functions (by name, or instances of function templates) and of
// pointers to functions.
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::CallExpression(CCPPSyntaxCallExpression* pcCall, SCPP65IRValue* psValue)
{
	CCPPBoundCall				cBound;
	SCPP65IRValue				sObject;
	CCPPSyntax*					pcCallee;
	CCPPSyntaxUnaryExpression*	pcUnary;
	SCPP65Type*					psOperandType;

	if (!mpcUnit->GetBinder()->Bind(pcCall, &cBound, false))
	{
		return Unsupported(__FILE__, __LINE__);
	}
	switch (cBound.meHow)
	{
	case CPPBC_Member:
		return MemberCall(&cBound, psValue);
	case CPPBC_Destructor:
		return DestructorCall(cBound.mpapcArguments, cBound.mpcClass, cBound.mpcObject, cBound.mbArrow, cBound.mbVirtual, psValue);
	case CPPBC_PseudoDestructor:
		//Nothing is destroyed: the object's expression is worked out.  [expr.pseudo] 1
		psValue->psType = &mpcTypes->msVoid;
		return Value(cBound.mpcObject, &sObject);
	case CPPBC_MemberPointer:
		return MemberPointerCall(cBound.mpapcArguments, (CCPPSyntaxBinaryExpression*)cBound.mpcCallee, psValue);
	case CPPBC_Function:
		if (cBound.mpcFunction->mpcClass && !cBound.mpcFunction->mbStatic)
		{
			return Unsupported(__FILE__, __LINE__);
		}
		return Call(cBound.mpcFunction, FunctionSymbol(cBound.mpcFunction), NULL, cBound.mpapcArguments, psValue);
	case CPPBC_InlineMemcpy:
		return InlineMemcpy(cBound.mpapcArguments, mpcUnit->GetTypeChecker()->TypeOf(pcCall), psValue);
	case CPPBC_Builtin:
		return Builtin(pcCall, cBound.mpapcArguments, cBound.mlliName, psValue);
	case CPPBC_ImplicitAssignment:
		if (!ImplicitAssignment(&cBound, psValue))
		{
			return false;
		}
		psValue->psType = mpcTypes->Reference(psValue->psType);
		return true;
	case CPPBC_Surrogate:
		//object(): the pointer its conversion function gives, called.  [over.call.object] 2
		if (!Call(cBound.mpcFunction, FunctionSymbol(cBound.mpcFunction), NULL, &mapcNone, &sObject, cBound.mpcObject, false, ObjectClass(cBound.mpcObject, cBound.mpcFunction->mpcClass)))
		{
			return false;
		}
		return Call(NULL, sObject.sValue, CCPPOverloads::SurrogateType(cBound.mpcFunction), cBound.mpapcArguments, psValue);
	case CPPBC_Pointer:
		//(*pf)() is pf(); (*ppf)() calls the function pointer ppf points to, so it keeps its *.
		pcCallee = cBound.mpcCallee;
		if (!cBound.mpcName && (pcCallee->GetKind() == CPPS_UnaryExpression))
		{
			pcUnary = (CCPPSyntaxUnaryExpression*)pcCallee;
			psOperandType = (pcUnary->meOperator == CT_Multiply) ? mpcUnit->GetTypeChecker()->TypeOf(pcUnary->mpcOperand) : NULL;
			if (psOperandType && psOperandType->IsPointer() && psOperandType->psBase->IsFunction())
			{
				pcCallee = pcUnary->mpcOperand->WithoutParentheses();
			}
		}
		return CallThroughPointer(cBound.mpapcArguments, pcCallee, psValue);
	default:
		return Unsupported(__FILE__, __LINE__);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// __builtin_clz or __builtin_ctz (bLeading) of psArgument (psType wide): the
// width when it is 0, else narrowed by halves to a byte (NarrowCount, each
// half's bits counted) and the byte's leading or trailing zeros looked up in
// the runtime's 256 byte table (CCPPTarget::GetCountTable), instead of a loop of
// up to 15 shifts.
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::CountTable(bool bLeading, SCPP65IRValue* psArgument, SCPP65Type* psType, SCPP65IRValue* psValue)
{
	SIRType			sType;
	SIRType			sInt;
	SIRType			sByte;
	SIRReference	sTest;
	SIRReference	sCount;
	SIRReference	sByteValue;
	SIRReference	sAddress;
	SIRReference	sZeros;
	const char*		szTable;
	CIRBlock*		pcZero;
	CIRBlock*		pcNarrow;
	CIRBlock*		pcCounted;
	CIRBlock*		pcDone;
	int				iBits;

	sType = IRTypeOf(psType);
	sInt = IRTypeOf(&mpcTypes->msInt);
	sByte = IRType(IRTK_I8);
	iBits = psType->iBytes * 8;
	pcZero = NewBlock();
	pcNarrow = NewBlock();
	pcDone = NewBlock();
	sTest = mpcFunction->Add(mpcBlock, IRO_Eq, sType, psArgument->sValue, mpcFunction->AddInteger(sType, 0));
	mpcBlock->Branch(sTest, pcZero, pcNarrow);

	StartBlock(pcNarrow);
	sByteValue = psArgument->sValue;
	sCount = mpcFunction->AddInteger(sInt, 0);
	while (iBits > 8)
	{
		NarrowCount(bLeading, &sByteValue, &sCount, &iBits, sInt);
	}
	szTable = mpcUnit->GetTarget()->GetCountTable(bLeading);
	maszRuntime.AddIfUnique((char*)szTable);
	sAddress = mpcFunction->Add(mpcBlock, IRO_ZExt, IRIntegerType(mcModule.GetPointerSize(0)), sByteValue);
	sAddress = mpcFunction->Add(mpcBlock, IRO_PtrAdd, IRType(IRTK_Pointer), mcModule.Symbol(szTable), sAddress);
	sZeros = mpcFunction->Load(mpcBlock, sByte, sAddress);
	sZeros = mpcFunction->Add(mpcBlock, IRO_ZExt, sInt, sZeros);
	sCount = mpcFunction->Add(mpcBlock, IRO_Add, sInt, sCount, sZeros);
	pcCounted = mpcBlock;
	mpcBlock->Jump(pcDone);

	StartBlock(pcZero);
	mpcBlock->Jump(pcDone);

	StartBlock(pcDone);
	psValue->sValue = Phi(pcDone, sInt, pcCounted, sCount, pcZero, mpcFunction->AddInteger(sInt, psType->iBytes * 8));
	psValue->psType = &mpcTypes->msInt;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The half of *psValue (*piBits wide and not 0) that ctz (the low half) or
// clz (the high half) counts from, unless it is 0: then the other half, and
// the half's bits are added to *psCount.  *psValue and *piBits become the
// half's.
//
//////////////////////////////////////////////////////////////////////////
void CCPP65IRFrontEnd::NarrowCount(bool bLeading, SIRReference* psValue, SIRReference* psCount, int* piBits, SIRType sInt)
{
	SIRType			sType;
	SIRType			sHalf;
	SIRReference	sHigh;
	SIRReference	sLow;
	SIRReference	sFirst;
	SIRReference	sOther;
	SIRReference	sTest;
	SIRReference	sCounted;
	CIRBlock*		pcFrom;
	CIRBlock*		pcOther;
	CIRBlock*		pcJoin;
	int				iHalf;

	iHalf = *piBits / 2;
	sType = mpcFunction->TypeOf(*psValue);
	sHalf = IRType((iHalf == 32) ? IRTK_I32 : (iHalf == 16) ? IRTK_I16 : IRTK_I8);
	sHigh = mpcFunction->Add(mpcBlock, IRO_LShr, sType, *psValue, mpcFunction->AddInteger(sType, iHalf));
	sHigh = mpcFunction->Add(mpcBlock, IRO_Trunc, sHalf, sHigh);
	sLow = mpcFunction->Add(mpcBlock, IRO_Trunc, sHalf, *psValue);
	sFirst = bLeading ? sHigh : sLow;
	sOther = bLeading ? sLow : sHigh;
	sTest = mpcFunction->Add(mpcBlock, IRO_Eq, sHalf, sFirst, mpcFunction->AddInteger(sHalf, 0));
	pcFrom = mpcBlock;
	pcOther = NewBlock();
	pcJoin = NewBlock();
	mpcBlock->Branch(sTest, pcOther, pcJoin);
	StartBlock(pcOther);
	sCounted = mpcFunction->Add(mpcBlock, IRO_Add, sInt, *psCount, mpcFunction->AddInteger(sInt, iHalf));
	mpcBlock->Jump(pcJoin);
	StartBlock(pcJoin);
	*psValue = Phi(pcJoin, sHalf, pcFrom, sFirst, pcOther, sOther);
	*psCount = Phi(pcJoin, sInt, pcFrom, *psCount, pcOther, sCounted);
	*piBits = iHalf;
}


//////////////////////////////////////////////////////////////////////////
//
// The __builtin_ functions the generator has (CCPP65TypeChecker::Builtin), as IR: the float constants (huge_val,
// inf, nan), expect, unreachable and trap, ia32_pause, and ctz, clz and popcount (of unsigned int, l: unsigned long,
// ll: unsigned long long) as loops.
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::Builtin(CCPPSyntaxCallExpression* pcCall, CArraySyntax* papcArguments, int64 lliName, SCPP65IRValue* psValue)
{
	const SCPPBuiltin*	psBuiltin;
	char*			szLabel;
	double			dValue;
	int64			lliBits;
	SCPP65Type*		psType;
	SCPP65IRValue	sArgument;
	SIRType			sType;
	SIRType			sInt;
	CIRBlock*		pcEntry;
	CIRBlock*		pcLoop;
	CIRBlock*		pcBody;
	CIRBlock*		pcZero;
	CIRBlock*		pcNarrow;
	CIRBlock*		pcDone;
	SIRReference	sX;
	SIRReference	sCounted;
	SIRReference	sX2;
	SIRReference	sCount2;
	SIRReference	sCount;
	SIRReference	sTest;
	int				iBits;
	bool			bPopcount;
	bool			bClz;

	if (mpcUnit->GetFolder()->FloatBuiltin(pcCall, &dValue, &psType))
	{
		//Its bits as the folder makes them: a signalling NaN stays signalling as a float.
		lliBits = mpcUnit->GetFolder()->FloatBits(psType, dValue);
		psValue->sValue = (psType->iBytes == 4) ? mpcFunction->AddConstant(IRType(IRTK_F32), (uint32)lliBits) : mpcFunction->AddConstant(IRTypeOf(psType), (uint64)lliBits);
		psValue->psType = psType;
		return true;
	}

	psBuiltin = mpcUnit->GetBuiltins()->FindBuiltin(lliName);
	if (!psBuiltin || ((int)papcArguments->NumElements() != psBuiltin->iArguments) ||
		(psBuiltin->szDecimalModeOnly && !mpcUnit->GetTarget()->HasDecimalMode()))
	{
		return Unsupported(__FILE__, __LINE__);
	}
	psValue->sValue = IRNone();
	psValue->psType = &mpcTypes->msVoid;
	switch (psBuiltin->eBuiltin)
	{
	case CPPB_Unreachable:
		mpcBlock->Unreachable();
		StartBlock(NewBlock());
		return true;
	case CPPB_Pause:
		return true;
	case CPPB_Expect:
		return Value(papcArguments->GetPtr(0), psValue) && Convert(psValue, mpcTypes->Promote(psValue->psType));
	case CPPB_Memcpy:
		//Copied in place for a small constant count, as memcpy is.
		if (mpcUnit->GetBuiltins()->IsInlineMemcpy(lliName, papcArguments))
		{
			return InlineMemcpy(papcArguments, mpcUnit->GetTypeChecker()->TypeOf(pcCall), psValue);
		}
		return BuiltinMemcpy(pcCall, papcArguments, psValue);
	case CPPB_BCDAdd:
	case CPPB_BCDSubtract:
		return BuiltinBCD(pcCall, papcArguments, psBuiltin->eBuiltin == CPPB_BCDSubtract, psValue);
	case CPPB_Alloca:
		//Frames are fixed in size (and the W65C816's stack is small); malloc instead.
		mpcDiagnostics->ReportError(pcCall, "__builtin_alloca is not supported");
		return Unsupported(__FILE__, __LINE__);
	default:
		break;
	}

	//ctz, clz and popcount.
	bPopcount = psBuiltin->eBuiltin == CPPB_Popcount;
	bClz = psBuiltin->eBuiltin == CPPB_Clz;
	psType = mpcUnit->GetBuiltins()->BuiltinOperandType(psBuiltin);
	if (!Value(papcArguments->GetPtr(0), &sArgument) || !Convert(&sArgument, psType))
	{
		return Unsupported(__FILE__, __LINE__);
	}

	//loop: x and the count; ctz and clz stop at the first set bit from their end (0 counts the width), popcount
	//clears the lowest set bit until there are none.  ctz and clz of more than 16 bits are narrowed first
	//(NarrowCount), so the loop goes round at most 15 times on 16 bits.  A target with a runtime routine for the
	//width calls it (CCPPTarget::GetCountRoutine: the W65C816's R816_Clz16 ...), and one with a table of bytes'
	//counts narrows wider ones to a byte and looks its count up (CountTable).
	szLabel = bPopcount ? NULL : (char*)mpcUnit->GetTarget()->GetCountRoutine(bClz, psType->iBytes);
	if (szLabel)
	{
		maszRuntime.AddIfUnique(szLabel);
		mpcFunction->Argument(mpcBlock, IRTypeOf(psType), sArgument.sValue);
		psValue->sValue = mpcFunction->Call(mpcBlock, IRTypeOf(&mpcTypes->msInt), mcModule.Symbol(szLabel));
		psValue->psType = &mpcTypes->msInt;
		return true;
	}
	if (!bPopcount && mpcUnit->GetTarget()->GetCountTable(bClz))
	{
		return CountTable(bClz, &sArgument, psType, psValue) || Unsupported(__FILE__, __LINE__);
	}
	sType = IRTypeOf(psType);
	sInt = IRTypeOf(&mpcTypes->msInt);
	iBits = psType->iBytes * 8;
	pcLoop = NewBlock();
	pcBody = NewBlock();
	pcZero = bPopcount ? NULL : NewBlock();
	pcDone = NewBlock();
	sTest = mpcFunction->Add(mpcBlock, IRO_Eq, sType, sArgument.sValue, mpcFunction->AddInteger(sType, 0));
	sCount = mpcFunction->AddInteger(sInt, 0);
	if (pcZero && (iBits > 16))
	{
		pcNarrow = NewBlock();
		mpcBlock->Branch(sTest, pcZero, pcNarrow);
		StartBlock(pcNarrow);
		while (iBits > 16)
		{
			NarrowCount(bClz, &sArgument.sValue, &sCount, &iBits, sInt);
		}
		sType = IRType(IRTK_I16);
		mpcBlock->Jump(pcLoop);
	}
	else
	{
		mpcBlock->Branch(sTest, bPopcount ? pcDone : pcZero, pcLoop);
	}
	pcEntry = mpcBlock;
	StartBlock(pcLoop);
	sX = LoopPhi(pcLoop, sType, pcEntry, sArgument.sValue);
	sCounted = LoopPhi(pcLoop, sInt, pcEntry, sCount);
	if (bPopcount)
	{
		sTest = mpcFunction->Add(mpcBlock, IRO_Eq, sType, sX, mpcFunction->AddInteger(sType, 0));
	}
	else
	{
		sTest = mpcFunction->Add(mpcBlock, IRO_And, sType, sX, mpcFunction->AddConstant(sType, !bClz ? 1 : ((uint64)1 << (iBits - 1))));
		sTest = mpcFunction->Add(mpcBlock, IRO_Ne, sType, sTest, mpcFunction->AddInteger(sType, 0));
	}
	mpcBlock->Branch(sTest, pcDone, pcBody);
	StartBlock(pcBody);
	if (bPopcount)
	{
		sX2 = mpcFunction->Add(mpcBlock, IRO_Sub, sType, sX, mpcFunction->AddInteger(sType, 1));
		sX2 = mpcFunction->Add(mpcBlock, IRO_And, sType, sX, sX2);
	}
	else
	{
		sX2 = mpcFunction->Add(mpcBlock, !bClz ? IRO_LShr : IRO_Shl, sType, sX, mpcFunction->AddInteger(sType, 1));
	}
	sCount2 = mpcFunction->Add(mpcBlock, IRO_Add, sInt, sCounted, mpcFunction->AddInteger(sInt, 1));
	mpcBlock->Jump(pcLoop);
	ClosePhi(pcLoop, sX, pcBody, sX2);
	ClosePhi(pcLoop, sCounted, pcBody, sCount2);
	if (pcZero)
	{
		StartBlock(pcZero);
		mpcBlock->Jump(pcDone);
	}
	StartBlock(pcDone);
	psValue->sValue = Phi(pcDone, sInt, pcLoop, sCounted, bPopcount ? pcEntry : pcZero, mpcFunction->AddInteger(sInt, bPopcount ? 0 : psType->iBytes * 8));
	psValue->psType = &mpcTypes->msInt;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A call through pcCallee, a pointer to a function (a variable, a field,
// table[i], GetF()).  A call in the callee isn't the one the object being
// initialised is made by (msElide).
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::CallThroughPointer(CArraySyntax* papcArguments, CCPPSyntax* pcCallee, SCPP65IRValue* psValue)
{
	SCPP65Type*		psType;
	SCPP65IRValue	sCallee;
	SIRReference	sElide;

	psType = mpcUnit->GetTypeChecker()->CalleePointerType(pcCallee);
	sElide = msElide;
	msElide = IRNone();
	if (!psType)
	{
		return Unsupported(__FILE__, __LINE__);
	}
	//The pointer before the arguments.  [expr.call] 8
	if (!Value(pcCallee, &sCallee))
	{
		return false;
	}
	msElide = sElide;
	return Call(NULL, sCallee.sValue, psType->psBase, papcArguments, psValue);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member's call reads the function from the object's vtable: a
// virtual one (mbVirtual), or one on a named object whose class has another
// final overrider of the function, which a using-declaration names in a
// base.  [class.virtual] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::CallsThroughVtable(CCPPBoundCall* pcBound)
{
	CCPPFunction*	pcOverrider;
	bool			bAmbiguous;

	if (pcBound->mbVirtual || !pcBound->mpcObject || !pcBound->mpcClass || pcBound->mpcQualifier || !pcBound->mpcFunction || !pcBound->mpcFunction->mbVirtual || (pcBound->mpcFunction->meKind != CPPFK_Function))
	{
		return pcBound->mbVirtual;
	}
	bAmbiguous = false;
	pcOverrider = OverriderIn(pcBound->mpcClass, pcBound->mpcFunction, &bAmbiguous);
	return pcOverrider && !bAmbiguous && (pcOverrider != pcBound->mpcFunction);
}


//////////////////////////////////////////////////////////////////////////
//
// A call of a member function, as the binder bound it.  The object's
// expression is worked out for a static member function too, which has no
// use for it ([expr.ref] 1).  A name qualified by a base, p->C::f() or
// this's C::f(), calls the function on the part of the object that is in
// that base: f's class may be a base of the object's class more than once,
// and the first isn't then the one meant.  [class.member.lookup]
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::MemberCall(CCPPBoundCall* pcBound, SCPP65IRValue* psValue)
{
	CCPPFunction*	pcFunction;
	CCPPClass*		pcClass;
	SIRReference	sObject;

	pcFunction = pcBound->mpcFunction;
	if (!pcBound->mpcObject && !pcFunction->mbStatic && msThis.IsNone())
	{
		//this's, where there is none to call it on.
		return Unsupported(__FILE__, __LINE__);
	}
	if (!pcFunction->mbStatic && !pcBound->mpcQualifier)
	{
		return Call(pcFunction, FunctionSymbol(pcFunction), NULL, pcBound->mpapcArguments, psValue, pcBound->mpcObject, pcBound->mbArrow, pcBound->mpcObject ? pcBound->mpcClass : NULL, CallsThroughVtable(pcBound));
	}

	sObject = msThis;
	pcClass = pcBound->mpcObject ? pcBound->mpcClass : mpcUnit->GetClosures()->ThisClass();
	if (pcBound->mpcObject && !ObjectAddress(pcBound->mpcObject, pcBound->mbArrow, &sObject))
	{
		return false;
	}
	if (pcFunction->mbStatic)
	{
		return Call(pcFunction, FunctionSymbol(pcFunction), NULL, pcBound->mpapcArguments, psValue);
	}
	sObject = BaseAddress(sObject, pcClass, pcBound->mpcQualifier, false);
	return Call(pcFunction, FunctionSymbol(pcFunction), NULL, pcBound->mpapcArguments, psValue, NULL, false, pcBound->mpcQualifier, false, sObject);
}


//////////////////////////////////////////////////////////////////////////
//
// The address a member function is called with in *psObject: pcObject's
// (. or ->), sGivenObject, or this; moved to the function's class if that
// is a base.  A virtual call's *psCallee is the object's vtable's entry,
// unless the function it runs is known without it (KnownOverrider): then
// that is called directly, the object moved to its class.
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::ThisObject(CCPPFunction* pcFunction, CCPPSyntax* pcObject, bool bArrow, CCPPClass* pcObjectClass, bool bVirtual, SIRReference sGivenObject, SIRReference* psObject, SIRReference* psCallee)
{
	SIRReference	sVtable;
	CCPPFunction*	pcOverrider;

	if (pcObject)
	{
		if (!ObjectAddress(pcObject, bArrow, psObject))
		{
			return false;
		}
	}
	else if (!sGivenObject.IsNone())
	{
		*psObject = sGivenObject;
	}
	else
	{
		if (msThis.IsNone())
		{
			return Unsupported(__FILE__, __LINE__);
		}
		*psObject = msThis;
		pcObjectClass = mpcUnit->GetClosures()->ThisClass();
		if (!pcObjectClass)
		{
			return Unsupported(__FILE__, __LINE__);
		}
	}
	pcOverrider = (bVirtual && pcFunction && pcFunction->mbVirtual) ? KnownOverrider(pcFunction, pcObjectClass) : NULL;
	if (pcOverrider)
	{
		*psObject = BaseAddress(*psObject, pcObjectClass, pcOverrider->mpcClass, false);
		*psCallee = FunctionSymbol(pcOverrider);
		return true;
	}
	if (pcFunction)
	{
		*psObject = BaseAddress(*psObject, pcObjectClass, pcFunction->mpcClass, false);
	}
	if (bVirtual && pcFunction && pcFunction->mbVirtual)
	{
		sVtable = mpcFunction->Load(mpcBlock, IRType(IRTK_Pointer), AddressAt(*psObject, pcFunction->mpcClass->mcVtable.miPointerOffset));
		*psCallee = mpcFunction->Load(mpcBlock, IRType(IRTK_Pointer), AddressAt(sVtable, CPP65_VTABLE_ENTRY_BYTES * pcFunction->miSlot));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The function a virtual call of pcFunction on an object of pcObjectClass
// runs, when that is known without the object's vtable: pcFunction if it
// is final, or, when pcObjectClass is final (the object is one of it, not
// a base of a bigger one's), the final overrider of pcFunction in it.
// NULL if it isn't known, or is pure, a destructor, or returns another
// type than pcFunction (a covariant result the vtable's thunk moves).
// [class.virtual] 2, 4
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPP65IRFrontEnd::KnownOverrider(CCPPFunction* pcFunction, CCPPClass* pcObjectClass)
{
	CCPPFunction*	pcOverrider;
	bool			bAmbiguous;

	if (pcFunction->meKind != CPPFK_Function)
	{
		return NULL;
	}
	pcOverrider = NULL;
	if (pcFunction->mbFinal)
	{
		pcOverrider = pcFunction;
	}
	else if (pcObjectClass && pcObjectClass->mpcSpecifier && pcObjectClass->mpcSpecifier->mbFinal)
	{
		bAmbiguous = false;
		pcOverrider = OverriderIn(pcObjectClass, pcFunction, &bAmbiguous);
		pcOverrider = bAmbiguous ? NULL : pcOverrider;
	}
	if (!pcOverrider || pcOverrider->mbPure || (pcOverrider->mpsReturn != pcFunction->mpsReturn))
	{
		return NULL;
	}
	return pcOverrider;
}


//////////////////////////////////////////////////////////////////////////
//
// The final overrider of pcFunction in pcClass and its bases: pcClass's
// own function that is it or overrides it, else the one of the bases' that
// the others' classes are bases of.  *pbAmbiguous if no one is.  NULL if
// none.  [class.virtual] 2
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPP65IRFrontEnd::OverriderIn(CCPPClass* pcClass, CCPPFunction* pcFunction, bool* pbAmbiguous)
{
	CCPPFunction*	pcMember;
	CCPPFunction*	pcFound;
	CCPPFunction*	pcBase;
	size			i;

	if ((pcClass != pcFunction->mpcClass) && !mpcUnit->GetClasses()->IsDerived(pcClass, pcFunction->mpcClass, NULL))
	{
		return NULL;
	}
	for (i = 0; i < pcClass->mapcMembers.NumElements(); i++)
	{
		pcMember = pcClass->mapcMembers.GetPtr(i);
		if ((pcMember == pcFunction) || (pcMember->mbVirtual && !pcMember->mbStatic && pcMember->Overrides(pcFunction)))
		{
			return pcMember;
		}
	}
	pcFound = NULL;
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		pcBase = OverriderIn(pcClass->macBases.Get(i)->pcClass, pcFunction, pbAmbiguous);
		if (!pcBase || (pcBase == pcFound))
		{
			continue;
		}
		if (!pcFound || mpcUnit->GetClasses()->IsDerived(pcBase->mpcClass, pcFound->mpcClass, NULL))
		{
			pcFound = pcBase;
		}
		else if (!mpcUnit->GetClasses()->IsDerived(pcFound->mpcClass, pcBase->mpcClass, NULL))
		{
			*pbAmbiguous = true;
		}
	}
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// A member function's object is worked out first (ThisObject; last if
// bObjectLast, for a = b's operator), then the arguments (GatherArguments):
// the last first, but a list in braces' (mbListArguments) the first first.
// [expr.call] 8, [dcl.init.list] 4
// A reference gets the argument's address.  The result comes back as the
// IR return type and is narrowed to the C++ type.
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::Call(CCPPFunction* pcFunction, SIRReference sCallee, SCPP65Type* psFunctionType, CArraySyntax* papcArguments, SCPP65IRValue* psValue, CCPPSyntax* pcObject, bool bArrow, CCPPClass* pcObjectClass, bool bVirtual, SIRReference sGivenObject, bool bObjectLast)
{
	CArrayCPP65Types*	papsParameters;
	CArraySyntax*		papcDefaults;
	SCPP65Type*			psReturn;
	bool				bVariadic;
	size				uiParameters;
	size				ui;
	SIRReference		sObject;
	bool				bThisCall;
	bool				bList;
	SIRReference		sMade;
	SIRReference		sResult;
	SCPP65IRMade		sReturned;
	SIRReference		sVTT;
	CArrayIRReferences	asPieces;		//Every argument's value, an object's in pieces.

	if (pcFunction)
	{
		papsParameters = &pcFunction->mapsParameters;
		papcDefaults = &pcFunction->mapcDefaults;
		psReturn = pcFunction->mpsReturn;
		bVariadic = pcFunction->mbVariadic;
	}
	else
	{
		papsParameters = psFunctionType->papsParameters;
		papcDefaults = NULL;
		psReturn = psFunctionType->psBase;
		bVariadic = psFunctionType->bVariadic;
	}
	bList = mbListArguments;
	mbListArguments = false;
	//Where an object the call returns is made (msElide is the next call's, not the arguments'), and a base version's
	//VTT entries (CallObject).
	sMade = msElide;
	msElide = IRNone();
	sVTT = msVTTArgument;
	msVTTArgument = IRNone();
	if ((!IsSupportedType(psReturn) && !psReturn->IsClass()) || psReturn->IsArray() || (psReturn->IsClass() && (bVariadic || !mpcUnit->GetClasses()->CompleteClass(psReturn->pcClass, NULL))))
	{
		return Unsupported(__FILE__, __LINE__);
	}
	uiParameters = papsParameters ? papsParameters->NumElements() : 0;
	if ((papcArguments->NumElements() > uiParameters) && !bVariadic)
	{
		return Unsupported(__FILE__, __LINE__);
	}

	//A member function's object before its arguments (after them for an assignment operator's).  [expr.call] 8
	bThisCall = pcFunction ? (pcFunction->mpcClass && !pcFunction->mbStatic) : !sGivenObject.IsNone();
	sObject = IRNone();
	if (bThisCall && !bObjectLast && !ThisObject(pcFunction, pcObject, bArrow, pcObjectClass, bVirtual, sGivenObject, &sObject, &sCallee))
	{
		return false;
	}

	asPieces.Init();
	sReturned.bDestroy = false;
	if (!ArgumentPieces(papcArguments, papsParameters, papcDefaults, pcFunction ? pcFunction->mpcBindings : NULL, bVariadic, psReturn, &sMade, &sReturned, &asPieces, bList))
	{
		asPieces.Kill();
		return false;
	}
	if (bThisCall && bObjectLast && !ThisObject(pcFunction, pcObject, bArrow, pcObjectClass, bVirtual, sGivenObject, &sObject, &sCallee))
	{
		asPieces.Kill();
		return false;
	}
	if (pcFunction && mpcUnit->GetTypeChecker()->IsTypeInfoMember(pcFunction))
	{
		bThisCall = TypeInfoCall(pcFunction, sObject, &asPieces, psValue);
		asPieces.Kill();
		return bThisCall;
	}
	if (bThisCall)
	{
		mpcFunction->Argument(mpcBlock, IRType(IRTK_Pointer), sObject);
	}
	if (!sVTT.IsNone())
	{
		mpcFunction->Argument(mpcBlock, IRType(IRTK_Pointer), sVTT);
	}
	if (psReturn->IsClass())
	{
		mpcFunction->Argument(mpcBlock, IRType(IRTK_Pointer), sMade);
	}
	for (ui = 0; ui < asPieces.NumElements(); ui++)
	{
		mpcFunction->Argument(mpcBlock, mpcFunction->TypeOf(*asPieces.Get(ui)), *asPieces.Get(ui));
	}
	asPieces.Kill();

	//The call, the test of whether it threw (nothing may come between them), then what it returned.
	sResult = mpcFunction->Call(mpcBlock, ReturnIRType(psReturn), sCallee, bVariadic ? (int)uiParameters : -1, bThisCall);
	TestThrown(pcFunction, sCallee);
	CallResult(psReturn, sMade, sResult, psValue);

	//The object the call returned in a temporary has been made now, and not before.
	TemporaryMade(&sReturned);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A member of std::type_info that nothing defines (CCPP65TypeChecker::
// IsTypeInfoMember), worked out here: a type info's address is its type's,
// so ==, != and before compare addresses and hash_code is the address.
// name is the name the type info points to, the type as the program writes
// it (CCPPClassData::AppendTypeInfoName; CppParserTodo.txt question 8).  [type.info]
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::TypeInfoCall(CCPPFunction* pcFunction, SIRReference sObject, CArrayIRReferences* pasArguments, SCPP65IRValue* psValue)
{
	int64			lliName;
	uint32			uiOpcode;
	bool			bCompare;
	SIRReference	sCondition;

	lliName = pcFunction->mlliName;
	bCompare = true;
	uiOpcode = IRO_Eq;
	if (lliName == mpcUnit->GetOperatorName(CT_NotEqualTo, false))
	{
		uiOpcode = IRO_Ne;
	}
	else if (mpcUnit->GetBinder()->IsNamed(lliName, "before"))
	{
		uiOpcode = IRO_ULt;
	}
	else if (lliName != mpcUnit->GetOperatorName(CT_EqualTo, false))
	{
		bCompare = false;
	}
	if (bCompare && (pasArguments->NumElements() == 1))
	{
		sCondition = mpcFunction->Add(mpcBlock, uiOpcode, IRType(IRTK_Pointer), sObject, *pasArguments->Get(0));
		psValue->sValue = ConvertIR(sCondition, IRType(IRTK_I1), IRTypeOf(&mpcTypes->msBool), false);
		psValue->psType = &mpcTypes->msBool;
		return true;
	}
	if (mpcUnit->GetBinder()->IsNamed(lliName, "name") && (pasArguments->NumElements() == 0))
	{
		psValue->sValue = mpcFunction->Load(mpcBlock, IRType(IRTK_Pointer), AddressAt(sObject, CPP65_TYPE_INFO_NAME_OFFSET));
		psValue->psType = pcFunction->mpsReturn;
		return true;
	}
	if (mpcUnit->GetBinder()->IsNamed(lliName, "hash_code") && (pasArguments->NumElements() == 0) && pcFunction->mpsReturn->IsInteger())
	{
		psValue->sValue = ConvertIR(sObject, IRType(IRTK_Pointer), IRTypeOf(pcFunction->mpsReturn), false);
		psValue->psType = pcFunction->mpsReturn;
		return true;
	}
	return Unsupported(__FILE__, __LINE__);
}


//////////////////////////////////////////////////////////////////////////
//
// The arguments of a call worked out (GatherArguments), and their values in
// order in pasPieces, objects passed by value as their pieces.
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::ArgumentPieces(CArraySyntax* papcArguments, CArrayCPP65Types* papsParameters, CArraySyntax* papcDefaults, CCPPTemplateArguments* pcDefaultBindings, bool bVariadic, SCPP65Type* psReturn, SIRReference* psMade,
									  SCPP65IRMade* psReturned, CArrayIRReferences* pasPieces, bool bList)
{
	CArrayTemplate<SCPP65IRValue>	asArguments;
	CArrayIRReferences				asLoaded;		//The pieces of the objects passed by value...
	CArrayTemplate<int32>			aiLoaded;		//...and per argument where its pieces start, -1 for none.
	size							uiArguments;
	size							uiParameters;
	size							ui;
	int32							iLoaded;
	bool							bResult;

	uiArguments = papcArguments->NumElements();
	uiParameters = papsParameters ? papsParameters->NumElements() : 0;
	asArguments.Init();
	asArguments.GrowToAtLeastNumElements(uiArguments > uiParameters ? uiArguments : uiParameters, true, 0);
	asLoaded.Init();
	aiLoaded.Init();
	aiLoaded.GrowToAtLeastNumElements(asArguments.NumElements(), true, 0xFF);
	bResult = GatherArguments(papcArguments, papsParameters, papcDefaults, pcDefaultBindings, bVariadic, psReturn, psMade, psReturned, &asArguments, &asLoaded, &aiLoaded, bList);
	for (ui = 0; bResult && (ui < asArguments.NumElements()); ui++)
	{
		iLoaded = *aiLoaded.Get(ui);
		if (iLoaded < 0)
		{
			pasPieces->Add(&asArguments.Get(ui)->sValue);
		}
		else
		{
			pasPieces->InsertBlockAt(asLoaded.Get(iLoaded), PieceCount(asArguments.Get(ui)->psType->iBytes), pasPieces->NumElements());
		}
	}
	aiLoaded.Kill();
	asLoaded.Kill();
	asArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A call's value: an object is where it was made (sMade), a reference its
// address, and anything else is sResult, as the IR return type, narrowed to
// the C++ type.
//
//////////////////////////////////////////////////////////////////////////
void CCPP65IRFrontEnd::CallResult(SCPP65Type* psReturn, SIRReference sMade, SIRReference sResult, SCPP65IRValue* psValue)
{
	psValue->psType = psReturn;
	if (psReturn->IsClass())
	{
		psValue->sValue = sMade;
	}
	else if (psReturn->IsReference())
	{
		psValue->sValue = sResult;
	}
	else
	{
		psValue->sValue = psReturn->IsVoid() ? IRNone() : ConvertIR(sResult, ReturnIRType(psReturn), IRTypeOf(psReturn), false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Call's arguments, last first (first first where bList): each converted to its parameter's type
// (missing ones are the defaults; a variadic function's extra ones are
// promoted), an object passed by value loaded as its pieces into pasLoaded
// (paiLoaded: per argument where its pieces start, -1 for none), and the
// temporary an object returned is made in (*psMade, unless it is given;
// psReturned for the caller to register once the call has returned).
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::GatherArguments(CArraySyntax* papcArguments, CArrayCPP65Types* papsParameters, CArraySyntax* papcDefaults, CCPPTemplateArguments* pcDefaultBindings, bool bVariadic, SCPP65Type* psReturn,
									   SIRReference* psMade, SCPP65IRMade* psReturned, CArrayTemplate<SCPP65IRValue>* pasArguments, CArrayIRReferences* pasLoaded, CArrayTemplate<int32>* paiLoaded, bool bList)
{
	size			uiArguments;
	size			uiParameters;
	size			uiGiven;
	SCPP65IRPlace	sPlace;
	bool			bResult;

	uiArguments = papcArguments->NumElements();
	uiParameters = papsParameters ? papsParameters->NumElements() : 0;
	if (!bList && !VariadicArguments(papcArguments, uiParameters, pasArguments, bList))
	{
		return false;
	}
	//The parameters given none take their default arguments, the last first, written where the function is declared: a
	//template's instance's with its template arguments.  [dcl.fct.default] 5
	uiGiven = (uiArguments < uiParameters) ? uiArguments : uiParameters;
	mpcUnit->GetContext()->EnterBindings(pcDefaultBindings ? pcDefaultBindings : mpcUnit->GetContext()->GetBindings());
	bResult = ParameterArguments(papcDefaults, papsParameters, uiParameters, uiGiven, bVariadic, pasArguments, pasLoaded, paiLoaded, false);
	mpcUnit->GetContext()->LeaveBindings();
	if (!bResult || !ParameterArguments(papcArguments, papsParameters, uiGiven, 0, bVariadic, pasArguments, pasLoaded, paiLoaded, bList) ||
		(bList && !VariadicArguments(papcArguments, uiParameters, pasArguments, bList)))
	{
		return false;
	}

	//An object returned is made at the address passed first on the stack (a temporary's, or msElide's).
	//It is registered when the call has returned (the caller's TemporaryMade of psReturned).
	psReturned->bDestroy = false;
	if (psReturn->IsClass() && psMade->IsNone())
	{
		if (!Temporary(psReturn, &sPlace, psReturned))
		{
			return false;
		}
		*psMade = sPlace.sAddress;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// GatherArguments for the arguments after the last parameter, a variadic
// function's, promoted.  [expr.call] 7
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::VariadicArguments(CArraySyntax* papcArguments, size uiParameters, CArrayTemplate<SCPP65IRValue>* pasArguments, bool bList)
{
	size			uiArguments;
	size			uiDone;
	size			ui;
	SCPP65Type*		psParameter;
	SCPP65IRValue	sArgument;

	uiArguments = papcArguments->NumElements();
	for (uiDone = uiParameters; uiDone < uiArguments; uiDone++)
	{
		ui = bList ? uiDone : uiArguments - 1 - (uiDone - uiParameters);
		if (!Operand(papcArguments->GetPtr(ui), &sArgument))
		{
			return false;
		}
		psParameter = mpcUnit->GetTypeChecker()->VariadicArgumentType(sArgument.psType);
		if (!psParameter)
		{
			return Unsupported(__FILE__, __LINE__);
		}
		if (!Convert(&sArgument, psParameter))
		{
			return false;
		}
		*pasArguments->Get(ui) = sArgument;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// GatherArguments for the parameters from uiFrom down to the one after
// uiTo, each its parameter's argument in papcArguments (the call's, or the
// function's default arguments); up from that one where bList.
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::ParameterArguments(CArraySyntax* papcArguments, CArrayCPP65Types* papsParameters, size uiFrom, size uiTo, bool bVariadic, CArrayTemplate<SCPP65IRValue>* pasArguments,
										  CArrayIRReferences* pasLoaded, CArrayTemplate<int32>* paiLoaded, bool bList)
{
	size			uiParameters;
	size			uiDone;
	size			ui;
	CCPPSyntax*		pcArgument;
	SCPP65Type*		psParameter;
	SCPP65IRValue	sArgument;
	SCPP65IRPlace	sPlace;
	SCPP65IRPlace	sCopy;
	SCPP65IRMade	sTemporary;
	SIRType			sPiece;
	SIRReference	sLoaded;
	int				iOffset;
	int				iPiece;

	uiParameters = papsParameters ? papsParameters->NumElements() : 0;
	for (uiDone = uiTo; uiDone < uiFrom; uiDone++)
	{
		ui = bList ? uiDone + 1 : uiFrom - (uiDone - uiTo);
		pcArgument = papcArguments ? papcArguments->GetPtr(ui - 1) : NULL;
		psParameter = papsParameters->GetPtr(ui - 1);
		if (pcArgument && psParameter->IsClass() && (!bVariadic || (ui < uiParameters)) && mpcUnit->GetClasses()->CompleteClass(psParameter->pcClass, NULL) && IsPassedByAddress(psParameter))
		{
			//A copy made here (and destroyed at the end of the full expression) is passed by its address.  Not a variadic
			//function's last named parameter, whose address va_start takes for the arguments after it.
			if (!Temporary(psParameter, &sCopy, &sTemporary) || !Construct(&sCopy, NULL, pcArgument))
			{
				return false;
			}
			TemporaryMade(&sTemporary);
			sArgument.sValue = sCopy.sAddress;
			sArgument.psType = mpcTypes->Pointer(psParameter);
			*pasArguments->Get(ui - 1) = sArgument;
			continue;
		}
		if (!pcArgument || psParameter->IsArray() || (!IsSupportedType(psParameter) && !psParameter->IsClass()) ||
			(psParameter->IsClass() && (bVariadic || !mpcUnit->GetClasses()->CompleteClass(psParameter->pcClass, NULL) || !psParameter->pcClass->IsTriviallyCopyable())))
		{
			return Unsupported(__FILE__, __LINE__);
		}
		if (psParameter->IsClass())
		{
			//An object passed by value is copied a piece at a time (only objects whose copy is their bytes).  One made
			//for the call (not an object lvalue of the parameter's class: a call's, Class(...)'s, or one a converting
			//constructor or conversion function makes) is the parameter, which the called function destroys, so it's
			//made in a temporary the caller doesn't destroy.  So is one a constructor template's instance copies, or
			//moves a part of.
			if (!mpcUnit->GetTypeChecker()->IsObjectLvalue(pcArgument) || !IsObjectOf(pcArgument, psParameter->pcClass) || mpcUnit->GetBinder()->CopiesByConstructor(psParameter->pcClass, pcArgument) ||
				!mpcUnit->GetBinder()->CopiesAsBytes(psParameter->pcClass, mpcUnit->GetTypeChecker()->IsRvalue(pcArgument)))
			{
				if (!Temporary(psParameter, &sCopy, NULL) || !Construct(&sCopy, NULL, pcArgument))
				{
					return false;
				}
				sArgument.sValue = sCopy.sAddress;
				sArgument.psType = psParameter;
			}
			else if (!Value(pcArgument, &sArgument))
			{
				return false;
			}
			sPlace.sAddress = sArgument.sValue;
			sPlace.psType = sArgument.psType->WithoutReference();
			if (!sPlace.psType->IsClass() || !mpcUnit->GetClasses()->IsDerived(sPlace.psType->pcClass, psParameter->pcClass, NULL) || !ReferenceAddress(&sPlace, mpcTypes->Pointer(psParameter), &sArgument.sValue))
			{
				return Unsupported(__FILE__, __LINE__);
			}
			sArgument.psType = psParameter;

			//It is copied as it is worked out (the generator constructs it on the stack then), through a temporary for a
			//class with vtables so the copy has its own class's.
			if (psParameter->pcClass->HasVtable())
			{
				if (!Temporary(psParameter, &sCopy, NULL) || !CopyBytes(&sCopy, &sArgument))
				{
					return false;
				}
				sArgument.sValue = sCopy.sAddress;
			}
			*paiLoaded->Get(ui - 1) = (int32)pasLoaded->NumElements();
			for (iOffset = 0; iOffset < psParameter->iBytes; iOffset += iPiece)
			{
				iPiece = PieceBytes(psParameter->iBytes - iOffset);
				sPiece = IRIntegerType(iPiece);
				sLoaded = LoadPiece(sPiece, AddressAt(sArgument.sValue, iOffset));
				pasLoaded->Add(&sLoaded);
			}
		}
		else if (psParameter->IsReference())
		{
			pcArgument = mpcUnit->GetBinder()->BoundInitialiser(psParameter, pcArgument);
			if (mpcUnit->GetBinder()->BindsToTemporary(psParameter, pcArgument))
			{
				if (!ValueTemporary(pcArgument, psParameter->psBase, &sPlace) || !ReferenceAddress(&sPlace, psParameter, &sArgument.sValue))
				{
					return false;
				}
			}
			else if (!ReferredPlace(pcArgument, psParameter, &sPlace) || !ReferenceAddress(&sPlace, psParameter, &sArgument.sValue))
			{
				return false;
			}
			sArgument.psType = psParameter;
		}
		else if (!ValueFor(pcArgument, psParameter, &sArgument) || !ConvertImplicit(&sArgument, psParameter, pcArgument))
		{
			return false;
		}
		*pasArguments->Get(ui - 1) = sArgument;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// object = value, object.operator=(value), pointer->operator=(value) or
// operator=(value) (this's) by the operator= the compiler declares for C, the
// object's class or a base of it (CPPBC_ImplicitAssignment): the object's C part assigned the value as
// object = value assigns an object of C (Assignment), the value worked out
// first as there.  It gives that part.  [class.copy] 18
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::ImplicitAssignment(CCPPBoundCall* pcBound, SCPP65IRValue* psValue)
{
	CCPPClass*		pcClass;
	CCPPClass*		pcObjectClass;
	CCPPSyntax*		pcRight;
	SCPP65IRPlace	sPlace;
	SCPP65IRValue	sRight;
	SIRReference	sObject;
	SIRReference	sCallee;
	bool			bBytes;
	bool			bMove;

	pcClass = pcBound->mpcQualifier;
	pcRight = pcBound->GetAssigned();
	pcObjectClass = pcBound->mpcObject ? pcBound->mpcClass : mpcUnit->GetClosures()->ThisClass();
	if (!pcObjectClass || !AssignedObject(pcRight, pcClass->mpsType, &sRight, &bMove))
	{
		return pcObjectClass ? false : Unsupported(__FILE__, __LINE__);
	}
	if (!ThisObject(NULL, pcBound->mpcObject, pcBound->mbArrow, pcObjectClass, false, IRNone(), &sObject, &sCallee))
	{
		return false;
	}
	sPlace.sAddress = BaseAddress(sObject, pcObjectClass, pcClass, false);
	sPlace.psType = pcClass->mpsType;
	bBytes = mpcUnit->GetBinder()->AssignsAsBytes(pcClass, bMove);
	if (!(bBytes ? CopyBytes(&sPlace, &sRight) : AssignMembers(&sPlace, &sRight, bMove)))
	{
		return false;
	}
	psValue->sValue = sPlace.sAddress;
	psValue->psType = sPlace.psType;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An explicit destructor call, p->~X(), o.~X() or ~X() (this's): the class's
// destructor runs on the object (through its vtable unless the call is
// qualified or on a named object), or nothing happens if it has none.
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::DestructorCall(CArraySyntax* papcArguments, CCPPClass* pcClass, CCPPSyntax* pcObject, bool bArrow, bool bVirtual, SCPP65IRValue* psValue)
{
	SIRReference	sObject;

	if (!pcClass || (papcArguments->NumElements() != 0))
	{
		return Unsupported(__FILE__, __LINE__);
	}
	psValue->psType = &mpcTypes->msVoid;
	psValue->sValue = IRNone();
	if (!pcClass->mpcDestructor)
	{
		return true;
	}

	if (pcObject)
	{
		if (!ObjectAddress(pcObject, bArrow, &sObject))
		{
			return false;
		}
	}
	else
	{
		if (msThis.IsNone())
		{
			return Unsupported(__FILE__, __LINE__);
		}
		sObject = msThis;
	}
	return CallObject(pcClass->mpcDestructor, sObject, pcClass, NULL, bVirtual);
}


//////////////////////////////////////////////////////////////////////////
//
// object op argument (pcArgument NULL for none): a call of the object's
// member operator.
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::OperatorCall(CCPPSyntax* pcObject, ECppTokens eOperator, CCPPSyntax* pcArgument, SCPP65IRValue* psValue)
{
	CCPPBoundCall	cBound;

	if (!mpcUnit->GetBinder()->BindOwnOperator(eOperator, pcObject, pcArgument, pcObject, &cBound, false))
	{
		return Unsupported(__FILE__, __LINE__);
	}
	return BoundOperatorCall(&cBound, eOperator, psValue);
}


//////////////////////////////////////////////////////////////////////////
//
// A bound operator's call: of the object's own operator function, on the object, or
// of one that is no class's, with the operands for arguments.
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::BoundOperatorCall(CCPPBoundCall* pcBound, ECppTokens eOperator, SCPP65IRValue* psValue)
{
	CArraySyntax	apcArguments;
	bool			bResult;

	if (pcBound->meHow == CPPBC_ImplicitAssignment)
	{
		return ImplicitAssignment(pcBound, psValue);
	}
	apcArguments.Init();
	if (pcBound->meHow == CPPBC_Function)
	{
		apcArguments.Add(pcBound->mpcLeft);
		if (pcBound->mpcRight)
		{
			apcArguments.Add(pcBound->mpcRight);
		}
		bResult = Call(pcBound->mpcFunction, FunctionSymbol(pcBound->mpcFunction), NULL, &apcArguments, psValue);
		apcArguments.Kill();
		return bResult;
	}
	if (pcBound->mpcFunction->mbStatic)
	{
		apcArguments.Kill();
		return Unsupported(__FILE__, __LINE__);
	}
	if (pcBound->mpcRight)
	{
		apcArguments.Add(pcBound->mpcRight);
	}

	//a = b and a op= b work out b first, other operators their left first, as the built in ones do.  [over.match.oper] 2
	bResult = Call(pcBound->mpcFunction, FunctionSymbol(pcBound->mpcFunction), NULL, &apcArguments, psValue, pcBound->mpcObject, false, pcBound->mpcClass, CallsThroughVtable(pcBound),
				   IRNone(), IsCPPAssignment(eOperator));
	apcArguments.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Calls a member function of the object at sObject (of psObjectClass, which
// is moved on to the function's class if that is a base).
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::CallObject(CCPPFunction* pcFunction, SIRReference sObject, CCPPClass* pcObjectClass, CArraySyntax* papcArguments, bool bVirtual)
{
	SIRReference	sSymbol;
	SCPP65IRValue	sValue;
	int				iIndex;

	sSymbol = FunctionSymbol(pcFunction);
	if (mpcBaseObject && (pcFunction->mpcClass == mpcBaseObject) && ((pcFunction->meKind == CPPFK_Constructor) || (pcFunction->meKind == CPPFK_Destructor)))
	{
		//A base subobject's: its base version, which leaves the virtual bases to the complete object's, given its VTT
		//entries in the object's (or for a delegated constructor's base version, the same).  A part of an object copied
		//outside its class's constructors (CopyParts) was given them: its class isn't the one being written.
		mpcBaseObject = NULL;
		if (pcFunction->mpcClass->HasVirtualBases() && !msBaseObjectVTT.IsNone())
		{
			sSymbol = FunctionSymbol(pcFunction, true);
			msVTTArgument = msBaseObjectVTT;
		}
		else if (pcFunction->mpcClass->HasVirtualBases())
		{
			iIndex = (pcFunction->mpcClass == mpcCPPFunction->mpcClass) ? 0 : mpcUnit->GetClassData()->VTTIndex(mpcCPPFunction->mpcClass, pcFunction->mpcClass);
			if (iIndex < 0)
			{
				return Unsupported(__FILE__, __LINE__);
			}
			sSymbol = FunctionSymbol(pcFunction, true);
			msVTTArgument = AddressAt(VTTOf(mpcCPPFunction->mpcClass), CPP65_VTABLE_ENTRY_BYTES * iIndex);
		}
	}
	return Call(pcFunction, sSymbol, NULL, papcArguments ? papcArguments : &mapcNone, &sValue, NULL, false, pcObjectClass, bVirtual, sObject);
}


//////////////////////////////////////////////////////////////////////////
//
// __builtin_memcpy(Dest, Source, Count) is a call of Libc65's memcpy, its
// count a size_t (16 bits on the W65C816, as memcpy's is).
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::BuiltinMemcpy(CCPPSyntaxCallExpression* pcCall, CArraySyntax* papcArguments, SCPP65IRValue* psValue)
{
	SCPP65Type*		apsParameter[3];

	apsParameter[0] = mpcTypes->Pointer(&mpcTypes->msVoid);
	apsParameter[1] = apsParameter[0];
	apsParameter[2] = mpcTypes->Size();
	mcModule.SetRegisterCall(mcModule.AddSymbol("_memcpy"));
	return CallWithArguments(papcArguments, apsParameter, 3, "_memcpy", apsParameter[0], psValue);
}


//////////////////////////////////////////////////////////////////////////
//
// The call's iCount arguments converted to apsParameters' types, passed to
// the function szSymbol, whose result is of psResult's type.
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::CallWithArguments(CArraySyntax* papcArguments, SCPP65Type** apsParameters, int iCount, const char* szSymbol, SCPP65Type* psResult, SCPP65IRValue* psValue)
{
	SCPP65IRValue	asArgument[IR65_MAX_BUILTIN_ARGUMENTS];
	int				i;

	for (i = 0; i < iCount; i++)
	{
		if (!Value(papcArguments->GetPtr(i), &asArgument[i]) || !Convert(&asArgument[i], apsParameters[i]))
		{
			return false;
		}
	}
	for (i = 0; i < iCount; i++)
	{
		mpcFunction->Argument(mpcBlock, IRTypeOf(apsParameters[i]), asArgument[i].sValue);
	}
	psValue->sValue = mpcFunction->Call(mpcBlock, IRTypeOf(psResult), mcModule.Symbol(szSymbol));
	psValue->psType = psResult;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// __builtin_bcd_add(Dest, Source, Words, Carry) and __builtin_bcd_subtract
// (Words packed BCD words of Source added to or subtracted from Dest's,
// returning the carry or borrow; the W65C816's decimal mode) are calls of
// the runtime routines R816_BcdAdd and R816_BcdSubtract.
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::BuiltinBCD(CCPPSyntaxCallExpression* pcCall, CArraySyntax* papcArguments, bool bSubtract, SCPP65IRValue* psValue)
{
	SCPP65Type*		apsParameter[4];
	char*			szLabel;

	apsParameter[0] = mpcTypes->Pointer(&mpcTypes->msVoid);
	apsParameter[1] = apsParameter[0];
	apsParameter[2] = &mpcTypes->msUnsignedInt;
	apsParameter[3] = &mpcTypes->msUnsignedInt;
	szLabel = (char*)(bSubtract ? "R816_BcdSubtract" : "R816_BcdAdd");
	maszRuntime.AddIfUnique(szLabel);
	return CallWithArguments(papcArguments, apsParameter, 4, szLabel, &mpcTypes->msUnsignedInt, psValue);
}


//////////////////////////////////////////////////////////////////////////
//
// Calls a runtime routine (_ and its name) with one argument; the generator
// adds it to the unit if the function is written.  A weak call (bWeak) is
// of a routine the program needn't have: the unit doesn't ask for it, and
// its address is 0 where nothing else in the program does (FinishUnit).
//
//////////////////////////////////////////////////////////////////////////
SIRReference CCPP65IRFrontEnd::CallRuntime(const char* szName, SIRType sResult, SIRType sArgument, SIRReference sValue, bool bWeak)
{
	CChars			szLabel;
	SIRReference	sSymbol;

	szLabel.Init("_");
	szLabel.Append(szName);
	(bWeak ? &maszWeakRuntime : &maszRuntime)->AddIfUnique(szLabel);
	sSymbol = mcModule.Symbol(szLabel.Text());
	szLabel.Kill();
	mpcFunction->Argument(mpcBlock, sArgument, sValue);
	return mpcFunction->Call(mpcBlock, sResult, sSymbol);
}
