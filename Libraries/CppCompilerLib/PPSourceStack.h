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
#ifndef __P_P_SOURCE_STACK_H__
#define __P_P_SOURCE_STACK_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "PreprocessedTokens.h"
#include "SourceFile.h"


typedef CArrayTemplate<int64> CArrayDefineIDs;


enum EPPSourceType
{
	PPST_File,
	PPST_Macro,
	PPST_Argument,
};


//Somewhere the preprocessor reads tokens from.  Sources are stacked: a file includes a file, a macro expansion is read
//before the rest of the line that invoked it.  [cpp.rescan]
struct SPPSource
{
	EPPSourceType				eType;
	CArrayPreprocessedTokens	acTokens;				//The current line of a file, or the tokens of a macro or argument.
	size						iToken;

	//PPST_File.
	CSourceFile*				pcFile;
	CSourceFile*				pcIncludingFile;
	size						iBlockSet;
	size						iLine;					//Index of the next line or directive in the block set.
	size						iConditionalDepth;		//Conditionals open when the file was entered.
	bool						bHeaderDirectory;		//A directory was pushed onto the header stack for it.
	int							iCurrentLine;			//Source line of the tokens in acTokens.
	int							iLineOffset;			//#line's: the presumed line (__LINE__) less the source line.
	CChars						szLineFile;				//#line's file name, as its string literal (__FILE__), or empty.
	uint64						uiDirectory;			//The file's directory, hashed.
	uint64						uiDirectories;			//The directories of the file and the files including it, hashed (a quoted #include looks in them).
	bool						bRecorded;				//The file's output is being kept (CCPPPreprocessor's BeginRecording).

	//PPST_Macro.
	int64						lliDefineID;			//The macro is not expanded again while this source is read.

	void	Init(EPPSourceType eType);
	void	Kill(void);
};


typedef CArrayTemplate<SPPSource> CArrayPPSources;


//What the preprocessor reads from (CCPPPreprocessor): its sources, innermost last, with the file being read and how
//deeply files are included; the macros being expanded (each a macro source's, not expanded again while it is read);
//and the tokens read ahead and put back, which are read before any source.
//Design page: Docs/compiler/design/front-end.md
class CPPSourceStack
{
protected:
	CArrayPPSources				macSources;
	CArrayPreprocessedTokens	macPushedBack;			//Tokens read ahead while looking for a '('.
	CArrayDefineIDs				maiDisabledDefines;		//Macros being expanded.
	CSourceFile*				mpcCurrentFile;
	size						miIncludeDepth;

public:
	void			Init(void);
	void			Kill(void);

	SPPSource*		PushFile(CSourceFile* pcFile);
	void			PushTokens(EPPSourceType eType, CArrayPreprocessedTokens* pacTokens, int64 lliDefineID);
	void			Pop(void);
	SPPSource*		Tail(void);
	SPPSource*		Get(size uiSource);
	size			NumSources(void) const;
	SPPSource*		GetCurrentFileSource(void);

	CSourceFile*	GetCurrentFile(void) const;
	void			SetCurrentFile(CSourceFile* pcFile);
	size			GetIncludeDepth(void) const;

	bool			IsDisabled(int64 lliDefineID);
	size			NumDisabled(void) const;

	void			PushBack(SPreprocessedToken* psToken);
	bool			TakePushedBack(SPreprocessedToken* psToken);
	size			NumPushedBack(void) const;
	void			ClearPushedBack(void);
	void			SetAsidePushedBack(CArrayPreprocessedTokens* pacAside);
	void			PutBackAside(CArrayPreprocessedTokens* pacAside);
};


#endif // !__P_P_SOURCE_STACK_H__

