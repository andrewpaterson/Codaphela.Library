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

** ------------------------------------------------------------------------ **/
#ifndef __SVG_WRITER_H__
#define __SVG_WRITER_H__
#include "BaseLib/Chars.h"
#include "BaseLib/XMLWriter.h"
#include "VectorPath.h"


//Where a text's x is: its start, its middle or its end.
enum ESVGAnchor
{
	SA_Start,
	SA_Middle,
	SA_End,
};


//Design page: Docs/libraries/supportlib/diagrams.md
//Writes an SVG of vector paths and text, to be put into a web page (no XML declaration): what a diagram is drawn as
//on the website.  Its coordinates are the caller's units, y down, with uiUnitsPerEm of them to an em: the SVG's size
//is given in em, so it scales with the page's text, and its font size (on a group inside it) is one em.  Each part of a CVectorPath that
//draws is a <path> of its own (an erasing part, exposure off, is left out); its arcs stay arcs.  Text is escaped,
//control characters written as spaces.  Nothing is active: no scripts, styles or foreign objects, and the only links
//are site paths (IsSafeHref), which the caller makes from symbol keys, never from a page's text.  Colours and fonts
//are the CSS classes given, which the site styles.
class CSVGWriter
{
protected:
	CXMLWriter	mcXML;
	uint32		muiUnitsPerEm;
	CChars		mszScratch;

public:
	void		Init(uint32 uiUnitsPerEm);
	void		Kill(void);

	void		Begin(int32 iWidth, int32 iHeight, const char* szClass, const char* szTitle);
	void		End(void);
	void		BeginGroup(const char* szClass);
	void		EndGroup(void);
	//noinspection UnusedLibraryFunction: TestSVGWriter calls it, which the analysed solutions don't build; class pages' diagrams link their boxes with it.
	bool		BeginLink(const char* szHref);
	//noinspection UnusedLibraryFunction: TestSVGWriter calls it, which the analysed solutions don't build; class pages' diagrams link their boxes with it.
	void		EndLink(void);
	void		Path(CVectorPath* pcPath, const char* szClass);
	void		Text(int32 iX, int32 iY, const char* szText, const char* szClass, ESVGAnchor eAnchor);

	const char*	GetText(void) const;
	bool		Write(const char* szFileName);

	static size	AppendPartData(CChars* pszDest, CVectorPath* pcPath, size uiFirst);
	static void	AppendNumber(CChars* pszDest, float64 fValue);
	static void	AppendEm(CChars* pszDest, int32 iUnits, uint32 uiUnitsPerEm);
	static bool	IsSafeHref(const char* szHref);
};


#endif // __SVG_WRITER_H__
