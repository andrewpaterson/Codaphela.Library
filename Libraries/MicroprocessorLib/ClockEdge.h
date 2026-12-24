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
#ifndef __CLOCK_EDGE_H__
#define __CLOCK_EDGE_H__
#include "BaseLib/XMLWriter.h"
#include "BaseLib/MarkupTag.h"
#include "TraceValue.h"


enum EClockLevel
{
	CLV_None,
	CLV_Low,
	CLV_High,
	CLV_Count,
};


//A clock input's edges: it rises going high from low, whatever it was between them, and not when the first level it's ever
//driven to is high, as a clock that idles high is as its driver gets power, unless it's InitLow.  A clock that rises in two
//steps, as one a gate drives whose inputs change one after the other, is told of twice and rises once.  Each reading is given
//to Rises, Falls or Changes, once.
class CClockEdge
{
protected:
	EClockLevel		meLevel;

public:
	void	Init(void);
	void	InitLow(void);
	bool	Rises(STraceValue sValue);
	bool	Falls(STraceValue sValue);
	bool	Changes(STraceValue sValue);
	bool	IsHigh(void) const;  //As it last was.

	void	SaveXML(CXMLWriter* pcWriter, const char* szName);
	bool	LoadXML(CMarkupTag* pcTag, const char* szName);
	bool	LoadSavedXML(CMarkupTag* pcTag, const char* szName);  //Low if a state from before it was saved doesn't have it.
	void	SaveNumberedXML(CXMLWriter* pcWriter, const char* szName, size uiNumber);  //As clock1.
	bool	LoadSavedNumberedXML(CMarkupTag* pcTag, const char* szName, size uiNumber);
};


#endif // __CLOCK_EDGE_H__

