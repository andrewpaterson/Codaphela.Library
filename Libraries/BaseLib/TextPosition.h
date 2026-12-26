#ifndef __TEXT_POSITION_H__
#define __TEXT_POSITION_H__
#include "PrimitiveTypes.h"


class CExternalString;


//A place in a text: a pointer to it, and its line and column.
struct STextPosition
{
	const char*	szPos;
	lsize	iLine;
	lsize	iColumn;

	void	Init(void);
	void	Init(const char* szPos, lsize iLine, lsize iColumn);
	void	Init(const char* szStartOfText, lsize iLength, const char* szPosition);
	void	Clear(void);
};


class CChars;
//Prints the line of a text a position is on, with a marker under the position.
class CTextPositionPrinter
{
protected:
	STextPosition		msTextPosition;
	const char*			mszText;
	lsize				miTextLength;
	const char*			mszFilename;

public:
	void	Init(CExternalString* pcText, STextPosition* psTextPosition, const char* szFilename = NULL);
	void	Init(const char* szText, lsize iTextLength, STextPosition* psTextPosition, const char* szFilename = NULL);
	void	Kill(void);

	void	PrintPosition(CChars* pszDest);

protected:
	void	PrintPositionSingleLineParser(CChars* pszDest);
	void	PrintPositionMultilineParser(CChars* pszDest);
	lsize	UsedLength(void);
	lsize	SearchLength(void);
};


lsize FindLineFeedBefore(const char* szText, lsize iSearchLength, lsize iIndex);
lsize FindLineFeedFrom(const char* szText, lsize iSearchLength, lsize iIndex);
void AppendMarkedLine(CChars* pszDest, CChars* pszPrefix, CChars* pszLine, size uiMarker);


#endif // __TEXT_POSITION_H__

