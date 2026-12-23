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
#include "BaseLib/FNVHash.h"
#include "CPPUnitData.h"


#define CPP65_SECTION_DIRECTIVE			"\t\t.section "
#define CPP65_SECTION_DIRECTIVE_LENGTH	(sizeof(CPP65_SECTION_DIRECTIVE) - 1)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::Init(void)
{
	mszData.Init();
	mszClasses.Init();
	maszStrings.Init();
	mabSharedStrings.Init();
	mmStrings.Init();
	mmSharedStrings.Init();
	miStartUps = 0;
	mszDataKind = "data";
	muiDataKind = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::Kill(void)
{
	size	i;

	for (i = 0; i < maszStrings.NumElements(); i++)
	{
		maszStrings.Get(i)->Kill();
	}
	maszStrings.Kill();
	mabSharedStrings.Kill();
	mmStrings.Kill();
	mmSharedStrings.Kill();
	mszData.Kill();
	mszClasses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// ".section kind.name" and szOptions (", comdat" for code or data every unit that
// uses it writes: inline, template and generated functions, vtables, thunks and
// runtime routines, so the linker keeps one copy).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::AppendSection(CChars* psz, const char* szKind, CChars* pszName, const char* szOptions)
{
	psz->Append(CPP65_SECTION_DIRECTIVE);
	psz->Append(szKind);
	psz->Append('.');
	psz->Append(pszName);
	if (szOptions)
	{
		psz->Append(szOptions);
	}
	psz->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// A routine's text section: a shared one's (bShared) is a COMDAT section,
// of which the linker keeps one, and its label is global.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::AppendRoutineSection(CChars* psz, CChars* pszLabel, bool bShared)
{
	AppendSection(psz, "text", pszLabel, bShared ? ", comdat" : NULL);
	if (bShared)
	{
		AppendGlobal(psz, pszLabel);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A routine to write once the unit's functions are (SCPPUnitRoutine).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::AddRoutine(CArrayCPPUnitRoutines* pasRoutines, const char* szLabel, SCPP65Type* psType, bool bShared, bool bThread)
{
	SCPPUnitRoutine*	psRoutine;

	psRoutine = pasRoutines->Add();
	psRoutine->szLabel.Init(szLabel);
	psRoutine->psType = psType;
	psRoutine->bShared = bShared;
	psRoutine->bThread = bThread;
}


//////////////////////////////////////////////////////////////////////////
//
// Empties a list of routines to write (AddRoutine).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::KillRoutines(CArrayCPPUnitRoutines* pasRoutines)
{
	size	i;

	for (i = 0; i < pasRoutines->NumElements(); i++)
	{
		pasRoutines->Get(i)->szLabel.Kill();
	}
	pasRoutines->ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The label is visible to the other objects.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::AppendGlobal(CChars* psz, CChars* pszLabel)
{
	psz->Append("\t\t.global ");
	psz->Append(pszLabel);
	psz->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// A data item's section (data.label, or bss.label if bBss, and szOptions),
// alignment, .global (if bGlobal) and label.  Its data follows (only .space
// in bss).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::BeginData(CChars* pszLabel, int iAlignment, bool bGlobal, const char* szOptions, bool bBss, bool bThread)
{
	//A thread_local's data is tdata, zeros and all, on a target with thread blocks (CCPPTarget::HasThreadBlocks).
	FlushClasses();
	mszDataKind = bThread ? "tdata" : (bBss ? "bss" : "data");
	muiDataKind = mszData.Length() + CPP65_SECTION_DIRECTIVE_LENGTH;
	AppendSection(&mszData, mszDataKind, pszLabel, szOptions);
	if (iAlignment > 1)
	{
		mszData.Append("\t\t.align ");
		mszData.Append(iAlignment);
		mszData.AppendNewLine();
	}
	if (bGlobal)
	{
		AppendGlobal(&mszData, pszLabel);
	}
	mszData.Append(pszLabel);
	mszData.Append(':');
	mszData.AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// The last BeginData's item is never written to: its section is rodata.label,
// not data.label.  Whether it is isn't known until its data has been written.
// Not for an item with start up routines, which are associated with data.label.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::SetReadOnly(void)
{
	mszData.Insert(muiDataKind, "ro");
	mszDataKind = "rodata";
}


//////////////////////////////////////////////////////////////////////////
//
// iBytes of a bss item.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::AppendSpace(int iBytes)
{
	mszData.Append("\t\t.space ");
	mszData.Append(iBytes);
	mszData.AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// A value of iBytes.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::AppendData(int iBytes, int64 lliValue)
{
	switch (iBytes)
	{
	case 1:
		mszData.Append("\t\t.byte ");
		mszData.Append((int64)(lliValue & 0xFF));
		break;
	case 2:
		mszData.Append("\t\t.word ");
		mszData.Append((int64)(lliValue & 0xFFFF));
		break;
	case 8:
		mszData.Append("\t\t.quad ");
		mszData.Append(lliValue);
		break;
	case 16:
		mszData.Append("\t\t.quad ");
		mszData.Append(lliValue);
		mszData.AppendNewLine();
		mszData.Append("\t\t.quad 0");
		break;
	default:
		mszData.Append("\t\t.long ");
		mszData.Append((int64)(lliValue & 0xFFFFFFFF));
		break;
	}
	mszData.AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// iBytes of zeros.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::AppendZeros(int iBytes)
{
	int		i;

	for (i = 0; i + 4 <= iBytes; i += 4)
	{
		mszData.Append("\t\t.long 0");
		mszData.AppendNewLine();
	}
	for (; i < iBytes; i++)
	{
		mszData.Append("\t\t.byte 0");
		mszData.AppendNewLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The address iOffset into pszLabel's data: a pointer, or a reference, of
// iBytes.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::AppendAddress(CChars* pszLabel, int iOffset, int iBytes)
{
	mszData.Append((iBytes == 2) ? "\t\t.word " : "\t\t.long ");
	mszData.Append(pszLabel);
	if (iOffset != 0)
	{
		mszData.Append('+');
		mszData.Append(iOffset);
	}
	mszData.AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// A start up routine's entry in the init (or fini) table, kept only while the global's data section is, or with
// bKeep whether it is or not (CCPPCompileOptions::mbKeepUnusedObjects).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::AppendStartUpEntry(const char* szTable, CChars* pszLabel, CChars* pszData, bool bKeep)
{
	CChars	szOptions;

	//Kept with the global's data, or (bKeep) kept whether the global is used or not: its routine keeps its data.
	if (bKeep)
	{
		szOptions.Init(", keep");
	}
	else
	{
		szOptions.Init(", associated ");
		szOptions.Append(mszDataKind);
		szOptions.Append('.');
		szOptions.Append(pszData);
	}
	AppendSection(&mszData, szTable, pszLabel, szOptions.Text());

	//Aligned, so an entry never crosses the end of a W65C816 bank (the linker would move it on, leaving a gap the start
	//up would read as an entry).
	mszData.Append("\t\t.align 4\n");
	mszData.Append("\t\t.long ");
	mszData.Append(pszLabel);
	mszData.AppendNewLine();
	szOptions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An object's exit node (iBytes: two pointers), bss kept with its data
// (pszData): CCPP65IRFrontEnd::PushExitNode fills it in.  A thread_local's
// (bThread) is the thread's, in tdata.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::AppendExitNode(CChars* pszLabel, CChars* pszData, int iBytes, bool bThread)
{
	CChars	szOptions;

	szOptions.Init(", associated ");
	szOptions.Append(mszDataKind);
	szOptions.Append('.');
	szOptions.Append(pszData);
	AppendSection(&mszData, bThread ? "tdata" : "bss", pszLabel, szOptions.Text());
	mszData.Append("\t\t.align ")->Append(CPP65_EXIT_NODE_ALIGNMENT);
	mszData.AppendNewLine();
	mszData.Append(pszLabel);
	mszData.Append(':');
	mszData.AppendNewLine();
	AppendSpace(iBytes);
	szOptions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The string literals, zero terminated, each a section of its own.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::AppendStrings(CChars* pszDest)
{
	size	i;
	CChars	szLabel;
	bool	bShared;

	for (i = 0; i < maszStrings.NumElements(); i++)
	{
		bShared = *mabSharedStrings.Get(i);
		szLabel.Init();
		StringLabel((int)i, maszStrings.Get(i), bShared, &szLabel);
		AppendSection(pszDest, "rodata", &szLabel, bShared ? ", comdat" : NULL);
		if (bShared)
		{
			AppendGlobal(pszDest, &szLabel);
		}
		pszDest->Append(&szLabel);
		szLabel.Kill();
		pszDest->Append(':');
		pszDest->AppendNewLine();
		pszDest->Append("\t\t.byte ");
		pszDest->Append(maszStrings.Get(i));
		pszDest->AppendNewLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A string's label: Str and its number, the unit's own; or, for one in an
// inline function, a template's instance or another function every unit may
// write (bShared), Str_ and a hash of its bytes (pszText, StringText's), so
// that it is one object in the program.  [dcl.fct.spec] 4
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::StringLabel(int iString, CChars* pszText, bool bShared, CChars* pszLabel)
{
	char	szHash[40];

	pszLabel->Append("Str");
	if (!bShared)
	{
		pszLabel->Append(iString);
		return;
	}
	snprintf(szHash, sizeof(szHash), "_%016llx%016llx", (unsigned long long)FNVHash64(pszText->Text(), pszText->Length()), (unsigned long long)FNVHash64(pszText->Text(), pszText->Length(), ~FNV_HASH64_START));
	pszLabel->Append(szHash);
}


//////////////////////////////////////////////////////////////////////////
//
// uiLength bytes and a zero as string data (StringLabel, by the number
// returned): the number the unit has already given the same bytes, if it
// has, else a new one.
//
//////////////////////////////////////////////////////////////////////////
int CCPPUnitData::AddString(char* szBytes, size uiLength, bool bShared)
{
	CChars	szText;
	int		iString;

	szText.Init();
	StringText(szBytes, uiLength, &szText);
	iString = FindString(&szText, bShared);
	szText.Kill();
	if (iString >= 0)
	{
		return iString;
	}
	return AppendString(szBytes, uiLength, bShared);
}


//////////////////////////////////////////////////////////////////////////
//
// uiLength bytes and a zero as string data under the next number, whether
// or not the unit has them already: for the IR front end, which numbers a
// function's strings before it gives them (it looks for those the unit has
// with FindString first, so it gives only new ones).  The first number the
// bytes were given stays the one FindString finds.
//
//////////////////////////////////////////////////////////////////////////
int CCPPUnitData::AppendString(char* szBytes, size uiLength, bool bShared)
{
	CChars*	pszBytes;
	int32	iString;

	pszBytes = maszStrings.Add();
	pszBytes->Init();
	StringText(szBytes, uiLength, pszBytes);
	mabSharedStrings.Add(&bShared);
	iString = (int32)maszStrings.NumElements() - 1;
	if (FindString(pszBytes, bShared) < 0)
	{
		(bShared ? &mmSharedStrings : &mmStrings)->Put(pszBytes->Text(), &iString);
	}
	return iString;
}


//////////////////////////////////////////////////////////////////////////
//
// The number of the string whose bytes are pszText (as StringText writes
// them), or -1 if the unit has none.
//
//////////////////////////////////////////////////////////////////////////
int CCPPUnitData::FindString(CChars* pszText, bool bShared)
{
	int32*	piString;

	piString = (bShared ? &mmSharedStrings : &mmStrings)->Get(pszText->Text(), pszText->Length());
	return piString ? *piString : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The vtables and type infos written since the last data began go after
// it.  A constant worked out for an object's bytes may need one before they
// are written.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::FlushClasses(void)
{
	mszData.Append(&mszClasses);
	mszClasses.Clear();
}


//////////////////////////////////////////////////////////////////////////
//
// A string's bytes and its zero as a .byte directive's operands, which is
// also how the unit tells strings apart: "72, 105, 0".
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitData::StringText(char* szBytes, size uiLength, CChars* pszDest)
{
	size	i;

	for (i = 0; i < uiLength; i++)
	{
		pszDest->Append((int)(uint8)szBytes[i]);
		pszDest->Append(", ");
	}
	pszDest->Append('0');
}


int CCPPUnitData::GetStartUp(void) const { return miStartUps; }
const char* CCPPUnitData::GetDataKind(void) const { return mszDataKind; }
void CCPPUnitData::SetDataKind(const char* szDataKind) { mszDataKind = szDataKind; }
CChars* CCPPUnitData::GetText(void) { return &mszData; }
CChars* CCPPUnitData::GetClassText(void) { return &mszClasses; }
size CCPPUnitData::NumStrings(void) const { return maszStrings.NumElements(); }
