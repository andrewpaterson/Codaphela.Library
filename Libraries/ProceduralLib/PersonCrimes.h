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
#ifndef __PERSON_CRIMES_H__
#define __PERSON_CRIMES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BehaviourTask.h"


//What somebody means to do, or is at, that they could be taken up for.
enum ECrimeKind
{
	CRM_Mugging,
	CRM_ShopTheft,
	CRM_Burglary,
	CRM_CarTheft,
	CRM_Protection,	//A town says when.
	CRM_Revenge,	//For somebody of their gang.  SCrime::uiWhat is how many times it's gone to and fro.
	CRM_PickPocket,	//Of somebody whom they walk up to, or are by already (CRS_At).
	CRM_HomeRobbery,	//Those from here on are an SJob's and not an SCrime's.
	CRM_BankRobbery,

	CRM_Num,
};


enum ECrimeState
{
	CRS_Going,		//They've made up their mind.
	CRS_At,			//They're at it.
	CRS_Away,		//It's done, or has come to nothing, and they're getting away.
	CRS_Refused,	//Whoever was to be robbed won't have it.
	CRS_Chased,		//It's done, and somebody runs after them.
};


//How somebody gets in where they've no business.
enum EWayIn
{
	WI_None,
	WI_Code,		//They were told it once.
	WI_Open,		//Whoever went out last didn't lock up, or there's no lock.
	WI_Watched,		//They'd seen it pressed.
	WI_Forced,		//Which can be heard.
};


struct SCrime
{
	SPlace	sPlace;			//Where it's done, for what isn't done to a person.
	uint16	uiWho;
	uint16	uiWith;			//Who looks out for them, or BEHAVIOUR_NONE.
	uint16	uiAgainst;		//BEHAVIOUR_NONE if it isn't done to one person.
	uint16	uiWhat;			//The town's number for what they're after.
	uint16	uiUntil;		//They let it be if they haven't got to it by then.
	uint16	uiHow;			//They got in, an EWayIn.
	uint8	uiKind;			//ECrimeKind.
	uint8	uiState;		//ECrimeState.

	void	Init(uint8 uiSetKind);
};

DATA_OF_FIXED_WIDTH(SCrime, 18);


//Somebody who was robbed not long ago.
struct SRobbed
{
	uint16	uiWho;
	uint16	uiHousehold;
	uint16	uiDay;
	uint16	uiKind;			//ECrimeKind.
	uint16	uiHow;			//Somebody got into their home, an EWayIn, until they've come back to it.
	uint16	uiNotices;		//The minutes until they find out what's gone from their pocket, or 0 once they have.
	uint16	uiBy;			//Who had it, if nobody saw that, or BEHAVIOUR_NONE.
};

DATA_OF_FIXED_WIDTH(SRobbed, 14);


//Somebody whom the police have caught.
struct SCrimeRecord
{
	uint16	uiWho;
	uint16	uiDay;			//The last time,
	uint8	uiCase;			//what it was for, an ECaseKind,
	uint8	uiTimes;		//and how often it's been.
};

DATA_OF_FIXED_WIDTH(SCrimeRecord, 6);


#define CMK_Crime		0x01	//They mean to do something, or look out for somebody who does.
#define CMK_Robbed		0x02	//They were, not long ago,
#define CMK_Unsafe		0x04	//and still feel it.
#define CMK_Loot		0x08	//They've something at home that they stole and mean to sell.
#define CMK_Prison		0x10	//They're in it, or
#define CMK_Visits		0x20	//are to see somebody there today.
#define CMK_Job			0x40	//They're in on one with others.
#define CMK_Awake		0x80	//They were held up in their own home, and sleep badly.


struct SCase;
class CPersonWorld;
class CFileReader;
class CFileWriter;


//Who means to do what to whom and does it, by themselves or with one who looks out: robbing people, picking their pockets and stealing cars.
//Who was robbed not long ago, and what the police have already caught somebody at.
class CPersonCrimes
{
protected:
	CPersonWorld*					mpcWorld;		//Who they are.  It has this.
	CArrayTemplate<SCrime>			masCrimes;
	CArrayTemplate<SRobbed>			masRobbed;
	CArrayTemplate<SCrimeRecord>	masRecords;
	CArrayTemplate<uint8>			mauiCrimesDue;	//By ECrimeKind, how many somebody still has to be found for.
	CArrayTemplate<uint8>			mauiCrimeMarks;	//By person, CMK_...  Not saved, as it's all in the others.

public:
	virtual void	Init(CPersonWorld* pcWorld);
	virtual void	Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	virtual bool	Find(SCrime* psDest);
	virtual bool	MayBeRobbed(uint16 uiWho);
	virtual void	SlipAway(uint16 uiWho, uint16 uiFrom);
	void			ShareWithGang(uint16 uiWho, uint16 uiMoney);
	bool			IsFree(uint16 uiWho);
	virtual uint8	StartCar(SCrime* psCrime);
	virtual bool	AskProtection(SCrime* psCrime);
	SRobbed*		AddRobbed(uint16 uiWho, uint8 uiKind);
	size			Num(void) const;
	SCrime*			Get(size uiCrime);
	SCrime*			FindBy(uint16 uiWho);
	bool			IsAimedAt(uint16 uiWho);
	void			Begin(SCrime* psCrime);
	uint8			GetProneness(uint16 uiWho);
	size			NumRobbed(void) const;
	SRobbed*		GetRobbed(size uiRobbed);
	bool			IsRobbedLately(uint16 uiWho);
	bool			FeelsUnsafe(uint16 uiWho);
	SCrimeRecord*	FindRecord(uint16 uiWho);
	bool			IsMarked(uint16 uiWho, uint8 uiMark);
	void			Mark(uint16 uiWho, uint8 uiMark);
	void			Unmark(uint16 uiWho, uint8 uiMark);
	bool			IsBusyWithLaw(uint16 uiWho);
	void			Stalk(uint16 uiWho);
	uint8			AddRecord(uint16 uiWho, uint8 uiCase);
	bool			Sentence(SCase* psCase);
	void			Pass(void);
	bool			IsDue(uint8 uiKind);
	void			FindWant(uint16 uiWho, SWant* psWant);
	bool			Do(uint16 uiWho, const STaskStep* psStep);
	bool			HoldUp(SCrime* psCrime);
	void			PickInPassing(SCrime* psCrime);
	void			Forget(uint16 uiWho);
	void			Start(void);

protected:
	virtual bool	IsInTown(uint16 uiWho);
	bool			TakeCar(SCrime* psCrime);
	void			MarkAll(void);
	bool			PassOne(SCrime* psCrime);
	bool			Try(uint8 uiKind);
	bool			RobThem(SCrime* psCrime);
	bool			TakeSmall(uint16 uiWho, uint16 uiFrom);
	bool			PickPocket(SCrime* psCrime);
	bool			TakeFromPocket(uint16 uiWho, uint16 uiFrom);
	bool			PocketCash(uint16 uiWho, uint16 uiFrom);
	bool			PocketThing(uint16 uiWho, uint16 uiFrom);
	uint32			FindInPocket(uint16 uiWho);
	bool			IsSeenPicking(uint16 uiWho, uint16 uiFrom);
	void			PassPicked(void);
	void			Fine(uint16 uiWho, uint16 uiFine);
};


#endif // __PERSON_CRIMES_H__

