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
#ifndef __JSON_PARSER_H__
#define __JSON_PARSER_H__
#include "Markup.h"
#include "Logger.h"
#include "BaseParserString.h"
#include "BaseParser.h"


//Reads a JSON document into a markup tree: objects and arrays become tags.
//Design page: Docs/libraries/baselib/parsers-and-markup.md
class CJSONParser : public CBaseParser
{
public:
	CMarkupDoc*			mpcDoc;

	void		Init(char* szText, lsize iTextLen, const char* szFileName, CMarkup* pcMarkup, CLogger* pcLogger, size uiMaxDepth = PARSER_MAX_DEPTH);
	void		Init(char* szText, lsize iTextLen, const char* szFileName, CMarkupDoc* pcDoc, CLogger* pcLogger, size uiMaxDepth = PARSER_MAX_DEPTH);
	void		Init(const char* szText, const char* szFileName, CMarkup* pcMarkup, CLogger* pcLogger, size uiMaxDepth = PARSER_MAX_DEPTH);
	void		Init(const char* szText, const char* szFileName, CMarkupDoc* pcDoc, CLogger* pcLogger, size uiMaxDepth = PARSER_MAX_DEPTH);
	void		Kill(void);

	ETristate	Parse(void);

	ETristate	ParseElement(SBaseParserString* psElement);
	ETristate	ParseValue(SBaseParserString* psElement);
	ETristate	ParseItems(SBaseParserString* psElement, bool bObject);
	ETristate	ParseLiteral(const char* szElementName);
	ETristate	ParseString(const char* szElementName);
	ETristate	ParseNumber(const char* szElementName);
	ETristate	ParseMember(void);
	ETristate	Require(ETristate eResult, const char* szError);
};


#endif // __JSON_PARSER_H__

