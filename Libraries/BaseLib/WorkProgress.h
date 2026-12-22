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
#ifndef __WORK_PROGRESS_H__
#define __WORK_PROGRESS_H__
#include "PrimitiveTypes.h"


#define WORK_PROGRESS_WHOLE		10000	//All of it.


//How far along some work is, told by whoever does it in a word that whoever shows it reads when it likes, on another
//thread too (AtomicLoadShort): 0 to WORK_PROGRESS_WHOLE.
//
//Work made of parts gives each a progress of its own, a share of its whole (Init with the whole's), as it comes to it:
//what came before is then done.  So a function that takes a CWorkProgress* steps through its own work and needn't know
//what it is a part of.  One that was given NULL, and its parts, tell no one, so the pointer is passed on unchecked.
//
//A Step is a multiply and a divide and a few tests: where that shows beside a loop's own work, step every 16th time.
//Design page: Docs/libraries/baselib/platform.md
class CWorkProgress
{
protected:
	uint16*	mpuiDone;	//NULL if there is no one to tell.
	uint16	muiFrom;	//What is done before this begins,
	uint16	muiShare;	//and how much this is.

public:
	void	Init(uint16* puiDone);
	void	Init(CWorkProgress* pcWhole, uint16 uiFrom, uint16 uiTo);

	void	Step(lsize uiDone, lsize uiTotal);
};


#endif // __WORK_PROGRESS_H__

