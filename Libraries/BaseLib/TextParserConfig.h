#ifndef __TEXT_PARSER_CONFIG_H__
#define __TEXT_PARSER_CONFIG_H__
#include "ErrorTypes.h"
#include "PrimitiveTypes.h"


class CTextParser;


typedef void(*TextParserSkipWhitespace)(CTextParser*);
typedef ETristate(*TextParserParseString)(CTextParser*, char*, size*);
typedef ETristate (*TextParserParseExactIdentifier)(CTextParser*, const char*);
typedef ETristate (*TextParserParseIdentifier)(CTextParser*, char*, size*);


//How a text parser skips white space and reads strings and identifiers.
struct STextParserConfig
{
	TextParserSkipWhitespace		fSkipWhitespace;
	TextParserParseString			fParseString;
	TextParserParseExactIdentifier	fParseExactIdentifier;
	TextParserParseIdentifier		fParseIdentifier;

	void	Init(TextParserSkipWhitespace pfSkipWhitespace, TextParserParseString pfParseString, TextParserParseExactIdentifier pfParseExactIdentifier, TextParserParseIdentifier pfParseIdentifier);
};


#endif // __TEXT_PARSER_CONFIG_H__

