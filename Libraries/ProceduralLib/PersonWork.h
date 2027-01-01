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
#ifndef __PERSON_WORK_H__
#define __PERSON_WORK_H__
#include "BaseLib/ArrayTemplate.h"
#include "BehaviourOffers.h"
#include "BehaviourTask.h"
#include "PersonTopic.h"


//A place at work or at school.
struct SPost
{
	SPlace			sPlace;
	STimetableEntry	sHours;
	uint16			uiWho;			//BEHAVIOUR_NONE for one that's empty.
	uint16			uiWage;			//A day.  0 at school.
	uint16			uiWorkplace;	//Those of one are filled from the rank below.  POST_NO_WORKPLACE for none.
	uint8			uiDress;		//EPersonDress.
	uint8			uiRank;			//0 for the lowest.
	uint8			uiTask;			//What's done there, an EPersonTask.
	uint8			uiMarks;		//Against whoever has it.
};

DATA_OF_FIXED_WIDTH(SPost, 24);


//The posts there are, at work and at school, who has each, and when they've to be there.
class CPersonWork : public CPersonTopic
{
protected:
	CArrayTemplate<SPost>	masPosts;

public:
	void			Init(CPersonWorld* pcWorld) override;
	void			Kill(void) override;
	bool			Write(CFileWriter* pcFile) override;
	bool			Read(CFileReader* pcFile) override;
	void			Forget(uint16 uiWho) override;

	uint16			Add(SPlace sPlace, const STimetableEntry* psHours, uint16 uiWage, uint8 uiDress, uint8 uiRank);
	SPost*			Get(uint16 uiPost);
	uint16			Num(void);
	virtual void	Give(uint16 uiWho, uint16 uiPost);
	virtual bool	MayTake(uint16 uiWho, uint16 uiPost);
	virtual bool	Keeps(uint16 uiWho);
	void			Lose(uint16 uiWho);
	bool			IsDue(uint16 uiWho, uint16 uiMinutesSooner);
	bool			IsAtPost(uint16 uiWho);
	bool			IsWorking(uint16 uiWho);
	uint16		GetAtWork(uint16 uiPost);
	virtual uint16	GetLunchPrice(uint16 uiWho);
	virtual uint32	FindOffice(uint16 uiWho);
	virtual uint16	Find(uint16 uiWho);
	bool			IsJob(uint16 uiWho);
	void			FindDuty(uint16 uiWho, SWant* psWant);
	void			FindWant(uint16 uiWho, SWant* psWant);
	bool			IsDueAt(uint16 uiWho, uint16 uiDay, uint16 uiMinute);
	int16			GetShiftMinute(uint16 uiWho);
	virtual uint16	GetToBeReady(uint16 uiWho);
	bool			HasTimeFor(uint16 uiWho, uint32 uiOffer);
	bool			IsTimeToRise(uint16 uiWho);
	bool			IsEarlyNight(uint16 uiWho);
	virtual uint16	GetWayToPost(uint16 uiWho);
	virtual uint16	GetWayToWork(uint16 uiWho, uint16 uiPost);
	bool			ClockOn(uint16 uiWho);
	bool			AskFor(uint16 uiWho);
	bool			IsNeededAtHome(uint16 uiWho);
	void			Fill(uint16 uiPost);
	void			PassDay(uint16 uiWho);
	void			LookNearer(uint16 uiWho);

protected:
	virtual bool	IsOfficeNear(uint16 uiWho);
	void			FindMeal(uint16 uiWho, SWant* psWant);
	bool			IsLunchBrought(uint16 uiWho);
	bool			WasDue(uint16 uiWho, uint16 uiMinutesAgo);
	virtual uint16	GetSpare(uint16 uiWho);
	bool			IsMealBreak(uint16 uiWho);
	void			SetHoursFor(uint16 uiWho);
};


#endif // __PERSON_WORK_H__

