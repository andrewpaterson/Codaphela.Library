/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __BEHAVIOUR_STEPPER_H__
#define __BEHAVIOUR_STEPPER_H__
#include "BaseLib/ArrayTemplatePrimitive.h"
#include "BehaviourWorld.h"


#define TICKS_IN_MINUTE		20	//A minute of the world's is a second to whoever's watching.


//Gives everyone their turns: once a minute each, spread evenly over its ticks, and for those who are seen every tick as
//well.
//Design page: Docs/libraries/procedurallib/behaviour.md
class CBehaviourStepper : public CObject
{
CONSTRUCTABLE(CBehaviourStepper);
DESTRUCTABLE(CBehaviourStepper);
protected:
	CArrayTemplatePrimitive<uint16>	mauiSeen;	//In order.
	uint8							muiTick;	//Of the minute.

public:
	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;

	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;

	void	Tick(CBehaviourWorld* pcWorld);
	uint8	GetTick(void);

	bool	SetSeen(uint16 uiWho, bool bSeen);
	bool	IsSeen(uint16 uiWho);
	uint16	NumSeen(void);
	uint16	GetSeen(uint16 uiIndex);
};


#endif // __BEHAVIOUR_STEPPER_H__

