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
#include "CPPClassData.h"
#include "CPPSyntaxEnums.h"
#include "CPPTypeWriter.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcData = pcUnit->GetData();
	mpcMangler = pcUnit->GetMangler();
	mpcTarget = pcUnit->GetTarget();
	mpiLabels = pcUnit->GetLabelCounter();
	mapcWaiting.Init();
	mszThunks.Init();
	mbPureVirtual = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::Kill(void)
{
	mszThunks.Kill();
	mapcWaiting.Kill();
	mpiLabels = NULL;
	mpcTarget = NULL;
	mpcMangler = NULL;
	mpcData = NULL;
	mpcUnit = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The thunks written (AsmRoutine, AppendThunkLabel), which the unit writes
// after its functions' code.
//
//////////////////////////////////////////////////////////////////////////
CChars* CCPPClassData::GetThunks(void) { return &mszThunks; }


//////////////////////////////////////////////////////////////////////////
//
// True if a vtable written has a pure virtual function, so the unit has the
// R_Pure routine it calls (CCPPUnit::AppendRuntime).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPClassData::HasPureVirtual(void) const { return mbPureVirtual; }


//////////////////////////////////////////////////////////////////////////
//
// _Class__2: the addresses of the virtual functions, written the first time an
// object of the class is made.  Its functions are generated.  Pure virtual
// functions are R_Pure, which stops.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::EnsureVtable(CCPPClass* pcClass)
{
	CArrayCPPVtableEntries	asEntries;
	CChars					szLabel;

	if (pcClass->mcVtable.mbWritten)
	{
		return;
	}
	pcClass->mcVtable.mbWritten = true;

	//Each unit that makes one of a class's objects writes its vtable in a COMDAT section
	//(the linker keeps one); a class that is the unit's own has its own.
	szLabel.Init();
	mpcMangler->AppendVtableLabel(&szLabel, pcClass);
	if (!mpcUnit->Emit(&szLabel))
	{
		szLabel.Kill();
		return;
	}
	AppendDataSection(&szLabel, !pcClass->IsUnitClass());
	AppendAlign();

	asEntries.Init();
	pcClass->mcVtable.GetEntries(&asEntries);
	AppendVtableParts(pcClass, &szLabel, &asEntries);
	asEntries.Kill();
	szLabel.Kill();

	EnsureTypeInfo(pcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// The section of a vtable, a VTT, a type info or its name, to be followed
// by its label and words.  One every unit may write (bShared) is global,
// and comdat so the linker keeps one; one that is the unit's own is neither.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendDataSection(CChars* pszLabel, bool bShared)
{
	CCPPUnitData::AppendSection(mpcData->GetClassText(), "rodata", pszLabel, bShared ? ", comdat" : NULL);
	if (bShared)
	{
		CCPPUnitData::AppendGlobal(mpcData->GetClassText(), pszLabel);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A vtable's words (CCPPVtable::GetEntries), with the label after the first
// part's header.  The headers have pcClass's type info.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendVtableParts(CCPPClass* pcClass, CChars* pszLabel, CArrayCPPVtableEntries* pasEntries)
{
	SCPPVtableEntry*	psEntry;
	size				i;
	bool				bLabelled;

	bLabelled = false;
	for (i = 0; i < pasEntries->NumElements(); i++)
	{
		psEntry = pasEntries->Get(i);
		if (psEntry->eKind == CPPVE_Offset)
		{
			AppendLong(psEntry->iAdjust);
			continue;
		}
		if (psEntry->eKind == CPPVE_Header)
		{
			AppendVtableHeader(pcClass, psEntry->iVtablePointer);
		}
		else
		{
			AppendVtableEntry(psEntry->pcFunction, psEntry->iAdjust);
		}
		if (!bLabelled)
		{
			AppendLabel(pszLabel);
			bLabelled = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// _Class__4, the VTT of a class with virtual bases (CPP65_VTT_LABEL): the
// class's vtable, then the entries of each base its constructors and
// destructor make with a base version, the non-virtual bases' then the
// virtual bases' (VTTIndex).  A base subobject's entries are its
// construction vtable then its own non-virtual bases' (VTTEntries), which is
// what the base version is passed.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::EnsureVTT(CCPPClass* pcClass)
{
	CChars				szLabel;
	CChars				szWords;
	SCPPBase*			psBase;
	SCPPVirtualBase*	psVirtual;
	size				i;

	szLabel.Init();
	mpcMangler->AppendVTTLabel(&szLabel, pcClass);
	if (!mpcUnit->Emit(&szLabel))
	{
		szLabel.Kill();
		return;
	}
	EnsureVtable(pcClass);

	//The construction vtables are written first, each in its own section.
	szWords.Init();
	szWords.Append("\t\t.long ");
	mpcMangler->AppendVtableLabel(&szWords, pcClass);
	szWords.AppendNewLine();
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		psBase = pcClass->macBases.Get(i);
		if (!psBase->bVirtual && psBase->pcClass->HasVirtualBases())
		{
			AppendVTTEntries(pcClass, psBase->pcClass, psBase->iOffset, &szWords);
		}
	}
	for (i = 0; i < pcClass->macVirtualBases.NumElements(); i++)
	{
		psVirtual = pcClass->macVirtualBases.Get(i);
		if (psVirtual->pcClass->HasVirtualBases())
		{
			AppendVTTEntries(pcClass, psVirtual->pcClass, psVirtual->iOffset, &szWords);
		}
	}

	AppendDataSection(&szLabel, !pcClass->IsUnitClass());
	AppendAlign();
	AppendLabel(&szLabel);
	mpcData->GetClassText()->Append(szWords);
	szWords.Kill();
	szLabel.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The VTT entries (in pszWords) of the pcClass subobject at iOffset in a
// pcComplete: its construction vtable, which is written, then its non-
// virtual bases' entries.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendVTTEntries(CCPPClass* pcComplete, CCPPClass* pcClass, int iOffset, CChars* pszWords)
{
	CCPPVtable				cVtable;
	CArrayCPPVtableEntries	asEntries;
	CChars					szLabel;
	SCPPBase*				psBase;
	size					i;

	szLabel.Init();
	mpcMangler->AppendConstructionVtableLabel(&szLabel, pcComplete, pcClass, iOffset);
	pszWords->Append("\t\t.long ");
	pszWords->Append(szLabel);
	pszWords->AppendNewLine();
	if (mpcUnit->Emit(&szLabel))
	{
		AppendDataSection(&szLabel, !pcComplete->IsUnitClass());
		AppendAlign();
		cVtable.Init();
		cVtable.LayoutConstruction(pcClass, pcComplete, iOffset);
		asEntries.Init();
		cVtable.GetEntries(&asEntries);
		AppendVtableParts(pcClass, &szLabel, &asEntries);
		asEntries.Kill();
		cVtable.Kill();
		EnsureTypeInfo(pcClass);
	}
	szLabel.Kill();

	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		psBase = pcClass->macBases.Get(i);
		if (!psBase->bVirtual && psBase->pcClass->HasVirtualBases())
		{
			AppendVTTEntries(pcComplete, psBase->pcClass, iOffset + psBase->iOffset, pszWords);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many words of VTT a base version of a constructor or destructor of
// pcClass is given: its construction vtable, then its non-virtual bases'.
//
//////////////////////////////////////////////////////////////////////////
size CCPPClassData::VTTEntries(CCPPClass* pcClass)
{
	SCPPBase*	psBase;
	size		i;
	size		uiEntries;

	uiEntries = 1;
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		psBase = pcClass->macBases.Get(i);
		if (!psBase->bVirtual && psBase->pcClass->HasVirtualBases())
		{
			uiEntries += VTTEntries(psBase->pcClass);
		}
	}
	return uiEntries;
}


//////////////////////////////////////////////////////////////////////////
//
// Where in pcClass's VTT (in words) the entries for its base pcBase are, a
// direct non-virtual base or a virtual base that has virtual bases of its
// own; -1 if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
int CCPPClassData::VTTIndex(CCPPClass* pcClass, CCPPClass* pcBase)
{
	SCPPBase*			psBase;
	SCPPVirtualBase*	psVirtual;
	size				i;
	size				uiIndex;

	uiIndex = 1;
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		psBase = pcClass->macBases.Get(i);
		if (!psBase->bVirtual && psBase->pcClass->HasVirtualBases())
		{
			if (psBase->pcClass == pcBase)
			{
				return (int)uiIndex;
			}
			uiIndex += VTTEntries(psBase->pcClass);
		}
	}
	for (i = 0; i < pcClass->macVirtualBases.NumElements(); i++)
	{
		psVirtual = pcClass->macVirtualBases.Get(i);
		if (psVirtual->pcClass->HasVirtualBases())
		{
			if (psVirtual->pcClass == pcBase)
			{
				return (int)uiIndex;
			}
			uiIndex += VTTEntries(psVirtual->pcClass);
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The lines a vtable and a type info are made of: what follows is aligned
// as an entry is.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendAlign(void)
{
	mpcData->GetClassText()->Append("\t\t.align ")->Append(CPP65_VTABLE_ENTRY_BYTES);
	mpcData->GetClassText()->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// A label.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendLabel(CChars* pszLabel)
{
	mpcData->GetClassText()->Append(pszLabel)->Append(":");
	mpcData->GetClassText()->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// A number.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendLong(int iValue)
{
	mpcData->GetClassText()->Append("\t\t.long ")->Append(iValue);
	mpcData->GetClassText()->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// A label, as a pointer.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendLong(CChars* pszLabel)
{
	mpcData->GetClassText()->Append("\t\t.long ")->Append(pszLabel);
	mpcData->GetClassText()->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// A class's type info, as a pointer.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendLongTypeInfo(CCPPClass* pcClass)
{
	mpcData->GetClassText()->Append("\t\t.long ");
	mpcMangler->AppendTypeInfoLabel(mpcData->GetClassText(), pcClass);
	mpcData->GetClassText()->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// The two words before each part of a vtable, for dynamic_cast: how far the
// object's start is from the vtable pointer using that part (iVtablePointer is
// where that pointer is in the object), then the class's type info (a
// construction vtable's is its subobject's class's, which typeid and
// dynamic_cast give while it is made).
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendVtableHeader(CCPPClass* pcClass, int iVtablePointer)
{
	AppendLong(-iVtablePointer);
	AppendLongTypeInfo(pcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// _Class__3: the class's type info, for typeid and dynamic_cast: its name and
// kind (CPP65_TYPE_INFO_NAME_OFFSET; the kind's word has the class's size
// from CPP65_TYPE_INFO_SIZE_SHIFT up, which ::delete of an object with a
// virtual destructor reads), then every subobject of an object of the
// class, the object itself first: the subobject class's type info, its
// offset in the object and its flags (CPP65_TYPE_INFO_PUBLIC,
// CPP65_TYPE_INFO_VIRTUAL, which virtual base it is or is in, and in the
// class's own entry where its vtable pointer is).  A zero ends it.  Each unit that needs it writes
// it in a COMDAT section (the linker keeps one) so its address identifies the
// class, or in a section of its own, its label local, when the class is the
// unit's own (CCPPClass::IsUnitClass).  The type infos of the bases are
// written too.
//
// A class that isn't laid out yet, as T* and int T::* may name one, has no
// size or bases to write: its type info waits for the unit's end
// (WriteWaitingTypeInfos).
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::EnsureTypeInfo(CCPPClass* pcClass)
{
	if (pcClass->mbTypeInfo)
	{
		return;
	}
	if (!pcClass->IsComplete())
	{
		if (mapcWaiting.Find(pcClass) == ARRAY_ELEMENT_NOT_FOUND)
		{
			mapcWaiting.Add(pcClass);
		}
		return;
	}
	WriteTypeInfo(pcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// The type infos that waited (EnsureTypeInfo) and weren't written since.
// One of a class the unit never laid out has the class's name but neither
// its size nor its bases: it is weak, so that the program has another
// unit's, which laid the class out, if there is one.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::WriteWaitingTypeInfos(void)
{
	size		i;
	CCPPClass*	pcClass;

	for (i = 0; i < mapcWaiting.NumElements(); i++)
	{
		pcClass = mapcWaiting.GetPtr(i);
		if (!pcClass->mbTypeInfo)
		{
			WriteTypeInfo(pcClass);
		}
	}
	mapcWaiting.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// EnsureTypeInfo's text, for a class whose type info isn't written.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::WriteTypeInfo(CCPPClass* pcClass)
{
	CChars		szLabel;
	CChars		szName;
	CCPPClass*	pcVirtual;
	size		i;
	uint32		uiVtable;
	uint32		uiBytes;
	bool		bWeak;

	pcClass->mbTypeInfo = true;

	szLabel.Init();
	mpcMangler->AppendTypeInfoLabel(&szLabel, pcClass);
	if (!mpcUnit->Emit(&szLabel))
	{
		szLabel.Kill();
		return;
	}
	szName.Init();
	AppendTypeInfoName(&szLabel, pcClass->mpsType, !pcClass->IsUnitClass(), &szName);
	bWeak = !pcClass->IsComplete() && !pcClass->IsUnitClass();
	AppendDataSection(&szLabel, !pcClass->IsUnitClass() && !bWeak);
	if (bWeak)
	{
		mpcData->GetClassText()->Append("\t\t.weak ")->Append(&szLabel)->AppendNewLine();
	}
	szLabel.Kill();
	AppendAlign();
	mpcMangler->AppendTypeInfoLabel(mpcData->GetClassText(), pcClass);
	mpcData->GetClassText()->Append(':');
	mpcData->GetClassText()->AppendNewLine();
	uiBytes = (uint32)pcClass->mpsType->iBytes;
	if (uiBytes >= ((uint32)1 << (32 - CPP65_TYPE_INFO_SIZE_SHIFT)))
	{
		uiBytes = 0;
	}
	AppendTypeInfoHeader(&szName, CPP65TIK_Class | (uiBytes << CPP65_TYPE_INFO_SIZE_SHIFT));
	uiVtable = 0;
	if (pcClass->HasVtable() || (pcClass->macVirtualBases.NumElements() > 0))
	{
		uiVtable = ((uint32)pcClass->GetVtablePointerOffset() + 1) << CPP65_TYPE_INFO_VTABLE_SHIFT;
	}
	AppendTypeInfoBases(pcClass, 0, CPP65_TYPE_INFO_PUBLIC, uiVtable);
	for (i = 0; i < pcClass->macVirtualBases.NumElements(); i++)
	{
		pcVirtual = pcClass->macVirtualBases.Get(i)->pcClass;
		AppendTypeInfoBases(pcVirtual, pcClass->macVirtualBases.Get(i)->iOffset, CPP65_TYPE_INFO_VIRTUAL | (mpcUnit->GetClasses()->IsPublicBase(pcClass, pcVirtual) ? CPP65_TYPE_INFO_PUBLIC : 0),
							((uint32)pcClass->GetVirtualBaseIndex(pcVirtual) + 1) << CPP65_TYPE_INFO_IN_VIRTUAL_SHIFT);
	}
	mpcData->GetClassText()->Append("\t\t.long 0");
	mpcData->GetClassText()->AppendNewLine();
	szName.Kill();

	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		EnsureTypeInfo(pcClass->macBases.Get(i)->pcClass);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The type info entries for the class's subobject at iOffset and its non-
// virtual bases' (a virtual base's are the complete object's, once), with
// its flags (uiFlags): whether only public bases lead to it, and whether it
// is a virtual base.  uiHigh is the flags word's bits from 8 up: which
// virtual base the subobject is or is in, which its bases have too, and for
// the class's own entry where its vtable pointer is, which they don't.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendTypeInfoBases(CCPPClass* pcClass, int iOffset, uint32 uiFlags, uint32 uiHigh)
{
	SCPPBase*	psBase;
	size		i;

	AppendLongTypeInfo(pcClass);
	AppendLong(iOffset);
	AppendLong((int)(uiFlags | uiHigh));
	for (i = 0; i < pcClass->macBases.NumElements(); i++)
	{
		psBase = pcClass->macBases.Get(i);
		if (!psBase->bVirtual)
		{
			AppendTypeInfoBases(psBase->pcClass, iOffset + psBase->iOffset, (psBase->eAccess == CPPA_Public) ? (uiFlags & CPP65_TYPE_INFO_PUBLIC) : 0, uiHigh & CPP65_TYPE_INFO_IN_VIRTUAL_MASK);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A type info's header, in the section being written: its name's label
// (pszName, AppendTypeInfoName) and its kind's word (an ECPP65TypeInfoKind,
// and for a pointer CPP65_TYPE_INFO_POINTEE_CONST and _VOLATILE).
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendTypeInfoHeader(CChars* pszName, uint32 uiKind)
{
	AppendLong(pszName);
	AppendLong((int)uiKind);
}


//////////////////////////////////////////////////////////////////////////
//
// The name a type info points to (pszInfo's, with __Name: *pszName), a
// string of its own written before it: the type as the program writes it
// (CCPPTypeWriter, shown).  COMDAT and global with a type info that is (bShared).
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendTypeInfoName(CChars* pszInfo, SCPP65Type* psType, bool bShared, CChars* pszName)
{
	CChars			szText;
	CCPPTypeWriter	cWriter;
	size			i;

	mpcMangler->AppendTypeNameLabel(pszName, pszInfo->Text());
	szText.Init();
	cWriter.Init(mpcUnit, CPPTW_Shown);
	cWriter.AppendType(psType, &szText);
	AppendDataSection(pszName, bShared);
	AppendLabel(pszName);
	mpcData->GetClassText()->Append("\t\t.byte ");
	for (i = 0; i < szText.Length(); i++)
	{
		mpcData->GetClassText()->Append((int)(uint8)szText.GetChar(i));
		mpcData->GetClassText()->Append(", ");
	}
	mpcData->GetClassText()->Append('0');
	mpcData->GetClassText()->AppendNewLine();
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The routine an asm statement is: its text in a routine of the unit's own
// (local to its object), which the statement calls.  Its label is in
// *pszLabel.  [dcl.asm]
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AsmRoutine(const char* szText, CChars* pszLabel)
{
	pszLabel->Append("__asm");
	pszLabel->Append((*mpiLabels)++);
	mszThunks.Append(pszLabel)->Append(":\n");
	mpcTarget->AppendAsmRoutine(&mszThunks, szText);
}


//////////////////////////////////////////////////////////////////////////
//
// A vtable entry: the function, or a thunk that adds iAdjust to this and jumps to
// it.  Each thunk is written once.  Pure virtual functions are R_Pure.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendVtableEntry(CCPPFunction* pcFunction, int iAdjust)
{
	CChars	szLabel;
	CChars	szFunction;

	mpcData->GetClassText()->Append("\t\t.long ");
	if (pcFunction->mbPure)
	{
		mpcMangler->AppendVtableEntryLabel(mpcData->GetClassText(), pcFunction, iAdjust);
		mbPureVirtual = true;
		mpcData->GetClassText()->AppendNewLine();
		return;
	}

	mpcUnit->RequireFunction(pcFunction);
	szLabel.Init();
	mpcMangler->AppendVtableEntryLabel(&szLabel, pcFunction, iAdjust);
	if (iAdjust != 0)
	{
		if (mpcUnit->Emit(&szLabel))
		{
			AppendThunkLabel(&szLabel, !pcFunction->IsUnitFunction());
			szFunction.Init();
			mpcMangler->AppendFunctionLabel(&szFunction, pcFunction);
			mpcTarget->AppendAdjustThunk(&mszThunks, iAdjust, szFunction.Text());
			szFunction.Kill();
		}
	}
	mpcData->GetClassText()->Append(szLabel);
	mpcData->GetClassText()->AppendNewLine();
	szLabel.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The label of the thunk a pointer to a virtual member function points to (as
// MSVC's vcall thunks): it jumps to the function in the object's vtable
// (CCPPTarget::AppendVirtualCallThunk).  Thunks are named by the vtable
// pointer's offset and the slot, __vcall_8_3, so every class and unit shares
// them (comdat).
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendVirtualCallThunk(CChars* psz, CCPPFunction* pcFunction)
{
	CChars	szLabel;

	szLabel.Init();
	mpcMangler->AppendVirtualCallLabel(&szLabel, pcFunction->mpcClass->mcVtable.miPointerOffset, pcFunction->miSlot);
	if (mpcUnit->Emit(&szLabel))
	{
		AppendThunkLabel(&szLabel, true);
		mpcTarget->AppendVirtualCallThunk(&mszThunks, pcFunction->mpcClass->mcVtable.miPointerOffset, CPP65_VTABLE_ENTRY_BYTES * pcFunction->miSlot);
	}
	psz->Append(szLabel);
	szLabel.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A thunk's section and label, to be followed by its code.  One every unit
// may write is global, and comdat so the linker keeps one.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendThunkLabel(CChars* pszLabel, bool bComdat)
{
	if (bComdat)
	{
		CCPPUnitData::AppendSection(&mszThunks, "text", pszLabel, ", comdat");
		CCPPUnitData::AppendGlobal(&mszThunks, pszLabel);
	}
	else
	{
		CCPPUnitData::AppendSection(&mszThunks, "text", pszLabel, NULL);
	}
	mszThunks.Append(*pszLabel);
	mszThunks.Append(':');
	mszThunks.AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// The label of a type's type info, the address typeid gives, written if it
// isn't yet: a class's is _Class__3 (EnsureTypeInfo), any other type's _3
// and the type mangled, in a COMDAT section, so its address is the type's in
// the whole program (no name starts with a digit), or local to the unit for a
// type made of one that is the unit's own.  Its name and kind, then
// for a pointer its pointee's type info, for a pointer to a member the
// member's type's and the class's (CPP65_TYPE_INFO_NAME_OFFSET); the kind
// word of both says whether what is pointed to is const or volatile.  The type
// infos it points to are written first, each a section of its own.
//
//////////////////////////////////////////////////////////////////////////
void CCPPClassData::AppendTypeidLabel(CChars* psz, SCPP65Type* psType)
{
	CChars				szLabel;
	CChars				szName;
	CChars				szFirst;
	CChars				szSecond;
	ECPP65TypeInfoKind	eKind;
	uint32				uiPointee;

	if (psType->IsClass())
	{
		EnsureTypeInfo(psType->pcClass);
		mpcMangler->AppendTypeInfoLabel(psz, psType->pcClass);
		return;
	}
	szLabel.Init();
	mpcMangler->AppendTypeInfoLabel(&szLabel, psType);
	if (mpcUnit->Emit(&szLabel))
	{
		szFirst.Init();
		szSecond.Init();
		uiPointee = 0;
		switch (psType->eKind)
		{
		case CPP65TK_Pointer:
			eKind = CPP65TIK_Pointer;
			uiPointee = (psType->psBase->bConst ? CPP65_TYPE_INFO_POINTEE_CONST : 0) | (psType->psBase->bVolatile ? CPP65_TYPE_INFO_POINTEE_VOLATILE : 0);
			AppendTypeidLabel(&szFirst, psType->psBase->Unqualified());
			break;
		case CPP65TK_MemberPointer:
			eKind = CPP65TIK_MemberPointer;
			uiPointee = (psType->psBase->bConst ? CPP65_TYPE_INFO_POINTEE_CONST : 0) | (psType->psBase->bVolatile ? CPP65_TYPE_INFO_POINTEE_VOLATILE : 0);
			AppendTypeidLabel(&szFirst, psType->psBase->Unqualified());
			AppendTypeidLabel(&szSecond, psType->pcClass->mpsType);
			break;
		case CPP65TK_Array:		eKind = CPP65TIK_Array;		break;
		case CPP65TK_Function:	eKind = CPP65TIK_Function;	break;
		case CPP65TK_NullPointer:	eKind = CPP65TIK_NullPointer;	break;
		default:				eKind = psType->pcEnum ? CPP65TIK_Enum : CPP65TIK_Fundamental;	break;
		}
		szName.Init();
		AppendTypeInfoName(&szLabel, psType, !psType->IsUnitType(), &szName);
		AppendDataSection(&szLabel, !psType->IsUnitType());
		AppendAlign();
		AppendLabel(&szLabel);
		AppendTypeInfoHeader(&szName, (uint32)eKind | uiPointee);
		if (szFirst.Length() > 0)
		{
			AppendLong(&szFirst);
		}
		if (szSecond.Length() > 0)
		{
			AppendLong(&szSecond);
		}
		szName.Kill();
		szSecond.Kill();
		szFirst.Kill();
	}
	psz->Append(&szLabel);
	szLabel.Kill();
}

