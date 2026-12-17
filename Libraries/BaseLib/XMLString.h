#ifndef __XML_STRING_H__
#define __XML_STRING_H__
#include "PrimitiveTypes.h"
#include "TextParserConfig.h"


ETristate ParseXMLTextString(CTextParser* pcTextParser, char* szString, size* piLength);
ETristate ParseXMLValueString(CTextParser* pcTextParser, char* szString, size* piLength);
ETristate ParseXMLStringUnset(CTextParser* pcTextParser, char* szString, size* piLength);


#endif // __XML_STRING_H__

