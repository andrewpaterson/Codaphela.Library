/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela WindowLib

Codaphela WindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela WindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela WindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __MERGE_VIEW_COLOURS_H__
#define __MERGE_VIEW_COLOURS_H__
#include "StandardLib/TextMerge.h"
#include "DiffViewColours.h"


//The colours a merge view shows changes in.  A change one side made, or both made alike, has the diff view's colours
//by what the side did (inserted, deleted, modified).  A conflict has its own, red, as IntelliJ IDEA's dark theme has:
//a band behind its rows, a stronger shade over the words that changed (and as the line where a side's rows would be),
//and the dividers' shapes, filled and outlined.  sMark is the chevrons and crosses on the dividers.
//
//The conflict's colours aren't a window theme's (EThemeColour): the HCP65's window palette has an entry for each of
//those, and no merge view is shown there.  Init gives the dark theme's; a view is given others by its Init.
class CWindowTheme;
struct SMergeViewColours
{
	SDiffViewColours	sDiff;
	ARGB32				sConflictLines;
	ARGB32				sConflictChanges;
	ARGB32				sConflictShape;
	ARGB32				sConflictOutline;
	ARGB32				sMark;

	void	Init(CWindowTheme* pcTheme);
	ARGB32	GetLines(ETextMergeKind eKind, bool bConflict);
	ARGB32	GetChanges(ETextMergeKind eKind, bool bConflict);
	ARGB32	GetShape(ETextMergeKind eKind, bool bConflict);
	ARGB32	GetOutline(ETextMergeKind eKind, bool bConflict);
};


ETextDiffBlockType	GetMergeKindBlockType(ETextMergeKind eKind);


#endif // __MERGE_VIEW_COLOURS_H__

