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
#include "BaseLib/ConstructorCall.h"
#include "Trace.h"
#include "Voltage.h"
#include "SegmentDisplay.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSegmentDisplay::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CSegmentDisplayPins> pPins, bool bCommonAnode)
{
	PreInit();
	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	mbCommonAnode = bCommonAnode;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSegmentDisplay::Class(void)
{
	CIntegratedCircuit::Class();
	U_Bool(mbCommonAnode);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSegmentDisplay::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSegmentDisplay::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
}


//////////////////////////////////////////////////////////////////////////
//
// A bit for each segment that is lit, A the lowest and the dot the highest of a
// digit's.  The first digit, the left, is the highest, as it's read.
//
//////////////////////////////////////////////////////////////////////////
uint64 CSegmentDisplay::GetLit(int64 iTime)
{
	CTrace*	pcSegment;
	CTrace*	pcCommon;
	float32	fSegment;
	float32	fCommon;
	uint64	uiLit;
	size	i;
	size	j;

	uiLit = 0;
	for (i = 0; i < GetSegmentDisplayPins()->NumDigits(); i++)
	{
		uiLit <<= GetSegmentDisplayPins()->NumSegments();
		pcCommon = GetSegmentDisplayPins()->GetCommon(i)->GetTrace();
		for (j = 0; (pcCommon != NULL) && (j < GetSegmentDisplayPins()->NumSegments()); j++)
		{
			pcSegment = GetSegmentDisplayPins()->GetSegment(i, j)->GetTrace();
			if (pcSegment != NULL)
			{
				//A side that nothing drives has no voltage, and no difference from it is any at all.
				fSegment = pcSegment->GetVoltage(iTime);
				fCommon = pcCommon->GetVoltage(iTime);
				uiLit |= ((mbCommonAnode ? fCommon - fSegment : fSegment - fCommon) >= SEGMENT_DISPLAY_LIT) ? 1ULL << j : 0;
			}
		}
	}
	return uiLit;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSegmentDisplay::NeedsPower(void) const { return false; }
const char* CSegmentDisplay::GetType(void) { return SEGMENT_DISPLAY_TYPE; }
bool CSegmentDisplay::IsCommonAnode(void) const { return mbCommonAnode; }
CSegmentDisplayPins* CSegmentDisplay::GetSegmentDisplayPins(void) { return (CSegmentDisplayPins*)&mpPins; }

