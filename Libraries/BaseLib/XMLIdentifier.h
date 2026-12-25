#ifndef __XML_IDENTIFIER_H__
#define __XML_IDENTIFIER_H__
#include "PrimitiveTypes.h"
#include "TextParserConfig.h"


ETristate ParseXMLExactIdentifier(CTextParser* pcTextParser, const char* szIdentifier);
ETristate ParseXMLIdentifier(CTextParser* pcTextParser, char* szIdentifier, size* piLength);
ETristate GetXMLIdentifierCharacter(CTextParser* pcTextParser, char* pc, bool bFirst);


#endif // __XML_IDENTIFIER_H__

