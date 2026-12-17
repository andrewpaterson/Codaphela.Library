#ifndef __JSON_IDENTIFIER_H__
#define __JSON_IDENTIFIER_H__
#include "PrimitiveTypes.h"
#include "TextParserConfig.h"


ETristate ParseJSONExactIdentifier(CTextParser* pcTextParser, const char* szIdentifier);
ETristate ParseJSONIdentifier(CTextParser* pcTextParser, char* szIdentifier, size* piLength);


#endif // __JSON_IDENTIFIER_H__

