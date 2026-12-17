#ifndef __GERBER_STRING_H__
#define __GERBER_STRING_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/TextParserConfig.h"


ETristate ParseGerberEscapeCharacter(CTextParser* pcTextParser, char* szUTF8, size* puiLength);
ETristate ParseGerberCommentString(CTextParser* pcTextParser, char* szString, size* piLength);
ETristate ParseGerberFieldString(CTextParser* pcTextParser, char* szString, size* piLength);
ETristate ParseGerberStringUnset(CTextParser* pcTextParser, char* szString, size* piLength);


#endif // __GERBER_STRING_H__

