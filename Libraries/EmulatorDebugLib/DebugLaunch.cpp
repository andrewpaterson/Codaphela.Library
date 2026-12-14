/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela EmulatorDebugLib

Codaphela EmulatorDebugLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela EmulatorDebugLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela EmulatorDebugLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/StringHelper.h"
#include "DebugLaunch.h"


//////////////////////////////////////////////////////////////////////////
//
// argv[0] is the program, so it is never an argument.
//
//////////////////////////////////////////////////////////////////////////
const char* DebugLaunchValue(int argc, char* argv[], const char* szArgument)
{
	size	uiFound;

	if (argc < 2)
	{
		return NULL;
	}
	uiFound = FindStringInList(szArgument, &argv[1], (size)(argc - 1));
	if (uiFound == ARRAY_ELEMENT_NOT_FOUND)
	{
		return NULL;
	}
	return (uiFound + 2 < (size)argc) ? argv[uiFound + 2] : "";
}

