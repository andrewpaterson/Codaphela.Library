#ifndef __SEGMENT_DISPLAY_PINS_H__
#define __SEGMENT_DISPLAY_PINS_H__
/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela MicroprocessorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MicroprocessorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MicroprocessorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "Port.h"
#include "Pins.h"


#define SEGMENT_DISPLAY_PIN_COMMON	"COM"


//The pins of a CSegmentDisplay: for each digit one for each of its segments and one common to them, "1A".."1DP" and "1COM"
//up, or "A".."DP" and "COM" of one alone.  They have no levels, so they aren't logic ports.
class CSegmentDisplayPins : public CPins
{
CONSTRUCTABLE(CSegmentDisplayPins);
protected:
	CArrayPortPtr	mapcSegments;  //The first digit's, then the next's.
	CArrayPortPtr	mapcCommons;
	size			muiSegments;

public:
			void		Init(size uiDigits, size uiSegments);
			void		Class(void) override;
			void		Free(void) override;

			size		NumDigits(void) const;
			size		NumSegments(void) const;
			CPort*		GetSegment(size uiDigit, size uiSegment);
			CPort*		GetCommon(size uiDigit);

	static	const char*	GetSegmentName(size uiSegments, size uiSegment);

protected:
			CPort*		AddPin(size uiDigit, size uiDigits, const char* szName);
};

#endif // __SEGMENT_DISPLAY_PINS_H__

