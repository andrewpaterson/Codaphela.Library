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
#ifndef __PERSON_CASES_H__
#define __PERSON_CASES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BehaviourOffers.h"
#include "BehaviourTask.h"


//What somebody's done that they could be taken up for.
enum ECaseKind
{
	CK_Theft,
	CK_Fight,
	CK_Mugging,
	CK_ShopTheft,
	CK_Burglary,
	CK_CarTheft,
	CK_Wounding,	//Somebody was badly hurt,
	CK_Killing,		//or died there and then.
	CK_Gun,			//One was shown or fired.
	CK_Defence,		//Something was used on somebody who was robbing them.
	CK_Protection,	//A shop that wouldn't pay a gang had something broken, or its keeper was hit.
	CK_Bribe,		//An officer was paid to look away.
	CK_HomeRobbery,
	CK_BankRobbery,

	CK_Num,
};


//How far it has got with somebody who has a heavy gun when the police come for them.
enum EStandOff
{
	SO_None,
	SO_HoldsOut,	//The officer keeps back until there's an enforcer.
	SO_GivesUp,
};


enum ECaseState
{
	CS_Seen,	//Whoever saw it means to tell the police.
	CS_Told,	//They know, and nobody's gone yet.
	CS_Sent,	//One of them is after whoever did it.
	CS_Caught,	//They're on their way to a cell, or in it.
};


#define CASES_MOST		64		//At once, in all of a town.  What's done when there are as many isn't seen to.


//Where it is with somebody who's to go to a prison that they can't be walked to.
enum ECaseMove
{
	CM_None,
	CM_Waits,		//In a cell, for somebody with a car.
	CM_Fetched,		//Whoever has one is on the way.
};


struct SCase
{
	uint16	uiWho;			//Did it.
	uint16	uiAgainst;
	uint16	uiTells;		//Who saw it.
	uint16	uiOfficer;		//BEHAVIOUR_NONE until one's sent.
	SPlace	sPlace;			//Where it was, and once they're caught, the cell.
	uint16	uiUntil;		//When it's given up, or they're let go.
	uint8	uiKind;			//ECaseKind.
	uint8	uiState;		//ECaseState.
	uint16	uiDays;			//How long they're to be in prison for, or 0 for a cell.
	uint8	uiMove;			//ECaseMove.
	uint8	uiWaited;		//Minutes that whoever's to fetch them hasn't set out for.
	uint16	uiEnforcer;		//Who comes for them if they hold out, or BEHAVIOUR_NONE.
	uint16	uiStood;		//Since when they do.
	uint8	uiStand;		//EStandOff.
	uint8	uiHeldOn;		//Minutes that they've shot at the enforcer for.
	uint8	uiTries;		//Times that they've got away from a stand-off.
	uint8	uiUnseen;		//Nobody saw who it was: whoever it was done to only found out later, and tells of that.
};

DATA_OF_FIXED_WIDTH(SCase, 28);


class CPersonWorld;
class CFileReader;
class CFileWriter;


//What the police know that somebody's done: who saw it and tells them, whom they send, and where whoever did it is kept.
class CPersonCases
{
protected:
	CPersonWorld*			mpcWorld;	//Who they are.  It has this.
	CArrayTemplate<SCase>	masCases;

public:
	virtual void	Init(CPersonWorld* pcWorld);
	virtual void	Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	bool			IsLockedUp(uint16 uiWho);
	uint8			Num(void);
	bool			AddReport(uint16 uiWho, uint16 uiAgainst, uint8 uiKind, uint16 uiTells);
	bool			Catch(uint16 uiOfficer, uint16 uiWho);
	SCase*			FindOf(uint16 uiWho, uint8 uiState);
	SCase*			FindFor(uint16 uiOfficer, uint16 uiWho);
	SCase*			Get(uint8 uiCase);
	virtual void	TroubleAt(SPlace sPlace, uint8 uiKind);
	virtual uint16	FindWitness(uint16 uiWho, uint16 uiAgainst);
	virtual bool	IsLawKept(SPlace sPlace, uint8 uiKind);
	virtual bool	LooksAway(uint16 uiOfficer, uint16 uiWho);
	void			Drop(SCase* psCase);
	void			AddTold(uint16 uiWho, uint16 uiAgainst, uint8 uiKind);
	virtual bool	FindCell(uint16 uiWho, SPlace* psDest, bool bPrison);
	virtual uint16	GetComing(uint16 uiOfficer, SPlace sTo);
	virtual bool	MayBeCaught(uint16 uiWho);
	virtual bool	CanBringThere(uint16 uiOfficer, SPlace sTo);
	bool			Add(uint16 uiWho, uint16 uiAgainst, uint8 uiKind, bool bNoticed);
	bool			IsInCare(uint16 uiWho);
	bool			IsOn(uint16 uiWho);
	void			FindWant(uint16 uiWho, SWant* psWant);
	void			HandBack(SCase* psCase);
	bool			FindPolice(uint16 uiWho, SWant* psWant);
	bool			IsCalled(uint16 uiWho);
	void			Chase(uint16 uiWho);
	bool			Do(uint16 uiWho, const STaskStep* psStep);
	void			Tell(uint16 uiWho);
	void			Pass(void);
	void			TellUnseen(uint16 uiBy, uint16 uiFrom);
	void			DiedOfIt(uint16 uiWho);
	void			Forget(uint16 uiWho);
	void			ForgetSeen(uint16 uiTells, uint16 uiWho);
	void			Remove(SCase* psCase);

protected:
	virtual uint16	FindFetcher(SPlace sPlace);
	void			PassToPrison(SCase* psCase);
	bool			BeginMove(SCase* psCase);
	bool			IsComingFor(SCase* psCase);
	bool			IsIdle(uint16 uiWho);
	uint16			FindOfficer(SCase* psCase);
	bool			HasAgainst(uint16 uiWho, uint16 uiAgainst);
	void			Make(SCase* psDest, uint16 uiWho, uint16 uiAgainst, uint8 uiKind, uint16 uiTells);
};


#endif // __PERSON_CASES_H__

