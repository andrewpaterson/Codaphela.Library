/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela AssemblerLib

Codaphela AssemblerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela AssemblerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela AssemblerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __ASM_LINKER_H__
#define __ASM_LINKER_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/ArrayUint8.h"
#include "AsmObject.h"
#include "AsmLibrary.h"
#include "AsmLineTable.h"
#include "AsmDebugInfo.h"


//A toolchain's linker: objects and libraries in, a placed program and its debug info out (Assembler65Lib's
//CAsm65Linker is the 65's).  The toolchain makes one (CCPPTarget::NewLinker); CCPPProgramLinker holds it.  How a
//program is placed is the toolchain's settings: where its text starts and must end, its banks, labels no object
//defines stubbed, what nothing uses left out, functions loaded lazily from a drive, a part loaded late, and seldom
//code: a part the program loads itself anywhere, with what only its seldom entries lead to.
class CAsmLinker
{
public:
	virtual void			Init(void) =0;
	virtual void			Kill(void) =0;

	virtual void			AddObject(CAsmObject* pcObject) =0;
	virtual void			AddResidentObject(CAsmObject* pcObject) =0;	//Kept in memory when functions are lazy.
	virtual void			AddLibrary(CAsmLibrary* pcLibrary) =0;
	virtual void			SetTextAddress(uint32 uiAddress) =0;
	virtual void			SetLimit(uint32 uiLimit) =0;
	virtual void			SetBankSize(uint32 uiBankSize) =0;
	virtual void			SetStubMissing(bool bStubMissing) =0;
	virtual void			SetStubOpcode(uint8 uiOpcode) =0;
	virtual void			SetRemoveUnused(bool bRemoveUnused) =0;
	virtual void			ForbidObject(const char* szObjectName, const char* szReason) =0;
	virtual void			SetLazy(uint32 uiCodeEnd, uint32 uiSectorSize, uint32 uiFirstSector) =0;
	virtual void			SetLate(uint32 uiStart, uint32 uiEnd) =0;
	virtual void			AddLateEntry(const char* szName) =0;
	virtual void			SetSeldom(void) =0;
	virtual void			AddSeldomEntry(const char* szName) =0;
	virtual void			AddSeldomForbidden(const char* szName) =0;	//A root whose reach must not be seldom code.

	virtual bool			Link(void) =0;

	virtual CAsmLineTable*	GetLineTable(void) =0;
	virtual CAsmDebugInfo*	GetDebugInfo(void) =0;
	virtual const char*		GetMap(void) const =0;
	virtual const char*		GetErrors(void) const =0;
	virtual bool			GetSymbol(const char* szName, int64* piValue) =0;
	virtual size			NumMissing(void) const =0;
	virtual char*			GetMissing(size uiIndex) =0;
	virtual size			NumUnits(void) const =0;
	virtual CArrayUint8*	GetLazyImage(void) =0;
};

#endif // __ASM_LINKER_H__

