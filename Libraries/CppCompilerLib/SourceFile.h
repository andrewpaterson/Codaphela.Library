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
#ifndef __SOURCE_FILE_H__
#define __SOURCE_FILE_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/Mutex.h"
#include "PPBlockSetArray.h"
#include "PPTokenMemory.h"
#include "PPComment.h"


class CSourceFile
{
protected:
	//noinspection LockConsistency: a unit's file is its own; a header's is loaded and tokenised once, under its own mutex (CCPPPreprocessor::TokeniseFile), and unloaded or changed with no unit being preprocessed.
	CChars				mszContents;
	CChars				mszFullName;
	//noinspection LockConsistency: as mszContents.
	bool				mbLoaded;
	//noinspection LockConsistency: as mszContents.
	bool				mbContentsSet;		//The contents were given (SetContents), not read from the file.
	//noinspection LockConsistency: as mszContents.
	CPPTokenMemory		mcTokenMemory;
	//noinspection LockConsistency: as mszContents.
	CPPBlockSetArray	macBlockSets;
	//noinspection LockConsistency: as mszContents.
	bool				mbBlockSetsKilled;
	//noinspection LockConsistency: as mszContents.
	CArrayPPComments	macComments;		//Filled when the file is tokenised.
	//noinspection LockConsistency: as mszContents.
	CArrayInt			maiLineStarts;		//Offset of the start of each line, made when first needed.
	CMutex				mcMutex;			//Held while the file is loaded and tokenised (Lock).

public:
			void				Init(char* szName);
	virtual void				Kill(void);

			void				KillBlockSets(void);
			void				Lock(void);
			void				Unlock(void);
			bool				Load(void);
			void				Unload(void);
			void				ClearContents(void);
			void				SetContents(const char* sz);
			void				ReplaceTrigraphs(void);
			bool				IsLoaded(void) const;
			bool				IsNamed(char* szName);
	virtual bool				IsTranslationUnit(void) const =0;
	virtual bool				IsHeader(void) const =0;
			char*				ShortName(void);
			char*				FullName(void);
	virtual bool				IsSystemFile(void) const =0;
			void				Path(CChars* pszPath);
			const char*			GetContents(void) const;
			size				GetContentsLength(void) const;
			CPPBlockSetArray*	GetBlockSets(void);
			CPPTokenMemory*		GetTokenMemory(void);
			CArrayPPComments*	GetComments(void);
			size				NumLines(void);
			bool				GetLineAndColumn(size iOffset, int* piLine, int* piColumn);
			size				GetOffset(int iLine, int iColumn);

protected:
			void				CalculateLineStarts(void);
};


#endif // !__SOURCE_FILE_H__

