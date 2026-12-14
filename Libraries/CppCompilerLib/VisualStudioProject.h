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
#ifndef __VISUAL_STUDIO_PROJECT_H__
#define __VISUAL_STUDIO_PROJECT_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"


//The C++ sources of a Visual Studio project (its <ClCompile Include="..."/> entries) that one platform's
//configurations build: one ExcludedFromBuild for that platform (or for every platform) is left out.  Win32 unless Read
//is told otherwise: a host project's tests compiled for the 65s leave out the HCP65 platform's own units, which Win32
//leaves out (TestBaseLib's UserLib start up: HCP65-IDE's TestBaseLibOnHCP65Plan.txt T1).  An HCP65 program's own
//project is read as HCP65C816, as hcp65build reads it, so its UserLib units, left out of the host builds, stay in
//(HCP65's TestStandardLibHCP65 built by TestHCP65Lib).  Their names are the files' on disk: Visual Studio's need not
//match their case.
class CVisualStudioProject
{
protected:
	CChars		mszDirectory;
	CArrayChars	maszSources;

public:
	void		Init(void);
	void		Kill(void);

	bool		Read(const char* szProjectFile, const char* szPlatform = "Win32");

	const char*	GetDirectory(void) const;
	size		NumSources(void) const;
	char*		GetSource(size uiIndex);

protected:
	void		MatchCase(CChars* pszSource);
	bool		IsExcluded(const char* szItem, const char* szItemEnd, const char* szPlatform);
};


#endif // __VISUAL_STUDIO_PROJECT_H__

