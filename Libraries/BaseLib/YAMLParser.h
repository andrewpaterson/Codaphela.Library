/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __YAML_PARSER_H__
#define __YAML_PARSER_H__
#include "Markup.h"
#include "BaseParser.h"


class CLogger;


//Reads a subset of YAML into a markup tree, the tree the JSON parser makes.
//Design page: Docs/libraries/baselib/parsers-and-markup.md
class CYAMLParser : public CBaseParser
{
public:
	CMarkupDoc*			mpcDoc;

	void		Init(char* szText, lsize iTextLen, const char* szFileName, CMarkup* pcMarkup, CLogger* pcLogger, size uiMaxDepth = PARSER_MAX_DEPTH);
	void		Init(char* szText, lsize iTextLen, const char* szFileName, CMarkupDoc* pcDoc, CLogger* pcLogger, size uiMaxDepth = PARSER_MAX_DEPTH);
	void		Init(const char* szText, const char* szFileName, CMarkup* pcMarkup, CLogger* pcLogger, size uiMaxDepth = PARSER_MAX_DEPTH);
	void		Init(const char* szText, const char* szFileName, CMarkupDoc* pcDoc, CLogger* pcLogger, size uiMaxDepth = PARSER_MAX_DEPTH);
	void		Kill(void);

	ETristate	Parse(void);

protected:
	ETristate	ParseRoot(void);
	ETristate	StepOverMarker(const char* szError);
	ETristate	ParseBlockNode(const char* szName, lsize uiParentIndent, bool bSameIndentSequence);
	ETristate	ParseBlockMapping(const char* szName, lsize uiIndent);
	ETristate	ParseBlockSequence(const char* szName, lsize uiIndent);
	ETristate	CheckBlockIndent(lsize uiIndent);
	ETristate	ParseInlineLine(const char* szName);
	ETristate	ParseInlineValue(const char* szName);
	ETristate	ParseTagged(const char* szName);
	ETristate	ParseFlowCollection(const char* szName, bool bMapping);
	ETristate	ParseFlowPair(void);
	ETristate	ParseFlowNode(const char* szName);
	ETristate	ParseBlockKey(CChars* pszKey);
	ETristate	ParseFlowKey(CChars* pszKey);
	ETristate	ParseQuoted(CChars* pszValue);
	ETristate	ParseDoubleQuoted(CChars* pszValue);
	ETristate	ParseSingleQuoted(CChars* pszValue);
	ETristate	ParseEscape(CChars* pszValue);
	ETristate	ParsePlain(CChars* pszValue, bool bFlow);
	ETristate	AddScalar(const char* szName, const char* szPlain);
	ETristate	AddTag(const char* szName);
	ETristate	CheckKey(const char* szKey);
	ETristate	CheckIndicator(void);
	ETristate	SkipToContent(void);
	ETristate	EndLine(void);
	ETristate	SkipFlowWhitespace(void);

	bool		IsLineEnd(void);
	bool		IsSequenceEntry(void);
	bool		IsKeyAhead(void);
	bool		IsDocumentMarker(const char* szMarker);
	char		Peek(lsize uiOffset);
	void		Step(lsize uiCount);
};


bool IsYAMLSeparator(char c);
bool IsYAMLFlowIndicator(char c);
size CountYAMLDigits(const char* szText);
bool IsYAMLNumber(const char* szText);


#endif // __YAML_PARSER_H__

