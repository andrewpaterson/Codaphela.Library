#ifndef __SIMPLE_TEXT_READER_H__
#define __SIMPLE_TEXT_READER_H__
/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#include "BaseLib/NaiveFile.h"
#include "BaseLib/ArrayTemplate.h"
#include "Font.h"
#include "Text.h"


//From uiPosition (in the reader's units, bytes for UTF8) the text is in pcFont with its baseline iBaselineShift
//pixels up (down if negative), as superscript and subscript are, and decorated with uiDecorations (TD_ flags) in
//sDecorationColour.
struct STextFontChange
{
	size	uiPosition;
	CFont*	pcFont;
	int16	iBaselineShift;
	uint8	uiDecorations;
	ARGB32	sDecorationColour;

	void	Init(size uiPosition, CFont* pcFont, int16 iBaselineShift = 0, uint8 uiDecorations = 0, ARGB32 sDecorationColour = 0);
};


typedef CArrayTemplate<STextFontChange>	CArrayTextFontChange;


//The most bytes a joined character may take as CUnicodeReader::GetCodePointMulti gives it: CTextLayout's buffer holds no more.
#define SIMPLE_TEXT_READER_MAX_JOINED	0x13


class CSimpleTextReader
{
protected:
	CFont*			mpcFont;
	CNaiveFile		mcFile;

public:
	void				Init(CFont* pcFont);
	void				Kill(void);

	Ptr<CText>			Read(ELifetime eLifetime, char* szFilename);
	Ptr<CText>			Read(ELifetime eLifetime, CUnicodeReader* pcUnicodeReader, bool bNewLines);
	Ptr<CText>			Read(ELifetime eLifetime, CUnicodeReader* pcUnicodeReader, bool bNewLines, CArrayTextFontChange* pasChanges);

protected:
	CUnicodeReader*		CreateReader(char* szFilename);
};


#endif // __SIMPLE_TEXT_READER_H__

