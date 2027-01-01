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
#ifndef __PERSON_HOUSEHOLDS_H__
#define __PERSON_HOUSEHOLDS_H__
#include "BaseLib/ArrayTemplate.h"
#include "StandardLib/Object.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "BehaviourPlace.h"


//What a household has to have done, by one of them at a time.
enum EPersonChore
{
	PCH_Food,
	PCH_Rubbish,
	PCH_Laundry,
	PCH_Tidy,
	PCH_Escort,
	PCH_Fetch,

	PCH_Num,
};


#define HOME_RUNGS			5		//Of the ladder of homes.
#define RENT_WEEKS_OWED		4		//How many weeks' rent they can owe before they have to go.
#define RENT_WEEKS_SAVED	12		//How many of the next rung's they save before they move up to it.
#define HOME_DEPOSIT		25		//Of 100 of what a home costs, that whoever buys it has to have.  A bank lends them the rest.
#define HOME_INTEREST		15		//Of 100 of what's lent, that's paid besides,
#define HOME_LOAN_WEEKS		60		//in so many weeks.
#define LOAN_WEEKS_MISSED	4		//How many weeks they can miss before they have to go.
#define LOAN_WEEKS_KEPT		6		//How many weeks' cost of their home they keep when they pay off more than they've to.
#define POCKET_LEAST		10		//With less cash than this on them they take some with them from home,
#define POCKET_FILLED		25		//up to this,
#define POCKET_MOST			60		//and with more than this they leave the rest there.
#define HOME_CASH_FIRST		80		//At home, at most, of what a household begins with, and what's left there when the rest goes to the bank.
#define HOME_CASH_MOST		250		//With more than this somebody takes it to the bank,
#define HOME_CASH_LEAST		20		//and with less than this, and enough there, fetches some.


//Somewhere to live.  Its number is that of the area its offers are in.
struct SDwelling
{
	uint16	uiHousehold;	//BEHAVIOUR_NONE if nobody lives there.
	uint16	uiRent;			//A week.
	uint8	uiBeds;
	uint8	uiRung;			//Of the ladder, of HOME_RUNGS: 0 is free.
	uint16	uiPad;
	int32	iPrice;			//What it's bought and sold for, 0 for one that's let.  Its rent is only what it costs to keep up, if it isn't.
};

DATA_OF_FIXED_WIDTH(SDwelling, 12);


//Those who share a home, its rent and their money.  Their numbers needn't follow one another (CHouseholds::GetNext).
struct SHousehold
{
	int32	iMoney;					//All they have: what's at home, in their pockets and, the rest of it, in the bank.
	uint16	uiDwelling;				//BEHAVIOUR_NONE for a household that there isn't any more, with nobody in it.
	uint16	uiFirst;				//Whoever's first of them: GetNext has whoever's next.
	uint8	uiPeople;
	uint8	uiWeeksOwed;
	uint8	uiMoves;				//How often they've moved home.
	uint8	uiLooked;				//The day that one of them last went to buy something, by its lowest eight bits.
	uint16	uiDebt;					//To a moneylender.
	uint16	auiClaimed[PCH_Num];	//Until when somebody has each of the chores in hand,
	uint16	auiClaimer[PCH_Num];	//and who.
	uint16	uiPledgedOn;			//The day that something was last taken to a pawn shop.
	SPlace	sLitter;				//Where something was left lying,
	uint16	uiLitter;				//how many times, 0 for nowhere.
	uint16	uiAtHome;				//The cash that's there.
	uint32	uiLarder;				//Holders of items.
	uint32	uiBin;
	uint32	uiThings;				//The holder of what they own.  It's of the household's number, and stays when there isn't one of it.
	uint32	uiPledged;				//The same, of what they own that's at a pawn shop.
	int32	iLoan;					//What they still have to pay a bank for their home,
	uint16	uiLoanWeek;				//how much of it each week,
	uint8	uiLoanMissed;			//and for how many weeks they haven't.
	uint8	uiPad;
	uint16	uiCareOwed;				//To a hospital, for having healed one of them.
	uint16	uiPadCare;
};

