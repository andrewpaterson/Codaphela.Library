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
#ifndef __PERSON_LOSING_H__
#define __PERSON_LOSING_H__
#include "BaseLib/ArrayTemplate.h"
#include "BehaviourOffers.h"
#include "BehaviourTask.h"
#include "PersonTopic.h"


//Something that lies about, or that was handed in to the police.
struct SLostThing
{
	uint32	uiItem;
	uint16	uiDay;		//When it was lost, thrown out or handed in.
	uint16	uiFinder;	//Whoever's seen it and goes to take it, or BEHAVIOUR_NONE.
};

DATA_OF_FIXED_WIDTH(SLostThing, 8);


//What people lose, throw out, find and hand in to the police.
class CPersonLosing : public CPersonTopic
{
protected:
	CArrayTemplate<SLostThing>	masLost;

public:
	void			Init(CPersonWorld* pcWorld) override;
	void			Kill(void) override;
	bool			Write(CFileWriter* pcFile) override;
	bool			Read(CFileReader* pcFile) override;
	void			Forget(uint16 uiWho) override;

	virtual uint32	FindLostProperty(uint16 uiWho);
	size			Num(void) const;
	SLostThing*		Get(size uiLost);
	bool			Lose(uint16 uiWho);
	bool			WouldHandIn(uint16 uiWho, uint32 uiItem);
	void			Add(uint32 uiItem);
	void			PassLosing(void);
	void			PassLost(void);
	bool			IsStillLost(SLostThing* psLost);
	bool			IsHandedIn(SLostThing* psLost);
	SLostThing*		FindSeen(uint16 uiWho);
	void			FindWant(uint16 uiWho, SWant* psWant);
	bool			Do(uint16 uiWho, const STaskStep* psStep);

protected:
	virtual bool	FindWhereLost(uint16 uiWho, SPlace* psDest);
	virtual uint16	FindPasser(uint32 uiItem);
	bool			WouldTake(uint16 uiWho, uint32 uiItem);
	SLostThing*		FindHandedIn(uint16 uiWho);
	uint32			FindToThrowOut(uint16 uiWho);
	bool			TakeFind(uint16 uiWho);
	bool			HandIn(uint16 uiWho);
	bool			FetchLost(uint16 uiWho);
	bool			FetchOut(uint16 uiWho);
	bool			ThrowOut(uint16 uiWho);
};


#endif // __PERSON_LOSING_H__

