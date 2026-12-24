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
#include "SupportLib/ColourFormat.h"
#include "WindowTheme.h"
#include "MergeViewColours.h"


//////////////////////////////////////////////////////////////////////////
//
// The theme's diff colours, a conflict's reds, and the theme's icon
// colour for the marks.
//
//////////////////////////////////////////////////////////////////////////
void SMergeViewColours::Init(CWindowTheme* pcTheme)
{
	sDiff.Init(pcTheme);
	sConflictLines = Set32BitColour((uint8)0x45, (uint8)0x30, (uint8)0x2B);
	sConflictChanges = Set32BitColour((uint8)0x8F, (uint8)0x52, (uint8)0x47);
	sConflictShape = sConflictLines;
	sConflictOutline = sConflictChanges;
	sMark = pcTheme->GetColour(TC_Icon);
}


//////////////////////////////////////////////////////////////////////////
//
// The diff's kind of block for what a side did: a side that left the
// rows alone has no colours, and is given a modified block's.
//
//////////////////////////////////////////////////////////////////////////
ETextDiffBlockType GetMergeKindBlockType(ETextMergeKind eKind)
{
	if (eKind == TMK_Inserted)
	{
		return TDBT_Inserted;
	}
	if (eKind == TMK_Deleted)
	{
		return TDBT_Deleted;
	}
	return TDBT_Modified;
}


ARGB32 SMergeViewColours::GetLines(ETextMergeKind eKind, bool bConflict) { return bConflict ? sConflictLines : sDiff.GetLines(GetMergeKindBlockType(eKind)); }
ARGB32 SMergeViewColours::GetChanges(ETextMergeKind eKind, bool bConflict) { return bConflict ? sConflictChanges : sDiff.GetChanges(GetMergeKindBlockType(eKind)); }
ARGB32 SMergeViewColours::GetShape(ETextMergeKind eKind, bool bConflict) { return bConflict ? sConflictShape : sDiff.GetShape(GetMergeKindBlockType(eKind)); }
ARGB32 SMergeViewColours::GetOutline(ETextMergeKind eKind, bool bConflict) { return bConflict ? sConflictOutline : sDiff.GetOutline(GetMergeKindBlockType(eKind)); }

