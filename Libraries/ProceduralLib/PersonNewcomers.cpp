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
#include "PersonWorld.h"


#define NEWCOMERS_FROM		(8 * 60)	//The first train that anybody comes by,
#define NEWCOMERS_UNTIL		(19 * 60)	//and the last.
#define NEWCOMERS_AT		10			//Minutes past each hour.
#define NEWCOMERS_MOST		4			//Together.
#define NEWCOMERS_PAIRS		45			//Of 100 who come with a partner, if there are two numbers for them.
#define NEWCOMERS_RUNG		3			//The best home that they begin in, of the ladder.
#define NEWCOMERS_WEEKS		5			//Whose rent they have with them,
#define NEWCOMERS_MONEY		160			//with this much more, at most.
#define NEWCOMERS_LOVE		70


//////////////////////////////////////////////////////////////////////////
//
// The numbers of those who've died or left, once they've been gone for some days.  How many there are, of no more than uiMost.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::FindFreed(uint16* puiFreed, uint8 uiMost)
{
	SHurt*	psHurt;
	size	ui;
	uint8	uiFreed;

	uiFreed = 0;
	for (ui = 0; (ui < masHurts.NumElements()) && (uiFreed < uiMost); ui++)
	{
		psHurt = masHurts.Get(ui);
		if ((psHurt->uiState == HS_Gone) && ((int16)(muiDay - psHurt->uiUntil) >= 0))
		{
			puiFreed[uiFreed] = psHurt->uiWho;
			uiFreed++;
		}
	}
	return uiFreed;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the freed come together, with somebody grown first: alone, as two, or as a family.  They're as old as those whose numbers they
// have were, so that there stay as many of each age.  How many there are.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonWorld::ChooseNewcomers(uint16* puiFreed, uint8 uiFreed, uint16* puiDest)
{
	uint8	auiAges[NEWCOMERS_MOST];
	uint8	uiCome;
	uint8	uiFirst;
	uint8	ui;
	bool	bPair;

	uiFirst = 0;
	for (ui = uiFreed; ui > 0; ui--)
	{
		auiAges[ui - 1] = GetCreature(puiFreed[ui - 1])->uiAge;
		uiFirst = (auiAges[ui - 1] >= CAG_Grown) ? (uint8)(ui - 1) : uiFirst;
	}
	if (auiAges[uiFirst] < CAG_Grown)
	{
		auiAges[uiFirst] = CAG_Grown;		//There's nobody for them to come with.
		GetCreature(puiFreed[uiFirst])->uiAge = CAG_Grown;
	}
	puiDest[0] = puiFreed[uiFirst];
	uiCome = 1;
	bPair = Random(0, 99) < NEWCOMERS_PAIRS;
	for (ui = 0; ui < uiFreed; ui++)
	{
		if ((ui != uiFirst) && bPair && (uiCome == 1) && (auiAges[ui] == auiAges[uiFirst]))
		{
			puiDest[1] = puiFreed[ui];
			uiCome = 2;
		}
	}
	for (ui = 0; ui < uiFreed; ui++)
	{
		if ((auiAges[ui] < CAG_Grown) && (auiAges[uiFirst] == CAG_Grown))
		{
			puiDest[uiCome] = puiFreed[ui];
			uiCome++;
		}
	}
	return uiCome;
}


//////////////////////////////////////////////////////////////////////////
//
// Now and then somebody comes to live here, for each who isn't here any more, as long as there's an empty home for them.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassNewcomers(void)
{
	uint16	auiFreed[NEWCOMERS_MOST];
	uint16	auiCome[NEWCOMERS_MOST];
	uint16	uiDwelling;
	uint8	uiFreed;
	uint8	uiCome;
	uint8	uiRung;

	if ((muiMinute % 60 != NEWCOMERS_AT) || (muiMinute < NEWCOMERS_FROM) || (muiMinute > NEWCOMERS_UNTIL))
	{
		return;
	}
	uiFreed = FindFreed(auiFreed, NEWCOMERS_MOST);
	if (uiFreed == 0)
	{
		return;
	}
	uiCome = ChooseNewcomers(auiFreed, uiFreed, auiCome);
	uiDwelling = BEHAVIOUR_NONE;
	for (uiRung = (uint8)Random(1, NEWCOMERS_RUNG); (uiRung != 0xff) && (uiDwelling == BEHAVIOUR_NONE); uiRung--)
	{
		uiDwelling = FindEmptyHome(uiRung, uiCome, INT32_MAX, auiCome[0], auiCome[0]);
	}
	if (uiDwelling != BEHAVIOUR_NONE)
	{
		ComeToLive(auiCome, uiCome, uiDwelling);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody knows them, and they've what they need for some weeks.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::ComeToLive(uint16* puiCome, uint8 uiCome, uint16 uiDwelling)
{
	uint16	uiHousehold;
	int32	iBrought;
	uint8	ui;

	uiHousehold = mpHouseholds->Open(uiDwelling, muiNow);
	AddThingHolders(uiHousehold);
	iBrought = (int32)mpHouseholds->GetDwelling(uiDwelling)->uiRent * NEWCOMERS_WEEKS + Random(NEWCOMERS_MONEY / 2, NEWCOMERS_MONEY);
	mpHouseholds->Earn(uiHousehold, iBrought);
	MoneyMoved(uiHousehold, BEHAVIOUR_NONE, iBrought, MW_Elsewhere);
	mpHouseholds->Get(uiHousehold)->uiAtHome = NEWCOMERS_MONEY / 2;
	for (ui = 0; ui < uiCome; ui++)
	{
		BeSomebodyNew(puiCome[ui], (ui >= 2) ? puiCome[0] : (uint16)BEHAVIOUR_NONE);
		mpHouseholds->Join(uiHousehold, puiCome[ui]);
		GetPerson(puiCome[ui])->uiHousehold = uiHousehold;
		GetCreature(puiCome[ui])->uiHome = uiDwelling;
		HasCome(puiCome[ui], puiCome[0]);
	}
	if ((uiCome >= 2) && (GetCreature(puiCome[1])->uiAge >= CAG_Grown))
	{
		mpTies->Add(puiCome[0], puiCome[1], CTI_Partner, NEWCOMERS_LOVE, CTR_TimeTogether, muiDay);
		mpTies->Add(puiCome[1], puiCome[0], CTI_Partner, NEWCOMERS_LOVE, CTR_TimeTogether, muiDay);
		AddCouple(puiCome[0], puiCome[1], CU_Together);
	}
	AddFamily(puiCome[0]);
	Settle(uiHousehold);
	BringBabies(uiHousehold);
	LearnWays(uiHousehold);
	for (ui = 0; ui < uiCome; ui++)
	{
		Arrive(puiCome[ui]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The number's theirs from now on, and whoever knew the one who had it doesn't know them.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::BeSomebodyNew(uint16 uiWho, uint16 uiLike)
{
	static const uint8	aauiYears[CAG_Old + 1][2] = { { 0, 2 }, { 4, 11 }, { 13, 17 }, { 20, 52 }, { 66, 84 } };
	SCreature*			psCreature;
	SPerson*			psPerson;
	size				ui;
	uint16				uiOther;
	uint8				uiAge;
	uint8				uiTie;

	for (ui = masHurts.NumElements(); ui > 0; ui--)
	{
		if (masHurts.Get(ui - 1)->uiWho == uiWho)
		{
			masHurts.RemoveAt(ui - 1);
		}
	}
	for (uiOther = 0; uiOther < NumWhos(); uiOther++)
	{
		mpTies->Remove(uiOther, uiWho);
	}
	ForgetSorrows(uiWho, true);
	for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
	{
		mpTies->Get(uiWho, uiTie)->Init();
	}
	psCreature = GetCreature(uiWho);
	uiAge = psCreature->uiAge;
	psCreature->Init();
	psCreature->uiAge = uiAge;
	psCreature->uiTended = muiNow;
	psCreature->uiBorn = (uint16)(Random((int16)aauiYears[uiAge][0], (int16)aauiYears[uiAge][1]) * 365 + Random(0, 364));
	MakePersonality(uiWho, uiLike);
	psPerson = GetPerson(uiWho);
	MakeNature(uiWho);
	psPerson->uiDress = PDR_Street;
	psPerson->uiPost = BEHAVIOUR_NONE;
	psPerson->uiAtPost = muiNow;
	mpHouseholds->SetPocket(uiWho, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// They come by train, with a bag, and walk home from there.  With no trains they're at home already.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Arrive(uint16 uiWho)
{
	SWant	sWant;
	SPlace	sStation;

	mpSteps->Drop(this, uiWho);
	SetPlace(uiWho, GetCreature(uiWho)->sHome);
	if ((GetCreature(uiWho)->uiAge == CAG_Baby) || !FindStation(uiWho, &sStation))
	{
		return;
	}
	SetPlace(uiWho, sStation);
	mpItems->AddCarried(PIT_Bag, 1, uiWho);
	sWant.Init(PTA_ComeToLive, POLICE_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Move, BEHAVIOUR_NONE);
	Begin(uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// For a town that has more to give whoever comes: a name, a look and something to wear.  Whoever comes with others has the first one's
// family name.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::HasCome(uint16, uint16) {}


//////////////////////////////////////////////////////////////////////////
//
// Where trains to other cities stop.  False with none.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::FindStation(uint16, SPlace*) { return false; }
