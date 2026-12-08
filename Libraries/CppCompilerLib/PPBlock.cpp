/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2025 Andrew Paterson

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
#include "PPBlock.h"
#include "BaseLib/ArrayIntAndPointer.h"


class CPPTokenMemory;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPPBlock::Init(size iLine, size iColumn, char* szFileName)
{
	CPPTokenListHolder::Init((int)iLine, (int)iColumn, szFileName);
	msNext.Init(-1, -1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPPBlock::Kill(void)
{
	CPPTokenListHolder::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPPBlock::IsBlock(void) const
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPPBlock::Copy(CPPToken* pcSource, CPPTokenMemory* pcTokens)
{
	CPPBlock*	pcCast;

	if (pcSource->IsBlock())
	{
		pcCast = (CPPBlock*)pcSource;
		Init(pcCast->miLine, pcCast->miColumn, pcCast->ShortFileName());
		CopyTokens(pcCast, pcTokens);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPPBlock::SetNext(size iTokenIndex, size iBlockIndex)
{
	msNext.Init(iTokenIndex, iBlockIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPPBlock::DumpPointersAsChars(CArrayIntAndPointer* papc)
{
	size		i;
	char*		sz;
	CChars		sz2;

	sz2.Init();
	for (i = 0; i < papc->NumElements(); i++)
	{
		sz = (char*)papc->GetPtr(i);
		sz2.Append(sz);
		sz2.AppendNewLine();
	}
	sz2.Dump();
	sz2.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPPTokenBlockIndex CPPBlock::GetNextTokenBlock(void) const
{
	return msNext;
}
