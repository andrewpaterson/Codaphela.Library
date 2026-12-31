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
#ifndef __PERSON_BURGLARIES_H__
#define __PERSON_BURGLARIES_H__
#include "BaseLib/PrimitiveTypes.h"
#include "PersonCrimes.h"


class CPersonWorld;


//Getting in where nobody's at home, or where a shop's shut, what's taken there, and who comes home to it.  The crimes are CPersonCrimes'.
class CPersonBurglaries
{
protected:
	CPersonWorld*	mpcWorld;	//Who they are.  It has this.

public:
	virtual void	Init(CPersonWorld* pcWorld);
	virtual void	Kill(void);

	virtual uint8	FindWayIn(SCrime* psCrime);
	virtual uint16	FindWhoHears(SCrime* psCrime);
	virtual void	MakeSafe(uint16 uiWhat, uint16 uiHow);
	bool			IsEverybodyOut(uint16 uiHousehold);
	bool			IsLookingOut(SCrime* psCrime);
	bool			OpenUp(SCrime* psCrime);
	bool			Ransack(SCrime* psCrime);
	bool			IsWalkedInOn(SCrime* psCrime);
	void			Pass(void);
	int32			TakeDearestOf(uint16 uiBy, uint16 uiAgainst, uint16 uiShop, uint32 uiHolder, uint8 uiSize, int32 iMost);

protected:
	uint16			GetBurgled(SCrime* psCrime);
	uint16			FindAnyoneIn(uint16 uiHousehold);
	int32			TakeDearest(SCrime* psCrime, uint32 uiHolder, uint8 uiSize, int32 iMost);
	void			ShareLoot(SCrime* psCrime, uint16 uiMoney);
};


#endif // __PERSON_BURGLARIES_H__

