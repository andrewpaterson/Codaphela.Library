/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BehaviourTask.h"


//////////////////////////////////////////////////////////////////////////
//
// Whether every run of its steps comes to an end, for a test of a table: the
// last of all is a last one, and each tidies up from a step that's after it.
//
//////////////////////////////////////////////////////////////////////////
bool IsTaskSound(const STaskKind* psTask)
{
	uint8	ui;

	if ((psTask->uiSteps == 0) || (psTask->uiSteps == TIDY_NONE) || ((psTask->asSteps[psTask->uiSteps - 1].uiFlags & TS_LAST) == 0))
	{
		return false;
	}
	for (ui = 0; ui < psTask->uiSteps; ui++)
	{
		if ((psTask->asSteps[ui].uiTidy != TIDY_NONE) && ((psTask->asSteps[ui].uiTidy <= ui) || (psTask->asSteps[ui].uiTidy >= psTask->uiSteps)))
		{
			return false;
		}
		if (((psTask->asSteps[ui].uiFlags & TS_AGAIN) != 0) && (psTask->asSteps[ui].uiState > ui))
		{
			return false;
		}
	}
	return true;
}

