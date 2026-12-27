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
#include "BaseLib/Logger.h"
#include "BaseLib/PointerFunctions.h"
#include "LongTime.h"
#include "SimultaneousEvents.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSimultaneousEvents::Init(int64 iTime)
{
	miTime = iTime;
	mcEvents.Init();
	muiNumEvents = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The events aren't killed, see KillEvents.
//
//////////////////////////////////////////////////////////////////////////
void CSimultaneousEvents::Kill(void)
{
	mcEvents.Kill();
	muiNumEvents = 0;
	miTime = -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Kills and frees every event, the timeline owns them.
//
//////////////////////////////////////////////////////////////////////////
void CSimultaneousEvents::KillEvents(void)
{
	CEvent*		pcEvent;
	CEvent*		pcNext;

	pcEvent = GetFirst();
	while (pcEvent != NULL)
	{
		pcNext = GetNext(pcEvent);
		SafeKill(pcEvent);
		pcEvent = pcNext;
	}
	mcEvents.Init();
	muiNumEvents = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Fails if the event isn't at this time or has already been added.
//
//////////////////////////////////////////////////////////////////////////
bool CSimultaneousEvents::Add(CEvent* pcEvent)
{
	CChars	sz;

	if (pcEvent->GetTime() != miTime)
	{
		sz.Init(" Simultaneous time [");
		AppendNanoseconds(&sz, miTime);
		sz.Append("] is not equal to event time [");
		AppendNanoseconds(&sz, pcEvent->GetTime());
		sz.Append("].");
		gcLogger.Error2(__METHOD__, sz.Text(), NULL);
		sz.Kill();
		return false;
	}

	if (Contains(pcEvent))
	{
		sz.Init(" Event [");
		pcEvent->PrintShort(&sz);
		sz.Append("] has already been added.");
		gcLogger.Error2(__METHOD__, sz.Text(), NULL);
		sz.Kill();
		return false;
	}

	mcEvents.InsertAfterTail(pcEvent->GetTimeNode());
	muiNumEvents++;
	pcEvent->SetAdded(true);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The event isn't killed.  Returns false if it wasn't one of these.
//
//////////////////////////////////////////////////////////////////////////
bool CSimultaneousEvents::Remove(CEvent* pcEvent)
{
	if (!Contains(pcEvent))
	{
		return false;
	}
	mcEvents.Remove(pcEvent->GetTimeNode());
	muiNumEvents--;
	pcEvent->SetAdded(false);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An event is only on one timeline, so one that has been added is here if
// it is at this time.
//
//////////////////////////////////////////////////////////////////////////
bool CSimultaneousEvents::Contains(CEvent* pcEvent)
{
	return pcEvent->IsAdded() && (pcEvent->GetTime() == miTime);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CEvent* CSimultaneousEvents::GetFirst(void)
{
	SLLNode*	psNode;

	psNode = mcEvents.GetHead();
	return (psNode != NULL) ? ((SEventNode*)psNode)->pcEvent : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that executes after pcEvent, which is one of these; NULL after the last.
//
//////////////////////////////////////////////////////////////////////////
CEvent* CSimultaneousEvents::GetNext(CEvent* pcEvent)
{
	SLLNode*	psNode;

	psNode = pcEvent->GetTimeNode()->psNext;
	return (psNode != NULL) ? ((SEventNode*)psNode)->pcEvent : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the time, the tree's key, is.  Worked out from an object as the
// event array makes the class one that offsetof isn't defined for.
//
//////////////////////////////////////////////////////////////////////////
size CSimultaneousEvents::GetTimeOffset(void)
{
	CSimultaneousEvents	cEvents;

	return (size)((uint8*)&cEvents.miTime - (uint8*)&cEvents);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSimultaneousEvents::NumEvents(void) const { return muiNumEvents; }
int64 CSimultaneousEvents::GetTime(void) const { return miTime; }

