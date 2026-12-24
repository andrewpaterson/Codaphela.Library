#include "BaseLib/CharHelper.h"
#include "BaseLib/TextParser.h"
#include "GerberWhitespace.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SkipGerberWhitespace(CTextParser* pcTextParser)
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

