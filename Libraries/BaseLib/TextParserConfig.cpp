#include "PointerFunctions.h"
#include "CharHelper.h"
#include "TextParser.h"
#include "TextParserConfig.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STextParserConfig::Init(TextParserSkipWhitespace pfSkipWhitespace, TextParserParseString pfParseString, TextParserParseExactIdentifier pfParseExactIdentifier, TextParserParseIdentifier pfParseIdentifier)
{
	fSkipWhitespace = pfSkipWhitespace;
	fParseString = pfParseString;
	fParseExactIdentifier = pfParseExactIdentifier;
	fParseIdentifier = pfParseIdentifier;
}


//////////////////////////////////////////////////////////////////////////
//
// Moves the parser past spaces, tabs and line ends, to the next other
// character or the text's end.
//
//////////////////////////////////////////////////////////////////////////
void SkipWhitespaceAndFeeds(CTextParser* pcTextParser)
{
	char	cCurrent;

	for (;;)
	{
		if (pcTextParser->IsOutside())
		{
			return;
		}

		cCurrent = pcTextParser->Current();

		//Nice clean white space...
		if (IsWhitespaceOrFeed(cCurrent))
		{
			pcTextParser->StepRight();
		}
		else
		{
			//Was not white-space at all.
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps the parser's place; false with the error set, and no place kept, off
// the end of the text.
//
//////////////////////////////////////////////////////////////////////////
static bool StartIdentifier(CTextParser* pcTextParser)
{
	pcTextParser->PushPosition();
	if (pcTextParser->IsOutside())
	{
		pcTextParser->PopPosition();
		pcTextParser->SetErrorEndOfFile();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the text at the parser is szIdentifier and no more: TRITRUE
// and the parser past it, or TRIFALSE and the parser where it was, as it
// is when an identifier's character (fCharacter) follows the text.
//
//////////////////////////////////////////////////////////////////////////
ETristate ParseExactIdentifierWith(CTextParser* pcTextParser, const char* szIdentifier, TextParserIdentifierCharacter fCharacter)
{
	char		cCurrent;
	size		iPos;
	ETristate	tResult;

	iPos = 0;
	if (!StartIdentifier(pcTextParser))
	{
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
				tResult = fCharacter(pcTextParser, &cCurrent, iPos == 0);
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
// The identifier at the parser, its characters those fCharacter takes
// (the first told apart from the rest), copied to szIdentifier if it
// isn't NULL: TRITRUE and the parser past it, or TRIFALSE and the parser
// where it was.
//
//////////////////////////////////////////////////////////////////////////
ETristate ParseIdentifierWith(CTextParser* pcTextParser, char* szIdentifier, size* piLength, TextParserIdentifierCharacter fCharacter)
{
	char		c;
	bool		bFirst;
	size		iPos;
	ETristate	tResult;

	bFirst = true;
	iPos = 0;
	if (!StartIdentifier(pcTextParser))
	{
		return TRIERROR;
	}

	for (;;)
	{
		if (!pcTextParser->IsOutside())
		{
			tResult = fCharacter(pcTextParser, &c, bFirst);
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
