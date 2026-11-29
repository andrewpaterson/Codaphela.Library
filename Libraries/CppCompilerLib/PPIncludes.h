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
#ifndef __P_P_INCLUDES_H__
#define __P_P_INCLUDES_H__
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "BaseLib/ExternalString.h"
#include "HeaderFiles.h"
#include "HeaderNameMapStack.h"
#include "PPSourceStack.h"


typedef CArrayTemplatePtr<CHeaderFiles> CArrayHeaderFiles;


//Where the preprocessor finds what an #include names (Find): the include directories in their order, the one each
//header being read was found in (for #include_next), and the headers with #pragma once read.  [cpp.include]
//Design page: Docs/compiler/design/front-end.md
class CPPIncludes
{
protected:
	CArrayHeaderFiles								mcHeaderNames;
	CHeaderNameMapStack								mcHeadersStack;
	CHashMapPrimitiveTemplate<CSourceFile*, bool>	mcPragmaOnce;			//The headers with #pragma once read so far (the value is unused).
	uint64											muiIncludeDirectories;	//The include directories, hashed (0 until a header is included).

public:
	void			Init(void);
	void			Kill(void);

	void			AddDirectory(CHeaderFiles* pcHeaderNameMap);
	void			Find(CExternalString* pcInclude, bool bSystemFile, bool bNext, CPPSourceStack* pcSources, CHeaderFile** ppcCFile, CHeaderFiles** ppcHeaderNameMap);
	void			EnterDirectory(CHeaderFiles* pcHeaderNameMap);
	void			LeaveDirectory(void);

	bool			IsOnce(CSourceFile* pcFile);
	void			SetOnce(CSourceFile* pcFile);

	uint64			DirectoriesKey(void);
	static uint64	DirectoriesHash(CSourceFile* pcFile, uint64 uiIncluding);
};


bool CollapseIncludePath(CChars* pszPath);


#endif // !__P_P_INCLUDES_H__

