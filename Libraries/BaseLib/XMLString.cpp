#include "Logger.h"
#include "PointerFunctions.h"
#include "TextParser.h"
#include "XMLString.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool XMLParserIsAllowedTextChar(uint8 uiChar)
{
	if ((uiChar == '&') || (uiChar == '>') || (uiChar == '<'))
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate XMLParserParseTextReplacement(CTextParser* pcTextParser, CChars* pszText)
{
	ETristate	tResult;

	tResult = pcTextParser->GetExactCaseInsensitiveCharacterSequence("amp");
	if (tResult == TRITRUE)
	{
		pszText->Append('&');
	}
	else if (tResult == TRIERROR)
	{
		return TRIERROR;
	}
	else
	{
		tResult = pcTextParser->GetExactCaseInsensitiveCharacterSequence("gt");
		if (tResult == TRITRUE)
		{
			pszText->Append('>');
		}
		else if (tResult == TRIERROR)
		{
			return TRIERROR;
		}
		else
		{
			tResult = pcTextParser->GetExactCaseInsensitiveCharacterSequence("lt");
			if (tResult == TRITRUE)
			{
				pszText->Append('<');
			}
			else if (tResult == TRIERROR)
			{
				return TRIERROR;
			}
			else
			{
				tResult = pcTextParser->GetExactCaseInsensitiveCharacterSequence("apos");
				if (tResult == TRITRUE)
				{
					pszText->Append('\'');
				}
				else if (tResult == TRIERROR)
				{
					return TRIERROR;
				}
				else
				{
					tResult = pcTextParser->GetExactCaseInsensitiveCharacterSequence("quot");
					if (tResult == TRITRUE)
					{
						pszText->Append('"');
					}
					else
					{
						return TRIFALSE;
					}
				}
			}
		}
	}
	tResult = pcTextParser->GetExactCharacter(';', false);
	if (tResult == TRIERROR)
	{
		return TRIERROR;
	}
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
/////////////////////////////////////////////////////////////////////////
ETristate ParseXMLStringSuccess(CChars* psz, char* szString, size* piLength)
{
	if (piLength)
	{
		*piLength = psz->Length();
	}
	if (szString)
	{
		psz->CopyIntoBuffer(szString, ARRAY_ELEMENT_NOT_FOUND);
	}
	psz->Kill();

	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
/////////////////////////////////////////////////////////////////////////
ETristate ParseXMLValueString(CTextParser* pcTextParser, char* szString, size* piLength)
{
	size		iPos;
	char		cCurrent;
	ETristate	tSingle;
	ETristate	tDouble;

	if (!pcTextParser->IsOutside())
	{
		tSingle = TRIFALSE;
		tDouble = pcTextParser->GetExactCharacter('"', false);
		if (tDouble == TRIFALSE)
		{
			tSingle = pcTextParser->GetExactCharacter('\'', false);
		}
		if ((tDouble == TRITRUE) || (tSingle == TRITRUE))
		{
			iPos = 0;
			for (;;)
			{
				if (!pcTextParser->IsOutside())
				{
					cCurrent = pcTextParser->Current();
					if (((cCurrent == '"') && (tDouble == TRITRUE)) ||
						((cCurrent == '\'') && (tSingle == TRITRUE)))
					{
						if (szString)
							szString[iPos] = 0;

						pcTextParser->StepRight();

						SafeAssign(piLength, iPos);
						return TRITRUE;
					}
					else
					{
						if (szString)
							szString[iPos] = cCurrent;

						iPos++;
						pcTextParser->StepRight();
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
			//No quote so not a string.
			return tDouble;
		}
	}
	else
	{
		pcTextParser->SetErrorEndOfFile();
		return TRIERROR;
	}
}

