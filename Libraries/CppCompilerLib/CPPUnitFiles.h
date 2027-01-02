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
#ifndef __C_P_P_UNIT_FILES_H__
#define __C_P_P_UNIT_FILES_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayUint8.h"
#include "BaseLib/HashSetString.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/MemoryFile.h"
#include "AssemblerLib/AsmObject.h"


#define CPP_UNIT_FILES_OBJECT	"o65"	//The extension of a unit's object.


//A folder of files kept of units between builds, each named after its unit.  Any of them may be damaged, half written
//or another build's: a file is used only if its bytes have the hash they are expected to, which is kept in another
//file, or for one that says what the rest are (CCPPCheckedFile) at its own start.
class CCPPUnitFiles
{
protected:
	CChars	mszDirectory;	//Empty for none.

public:
	void	Init(void);
	void	Kill(void);
	void	SetDirectory(const char* szDirectory);
	const char*	GetDirectory(void) const;
	bool	HasDirectory(void) const;
	bool	MakeDirectory(void);

	void	GetPath(const char* szUnit, const char* szExtension, CChars* pszDest);
	bool	ReadObject(const char* szUnit, uint64 ulliHash, CAsmObject* pcObject, bool bUse);
	bool	WriteObject(const char* szUnit, CArrayUint8* pacBytes, uint64* pulliHash);
	void	DeleteOthers(CHashSetString<>* pcKept);

	static void*	ReadHashed(const char* szPath, uint64 ulliHash, size* puiLength);
	static bool	Write(const char* szPath, void* pvBytes, size uiLength);
	static bool	ReadChecked(const char* szPath, CArrayUint8* pacDest);
	static void	DeleteOthers(const char* szDirectory, CHashSetString<>* pcKept);
};


//A file written whole, after a hash of its bytes (read by CCPPUnitFiles::ReadChecked): what it is to have is written to
//memory, then all of it to the disk.
class CCPPCheckedFile
{
protected:
	CMemoryFile*	mpcContents;	//mcMemory's.
	CFileBasic		mcMemory;
	bool			mbOpen;

public:
	void			Init(void);
	void			Kill(void);
	CFileWriter*	GetWriter(void);
	bool			Write(const char* szPath);
};


#endif // __C_P_P_UNIT_FILES_H__
