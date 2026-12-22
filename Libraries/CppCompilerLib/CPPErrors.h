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
#ifndef __C_P_P_ERRORS_H__
#define __C_P_P_ERRORS_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplate.h"


class CCPPCompileStatistics;


//Where an error is.  Lines and columns are 0 based; -1 if not known.  iToken is the index of the token in the
//stage's own tokens (preprocessed tokens for the preprocessor and tokeniser, C++ tokens for the parser and the
//stages after it), -1 if there isn't one.
struct SCPPErrorPosition
{
	int32	iLine;
	int32	iColumn;
	int32	iToken;
	size	uiFile;		//Index of the file name in CCPPErrors' file names, or ARRAY_ELEMENT_NOT_FOUND.
};


typedef CArrayTemplate<SCPPErrorPosition>	CArrayCPPErrorPositions;


//The errors one stage (the preprocessor, tokeniser, parser or a stage after it) found in the source, in the order
//found.  Each is a "File (line, column): message [token]" line.
class CCPPErrors
{
protected:
	CArrayChars				maszErrors;
	CArrayCPPErrorPositions	masPositions;
	CArrayChars				maszFiles;
	CChars					mszText;
	CCPPCompileStatistics*	mpcStatistics;	//Where errors taken off the list are counted (CountTakenAway), or NULL.

public:
	void	Init(void);
	void	Kill(void);
	void	Clear(void);

	void	Add(const char* szFile, int iLine, int iColumn, int iToken, const char* szMessage, const char* szDetail = NULL);
	void	Truncate(size uiNumErrors);
	void	CountTakenAway(CCPPCompileStatistics* pcStatistics);

	size	NumErrors(void) const;
	char*	Get(size iIndex);
	char*	GetFile(size iIndex);
	int		GetLine(size iIndex);
	int		GetColumn(size iIndex);
	int		GetToken(size iIndex);
	char*	Text(void);
	void	AppendTo(CCPPErrors* pcDest);
	void	MoveTailTo(CCPPErrors* pcDest, size uiFirst);
	bool	Has(const char* szError);
	bool	HasAt(int iToken, const char* szMessage);
	void	Remove(size uiIndex);
	void	Reverse(void);
	void	MoveTo(CCPPErrors* pcDest, size uiIndex);

protected:
	size	GetFileIndex(const char* szFile);
};


#endif // __C_P_P_ERRORS_H__
