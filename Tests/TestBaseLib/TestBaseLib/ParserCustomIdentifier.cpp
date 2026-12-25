#include "BaseLib/TextParser.h"
#include "ParserCustomIdentifier.h"


ETristate GetCustomIdentifierCharacter(CTextParser* pcTextParser, char* pc, bool bFirst);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate ParseCustomIdentifier(CTextParser* pcTextParser, char* szIdentifier, size* piLength)
{
	return ParseIdentifierWith(pcTextParser, szIdentifier, piLength, GetCustomIdentifierCharacter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate GetCustomIdentifierCharacter(CTextParser* pcTextParser, char* pc, bool bFirst)
{
	char	cCurrent;

	if (!pcTextParser->IsOutside())
	{
		cCurrent = pcTextParser->Current();
		*pc = cCurrent;
		//The first character of an identifier must be one of these...
		if  (cCurrent == '$')
		{
			pcTextParser->StepRight();
			return TRITRUE;
		}

		//Additional characters can also be...
		if (!bFirst)
		{
			if ((cCurrent >= '0') && (cCurrent <= '9'))
			{
				pcTextParser->StepRight();
				return TRITRUE;
			}
		}
		return TRIFALSE;
	}
	else
	{
		pcTextParser->SetErrorEndOfFile();
		return TRIERROR;
	}
}

