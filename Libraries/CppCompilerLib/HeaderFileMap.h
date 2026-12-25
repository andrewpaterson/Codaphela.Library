/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2022 Andrew Paterson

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
#ifndef __HEADER_FILE_MAP_H__
#define __HEADER_FILE_MAP_H__
#include "BaseLib/MapStringTemplate.h"
#include "BaseLib/LinkedListTemplate.h"
#include "BaseLib/SharedMutex.h"
#include "HeaderFile.h"


typedef CMapStringTemplate<CHeaderFile*>	CHeaderFilePtrMap;
typedef CLinkedListTemplate<CHeaderFile>	CHeadFileList;


//Every header the project's include directories have, by its full name.  The directories list their headers before
//any unit is compiled, but one without its sub directories adds a header in a sub directory when a unit first
//includes it (CHeaderFiles::GetFile), while other units are compiled: those additions and GetFile hold mcMutex.
class CHeaderFileMap
{
protected:
	//noinspection LockConsistency: AddFile's callers hold mcMutex (CHeaderFiles), so it doesn't take it.
	CHeaderFilePtrMap	mcFileMap;
	//noinspection LockConsistency: as mcFileMap.
	CHeadFileList		mcFileList;
	CSharedMutex		mcMutex;

public:
	void			Init(void);
	void			Kill(void);

	CHeaderFile*	AddFile(char* szAbsoluteFileName, bool bSystem);
	CHeaderFile*	GetFile(char* szAbsoluteFileName);
	CHeaderFile*	StartIteration(SMapIterator* psIter);
	CHeaderFile*	Iterate(SMapIterator* psIter);

	void			Lock(void);
	void			Unlock(void);
};


#endif // !__HEADER_FILE_MAP_H__

