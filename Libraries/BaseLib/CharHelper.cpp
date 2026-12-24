#include "CharHelper.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsWhitespace(char	c, bool bIncludeNewLines)
{
	if (bIncludeNewLines)
	{
		if ((c == ' ') || (c == '\t') || (c == '\n') || (c == '\r'))
		{
			return true;
		}
		return false;
	}
	else
	{
		if ((c == ' ') || (c == '\t'))
		{
			return true;
		}
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a source file's parser skips: the whitespace above and a form feed or a vertical tab.
//
//////////////////////////////////////////////////////////////////////////
bool IsWhitespaceOrFeed(char c)
{
	return IsWhitespace(c) || (c == '\f') || (c == '\v');
}

