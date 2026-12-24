#include "CharHelper.h"
#include "TextParser.h"
#include "JSONWhitespace.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SkipJSONWhitespace(CTextParser* pcTextParser)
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

