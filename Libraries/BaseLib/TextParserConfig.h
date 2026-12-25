#ifndef __TEXT_PARSER_CONFIG_H__
#define __TEXT_PARSER_CONFIG_H__
#include "ErrorTypes.h"
#include "PrimitiveTypes.h"


class CTextParser;


typedef void(*TextParserSkipWhitespace)(CTextParser*);
typedef ETristate(*TextParserParseString)(CTextParser*, char*, size*);
typedef ETristate (*TextParserParseExactIdentifier)(CTextParser*, const char*);
typedef ETristate (*TextParserParseIdentifier)(CTextParser*, char*, size*);
typedef ETristate (*TextParserIdentifierCharacter)(CTextParser* pcTextParser, char* pc, bool bFirst);	//Whether the character at the parser is an identifier's (its first, bFirst): TRITRUE, the parser past it and *pc it.


//How a text parser skips white space and reads strings and identifiers.
struct STextParserConfig
{
	TextParserSkipWhitespace		fSkipWhitespace;
	TextParserParseString			fParseString;
	TextParserParseExactIdentifier	fParseExactIdentifier;
	TextParserParseIdentifier		fParseIdentifier;

	void	Init(TextParserSkipWhitespace pfSkipWhitespace, TextParserParseString pfParseString, TextParserParseExactIdentifier pfParseExactIdentifier, TextParserParseIdentifier pfParseIdentifier);
};


//Past spaces, tabs and line ends, for a language with no comments: what JSON's and Gerber's SkipWhitespace call.
void SkipWhitespaceAndFeeds(CTextParser* pcTextParser);

//An identifier whose characters are those fCharacter takes: what a language's own ParseIdentifier and ParseExactIdentifier call.
ETristate ParseExactIdentifierWith(CTextParser* pcTextParser, const char* szIdentifier, TextParserIdentifierCharacter fCharacter);
ETristate ParseIdentifierWith(CTextParser* pcTextParser, char* szIdentifier, size* piLength, TextParserIdentifierCharacter fCharacter);


#endif // __TEXT_PARSER_CONFIG_H__

