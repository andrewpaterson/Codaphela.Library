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
#ifndef __HEADER_FILE_H__
#define __HEADER_FILE_H__
#include "SourceFile.h"


class CHeaderFile : public CSourceFile
{
protected:
	bool	mbSystemFile;

public:
	void	Init(char* szFullName, bool bSystemFile);
	void	Kill(void);
	bool	IsTranslationUnit(void) const;
	bool	IsHeader(void) const;
	bool	IsSystemFile(void) const;
};


//A header preprocessed from another file's text: where an #include finds pcOverridden, pcOverride is preprocessed
//in its place (CCPPPreprocessor::AddFileOverride).
struct SHeaderOverride
{
	CHeaderFile*	pcOverridden;
	CHeaderFile*	pcOverride;
};


typedef CArrayTemplate<SHeaderOverride>	CArrayHeaderOverrides;


#endif // !__HEADER_FILE_H__

