#ifndef __SEGMENT_DISPLAY_H__
#define __SEGMENT_DISPLAY_H__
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
#include "IntegratedCircuit.h"
#include "SegmentDisplayPins.h"


#define SEGMENT_DISPLAY_TYPE		"Segment Display"
#define SEGMENT_DISPLAY_SEVEN		8  //Segments, with the dot.
#define SEGMENT_DISPLAY_FOURTEEN	15
#define SEGMENT_DISPLAY_LIT			1.5f


//One or more digits of seven or fourteen segments and a dot, light emitting diodes with one side of a digit's joined at its
//common pin: their cathodes, or their anodes.  A segment is lit while its diode has at least SEGMENT_DISPLAY_LIT the way
//round that lights it (one lit drops about 2V, the rest is its resistor's).  It drives nothing and remembers nothing.
class CSegmentDisplay : public CIntegratedCircuit
{
CONSTRUCTABLE(CSegmentDisplay);
protected:
	bool	mbCommonAnode;

public:
			void					Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CSegmentDisplayPins> pPins, bool bCommonAnode);
			void					Class(void) override;

	virtual void					SimulationStarted(CTimeline* pcTimeline);
	virtual void					InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort);
	virtual bool					NeedsPower(void) const;
	virtual const char*				GetType(void);

			uint64					GetLit(int64 iTime);
			bool					IsCommonAnode(void) const;
			CSegmentDisplayPins*	GetSegmentDisplayPins(void);
};

#endif // __SEGMENT_DISPLAY_H__

