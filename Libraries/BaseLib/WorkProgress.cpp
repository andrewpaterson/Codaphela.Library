/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "Atomic.h"
#include "WorkProgress.h"


//////////////////////////////////////////////////////////////////////////
//
// The whole work, none of it done, told in *puiDone; NULL to tell no one.
//
//////////////////////////////////////////////////////////////////////////
void CWorkProgress::Init(uint16* puiDone)
{
	mpuiDone = puiDone;
	muiFrom = 0;
	muiShare = WORK_PROGRESS_WHOLE;
	Step(0, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The part of pcWhole from uiFrom to uiTo (of WORK_PROGRESS_WHOLE), begun
// now: what is before it is done.  With pcWhole NULL it tells no one.
//
//////////////////////////////////////////////////////////////////////////
void CWorkProgress::Init(CWorkProgress* pcWhole, uint16 uiFrom, uint16 uiTo)
{
	mpuiDone = NULL;
	muiFrom = 0;
	muiShare = 0;
	if ((pcWhole == NULL) || (pcWhole->mpuiDone == NULL))
	{
		return;
	}
	mpuiDone = pcWhole->mpuiDone;
	muiFrom = (uint16)(pcWhole->muiFrom + (uint16)((uint32)pcWhole->muiShare * uiFrom / WORK_PROGRESS_WHOLE));
	muiShare = (uint16)((uint32)pcWhole->muiShare * (uint16)(uiTo - uiFrom) / WORK_PROGRESS_WHOLE);
	Step(0, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// uiDone of this work's uiTotal are done.  Of none, all are.
//
//////////////////////////////////////////////////////////////////////////
void CWorkProgress::Step(lsize uiDone, lsize uiTotal)
{
	uint16	uiShare;

	if (mpuiDone == NULL)
	{
		return;
	}
	uiShare = muiShare;
	if (uiDone < uiTotal)
	{
		//In 32 bits.
		while (uiTotal > 0xFFFF)
		{
			uiTotal >>= 1;
			uiDone >>= 1;
		}
		uiShare = (uint16)((uint32)muiShare * (uint16)uiDone / (uint16)uiTotal);
	}
	AtomicStoreShort(mpuiDone, (uint16)(muiFrom + uiShare));
}

