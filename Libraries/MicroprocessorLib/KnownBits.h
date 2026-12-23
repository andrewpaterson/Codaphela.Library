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
#ifndef __KNOWN_BITS_H__
#define __KNOWN_BITS_H__
#include "BaseLib/XMLWriter.h"
#include "BaseLib/MarkupTag.h"
#include "LogicPort.h"


//What a chip remembers, some bits of which may not be known: since power up (EPowerUpState), or taken from an input that
//was neither high nor low.  An unknown bit is driven at VCC/2.  Its uiValue is 0.
struct SKnownBits
{
	uint32	uiValue;
	uint32	uiUnknown;

	void	Init(uint32 uiBits = 0, uint32 uiUnknownBits = 0);
	uint32	GetChanges(const SKnownBits* psOther) const;
	void	WriteBit(CTimeline* pcTimeline, CLogicPort* pcPort, size uiBit) const;

	void	SaveXML(CXMLWriter* pcWriter, const char* szName) const;
	bool	LoadXML(CMarkupTag* pcTag, const char* szName, uint32 uiMask);
};


#endif // __KNOWN_BITS_H__

