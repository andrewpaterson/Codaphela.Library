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
#ifndef __TRACE_CHANGE_H__
#define __TRACE_CHANGE_H__
#include "Trace.h"


//A change that traces joined by switches (CPort::Join) can all see: a port on one of them slewing, letting go or being
//connected, or a switch turning on or off.  Before it, the traces are added with the voltage each is at; after it, Notify
//tells the ports of those it moved.
class CTraceChange
{
protected:
	CArrayTraceReach	masTraces;
	int64				miTime;

public:
	void	Init(int64 iTime);
	void	Kill(void);

	void	Add(CTrace* pcTrace);
	void	AddJoined(CTrace* pcTrace);
	void	NotifySlew(CTimeline* pcTimeline, CPortOutput* pcSlew);
	void	Notify(CTimeline* pcTimeline, bool bSlewTold = false);

protected:
	void	AddReach(CTrace* pcTrace, float32 fPass, float32 fHold);
	void	NotifyTrace(CTimeline* pcTimeline, STraceReach* psReach, bool bSlewTold);
};


#endif // __TRACE_CHANGE_H__

