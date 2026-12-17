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
#ifndef __JAVA_TOKEN_PARSER_H__
#define __JAVA_TOKEN_PARSER_H__
#include "BaseLib/TextParser.h"
#include "BaseLib/Logger.h"


class CJavaToken;
class CJavaTokenMemory;
class CJavaTokenDefinitions;


class CJavaTokenParser
{
protected:
	CLogger*				mpcLogger;
	CJavaTokenMemory*		mpcTokens;
	CTextParser				mcParser;
	CChars					mszFilename;

	CJavaTokenDefinitions*	mpcDefinitions;

	CJavaToken*				mpcStart;

public:
	void					Init(CLogger* pcLogger, CJavaTokenDefinitions* pcDefinitions, CJavaTokenMemory* pcTokens, char* szFilename, char* szText);
	void					Init(CLogger* pcLogger, CJavaTokenDefinitions* pcDefinitions, CJavaTokenMemory* pcTokens, char* szFilename, char* szText, int iTextLen);
	void					Kill(void);

	ETristate				Parse(void);
	bool					Parse(bool bFailOnError);

	CJavaToken*				GetFirstToken(void);
	CLogger*				GetLogger(void);
	const char*				GetText(void);
	lsize					GetTextLength(void);

	CJavaTokenMemory*		GetTokenMemory(void);
	CJavaTokenDefinitions*	GetTokenDefinitions(void);
	char*					GetFilename(void);

	void					PrettyPrint(CChars* pszDest);
	void					TypePrint(CChars* pszDest);
	void					Dump(bool bIncludeType = false);

protected:
	CJavaToken*		GetLineEndToken(CJavaToken* pcStartToken);
	void			PrintLine(CChars* pszDest, CJavaToken* pcStartToken, CJavaToken* pcEndToken);
	int				ChangeDepth(CJavaToken* pcStartToken, CJavaToken* pcEndToken);
	bool			PrintSpace(CJavaToken* pcLeft, CJavaToken* pcRight);
	bool			PrintNewLine(CJavaToken* pcStartToken, CJavaToken* pcLastStartToken);
	bool			IsMethodDeclaration(CJavaToken* pcStartToken, CJavaToken* pcEndToken);
	bool			IsAnnotation(CJavaToken* pcStartToken, CJavaToken* pcEndToken);

	ETristate		ParseKeyword(CJavaToken** ppcCurrent);
	ETristate		ParseAmbiguous(CJavaToken** ppcCurrent);
	ETristate		ParseOperator(CJavaToken** ppcCurrent);
	ETristate		ParseSeparator(CJavaToken** ppcCurrent);
	ETristate		ParseScope(CJavaToken** ppcCurrent);
	ETristate		ParseBoolean(CJavaToken** ppcCurrent);
	ETristate		ParseIdentifier(CJavaToken** ppcCurrent);
	ETristate		ParseFloat(CJavaToken** ppcCurrent);
	ETristate		ParseInteger(CJavaToken** ppcCurrent);
	ETristate		ParseCharacter(CJavaToken** ppcCurrent);
	ETristate		ParseString(CJavaToken** ppcCurrent);
	ETristate		ParseNull(CJavaToken** ppcCurrent);
	ETristate		ParseAnnotation(CJavaToken** ppcCurrent);
};


#endif // !__JAVA_TOKEN_PARSER_H__

