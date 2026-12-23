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
#include "XMLParser.h"
#include "XMLWhitespace.h"
#include "XMLString.h"
#include "XMLIdentifier.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CXMLParser::Init(const char* szText, const char* szFileName, CMarkup* pcMarkup, CLogger* pcLogger, size uiMaxDepth)
{
	Init(szText, szFileName, pcMarkup->mpcDoc, pcLogger, uiMaxDepth);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CXMLParser::Init(const char* szText, const char* szFileName, CMarkupDoc* pcDoc, CLogger* pcLogger, size uiMaxDepth)
{
	CBaseParser::Init(szText, szFileName, pcLogger, SkipXMLWhitespace, ParseXMLValueString, ParseXMLExactIdentifier, ParseXMLIdentifier);

	mpcDoc = pcDoc;
	muiMaxDepth = uiMaxDepth;

	mcProlog.Init();
	macEntities.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CXMLParser::Init(char* szText, lsize iTextLen, const char* szFileName, CMarkup* pcMarkup, CLogger* pcLogger, size uiMaxDepth)
{
	Init(szText, iTextLen, szFileName, pcMarkup->mpcDoc, pcLogger, uiMaxDepth);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CXMLParser::Init(char* szText, lsize iTextLen, const char* szFileName, CMarkupDoc* pcDoc, CLogger* pcLogger, size uiMaxDepth)
{
	CBaseParser::Init(szText, iTextLen, szFileName, pcLogger, SkipXMLWhitespace, ParseXMLValueString, ParseXMLExactIdentifier, ParseXMLIdentifier);

	mpcDoc = pcDoc;
	muiMaxDepth = uiMaxDepth;

	mcProlog.Init();
	macEntities.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CXMLParser::Kill(void)
{
	size			i;
	CXMLEntity*		pcEntity;
	size			uiNumElements;

	CBaseParser::Kill();

	mpcDoc = NULL;

	uiNumElements = macEntities.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcEntity = macEntities.Get(i);
		pcEntity->Kill();
	}
	macEntities.Kill();
	mcProlog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CXMLParser::IsAllowedTextChar(uint8 uiChar)
{
	if ((uiChar == '&') || (uiChar == '>') || (uiChar == '<'))
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::Parse(void)
{
	ETristate	tResult;

	if (mbRefused)
	{
		return TRIERROR;
	}

	tResult = mcParser.SkipUTF8BOM();
	ReturnOnError(tResult);

	tResult = ParseProlog();
	ReturnOnError(tResult);

	//The comments before the root element are kept: they describe the file.
	tResult = ParseComments(true);
	ReturnOnError(tResult);

	tResult = ParseDocType();
	ReturnOnError(tResult);

	tResult = ParseComments(true);
	ReturnOnError(tResult);

	tResult = ParseElement();

	if (tResult != TRITRUE)
	{
		return TRIERROR;
	}
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::FailOnErrorReturnOnFalse(ETristate eResult, char* szExpected)
{
	CChars	szError;

	if (eResult == TRIERROR)
	{
		szError.Init("Expected [");
		szError.Append(szExpected);
		szError.Append("].  Got ");
		mcParser.AppendError(&szError);
		szError.Append('.');
		szError.AppendNewLine();
		mcParser.PrintPosition(&szError);
		mpcLogger->Warning(szError.Text());
		szError.Kill();
	}
	return eResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::FailAlways(ETristate eResult, const char* szExpected)
{
	CChars	szError;

	szError.Init("Expected [");
	szError.Append(szExpected);
	szError.Append("].");
	if (eResult == TRIERROR)
	{
		szError.Append("  Got ");
		mcParser.AppendError(&szError);
		szError.Append('.');
	}
	szError.AppendNewLine();
	mcParser.PrintPosition(&szError);
	mpcLogger->Warning(szError.Text());
	szError.Kill();

	return TRIERROR;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseVersion(void)
{
	ETristate	tResult;
	double		pfVersion;
	char		acQuote[2];

	tResult = mcParser.GetExactIdentifier("version");
	if (NotTrue(tResult))
	{
		return FailAlways(tResult, "version");
	}

	tResult = mcParser.GetExactCharacter('=', false);
	if (NotTrue(tResult))
	{
		return FailAlways(tResult, "=");
	}

	acQuote[0] = '\0';
	acQuote[1] = '\0';
	tResult = mcParser.GetHFOpeningQuote(acQuote);
	if (NotTrue(tResult))
	{
		return FailAlways(tResult, "'] or [\"");
	}

	tResult = mcParser.GetFloat(&pfVersion);
	if (NotTrue(tResult))
	{
		return FailAlways(tResult, "${float}");
	}

	tResult = mcParser.GetHFClosingQuote(acQuote[0]);
	if (NotTrue(tResult))
	{
		return FailAlways(tResult, acQuote);
	}

	mcProlog.SetVersion((float)pfVersion);

	if (pfVersion != 1.0f)
	{
		mpcLogger->Warning("Expected XML version equal to 1.0");
		return TRIERROR;
	}
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
// The prolog's encoding.  Without one the document is UTF-8, as XML says.
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseEncoding(void)
{
	ETristate		tResult;
	CChars			szEncoding;
	ECharEncoding	eEncoding;

	tResult = mcParser.GetExactIdentifier("encoding");
	if (tResult == TRIFALSE)
	{
		mcProlog.SetEncoding(CE_UTF_8);
		return TRITRUE;
	}
	ReturnOnError(tResult);

	szEncoding.Init();
	tResult = ParseValue(&szEncoding);
	if (tResult != TRITRUE)
	{
		szEncoding.Kill();
		return TRIERROR;
	}

	szEncoding.StripWhitespace();

	eEncoding = CCharEncoding::ParseEncoding(szEncoding.Text());
	szEncoding.Kill();

	mcProlog.SetEncoding(eEncoding);
	if (eEncoding == CE_NoSet || eEncoding == CE_Unkown)
	{
		return TRIERROR;
	}

	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseStandalone(void)
{
	ETristate	tResult;
	CChars		szStandalone;

	tResult = mcParser.GetExactIdentifier("standalone");
	if (tResult == TRIFALSE)
	{
		mcProlog.SetStandalone(true);
		return TRITRUE;
	}
	ReturnOnError(tResult);

	szStandalone.Init();
	tResult = ParseValue(&szStandalone);
	if (tResult != TRITRUE)
	{
		szStandalone.Kill();
		return TRIERROR;
	}

	szStandalone.StripWhitespace();
	if (szStandalone.EqualsIgnoreCase("yes"))
	{
		mcProlog.SetStandalone(true);
		szStandalone.Kill();
		return TRITRUE;
	}
	else if (szStandalone.EqualsIgnoreCase("no"))
	{
		mcProlog.SetStandalone(false);
		szStandalone.Kill();
		return TRITRUE;
	}
	else
	{
		szStandalone.Kill();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseProlog(void)
{
	ETristate	tResult;

	mcParser.PushPosition();
	tResult = mcParser.GetExactCharacterSequence("<?xml");
	if (tResult != TRITRUE)
	{
		mcParser.PopPosition();
		return tResult;
	}

	tResult = ParseVersion();
	if (tResult != TRITRUE)
	{
		mcParser.PopPosition();
		return TRIERROR;
	}

	tResult = ParseEncoding();
	if (tResult == TRIERROR)
	{
		mcParser.PopPosition();
		return TRIERROR;
	}

	tResult = ParseStandalone();
	if (tResult == TRIERROR)
	{
		mcParser.PopPosition();
		return TRIERROR;
	}

	tResult = mcParser.GetExactCharacterSequence("?>");
	if (tResult != TRITRUE)
	{
		mcParser.PopPosition();
		return TRIERROR;
	}
	mcParser.PassPosition();
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseIdentifier(CChars* pszIdentifier)
{
	ETristate	tResult;
	char*		psz;
	size		uiIdentifierLength;
	size		uiStringLength;

	mcParser.PushPosition();
	tResult = mcParser.GetIdentifier(NULL, 0, &uiIdentifierLength, true);
	mcParser.PopPosition();
	if (tResult != TRITRUE)
	{
		return tResult;
	}

	uiStringLength = pszIdentifier->Length();
	pszIdentifier->Append(' ', uiIdentifierLength);

	psz = pszIdentifier->Text(uiStringLength);
	tResult = mcParser.GetIdentifier(psz, uiIdentifierLength + 1, NULL, true);
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseValue(CChars* pszValue)
{
	ETristate		tResult;
	const char*		szStart;

	tResult = mcParser.GetExactCharacter('=', false);
	if (tResult != TRITRUE)
	{
		return FailAlways(tResult, "=");
	}

	mcParser.SkipWhitespace();
	szStart = mcParser.mszParserPos;
	tResult = mcParser.GetString(NULL, 0, NULL, false);
	ReturnOnError(tResult);
	if (tResult == TRIFALSE)
	{
		return FailAlways(tResult, "'] or [\"");
	}

	AppendDecodedValue(pszValue, szStart + 1, mcParser.mszParserPos - 1);
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces the predefined entities (&amp; &lt; &gt; &quot; &apos;) and
// character references (&#65; &#x41;) in an attribute value, as text
// between tags has them replaced.  An ampersand that starts none of these
// is kept.
//
//////////////////////////////////////////////////////////////////////////
void CXMLParser::AppendDecodedValue(CChars* pszValue, const char* szStart, const char* szEnd)
{
	const char*		pc;
	const char*		pcSemicolon;
	size			uiLength;
	uint32			uiCode;
	bool			bHex;
	const char*		pcDigit;
	bool			bValid;

	pc = szStart;
	while (pc < szEnd)
	{
		if (*pc != '&')
		{
			pszValue->Append(*pc);
			pc++;
			continue;
		}

		pcSemicolon = pc + 1;
		while ((pcSemicolon < szEnd) && (*pcSemicolon != ';') && (*pcSemicolon != '&'))
		{
			pcSemicolon++;
		}
		if ((pcSemicolon >= szEnd) || (*pcSemicolon != ';'))
		{
			pszValue->Append(*pc);
			pc++;
			continue;
		}

		uiLength = pcSemicolon - (pc + 1);
		if ((uiLength == 3) && (memcmp(pc + 1, "amp", 3) == 0))
		{
			pszValue->Append('&');
		}
		else if ((uiLength == 2) && (memcmp(pc + 1, "lt", 2) == 0))
		{
			pszValue->Append('<');
		}
		else if ((uiLength == 2) && (memcmp(pc + 1, "gt", 2) == 0))
		{
			pszValue->Append('>');
		}
		else if ((uiLength == 4) && (memcmp(pc + 1, "quot", 4) == 0))
		{
			pszValue->Append('"');
		}
		else if ((uiLength == 4) && (memcmp(pc + 1, "apos", 4) == 0))
		{
			pszValue->Append('\'');
		}
		else if ((uiLength >= 2) && (pc[1] == '#'))
		{
			bHex = (pc[2] == 'x') || (pc[2] == 'X');
			pcDigit = bHex ? pc + 3 : pc + 2;
			uiCode = 0;
			bValid = pcDigit < pcSemicolon;
			for (; (pcDigit < pcSemicolon) && bValid; pcDigit++)
			{
				if ((*pcDigit >= '0') && (*pcDigit <= '9'))
				{
					uiCode = uiCode * (bHex ? 16 : 10) + (*pcDigit - '0');
				}
				else if (bHex && (*pcDigit >= 'a') && (*pcDigit <= 'f'))
				{
					uiCode = uiCode * 16 + (*pcDigit - 'a' + 10);
				}
				else if (bHex && (*pcDigit >= 'A') && (*pcDigit <= 'F'))
				{
					uiCode = uiCode * 16 + (*pcDigit - 'A' + 10);
				}
				else
				{
					bValid = false;
				}
			}

			//Only single byte characters fit; anything else is kept as written.
			if (bValid && (uiCode > 0) && (uiCode < 256))
			{
				pszValue->Append((char)uiCode);
			}
			else
			{
				pszValue->AppendSubString(pc, pcSemicolon + 1);
			}
		}
		else
		{
			pszValue->AppendSubString(pc, pcSemicolon + 1);
		}
		pc = pcSemicolon + 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseStartTagOrEmptyTag(bool* pbStart, CChars* pszIdentifier)
{
	ETristate	tResult;
	ETristate	tEmpty;
	ETristate	tClosing;
	lsize		iLine;
	lsize		iColumn;

	mcParser.PushPosition();

	tResult =  mcParser.GetExactCharacter('<');
	if (tResult != TRITRUE)
	{
		mcParser.PopPosition();
		return TRIFALSE;
	}
	iLine = mcParser.Line();
	iColumn = mcParser.Column();

	tResult = ParseIdentifier(pszIdentifier);
	if (tResult != TRITRUE)
	{
		mcParser.PopPosition();
		return TRIFALSE;
	}

	tResult = BeginTag(mpcDoc, pszIdentifier->Text(), iLine, iColumn);
	if (tResult != TRITRUE)
	{
		mcParser.PopPosition();
		return TRIERROR;
	}

	for (;;)
	{
		tResult = ParseAttribute();
		if (tResult == TRIERROR)
		{
			mcParser.PopPosition();
			return TRIERROR;
		}
		if (tResult == TRIFALSE)
		{
			break;
		}
	}

	//Whitespace is allowed before the end of a tag: <Tag a="1" /> and <Tag >.  The / and > of an empty tag aren't apart.
	mcParser.SkipWhitespace();
	tEmpty =  mcParser.GetExactCharacter('/', false);
	if (tEmpty == TRIERROR)
	{
		mcParser.PopPosition();
		return TRIERROR;
	}
	else if (tEmpty == TRITRUE)
	{
		*pbStart = false;
	}
	else if (tEmpty == TRIFALSE)
	{
		*pbStart = true;
	}

	tClosing =  mcParser.GetExactCharacter('>', false);
	if (tClosing != TRITRUE)
	{
		mcParser.PopPosition();
		return TRIERROR;
	}

	if (!(*pbStart))
	{
		EndTag();
	}

	mcParser.PassPosition();
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseEndTag(char* szIdentifier)
{
	ETristate	tResult;
	CChars		szEndName;

	mcParser.PushPosition();

	tResult = mcParser.GetExactCharacterSequence("</");
	if (tResult != TRITRUE)
	{
		mcParser.PopPosition();
		return tResult;
	}

	szEndName.Init();
	tResult = ParseIdentifier(&szEndName);

	if (tResult != TRITRUE)
	{
		mcParser.PopPosition();
		szEndName.Kill();
		return TRIERROR;
	}

	if (!szEndName.Equals(szIdentifier))
	{
		mcParser.PopPosition();
		szEndName.Kill();
		return TRIERROR;
	}
	szEndName.Kill();

	tResult = mcParser.GetExactCharacter('>');
	if (tResult != TRITRUE)
	{
		mcParser.PopPosition();
		return TRIERROR;
	}

	EndTag();
	mcParser.PassPosition();
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseContent(void)
{
	ETristate	tResult;

	for (;;)
	{
		tResult = ParseComment(false);
		if (tResult == TRITRUE)
		{
			continue;
		}
		else if (tResult == TRIERROR)
		{
			return TRIERROR;
		}

		tResult = ParseElement();
		if (tResult == TRITRUE)
		{
			continue;
		}
		else if (tResult == TRIERROR)
		{
			return TRIERROR;
		}

		tResult = ParseText();
		if (tResult == TRITRUE)
		{
			continue;
		}
		else if (tResult == TRIERROR)
		{
			return TRIERROR;
		}

		tResult = ParseNamedReference();
		if (tResult == TRITRUE)
		{
			continue;
		}
		else if (tResult == TRIERROR)
		{
			return TRIERROR;
		}
		break;
	}
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseNamedReference(void)
{
	ETristate			tResult;
	CChars				szIdentifier;
	CMarkupNamedRef*	pcNamedRef;

	mcParser.SkipWhitespace();


	tResult = mcParser.GetExactCharacter('&', false);
	if (tResult == TRITRUE)
	{
		szIdentifier.Init();
		ParseIdentifier(&szIdentifier);
		if (!szIdentifier.Empty())
		{
			pcNamedRef = mpcCurrent->AppendNamedReference(szIdentifier.Text());
			pcNamedRef->SetLineAndColumn(mcParser.miLine, mcParser.miColumn);
			szIdentifier.Kill();
			tResult = mcParser.GetExactCharacter(';', false);
			if (tResult == TRIERROR)
			{
				return TRIERROR;
			}
			return TRITRUE;
		}
		else
		{
			szIdentifier.Kill();
			return TRIERROR;
		}
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseText(void)
{
	ETristate		tResult;
	CChars			szText;
	CMarkupText*	pcMarkupText;


	szText.Init();
	tResult = ParseText(&szText);
	if (tResult == TRITRUE)
	{
		if (!szText.IsWhitespace())
		{
			pcMarkupText = mpcCurrent->AppendText(szText.Text());
			pcMarkupText->SetLineAndColumn(mcParser.miLine, mcParser.miColumn);
		}
		szText.Kill();
		return TRITRUE;
	}
	szText.Kill();
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseComment(bool bKeep)
{
	ETristate	tResult;
	const char*	szText;

	mcParser.PushPosition();
	tResult = mcParser.GetExactCharacterSequence("<!--");
	if (tResult != TRITRUE)
	{
		mcParser.PopPosition();
		return TRIFALSE;
	}

	//Nested comments aren't allowed but we should still fail gracefully on them.
	szText = mcParser.mszParserPos;
	tResult = mcParser.FindExactCharacterSequence("-->");
	if (tResult != TRITRUE)
	{
		mcParser.PopPosition();
		return TRIERROR;
	}

	if (bKeep && mpcDoc)
	{
		mpcDoc->AddComment(szText, (lsize)(mcParser.mszParserPos - szText));
	}
	mcParser.GetExactCharacterSequence("-->");
	mcParser.PassPosition();
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseComments(bool bKeep)
{
	ETristate tResult;

	for (;;)
	{
		tResult = ParseComment(bKeep);
		if (tResult == TRIERROR)
		{
			return TRIERROR;
		}
		else if (tResult == TRIFALSE)
		{
			return TRITRUE;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseElement(void)
{
	bool		bStart;
	ETristate	tResult;
	CChars		szIdentifier;

	mcParser.PushPosition();

	szIdentifier.Init();
	tResult = ParseStartTagOrEmptyTag(&bStart, &szIdentifier);
	if (tResult != TRITRUE)
	{
		szIdentifier.Kill();
		mcParser.PopPosition();
		if (tResult == TRIERROR)
		{
			return TRIERROR;
		}
		else
		{
			return TRIFALSE;
		}
	}

	if (bStart)
	{
		tResult = ParseContent();
		if (tResult == TRIERROR)
		{
			szIdentifier.Kill();
			mcParser.PopPosition();
			return TRIERROR;
		}

		tResult = ParseEndTag(szIdentifier.Text());
		if (tResult != TRITRUE)
		{
			szIdentifier.Kill();
			mcParser.PopPosition();
			return TRIERROR;
		}
	}

	szIdentifier.Kill();
	mcParser.PassPosition();
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseAttribute(void)
{
	CChars		szIdentifier;
	CChars		szValue;
	ETristate	tResult;
	bool		bResult;

	szIdentifier.Init();
	tResult = ParseIdentifier(&szIdentifier);
	if (tResult != TRITRUE)
	{
		szIdentifier.Kill();
		if (tResult == TRIERROR)
		{
			return TRIERROR;
		}
		else
		{
			return TRIFALSE;
		}
	}

	szValue.Init();
	tResult = ParseValue(&szValue);
	if (tResult != TRITRUE)
	{
		szValue.Kill();
		szIdentifier.Kill();
		return TRIERROR;
	}
	bResult = mpcCurrent->AddStringAttribute(szIdentifier.Text(), szValue.Text(), false);

	szValue.Kill();
	szIdentifier.Kill();

	if (!bResult)
	{
		return TRIERROR;
	}
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseText(CChars* pszText)
{
	char		c;
	ETristate	tResult;
	size		i;

	for (i = 0;; i++)
	{
		tResult = mcParser.GetCharacter(&c);
		if (tResult != TRITRUE)
		{
			if (i == 0)
			{
				return TRIFALSE;
			}
			return TRITRUE;
		}

		if (IsAllowedTextChar(c))
		{
			pszText->Append(c);
		}
		else
		{
			if (c == '&')
			{
				mcParser.PushPosition();
				tResult = ParseTextReplacement(pszText);
				if (tResult == TRIERROR)
				{
					mcParser.PopPosition();
					return TRIERROR;
				}
				else if (tResult == TRIFALSE)
				{
					mcParser.PopPosition();
					mcParser.StepLeft();
					if (i == 0)
					{
						return TRIFALSE;
					}
					return TRITRUE;
				}
				mcParser.PassPosition();
			}
			else
			{
				mcParser.StepLeft();
				if (i == 0)
				{
					return TRIFALSE;
				}
				return TRITRUE;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseTextReplacement(CChars* pszText)
{
	ETristate	tResult;

	tResult = mcParser.GetExactCaseInsensitiveCharacterSequence("amp");
	if (tResult == TRITRUE)
	{
		pszText->Append('&');
	}
	else if (tResult == TRIERROR)
	{
		return TRIERROR;
	}
	else
	{
		tResult = mcParser.GetExactCaseInsensitiveCharacterSequence("gt");
		if (tResult == TRITRUE)
		{
			pszText->Append('>');
		}
		else if (tResult == TRIERROR)
		{
			return TRIERROR;
		}
		else
		{
			tResult = mcParser.GetExactCaseInsensitiveCharacterSequence("lt");
			if (tResult == TRITRUE)
			{
				pszText->Append('<');
			}
			else if (tResult == TRIERROR)
			{
				return TRIERROR;
			}
			else
			{
				tResult = mcParser.GetExactCaseInsensitiveCharacterSequence("apos");
				if (tResult == TRITRUE)
				{
					pszText->Append('\'');
				}
				else if (tResult == TRIERROR)
				{
					return TRIERROR;
				}
				else
				{
					tResult = mcParser.GetExactCaseInsensitiveCharacterSequence("quot");
					if (tResult == TRITRUE)
					{
						pszText->Append('"');
					}
					else
					{
						return TRIFALSE;
					}
				}
			}
		}
	}
	tResult = mcParser.GetExactCharacter(';', false);
	if (tResult == TRIERROR)
	{
		return TRIERROR;
	}
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseDocType(void)
{
	ETristate	tResult;
	CChars		szRootName;

	tResult = mcParser.GetExactCaseInsensitiveCharacterSequence("<!DOCTYPE");
	ReturnOnErrorAndFalse(tResult);

	szRootName.Init();
	tResult = ParseIdentifier(&szRootName);
	if (tResult == TRIERROR)
	{
		szRootName.Kill();
		return TRIERROR;
	}
	else if (tResult == TRIFALSE)
	{
		szRootName.Kill();
		return TRIERROR;
	}

	tResult = mcParser.GetExactCaseInsensitiveCharacterSequence("SYSTEM");
	if (tResult == TRIERROR)
	{
		szRootName.Kill();
		return TRIERROR;
	}
	else if (tResult == TRITRUE)
	{
		tResult = mcParser.GetString(NULL, 0);
		if (tResult == TRIERROR)
		{
			szRootName.Kill();
			return TRIERROR;
		}
		else if (tResult == TRIFALSE)
		{
			szRootName.Kill();
			return TRIERROR;
		}
	}

	tResult = mcParser.GetExactCharacter('[');
	if (tResult == TRIERROR)
	{
		szRootName.Kill();
		return TRIERROR;
	}
	else if (tResult == TRITRUE)
	{
		tResult = ParseEntities();
		if (tResult == TRIERROR)
		{
			szRootName.Kill();
			return TRIERROR;
		}

		tResult = mcParser.GetExactCharacter(']');
		if ((tResult == TRIERROR) || (tResult == TRIFALSE))
		{
			szRootName.Kill();
			return TRIERROR;
		}
	}

	tResult = mcParser.GetExactCharacter('>');
	if ((tResult == TRIERROR) || (tResult == TRIFALSE))
	{
		szRootName.Kill();
		return TRIERROR;
	}

	szRootName.Kill();
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseEntities(void)
{
	ETristate	tResult;

	for (;;)
	{
		tResult = ParseEntity();
		if (tResult == TRIERROR)
		{
			return TRIERROR;
		}
		else if (tResult == TRIFALSE)
		{
			break;
		}
	}
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseEntity(void)
{
	ETristate	tResult;
	CChars		szEntityName;
	bool		bSystem;
	size		iLength;
	CChars		szContent;

	tResult = mcParser.GetExactCaseInsensitiveCharacterSequence("<!ENTITY");
	if (tResult == TRIERROR)
	{
		return TRIERROR;
	}
	else if (tResult == TRIFALSE)
	{
		return TRIFALSE;
	}

	szEntityName.Init();
	tResult = ParseIdentifier(&szEntityName);
	if (tResult == TRIERROR)
	{
		szEntityName.Kill();
		return TRIERROR;
	}
	else if (tResult == TRIFALSE)
	{
		szEntityName.Kill();
		return TRIERROR;
	}

	bSystem = false;
	tResult = mcParser.GetExactCaseInsensitiveCharacterSequence("SYSTEM");
	if (tResult == TRIERROR)
	{
		szEntityName.Kill();
		return TRIERROR;
	}
	else if (tResult == TRITRUE)
	{
		bSystem = true;
	}

	mcParser.PushPosition();
	tResult = mcParser.GetString(NULL, 0, &iLength);
	mcParser.PopPosition();
	if (tResult != TRITRUE)
	{
		szEntityName.Kill();
		return TRIERROR;
	}

	szContent.InitLength(iLength);
	mcParser.GetString(szContent.Text(), iLength + 1);

	if (bSystem)
	{
		tResult = ParseExternalEntity(szEntityName.Text(), szContent.Text());
	}
	else
	{
		tResult = ParseInternalEntity(szEntityName.Text(), szContent.Text());
	}

	if (tResult == TRITRUE)
	{
		tResult = mcParser.GetExactCharacter('>');
	}
	if ((tResult == TRIERROR) || (tResult == TRIFALSE))
	{
		szContent.Kill();
		szEntityName.Kill();
		return TRIERROR;
	}

	szContent.Kill();
	szEntityName.Kill();
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseExternalEntity(char* szName, char* szContent)
{
	CTextParser		cParser;
	ETristate		tResult;
	EXMLEntityType	eType;
	CXMLEntity*		pcEntity;

	cParser.Init(szContent);
	tResult = cParser.GetExactCaseInsensitiveCharacterSequence("file:");
	if (tResult == TRIERROR)
	{
		cParser.Kill();
		return TRIERROR;
	}
	if (tResult == TRIFALSE)
	{
		eType = XET_External;
	}
	else
	{
		eType = XET_ExternalFile;
	}

	pcEntity = macEntities.Add();
	pcEntity->Init(szName, cParser.mszParserPos, eType);

	cParser.Kill();
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CXMLParser::ParseInternalEntity(char* szName, char* szContent)
{
	CXMLEntity*		pcEntity;

	pcEntity = macEntities.Add();
	pcEntity->Init(szName, szContent, XET_Internal);
	return TRITRUE;
}

