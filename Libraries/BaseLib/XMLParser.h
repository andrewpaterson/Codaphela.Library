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
#ifndef __XML_PARSER_H__
#define __XML_PARSER_H__
#include "Markup.h"
#include "Logger.h"
#include "BaseParser.h"
#include "XMLEntity.h"
#include "XMLProlog.h"


//Reads an XML document into a markup tree, and its prolog and entities.
//Design page: Docs/libraries/baselib/parsers-and-markup.md
class CXMLParser : public CBaseParser
{
protected:
	CXMLProlog			mcProlog;

public:
	CArrayXMLEntity		macEntities;
	CMarkupDoc*			mpcDoc;

	void		Init(char* szText, lsize iTextLen, const char* szFileName, CMarkup* pcMarkup, CLogger* pcLogger, size uiMaxDepth = PARSER_MAX_DEPTH);
	void		Init(char* szText, lsize iTextLen, const char* szFileName, CMarkupDoc* pcDoc, CLogger* pcLogger, size uiMaxDepth = PARSER_MAX_DEPTH);
	void		Init(const char* szText, const char* szFileName, CMarkup* pcMarkup, CLogger* pcLogger, size uiMaxDepth = PARSER_MAX_DEPTH);
	void		Init(const char* szText, const char* szFileName, CMarkupDoc* pcDoc, CLogger* pcLogger, size uiMaxDepth = PARSER_MAX_DEPTH);
	void		Kill(void);

	ETristate	Parse(void);
	ETristate	ParseProlog(void);
	ETristate	ParseStandalone(void);
	ETristate	ParseVersion(void);
	ETristate	ParseEncoding(void);
	ETristate	ParseElement(void);
	ETristate	ParseStartTagOrEmptyTag(bool* pbStart, CChars* pszIdentifier);
	ETristate	ParseEndTag(char* szIdentifier);
	ETristate	ParseContent(void);
	ETristate	ParseText(void);
	ETristate	ParseAttribute(void);
	ETristate	ParseNamedReference(void);
	ETristate	ParseText(CChars* pszText);
	ETristate	ParseIdentifier(CChars* pszIdentifier);
	ETristate	ParseValue(CChars* pszValue);
	void		AppendDecodedValue(CChars* pszValue, const char* szStart, const char* szEnd);
	ETristate	ParseTextReplacement(CChars* pszText);
	ETristate	ParseComment(bool bKeep);
	ETristate	ParseComments(bool bKeep);
	ETristate	ParseDocType(void);
	ETristate	ParseEntity(void);
	ETristate	ParseEntities(void);
	ETristate	ParseExternalEntity(char* szName, char* szContent);
	ETristate	ParseInternalEntity(char* szName, char* szContent);
	bool		IsAllowedTextChar(uint8 uiChar);
	ETristate	FailOnErrorReturnOnFalse(ETristate eResult, char* szExpected);
	ETristate	FailAlways(ETristate eResult, const char* szExpected);
};


#endif // __XML_PARSER_H__

