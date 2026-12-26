#ifndef __BASE_PARSER_H__
#define __BASE_PARSER_H__
#include "TextParser.h"
#include "Logger.h"
#include "BaseParserString.h"


//How deep a text may nest unless its parser is given another limit.  Each level is a call or more of the parser's.
#ifdef __W65C816__
#define PARSER_MAX_DEPTH	32	//All of its stack, in bank 0, holds between 200 and 256 levels.
#else
#define PARSER_MAX_DEPTH	256
#endif // __W65C816__


class CMarkupTag;
class CMarkupDoc;
//What the XML, JSON and YAML parsers share: the text, the tag and how deep it is.
//Design page: Docs/libraries/baselib/parsers-and-markup.md
class CBaseParser
{
protected:
	CTextParser		mcParser;
	bool			mbRefused;		//The text parser refused the text.
	CChars			mszFilename;
	CLogger*		mpcLogger;
	CMarkupTag*		mpcCurrent;
	size			muiDepth;		//How many tags are open.
	size			muiMaxDepth;	//More than this many is an error.

public:
	void		Init(const char* szText, lsize iTextLen, const char* szFileName, CLogger* pcLogger, TextParserSkipWhitespace pfSkipWhitespace, TextParserParseString pfParseString, TextParserParseExactIdentifier pfParseExactIdentifier, TextParserParseIdentifier pfParseIdentifier);
	void		Init(const char* szText, const char* szFileName, CLogger* pcLogger, TextParserSkipWhitespace pfSkipWhitespace, TextParserParseString pfParseString, TextParserParseExactIdentifier pfParseExactIdentifier, TextParserParseIdentifier pfParseIdentifier);
	void		Kill(void);

protected:
	ETristate	Error(const char* szError);
	ETristate	BeginTag(CMarkupDoc* pcDoc, const char* szName, lsize uiLine, lsize uiColumn);
	void		EndTag(void);
	ETristate	GetString(SBaseParserString* psString, bool bSkipWhitespace);

	ETristate	AddStringAttribute(const char* szElementName, const char* szString, bool bAllowDuplicates);
	ETristate	AddNumberAttribute(const char* szElementName, CNumber* pcNumber, bool bAllowDuplicates);
	ETristate	AddBooleanAttribute(const char* szElementName, bool bValue, bool bAllowDuplicates);
	ETristate	AddNullAttribute(const char* szElementName, bool bAllowDuplicates);
};


ETristate	LogParserError(CTextParser* pcParser, const char* szMethod, CChars* pszFilename, const char* szError, CLogger* pcLogger);


#endif // __BASE_PARSER_H__

