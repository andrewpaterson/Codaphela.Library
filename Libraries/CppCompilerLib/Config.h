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
#ifndef __CONIFG_H__
#define __CONIFG_H__
#include "BaseLib/LinkedListTemplate.h"
#include "BaseLib/ArrayChars.h"


class CConfig
{
public:
	CChars			mszName;
	CArrayChars		maszDefines;
	bool			mbKeepPragmaPack;	//#pragma pack(...) is kept as __pragma(pack(...)) for the parser (the class layout, CPPClassLayout.cpp, lays classes out with it).
	//noinspection LockConsistency: set as the configuration is made, before a unit reads it.
	bool			mbHostDefines;		//The macros of the compiler this is built with (_MSC_VER, _WIN32, ...) are defined.  Not for the 65 targets.

	void	Init(char* szName);
	void	Kill(void);
	void	AddDefine(const char* szDefine);
	void	AddDefines(const char* szDefines);
};


typedef CLinkedListTemplate<CConfig>	CListConfigs;


#endif // !__CONIFG_H__

