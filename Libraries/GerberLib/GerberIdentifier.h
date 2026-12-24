#ifndef __GERBER_IDENTIFIER_H__
#define __GERBER_IDENTIFIER_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/TextParserConfig.h"


ETristate ParseGerberExactIdentifierUnset(CTextParser* pcTextParser, const char* szIdentifier);

ETristate ParseGerberIdentifier(CTextParser* pcTextParser, char* szIdentifier, size* piLength);
ETristate ParseGerberMacroVariable(CTextParser* pcTextParser, char* szIdentifier, size* piLength);


#endif // __GERBER_IDENTIFIER_H__

