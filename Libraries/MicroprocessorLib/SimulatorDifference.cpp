/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "SimulatorDifference.h"


//////////////////////////////////////////////////////////////////////////
//
// Appends " szName simulator 0x... fast 0x..." to psz if a cycle level simulator's value differs from the fast one's.
//
//////////////////////////////////////////////////////////////////////////
void AppendSimulatorDifference(CChars* psz, const char* szName, uint64 uiSimulator, uint64 uiFast)
{
	if (uiSimulator != uiFast)
	{
		psz->Append(" ");
		psz->Append(szName);
		psz->Append(" simulator 0x");
		psz->AppendHexHiLo(&uiSimulator, 8);
		psz->Append(" fast 0x");
		psz->AppendHexHiLo(&uiFast, 8);
	}
}