DATA_OF_FIXED_WIDTH(SHousehold, 76);


enum ERentWeek
{
	RW_Paid,
	RW_Owed,
	RW_MustGo,
	RW_CanMoveUp,
};


//The households, their accounts, and the homes there are.  Money comes from nowhere and what's spent is gone.
//Design page: Docs/libraries/procedurallib/behaviour.md
class CHouseholds : public CObject
{
CONSTRUCTABLE(CHouseholds);
DESTRUCTABLE(CHouseholds);
protected:
	CArrayTemplate<SHousehold>	masHouseholds;
	CArrayTemplate<SDwelling>	masDwellings;
	CArrayTemplate<uint16>		mauiNext;		//Whoever's next of the same household, for each person,
	CArrayTemplate<uint16>		mauiPockets;	//and the cash that they've on them.

public:
	void		Init(uint16 uiDwellings, uint16 uiWhos);
	void		Class(void) override;
	void		Free(void) override;

	bool		Save(CObjectWriter* pcFile) override;
	bool		Load(CObjectReader* pcFile) override;

	uint16		Add(uint16 uiDwelling, uint16 uiFirst, uint8 uiPeople, int32 iMoney);
	uint16		Open(uint16 uiDwelling, uint16 uiNow);
	void		Close(uint16 uiHousehold);
	void		Join(uint16 uiHousehold, uint16 uiWho);
	void		Leave(uint16 uiHousehold, uint16 uiWho, uint16 uiNow);
	uint16		NumHouseholds(void);
	uint16		NumDwellings(void);
	SHousehold*	Get(uint16 uiHousehold);
	SDwelling*	GetDwelling(uint16 uiDwelling);
	uint16		GetNext(uint16 uiWho);
	void		SetNext(uint16 uiWho, uint16 uiNext);
	uint16		GetMember(uint16 uiHousehold, uint8 uiMember);

	void		Earn(uint16 uiHousehold, int32 iMoney);
	bool		Spend(uint16 uiHousehold, int32 iMoney);
	void		SpendMost(uint16 uiHousehold, uint16 uiMoney);
	int32		GetInBank(uint16 uiHousehold);
	uint16		GetPocket(uint16 uiWho);
	void		SetPocket(uint16 uiWho, uint16 uiCash);
	void		EarnCash(uint16 uiHousehold, uint16 uiWho, uint16 uiMoney);
	bool		Pay(uint16 uiHousehold, uint16 uiWho, uint16 uiMoney, bool bHome);
	void		PutBy(uint16 uiHousehold, uint16 uiWho);
	bool		IsTimeToBank(uint16 uiHousehold, uint16 uiWho);
	void		TakeCash(uint16 uiHousehold, uint16 uiWho);
	void		Bank(uint16 uiHousehold, uint16 uiWho);
	uint16		Rob(uint16 uiHousehold, uint16 uiWho, uint16 uiMost);
	uint16		RobHome(uint16 uiHousehold, uint16 uiMost);
	void		FitCash(uint16 uiHousehold);
	ERentWeek	PayRent(uint16 uiHousehold);

	int32		GetDeposit(uint16 uiDwelling);
	int32		GetWeeksCost(uint16 uiHousehold);
	void		SetLoan(uint16 uiHousehold, int32 iLoan);
	bool		PayLoan(uint16 uiHousehold);
	int32		GetLoanToPayOff(uint16 uiHousehold);

	uint16		FindDwelling(uint8 uiRung, uint8 uiPeople, uint16 uiFrom, int32 iMoney = 0);
	uint16		FindOnLadder(uint16 uiHousehold, bool bUp);
	void		Move(uint16 uiHousehold, uint16 uiDwelling);

protected:
	void		LeaveDwelling(uint16 uiHousehold);
	void		StartHousehold(SHousehold* psHousehold, uint16 uiDwelling, uint16 uiFirst, uint8 uiPeople, int32 iMoney);
};


#endif // __PERSON_HOUSEHOLDS_H__

