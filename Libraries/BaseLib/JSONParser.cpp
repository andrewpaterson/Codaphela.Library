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
#include "Logger.h"
#include "JSONParser.h"
#include "JSONWhitespace.h"
#include "JSONString.h"
#include "JSONIdentifier.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CJSONParser::Init(const char* szText, const char* szFileName, CMarkup* pcMarkup, CLogger* pcLogger, size uiMaxDepth)
{
	Init(szText, szFileName, pcMarkup->mpcDoc, pcLogger, uiMaxDepth);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CJSONParser::Init(const char* szText, const char* szFileName, CMarkupDoc* pcDoc, CLogger* pcLogger, size uiMaxDepth)
{
	CBaseParser::Init(szText, szFileName, pcLogger, SkipJSONWhitespace, ParseJSONString, ParseJSONExactIdentifier, ParseJSONIdentifier);

	mpcDoc = pcDoc;
	muiMaxDepth = uiMaxDepth;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CJSONParser::Init(char* szText, lsize iTextLen, const char* szFileName, CMarkup* pcMarkup, CLogger* pcLogger, size uiMaxDepth)
{
	Init(szText, iTextLen, szFileName, pcMarkup->mpcDoc, pcLogger, uiMaxDepth);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CJSONParser::Init(char* szText, lsize iTextLen, const char* szFileName, CMarkupDoc* pcDoc, CLogger* pcLogger, size uiMaxDepth)
{
	CBaseParser::Init(szText, iTextLen, szFileName, pcLogger, SkipJSONWhitespace, ParseJSONString, ParseJSONExactIdentifier, ParseJSONIdentifier);

	mpcDoc = pcDoc;
	muiMaxDepth = uiMaxDepth;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CJSONParser::Kill(void)
{
	CBaseParser::Kill();

	mpcDoc = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CJSONParser::Parse(void)
{
	ETristate			tResult;
	SBaseParserString	sString;
	bool				bPlain;

	if (mbRefused)
	{
		return TRIERROR;
	}

	tResult = mcParser.SkipUTF8BOM();
	if (tResult == TRIERROR)
	{
		return TRIERROR;
	}

	//A document that is one plain value needs a tag to hold it, as an object or an array is.
	mcParser.SkipWhitespace();
	bPlain = !mcParser.IsOutside() && (mcParser.Current() != '{') && (mcParser.Current() != '[');
	if (bPlain)
	{
		tResult = BeginTag(mpcDoc, "", mcParser.Line(), mcParser.Column());
		ReturnOnError(tResult);
	}

	sString.Init(mcParser.Column(), mcParser.Line());
	tResult = ParseElement(&sString);
	sString.Kill();

	if (tResult != TRITRUE)
	{
		return TRIERROR;
	}
	if (bPlain)
	{
		EndTag();
	}
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CJSONParser::ParseElement(SBaseParserString* psElement)
{
	ETristate	tResult;

	mcParser.PushPosition();
	mcParser.SkipWhitespace();

	tResult = ParseValue(psElement);

	mcParser.SkipWhitespace();

	if (tResult != TRITRUE)
	{
		mcParser.PopPosition();
		return tResult;
	}

	mcParser.PassPosition();
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CJSONParser::ParseValue(SBaseParserString* psElement)
{
	ETristate	tResult;

	tResult = ParseItems(psElement, true);
	ReturnOnError(tResult);
	if (tResult == TRITRUE)
	{
		return TRITRUE;
	}

	tResult = ParseItems(psElement, false);
	ReturnOnError(tResult);
	if (tResult == TRITRUE)
	{
		return TRITRUE;
	}

	tResult = ParseLiteral(psElement->GetString());
	ReturnOnError(tResult);
	if (tResult == TRITRUE)
	{
		return TRITRUE;
	}

	tResult = ParseString(psElement->GetString());
	ReturnOnError(tResult);
	if (tResult == TRITRUE)
	{
		return TRITRUE;
	}

	tResult = ParseNumber(psElement->GetString());
	ReturnOnError(tResult);
	if (tResult == TRITRUE)
	{
		return TRITRUE;
	}

	return tResult;
}

//////////////////////////////////////////////////////////////////////////
//
// An object's members (bObject) or an array's elements, as a tag named
// by psElement: TRIFALSE, nothing read, if the text doesn't open one.
//
//////////////////////////////////////////////////////////////////////////
ETristate CJSONParser::ParseItems(SBaseParserString* psElement, bool bObject)
{
	ETristate			tResult;
	bool				bFirst;
	bool				bLast;
	SBaseParserString	sString;

	tResult = mcParser.GetExactCharacter(bObject ? '{' : '[');
	ReturnOnErrorAndFalse(tResult);

	mcParser.PushPosition();

	tResult = BeginTag(mpcDoc, psElement->GetString(), psElement->uiLine, psElement->uiColumn);
	if (tResult != TRITRUE)
	{
		mcParser.PopPosition();
		return TRIERROR;
	}

	bFirst = true;
	bLast = false;
	for (;;)
	{
		mcParser.SkipWhitespace();
		tResult = mcParser.GetExactCharacter(bObject ? '}' : ']');
		if (tResult == TRIERROR)
		{
			mcParser.PopPosition();
			return TRIERROR;
		}
		if ((tResult == TRIFALSE) && bLast)
		{
			Error(bObject ? "Expected '}'" : "Expected ']'");
			mcParser.PopPosition();
			return TRIERROR;
		}
		if (tResult == TRITRUE)
		{
			EndTag();
			mcParser.PassPosition();
			return TRITRUE;
		}

		if (!bFirst)
		{
			tResult = mcParser.GetExactCharacter(',');
			if (tResult == TRIERROR)
			{
				mcParser.PopPosition();
				return TRIERROR;
			}
			if (tResult == TRIFALSE)
			{
				Error("Expected ','");
				mcParser.PopPosition();
				return TRIERROR;
			}
		}

		bFirst = false;
		if (bObject)
		{
			tResult = ParseMember();
		}
		else
		{
			mcParser.SkipWhitespace();
			sString.Init(mcParser.Column(), mcParser.Line());
			tResult = ParseElement(&sString);
			sString.Kill();
		}
		if (tResult == TRIERROR)
		{
			mcParser.PopPosition();
			return TRIERROR;
		}
		if (tResult == TRIFALSE)
		{
			bLast = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CJSONParser::ParseMember(void)
{
	ETristate			tResult;
	SBaseParserString	sString;

	tResult = GetString(&sString, true);
	ReturnOnErrorAndFalse(tResult);

	tResult = Require(mcParser.GetExactCharacter(':'), "Expected ':'");
	if (tResult == TRITRUE)
	{
		tResult = Require(ParseElement(&sString), "Expected Element");
	}

	sString.Kill();
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CJSONParser::Require(ETristate eResult, const char* szError)
{
	if (eResult == TRIFALSE)
	{
		Error(szError);
		return TRIERROR;
	}
	return eResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CJSONParser::ParseLiteral(const char* szElementName)
{
	ETristate	eResult;

	//true, false and null are bare (RFC 8259 3), and each is a whole name: "trueish" isn't true.
	eResult = mcParser.GetExactIdentifier("true");
	ReturnOnError(eResult);
	if (eResult == TRITRUE)
	{
		return AddBooleanAttribute(szElementName, true, true);
	}

	eResult = mcParser.GetExactIdentifier("false");
	ReturnOnError(eResult);
	if (eResult == TRITRUE)
	{
		return AddBooleanAttribute(szElementName, false, true);
	}

	eResult = mcParser.GetExactIdentifier("null");
	ReturnOnError(eResult);
	if (eResult == TRITRUE)
	{
		return AddNullAttribute(szElementName, true);
	}

	return TRIFALSE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CJSONParser::ParseString(const char* szElementName)
{
	ETristate			eResult;
	SBaseParserString	sString;

	eResult = GetString(&sString, true);
	ReturnOnError(eResult);

	if (eResult == TRIFALSE)
	{
		return TRIFALSE;
	}

	eResult = AddStringAttribute(szElementName, sString.GetString(), true);
	sString.Kill();

	ReturnErrorOnFalse(eResult);
	return eResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CJSONParser::ParseNumber(const char* szElementName)
{
	ETristate	eResult;
	CNumber		cNumber;

	eResult = mcParser.GetNumber(&cNumber);
	ReturnOnError(eResult);

	if (eResult == TRIFALSE)
	{
		return TRIFALSE;
	}

	eResult = AddNumberAttribute(szElementName, &cNumber, true);

	ReturnErrorOnFalse(eResult);
	return eResult;
}

