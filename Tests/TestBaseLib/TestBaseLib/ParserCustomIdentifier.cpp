#include "BaseLib/PointerFunctions.h"
#include "BaseLib/TextParser.h"
#include "BaseLib/Logger.h"
#include "ParserCustomIdentifier.h"


ETristate GetCustomIdentifierCharacter(CTextParser* pcTextParser, char* pc, bool bFirst);


//////////////////////////////////////////////////////////////////////////
//
//
/////////////////////////////////////////////////////////////////////////
ETristate ParseCustomExactIdentifier(CTextParser* pcTextParser, const char* szIdentifier)
{
	char		cCurrent;
	size		iPos;
	ETristate	tResult;

	iPos = 0;
	pcTextParser->PushPosition();

	//Make sure we're not off the end of the file.
	if (pcTextParser->IsOutside())
	{
		pcTextParser->PopPosition();
		pcTextParser->SetErrorEndOfFile();
		return TRIERROR;
	}

	for (;;)
	{
		if (szIdentifier[iPos] == 0)
		{
			//Got all the way to the NULL character.
			//If there are additional identifier characters then we do not have the right identifier.
			if (!pcTextParser->IsOutside())
			{
				tResult = GetCustomIdentifierCharacter(pcTextParser, &cCurrent, iPos == 0);
				if (tResult == TRITRUE)
				{
					//Put the parser back where it was.
					pcTextParser->PopPosition();
					return TRIFALSE;
				}
			}
			pcTextParser->PassPosition();
			return TRITRUE;
		}

		if (!pcTextParser->IsOutside())
		{
			cCurrent = pcTextParser->Current();
			if (cCurrent == szIdentifier[iPos])
			{
				pcTextParser->StepRight();
				iPos++;
			}
			else
			{
				//Put the parser back where it was.
				pcTextParser->PopPosition();
				return TRIFALSE;
			}
		}
		else
		{
			//Put the parser back where it was.
			pcTextParser->PopPosition();
			return TRIFALSE;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate ParseCustomIdentifier(CTextParser* pcTextParser, char* szIdentifier, size* piLength)
{
	char		c;
	bool		bFirst;
	size		iPos;
	ETristate	tResult;

	bFirst = true;
	iPos = 0;
	pcTextParser->PushPosition();

	//Make sure we're not off the end of the file.
	if (pcTextParser->IsOutside())
	{
		pcTextParser->PopPosition();
		pcTextParser->SetErrorEndOfFile();
		return TRIERROR;
	}

	for (;;)
	{
		if (!pcTextParser->IsOutside())
		{
			tResult = GetCustomIdentifierCharacter(pcTextParser, &c, bFirst);
			if (tResult != TRITRUE)
			{
				if (bFirst)
				{
					if (szIdentifier)
					{
						szIdentifier[iPos] = 0;
					}

					pcTextParser->PopPosition();
					return TRIFALSE;
				}
				else
				{
					if (szIdentifier)
					{
						szIdentifier[iPos] = 0;
					}

					pcTextParser->PassPosition();

					SafeAssign(piLength, iPos);
					return TRITRUE;
				}
			}
			else
			{
				if (szIdentifier)
				{
					szIdentifier[iPos] = c;
				}
			}
		}
		else
		{
			if (bFirst)
			{
				pcTextParser->PopPosition();
				pcTextParser->SetErrorEndOfFile();
				return TRIERROR;
			}
			else
			{
				if (szIdentifier)
				{
					szIdentifier[iPos] = 0;
				}

				pcTextParser->PassPosition();

				SafeAssign(piLength, iPos);
				return TRITRUE;
			}
		}
		bFirst = false;
		iPos++;
	}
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

