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
#include "BaseLib/StringHelper.h"
#include "BaseLib/PointerFunctions.h"
#include "Project.h"
#include "CPPUnit.h"
#include "CPPProgramLinker.h"


//////////////////////////////////////////////////////////////////////////
//
// The objects are linked for pcBuild's target; the errors go to pszErrors
// and linking is timed in pcStatistics.
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::Init(CCPPBuild* pcBuild, CChars* pszErrors, CCPPCompileStatistics* pcStatistics)
{
	mpcBuild = pcBuild;
	mpszErrors = pszErrors;
	mpcStatistics = pcStatistics;
	macLinkLibraries.Init();
	muiLimit = CPP65_HEAP_ADDRESS;
	muiTextAddress = CPP65_PROGRAM_ADDRESS;
	mbLate = false;
	muiLateStart = 0;
	muiLateEnd = 0;
	maszLateEntries.Init();
	mbSeldom = false;
	maszSeldomEntries.Init();
	maszSeldomForbidden.Init();
	mbStubMissing = true;
	mbRemoveUnused = true;
	mbLazy = false;
	muiLazySectorSize = 0;
	muiLazyFirstSector = 0;
	mpcObjects = NULL;
	macObjects.Init();
	mpcLinkWithObjects = NULL;
	mpcLinker = NULL;
	maszTested.Init();
	mapcCompiled.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::Kill(void)
{
	size	i;

	mapcCompiled.Kill();
	maszTested.Kill();
	maszSeldomForbidden.Kill();
	maszSeldomEntries.Kill();
	maszLateEntries.Kill();
	macObjects.Kill();
	KillLinker();
	for (i = 0; i < macLinkLibraries.NumElements(); i++)
	{
		SafeKill(macLinkLibraries.Get(i)->pcObjects);
	}
	macLinkLibraries.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The build's target's linker, and the libraries the objects are kept in,
// with the settings given so far.  Made when the target is set
// (CCPP65Builder::SetTarget), before anything is added, and again if it is
// set again.  Returns false for a target with no linker (the host's): then
// nothing can be added or linked.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPProgramLinker::MakeLinker(void)
{
	CCPPTarget*	pcTarget;

	KillLinker();
	pcTarget = mpcBuild->GetTarget();
	mpcLinker = pcTarget ? pcTarget->NewLinker() : NULL;
	if (!mpcLinker)
	{
		return false;
	}

	mpcObjects = pcTarget->NewLibrary();
	mpcObjects->Init("objects");
	mpcLinkWithObjects = pcTarget->NewLibrary();
	mpcLinkWithObjects->Init("link with");
	mpcLinker->Init();
	SetUpLinker();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::KillLinker(void)
{
	SafeKill(mpcLinker);
	SafeKill(mpcLinkWithObjects);
	SafeKill(mpcObjects);
}


//////////////////////////////////////////////////////////////////////////
//
// The settings given to a new linker: missing labels stubbed, what nothing
// uses left out, floats forbidden and functions loaded lazily.
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::SetUpLinker(void)
{
	mpcLinker->SetStubMissing(mbStubMissing);
	mpcLinker->SetRemoveUnused(mbRemoveUnused);
	if (mpcBuild->HasNoFloats())
	{
		ForbidFloats();
	}
	if (mbLazy)
	{
		mpcLinker->SetLazy(CPP65_HEAP_ADDRESS, muiLazySectorSize, muiLazyFirstSector);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcLibrary's units are linked as the library szName: only those another
// object needs.
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::AddLinkLibrary(CLibrary* pcLibrary, const char* szName)
{
	SCPP65LinkLibrary*	psLinkLibrary;

	psLinkLibrary = macLinkLibraries.Add();
	psLinkLibrary->pcLibrary = pcLibrary;
	psLinkLibrary->pcObjects = mpcBuild->GetTarget()->NewLibrary();
	psLinkLibrary->pcObjects->Init(szName);
}


//////////////////////////////////////////////////////////////////////////
//
// A compiled source's object, assembled from szAssembly and linked: C++'s,
// so the functions C++ tests may be in it (CheckTested).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPProgramLinker::AddCompiledObject(const char* szName, const char* szAssembly)
{
	bool	bResult;

	bResult = AddObject(szName, szAssembly);
	mapcCompiled.Add(&macObjects.Tail()->pcObject);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What a compiled unit tests (paszTested), and that its object (if it has
// one) is C++'s, for CheckTested.
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::AddCompiled(CAsmObject* pcObject, CArrayChars* paszTested)
{
	size	ui;

	for (ui = 0; ui < paszTested->NumElements(); ui++)
	{
		maszTested.AddIfUnique(paszTested->GetText(ui));
	}
	if (pcObject)
	{
		mapcCompiled.Add(&pcObject);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The functions compiled sources call by name and test, for a source
// compiled outside the units (CCPPBuild::SetTested).
//
//////////////////////////////////////////////////////////////////////////
CArrayChars* CCPPProgramLinker::GetTested(void)
{
	return &maszTested;
}


//////////////////////////////////////////////////////////////////////////
//
// LinkWith's source's object, from szAssembly, in place of the last
// one's, linked after the others (ResetLinker first).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPProgramLinker::AddLinkWithObject(const char* szName, const char* szAssembly)
{
	bool	bResult;

	mpcLinkWithObjects->Kill();
	mpcLinkWithObjects->Init("link with");
	bResult = Assemble(mpcLinkWithObjects->AddObject(szName), szAssembly);
	mpcLinker->AddObject(mpcLinkWithObjects->GetObject(0));
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a label no object defines is stubbed (the default) or is a link error.
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::SetStubMissing(bool bStubMissing)
{
	mbStubMissing = bStubMissing;
	if (mpcLinker)
	{
		mpcLinker->SetStubMissing(bStubMissing);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what nothing uses is left out of the program (the default).
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::SetRemoveUnused(bool bRemoveUnused)
{
	mbRemoveUnused = bRemoveUnused;
	if (mpcLinker)
	{
		mpcLinker->SetRemoveUnused(bRemoveUnused);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Functions are loaded when they are first called, from a drive with uiSectorSize byte
// sectors from uiFirstSector, into the memory after the core up to the heap.
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::SetLazy(uint32 uiSectorSize, uint32 uiFirstSector)
{
	mbLazy = true;
	muiLazySectorSize = uiSectorSize;
	muiLazyFirstSector = uiFirstSector;
	if (mpcLinker)
	{
		mpcLinker->SetLazy(CPP65_HEAP_ADDRESS, uiSectorSize, uiFirstSector);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCPPProgramLinker::NumUnits(void)
{
	return mpcLinker ? mpcLinker->NumUnits() : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The linked program's source lines and fingerprints (SetLineTable).
//
//////////////////////////////////////////////////////////////////////////
CAsmLineTable* CCPPProgramLinker::GetLineTable(void)
{
	return mpcLinker ? mpcLinker->GetLineTable() : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What the last link gives a debugger: its line table and debug records.
//
//////////////////////////////////////////////////////////////////////////
CAsmDebugInfo* CCPPProgramLinker::GetDebugInfo(void)
{
	return mpcLinker ? mpcLinker->GetDebugInfo() : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A global's address after Link (see CAsmLinker::GetSymbol).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPProgramLinker::GetSymbol(const char* szName, int64* plliValue)
{
	return mpcLinker ? mpcLinker->GetSymbol(szName, plliValue) : false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the program must end (CPP65_HEAP_ADDRESS unless set).  A program in a memory of more than 2MB has its heap
// above 0020:0000 (Libc65's malloc), so it can end nearer the stack.
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::SetLimit(uint32 uiLimit)
{
	muiLimit = uiLimit;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the program's code starts (CPP65_PROGRAM_ADDRESS unless set): for
// a program that runs somewhere else, such as a ROM image copied into a
// higher bank.
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::SetTextAddress(uint32 uiTextAddress)
{
	muiTextAddress = uiTextAddress;
}


//////////////////////////////////////////////////////////////////////////
//
// The code only a late entry leads to goes from uiStart up to uiEnd, for
// the program to load itself (CAsmLinker::SetLate).
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::SetLate(uint32 uiStart, uint32 uiEnd)
{
	mbLate = true;
	muiLateStart = uiStart;
	muiLateEnd = uiEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// A function the program calls only once it has loaded its late code
// (CAsmLinker::AddLateEntry).
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::AddLateEntry(const char* szName)
{
	maszLateEntries.Add(szName);
}


//////////////////////////////////////////////////////////////////////////
//
// The code only a seldom entry leads to is a module the program loads
// itself (CAsmLinker::SetSeldom).
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::SetSeldom(void)
{
	mbSeldom = true;
}


//////////////////////////////////////////////////////////////////////////
//
// A function the program calls seldom code through
// (CAsmLinker::AddSeldomEntry).
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::AddSeldomEntry(const char* szName)
{
	maszSeldomEntries.Add(szName);
}


//////////////////////////////////////////////////////////////////////////
//
// A root whose reach must not be seldom code
// (CAsmLinker::AddSeldomForbidden).
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::AddSeldomForbidden(const char* szName)
{
	maszSeldomForbidden.Add(szName);
}


//////////////////////////////////////////////////////////////////////////
//
// The lazy units' sectors, to write to the drive from the first sector given to
// SetLazy.
//
//////////////////////////////////////////////////////////////////////////
CArrayUint8* CCPPProgramLinker::GetLazyImage(void)
{
	return mpcLinker ? mpcLinker->GetLazyImage() : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The linker, for the linked program's symbols once Link has run: the
// target's (NULL before it is set), so its builder may know its kind.
//
//////////////////////////////////////////////////////////////////////////
CAsmLinker* CCPPProgramLinker::GetLinker(void)
{
	return mpcLinker;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCPPProgramLinker::GetMap(void)
{
	return mpcLinker ? mpcLinker->GetMap() : "";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCPPProgramLinker::NumMissing(void)
{
	return mpcLinker ? mpcLinker->NumMissing() : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CCPPProgramLinker::GetMissing(size uiIndex)
{
	return mpcLinker ? mpcLinker->GetMissing(uiIndex) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The objects linked (not those in link libraries): the units' (once
// compiled) and the assembly's, in the order they were added.
//
//////////////////////////////////////////////////////////////////////////
size CCPPProgramLinker::NumUnitObjects(void) const
{
	return macObjects.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CAsmObject* CCPPProgramLinker::GetUnitObject(size uiIndex)
{
	return macObjects.Get(uiIndex)->pcObject;
}


//////////////////////////////////////////////////////////////////////////
//
// The labels no object defines, sorted and space separated.
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::GetMissingNames(CChars* pszDest)
{
	CArrayChars	aszMissing;
	size		i;

	aszMissing.Init();
	for (i = 0; i < NumMissing(); i++)
	{
		aszMissing.Add(GetMissing(i));
	}
	aszMissing.QuickSort(true);
	for (i = 0; i < aszMissing.NumElements(); i++)
	{
		if (i > 0)
		{
			pszDest->Append(' ');
		}
		pszDest->Append(aszMissing.GetText(i));
	}
	aszMissing.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::ForbidFloats(void)
{
	static const char*	aszFloatUnits[] = { "softfloatW65C816.asm", "softfloat.asm", "softfloat.cpp", "math.cpp", NULL };
	size				i;

	if (!mpcLinker)
	{
		return;
	}
	for (i = 0; aszFloatUnits[i]; i++)
	{
		mpcLinker->ForbidObject(aszFloatUnits[i], "Floating point is used, and this build has none (CCPPProgramLinker::SetNoFloats: the kernal has no floats)");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A new linker with the builder's settings and objects, for LinkWith.
//
//////////////////////////////////////////////////////////////////////////
void CCPPProgramLinker::ResetLinker(void)
{
	SCPP65Object*	psObject;
	size			i;

	mpszErrors->Kill();
	mpszErrors->Init();
	mpcLinker->Kill();
	mpcLinker->Init();
	SetUpLinker();
	for (i = 0; i < macObjects.NumElements(); i++)
	{
		psObject = macObjects.Get(i);
		if (psObject->bResident)
		{
			mpcLinker->AddResidentObject(psObject->pcObject);
		}
		else
		{
			mpcLinker->AddObject(psObject->pcObject);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Exceptions (ExceptionsPlan.txt): a function that throws returns with a
// flag set, and compiled C++ returns with it clear when it doesn't.  An
// assembly routine leaves it as it falls, so C++ that tests a call of one
// would take what it finds for an exception.  Every function the compiled
// units call by name and test must therefore be one a compiled unit
// defines; one that is linked from anything else is an error, which says
// what to do: declare it noexcept, and its calls aren't tested.  (A function
// nothing defines is the linker's to report, or a stub.)
//
//////////////////////////////////////////////////////////////////////////
bool CCPPProgramLinker::CheckTested(void)
{
	CAsmObject*		pcObject;
	const char*		szName;
	size			ui;
	size			uiObject;
	size			uiMissing;
	bool			bCompiled;
	bool			bMissing;
	bool			bResult;

	bResult = true;
	for (ui = 0; ui < maszTested.NumElements(); ui++)
	{
		szName = maszTested.GetText(ui);
		bCompiled = false;
		for (uiObject = 0; !bCompiled && (uiObject < mapcCompiled.NumElements()); uiObject++)
		{
			pcObject = *mapcCompiled.Get(uiObject);
			bCompiled = pcObject->DefinesSymbol(szName);
		}
		bMissing = false;
		for (uiMissing = 0; !bCompiled && !bMissing && (uiMissing < mpcLinker->NumMissing()); uiMissing++)
		{
			bMissing = strcmp(mpcLinker->GetMissing(uiMissing), szName) == 0;
		}
		if (!bCompiled && !bMissing)
		{
			mpszErrors->Append(szName)->Append(" is assembly and is called by C++ that tests for an exception: declare it noexcept.\n");
			bResult = false;
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPProgramLinker::LinkObjects(void)
{
	const char*	szPrefix;
	bool		bResult;
	size		i;

	//The libraries are only added now, when their array won't move them any more.
	for (i = 0; i < macLinkLibraries.NumElements(); i++)
	{
		mpcLinker->AddLibrary(macLinkLibraries.Get(i)->pcObjects);
	}
	mpcLinker->SetTextAddress(muiTextAddress);
	mpcLinker->SetLimit(muiLimit);
	mpcLinker->SetBankSize(mpcBuild->GetTarget()->GetBankSize());
	if (mbLate)
	{
		mpcLinker->SetLate(muiLateStart, muiLateEnd);
		for (i = 0; i < maszLateEntries.NumElements(); i++)
		{
			mpcLinker->AddLateEntry(maszLateEntries.GetText(i));
		}
	}
	if (mbSeldom)
	{
		mpcLinker->SetSeldom();
		for (i = 0; i < maszSeldomEntries.NumElements(); i++)
		{
			mpcLinker->AddSeldomEntry(maszSeldomEntries.GetText(i));
		}
		for (i = 0; i < maszSeldomForbidden.NumElements(); i++)
		{
			mpcLinker->AddSeldomForbidden(maszSeldomForbidden.GetText(i));
		}
	}
	if (mpcBuild->GetTarget()->GetStubOpcode() >= 0)
	{
		mpcLinker->SetStubOpcode((uint8)mpcBuild->GetTarget()->GetStubOpcode());
	}
	mpcStatistics->Begin(CPPCP_Link);
	bResult = mpcLinker->Link();
	mpcStatistics->End(CPPCP_Link);
	mpszErrors->Append(mpcLinker->GetErrors());
	bResult &= CheckTested();

	//A runtime routine isn't stubbed: its program would stop at the first multiply.
	szPrefix = mpcBuild->GetTarget()->GetRuntimePrefix();
	for (i = 0; szPrefix && (i < mpcLinker->NumMissing()); i++)
	{
		if (strncmp(mpcLinker->GetMissing(i), szPrefix, strlen(szPrefix)) == 0)
		{
			mpszErrors->Append("The ")->Append(mpcBuild->GetTarget()->GetConfigurationName())->Append(" runtime routine ")->Append(mpcLinker->GetMissing(i))->Append(" isn't linked (CCPPProgramLinker::AddMathTables or AddLibc65 adds the runtime).\n");
			bResult = false;
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Assembles one object and adds it to the link.  .inchex file names are
// relative to szDirectory.  szSourceFile, the assembly's own file, makes
// its lines that write bytes source lines (CAsmAssembler::SetSourceFile).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPProgramLinker::AddObject(const char* szName, const char* szAssembly, bool bResident, const char* szDirectory, const char* szSourceFile)
{
	CAsmTextSource	cSource;
	bool				bResult;

	cSource.Init(szAssembly);
	bResult = AddObject(szName, &cSource, bResident, szDirectory, szSourceFile);
	cSource.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPProgramLinker::AddObject(const char* szName, CAsmSource* pcSource, bool bResident, const char* szDirectory, const char* szSourceFile)
{
	CAsmObject*		pcObject;
	SCPP65Object*	psObject;
	bool			bResult;

	pcObject = mpcObjects->AddObject(szName);
	bResult = Assemble(pcObject, pcSource, szDirectory, mpszErrors, szSourceFile);
	psObject = macObjects.Add();
	psObject->pcObject = pcObject;
	psObject->bResident = bResident;
	if (bResident)
	{
		mpcLinker->AddResidentObject(pcObject);
	}
	else
	{
		mpcLinker->AddObject(pcObject);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// szDirectory is the directory .inchex file names are relative to (an
// assembly unit's own).  The errors go to pszErrors.  szSourceFile, the
// assembly's own file, makes its lines that write bytes source lines.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPProgramLinker::Assemble(CAsmObject* pcObject, const char* szAssembly, const char* szDirectory, const char* szSourceFile)
{
	CAsmTextSource	cSource;
	bool				bResult;

	cSource.Init(szAssembly);
	bResult = Assemble(pcObject, &cSource, szDirectory, mpszErrors, szSourceFile);
	cSource.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Assembles pcSource into pcObject with the target's assembler.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPProgramLinker::Assemble(CAsmObject* pcObject, CAsmSource* pcSource, const char* szDirectory, CChars* pszErrors, const char* szSourceFile)
{
	return mpcBuild->GetTarget()->Assemble(pcSource, pcObject, szDirectory, szSourceFile, pszErrors);
}


//////////////////////////////////////////////////////////////////////////
//
// The library a project library's units are linked as, or NULL if they are linked as objects.
//
//////////////////////////////////////////////////////////////////////////
CAsmLibrary* CCPPProgramLinker::GetLinkLibrary(CLibrary* pcLibrary)
{
	size	i;

	for (i = 0; i < macLinkLibraries.NumElements(); i++)
	{
		if (macLinkLibraries.Get(i)->pcLibrary == pcLibrary)
		{
			return macLinkLibraries.Get(i)->pcObjects;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A unit's (empty) object for pcFile, added to its link library or to the
// objects linked, after the units before it.
//
//////////////////////////////////////////////////////////////////////////
CAsmObject* CCPPProgramLinker::AddUnitObject(CTranslationUnit* pcFile)
{
	CAsmLibrary*	pcLinkLibrary;
	SCPP65Object*	psObject;
	CAsmObject*		pcObject;

	pcLinkLibrary = GetLinkLibrary(pcFile->GetLibrary());
	if (pcLinkLibrary)
	{
		return pcLinkLibrary->AddObject(pcFile->ShortName());
	}
	pcObject = mpcObjects->AddObject(pcFile->ShortName());
	psObject = macObjects.Add();
	psObject->pcObject = pcObject;
	psObject->bResident = false;
	mpcLinker->AddObject(pcObject);
	return pcObject;
}
