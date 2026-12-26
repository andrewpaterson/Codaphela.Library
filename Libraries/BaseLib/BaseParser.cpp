#include "MarkupDoc.h"
#include "MarkupTag.h"
#include "Memory32.h"
#include "BaseParser.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseParser::Init(const char* szText, lsize iTextLen, const char* szFileName, CLogger* pcLogger, TextParserSkipWhitespace pfSkipWhitespace, TextParserParseString pfParseString, TextParserParseExactIdentifier pfParseExactIdentifier, TextParserParseIdentifier pfParseIdentifier)
{
	STextParserConfig	sConfig;

	sConfig.Init(pfSkipWhitespace, pfParseString, pfParseExactIdentifier, pfParseIdentifier);

	mbRefused = !mcParser.Init(szText, iTextLen, &sConfig);
	mszFilename.Init(szFileName);
	mpcLogger = pcLogger;
	mpcCurrent = NULL;
	muiDepth = 0;
	muiMaxDepth = PARSER_MAX_DEPTH;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseParser::Init(const char* szText, const char* szFileName, CLogger* pcLogger, TextParserSkipWhitespace pfSkipWhitespace, TextParserParseString pfParseString, TextParserParseExactIdentifier pfParseExactIdentifier, TextParserParseIdentifier pfParseIdentifier)
{
	lsize	uiLength;

	uiLength = (szText != NULL) ? (lsize)strlen32(szText) : (lsize)0;

	Init(szText, uiLength, szFileName, pcLogger, pfSkipWhitespace, pfParseString, pfParseExactIdentifier, pfParseIdentifier);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseParser::Kill(void)
{
	mszFilename.Kill();
	mcParser.Kill();

	mpcLogger = NULL;
	mpcCurrent = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Each open tag is another call of the parser's, so how many there may be is
// limited: enough of them would overflow the stack.
//
//////////////////////////////////////////////////////////////////////////
ETristate CBaseParser::BeginTag(CMarkupDoc* pcDoc, const char* szName, lsize uiLine, lsize uiColumn)
{
	CChars	sz;

	if (muiDepth >= muiMaxDepth)
	{
		sz.Init("Nested more than ");
		sz.Append(muiMaxDepth);
		sz.Append(" deep");
		Error(sz.Text());
		sz.Kill();
		return TRIERROR;
	}
	if ((mpcCurrent == NULL) && (pcDoc->GetRootTag() != NULL))
	{
		return Error("The document has a root tag already");
	}

	mpcCurrent = pcDoc->AppendTag(mpcCurrent, szName, uiLine, uiColumn);
	muiDepth++;
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseParser::EndTag(void)
{
	mpcCurrent = mpcCurrent->mpcParent;
	muiDepth--;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CBaseParser::GetString(SBaseParserString* psString, bool bSkipWhitespace)
{
	ETristate	tResult;
	size		iLength;

	mcParser.PushPosition();
	if (bSkipWhitespace)
	{
		mcParser.SkipWhitespace();
	}

	tResult = mcParser.GetString(NULL, 0, &iLength, false);
	mcParser.PopPosition();
	if (tResult != TRITRUE)
	{
		return tResult;
	}

	psString->szString.InitLength(iLength);
	if (psString->szString.Length() != iLength)
	{
		return TRIERROR;
	}

	if (bSkipWhitespace)
	{
		mcParser.SkipWhitespace();
	}

	psString->uiLine = mcParser.Line();
	psString->uiColumn = mcParser.Column();
	mcParser.GetString(psString->szString.Text(), iLength + 1, NULL, false);
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CBaseParser::Error(const char* szError)
{
	return LogParserError(&mcParser, __METHOD__, &mszFilename, szError, mpcLogger);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CBaseParser::AddStringAttribute(const char* szElementName, const char* szString, bool bAllowDuplicates)
{
	bool	bNoName;
	bool	bResult;

	bNoName = StrEmpty(szElementName);
	if (bNoName)
	{
		bResult = mpcCurrent->AddStringAttribute(szString);
	}
	else
	{
		bResult = mpcCurrent->AddStringAttribute(szElementName, szString, bAllowDuplicates);
	}

	ReturnErrorOnFalse(bResult);
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CBaseParser::AddNumberAttribute(const char* szElementName, CNumber* pcNumber, bool bAllowDuplicates)
{
	bool	bNoName;
	bool	bResult;

	bNoName = StrEmpty(szElementName);
	if (bNoName)
	{
		bResult = mpcCurrent->AddNumberAttribute(pcNumber);
	}
	else
	{
		bResult = mpcCurrent->AddNumberAttribute(szElementName, pcNumber, bAllowDuplicates);
	}

	ReturnErrorOnFalse(bResult);
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CBaseParser::AddNullAttribute(const char* szElementName, bool bAllowDuplicates)
{
	bool	bNoName;
	bool	bResult;

	bNoName = StrEmpty(szElementName);
	if (bNoName)
	{
		bResult = mpcCurrent->AddNullAttribute();
	}
	else
	{
		bResult = mpcCurrent->AddNullAttribute(szElementName, bAllowDuplicates);
	}

	ReturnErrorOnFalse(bResult);
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CBaseParser::AddBooleanAttribute(const char* szElementName, bool bValue, bool bAllowDuplicates)
{
	bool	bNoName;
	bool	bResult;

	bNoName = StrEmpty(szElementName);
	if (bNoName)
	{
		bResult = mpcCurrent->AddBooleanAttribute(bValue);
	}
	else
	{
		bResult = mpcCurrent->AddBooleanAttribute(szElementName, bValue, bAllowDuplicates);
	}

	ReturnErrorOnFalse(bResult);
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
// Logs szError with where pcParser is in its text, and sets the parser's error to a syntax error.  TRIERROR always.
//
//////////////////////////////////////////////////////////////////////////
ETristate LogParserError(CTextParser* pcParser, const char* szMethod, CChars* pszFilename, const char* szError, CLogger* pcLogger)
{
	CChars			sz;
	SLogConfig		sLogConfig;

	sz.Init(pszFilename);
	sz.Append('(');
	sz.Append(pcParser->Line());
	sz.Append(',');
	sz.Append(pcParser->Column());
	sz.Append("): ");
	sz.Append(szError);
	sz.AppendNewLine();
	pcParser->GetLineLocationMarkerString(&sz);

	//After the message is made: finding the line sets the error too, to an end of file past the text's end.
	pcParser->SetErrorSyntaxError();
	pcLogger->GetConfig(&sLogConfig);
	pcLogger->SetBreakOnError(false);
	pcLogger->Error2(szMethod, " ", sz.Text(), NULL);
	pcLogger->SetConfig(&sLogConfig);
	sz.Kill();
	return TRIERROR;
}

