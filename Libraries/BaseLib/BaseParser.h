#ifndef __BASE_PARSER_H__
#define __BASE_PARSER_H__
#include "TextParser.h"
#include "Logger.h"
#include "BaseParserString.h"


class CMarkupTag;
//What the XML, JSON and YAML parsers share: the text, the tag and the errors.
//Design page: Docs/libraries/baselib/parsers-and-markup.md
class CBaseParser
{
protected:
	CTextParser		mcParser;
	CChars			mszFilename;
	CLogger*		mpcLogger;
	CMarkupTag*		mpcCurrent;

public:
	void		Init(const char* szText, lsize iTextLen, const char* szFileName, CLogger* pcLogger, TextParserSkipWhitespace pfSkipWhitespace, TextParserParseString pfParseString, TextParserParseExactIdentifier pfParseExactIdentifier, TextParserParseIdentifier pfParseIdentifier);
	void		Init(const char* szText, const char* szFileName, CLogger* pcLogger, TextParserSkipWhitespace pfSkipWhitespace, TextParserParseString pfParseString, TextParserParseExactIdentifier pfParseExactIdentifier, TextParserParseIdentifier pfParseIdentifier);
	void		Kill(void);

protected:
	ETristate	Error(const char* szError);
	ETristate	GetString(SBaseParserString* psString, bool bSkipWhitespace);

	ETristate	AddStringAttribute(const char* szElementName, const char* szString, bool bAllowDuplicates);
	ETristate	AddNumberAttribute(const char* szElementName, CNumber* pcNumber, bool bAllowDuplicates);
	ETristate	AddBooleanAttribute(const char* szElementName, bool bValue, bool bAllowDuplicates);
	ETristate	AddNullAttribute(const char* szElementName, bool bAllowDuplicates);
};


#endif // __BASE_PARSER_H__

