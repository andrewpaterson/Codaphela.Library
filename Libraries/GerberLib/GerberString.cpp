#include "BaseLib/PointerFunctions.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextParser.h"
#include "BaseLib/Logger.h"
#include "GerberString.h"


ETristate ParseGerberString(CTextParser* pcTextParser, char* szString, size* piLength, char* szEndCharacters);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate ParseGerberCommentString(CTextParser* pcTextParser, char* szString, size* piLength)
{
	return ParseGerberString(pcTextParser, szString, piLength, "*");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate ParseGerberFieldString(CTextParser* pcTextParser, char* szString, size* piLength)
{
	return ParseGerberString(pcTextParser, szString, piLength, "*,");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate ParseGerberStringUnset(CTextParser* pcTextParser, char* szString, size* piLength)
{
	gcLogger.Error2(__METHOD__, " Gerber String Parser not set.", NULL);
	return TRIERROR;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate ParseGerberString(CTextParser* pcTextParser, char* szString, size* piLength, char* szEndCharacters)
{
	size		iPos;
	char		cCurrent;
	ETristate	tResult;
	char		szEscape[4];
	size		uiEscapeLength;
	size		i;
	size		uiNumEndCharacters;

	uiNumEndCharacters = strlen(szEndCharacters);
	if (!pcTextParser->IsOutside())
	{
		iPos = 0;
		for (;;)
		{
			if (!pcTextParser->IsOutside())
			{
				pcTextParser->PushPosition();
				for (i = 0; i < uiNumEndCharacters; i++)
				{
					tResult = pcTextParser->GetExactCharacter(szEndCharacters[i], false);
					if (tResult == TRITRUE)
					{
						if (szString)
						{
							szString[iPos] = 0;
						}

						pcTextParser->PassPosition();

						SafeAssign(piLength, iPos);
						return TRITRUE;
					}
					else if (tResult == TRIERROR)
					{
						pcTextParser->PopPosition();
						return TRIFALSE;
					}
				}

				tResult = ParseGerberEscapeCharacter(pcTextParser, szEscape, &uiEscapeLength);
				if (tResult == TRITRUE)
				{
					if (szString)
					{
						memcpy(&szString[iPos], szEscape, uiEscapeLength);
					}
					iPos += uiEscapeLength;

					pcTextParser->PassPosition();
				}
				else if (tResult == TRIERROR)
				{
					pcTextParser->PopPosition();
					return TRIFALSE;
				}
				else if (tResult == TRIFALSE)
				{
					tResult = pcTextParser->GetCharacter(&cCurrent);
					if (tResult == TRIERROR)
					{
						pcTextParser->PopPosition();
						return TRIFALSE;
					}

					if (szString)
					{
						szString[iPos] = cCurrent;
					}
					iPos++;

					pcTextParser->PassPosition();
				}
			}
			else
			{
				//This has never been tested.
				pcTextParser->SetErrorSyntaxError();
				return TRIERROR;
			}
		}

	}
	else
	{
		pcTextParser->SetErrorEndOfFile();
		return TRIERROR;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate ParseGerberEscapeCharacter(CTextParser* pcTextParser, char* szUTF8, size* puiLength)
{
	ETristate	tResult;
	uint64		ulli;
	uint16		uiNumDigits;
	uint16		uiMaxDigits;

	//\\uXXXX is a 16 bit and \\UXXXXXXXX a 32 bit Unicode code point.  Strings are UTF-8.  3.4.3
	tResult = pcTextParser->GetExactCharacterSequence("\\u", false);
	ReturnOnError(tResult);

	if (tResult == TRITRUE)
	{
		uiMaxDigits = 4;
	}
	else
	{
		tResult = pcTextParser->GetExactCharacterSequence("\\U", false);
		ReturnOnErrorAndFalse(tResult);

		uiMaxDigits = 8;
	}

	tResult = pcTextParser->GetHexadecimalPart(&ulli, &uiNumDigits, uiMaxDigits);
	ReturnOnError(tResult);
	ReturnErrorOnFalse(tResult);

	if ((ulli > 0x10FFFF) || ((ulli >= 0xD800) && (ulli <= 0xDFFF)))
	{
		//Surrogates are not characters.
		return TRIERROR;
	}
	*puiLength = EncodeUTF8((uint32)ulli, szUTF8);
	return TRITRUE;
}

