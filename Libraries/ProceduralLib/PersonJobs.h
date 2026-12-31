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
#ifndef __PERSON_JOBS_H__
#define __PERSON_JOBS_H__
#include "BaseLib/ArrayTemplate.h"
#include "PersonCrimes.h"


//What somebody does in a job that several do together.
enum EJobPart
{
	JP_Leads,
	JP_Covers,		//Goes in as well.
	JP_LooksOut,
	JP_Drives,

	JP_Num,
};


enum EJobState
{
	JS_Watched,		//One of them looks on for some days.  The rest are chosen after that.
	JS_Gathers,		//They meet by the door.
	JS_GoesIn,
	JS_At,
	JS_Away,
};


//What they go to a home for.
enum EJobWhy
{
	JW_Cash,
	JW_Ornament,
	JW_Unpaid,		//Somebody there won't pay for their shop to be left alone.
};


struct SJobHand
{
	uint16	uiWho;	//BEHAVIOUR_NONE for nobody.
	uint8	uiPart;	//EJobPart.
	uint8	uiPad;
};


#define JOB_HANDS			6
#define JOB_CAR_HOLDS		3		//How many of the first of them get away in it, besides who drives.
#define JOB_STEP_WAITS		1		//Which step of a crew's task they wait for the others in,
#define JOB_STEP_DRIVEN		3		//which whoever drives waits in,
#define JOB_STEP_BY_CAR		5		//and in which for the car, if there's one.


struct SJob
{
	SPlace		sPlace;		//Where it's done.
	uint16		uiWhat;		//The town's number for what that is.
	uint16		uiAgainst;	//BEHAVIOUR_NONE if it isn't done to one person.
	uint16		uiUntil;	//When its state's over.
	uint16		uiCar;		//That they get away in, or BEHAVIOUR_NONE.
	uint16		uiDay;		//The first that they'd do it on, if it's watched.
	uint8		uiKind;		//ECrimeKind.
	uint8		uiState;	//EJobState.
	uint8		uiGang;
	uint8		uiWhy;		//EJobWhy.
	uint8		uiHow;		//They got in, an EWayIn.
	uint8		uiTries;	//Days that it's been put off.
	SJobHand	asHands[JOB_HANDS];

	void		Init(uint8 uiSetKind);
	bool		Add(uint16 uiWho, uint8 uiPart);
	uint8		NumHands(void) const;
	SJobHand*	Find(uint16 uiWho);
	uint16		GetHand(uint8 uiPart) const;
};


class CPersonWorld;
class CFileReader;
class CFileWriter;


//What several do together with a car and guns: a bank, or a home with somebody in it.  One leads, the others wait for each other, and they share it.
class CPersonJobs
{
protected:
	CPersonWorld*			mpcWorld;	//Who they are.  It has this.
	CArrayTemplate<SJob>	masJobs;

public:
	virtual void	Init(CPersonWorld* pcWorld);
	virtual void	Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	virtual bool	StartCar(uint16 uiWho);
	size			Num(void) const;
	SJob*			Get(size uiJob);
	SJob*			FindOf(uint16 uiWho);
	void			Begin(SJob* psJob);
	uint16			GetHeldHome(SJob* psJob);
	bool			SleepsBadly(uint16 uiWho);
	bool			Try(uint8 uiKind);
	void			FindWant(uint16 uiWho, SWant* psWant);
	bool			IsEnough(uint16 uiWho, uint16 uiTask);
	void			Share(SJob* psJob, int32 iMoney);
	void			Pass(void);
	void			Forget(uint16 uiWho);

protected:
	virtual bool	Find(SJob* psDest);
	virtual bool	FindJobCrew(SJob* psJob);
	virtual bool	IsCarFor(SJob* psJob);
	virtual bool	IsOn(SJob* psJob);
	virtual uint8	OpenFor(SJob* psJob);
	virtual void	GoesIn(SJob* psJob);
	virtual void	IsAway(SJob* psJob);
	virtual void	FindHeldUp(SJob* psJob, CArrayTemplate<uint16>* pauiDest);
	virtual void	TakeFor(SJob* psJob);
	bool			KeepCrew(SJob* psJob);
	bool			PassWatch(SJob* psJob);
	void			MarkCrew(SJob* psJob);
	bool			IsCrewByCar(SJob* psJob);
	bool			IsReady(uint16 uiWho);
	bool			GoInTogether(SJob* psJob);
	bool			MayBeHeldUp(uint16 uiWho);
	void			HoldEverybody(SJob* psJob);
	void			GetAwayWithIt(SJob* psJob);
	bool			PassOne(SJob* psJob);
};


#endif // __PERSON_JOBS_H__

