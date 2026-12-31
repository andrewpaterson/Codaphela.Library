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
//////////////////////////////////////////////////////////////////////////
//
// Feuds: what two gangs have against each other, what comes of it when their people meet, and what's owed for one who was killed.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "PersonTasks.h"
#include "PersonWorld.h"


#define FACE_RESTS			300		//Minutes after somebody's faced one of another gang that they let the next one be.
#define FACE_ONE_IN			4		//Of the minutes that two are by each other, how often it comes to something.
#define FACE_CHANCE			50		//How much of what it comes to is chance,
#define FACE_FREE			10		//and how much readier somebody of a gang of its own is.
#define SHOVES_FROM			50		//What that and the heat have to be together for a shove,
#define FIGHTS_FROM			80		//or a fight.
#define HEAT_MOST			100
#define HEAT_STARE			1		//What each puts on it.
#define HEAT_SHOVE			2
#define HEAT_FIGHT			4
#define HEAT_HURT			6
#define HEAT_COOLS			3		//A day.
#define SHOVED_RUNS			60		//Of 100 without the nerve, how many go when they've been shoved.
#define LIES_LOW			(20 * 60)	//Minutes after a fight that two gangs don't begin another.
#define JOINS_MOST			3		//Of each side besides the two who began it.
#define COOLS_AT			(4 * 60)
#define REVENGE_FROM		(14 * 60)
#define REVENGE_EACH		10		//Minutes between one look for whoever's to pay and the next.
#define REVENGE_SOONEST		1		//Days.
#define REVENGE_LATEST		3
#define REVENGE_TRIES		4		//Until they let it be.
#define REVENGE_DAYS		14		//The same.
#define OWED_HURT_DAYS		5		//That it's waited for whether somebody dies of it.
#define ROUND_ANSWERED		50		//Of 100 killed in revenge, how many are paid back in turn, and half as many each time after that.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonFeuds::Init(CPersonWorld* pcWorld)
{
	CPersonTopic::Init(pcWorld);
	mauiFaced.Init();
	masFeuds.Init();
	masOwed.Init();
	mauiFaced.GrowToAtLeastNumElements(pcWorld->NumWhos());
	mauiFaced.Zero();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonFeuds::Kill(void)
{
	masOwed.Kill();
	masFeuds.Kill();
	mauiFaced.Kill();
	CPersonTopic::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonFeuds::Write(CFileWriter* pcFile) { return mauiFaced.Write(pcFile) && masFeuds.Write(pcFile) && masOwed.Write(pcFile); }
bool CPersonFeuds::Read(CFileReader* pcFile) { return mauiFaced.Read(pcFile) && masFeuds.Read(pcFile) && masOwed.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPersonFeuds::Num(void) const { return masFeuds.NumElements(); }
SFeud* CPersonFeuds::Get(size uiFeud) { return masFeuds.Get(uiFeud); }
size CPersonFeuds::NumOwed(void) const { return masOwed.NumElements(); }
SOwed* CPersonFeuds::GetOwed(size uiOwed) { return masOwed.Get(uiOwed); }


//////////////////////////////////////////////////////////////////////////
//
// The number of whoever owns it or is paid by it, from 1, or 0.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonFeuds::GetSide(uint8 uiGang) { return (uint16)((mpcWorld->GetGangs()->Get(uiGang)->uiKind == GK_Free) ? mpcWorld->GetGangs()->Get(uiGang)->uiPays : mpcWorld->GetGangs()->Get(uiGang)->uiFrom + 1); }


//////////////////////////////////////////////////////////////////////////
//
// Those who run a family fight nobody themselves, and gangs of one family leave each other alone.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonFeuds::IsRivals(uint8 uiGang, uint8 uiOther)
{
	if ((uiGang == GANG_NONE) || (uiOther == GANG_NONE) || (uiGang == uiOther) || (mpcWorld->GetGangs()->Get(uiGang)->uiKind == GK_Family) || (mpcWorld->GetGangs()->Get(uiOther)->uiKind == GK_Family))
	{
		return false;
	}
	return (GetSide(uiGang) == 0) || (GetSide(uiGang) != GetSide(uiOther));
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if they've nothing against each other.
//
//////////////////////////////////////////////////////////////////////////
SFeud* CPersonFeuds::Find(uint8 uiGang, uint8 uiOther)
{
	SFeud*	psFeud;
	size	ui;

	for (ui = 0; ui < masFeuds.NumElements(); ui++)
	{
		psFeud = masFeuds.Get(ui);
		if (((psFeud->uiOne == uiGang) && (psFeud->uiOther == uiOther)) || ((psFeud->uiOne == uiOther) && (psFeud->uiOther == uiGang)))
		{
			return psFeud;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonFeuds::GetHeat(uint8 uiGang, uint8 uiOther)
{
	SFeud*	psFeud;

	psFeud = Find(uiGang, uiOther);
	return (uint8)((psFeud != NULL) ? psFeud->uiHeat : 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonFeuds::AddHeat(uint8 uiGang, uint8 uiOther, uint8 uiBy)
{
	SFeud*	psFeud;
	SFeud	sFeud;

	if (!IsRivals(uiGang, uiOther))
	{
		return;
	}
	psFeud = Find(uiGang, uiOther);
	if (psFeud == NULL)
	{
		sFeud.uiOne = uiGang;
		sFeud.uiOther = uiOther;
		sFeud.uiHeat = 0;
		sFeud.uiFights = 0;
		sFeud.uiFought = 0;
		masFeuds.Add(&sFeud);
		psFeud = masFeuds.Tail();
	}
	psFeud->uiHeat = (uint8)((psFeud->uiHeat + uiBy < HEAT_MOST) ? psFeud->uiHeat + uiBy : HEAT_MOST);
}


//////////////////////////////////////////////////////////////////////////
//
// Two gangs leave it at that, and nobody owes anything.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFeuds::End(uint8 uiGang, uint8 uiOther)
{
	SOwed*	psOwed;
	size	ui;

	for (ui = masFeuds.NumElements(); ui > 0; ui--)
	{
		if (masFeuds.Get(ui - 1) == Find(uiGang, uiOther))
		{
			masFeuds.RemoveAt(ui - 1);
		}
	}
	for (ui = masOwed.NumElements(); ui > 0; ui--)
	{
		psOwed = masOwed.Get(ui - 1);
		if (((psOwed->uiGang == uiGang) && (psOwed->uiOf == uiOther)) || ((psOwed->uiGang == uiOther) && (psOwed->uiOf == uiGang)))
		{
			masOwed.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two are out of doors and right by each other, how they look at each other, whose streets become whose, and who's to pay for one who
// was killed and who sees to it.  A town says.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonFeuds::IsFaceToFace(uint16 uiWho, uint16 uiOther) { return !mpcWorld->IsHome(uiWho) && !mpcWorld->IsHome(uiOther) && mpcWorld->IsNearby(uiWho, uiOther); }
void CPersonFeuds::Glare(uint16, uint16) {}
void CPersonFeuds::Won(uint8, uint8) {}
bool CPersonFeuds::FindRevenge(SOwed*, SCrime*) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// A stare, a shove or a fight, by how much there is between their gangs already.  Any of it makes that worse, but after a fight both lie low for
// most of a day, and nothing gets worse then.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFeuds::FaceOff(uint16 uiWho, uint16 uiOther)
{
	uint16	uiShoved;
	uint8	uiGang;
	uint8	uiTheirs;
	SFeud*	psFeud;
	int32	iLevel;
	bool	bLow;

	uiGang = mpcWorld->GetGangs()->GetOf(uiWho);
	uiTheirs = mpcWorld->GetGangs()->GetOf(uiOther);
	psFeud = Find(uiGang, uiTheirs);
	bLow = (psFeud != NULL) && (psFeud->uiFights != 0) && ((uint16)(mpcWorld->GetNow() - psFeud->uiFought) < LIES_LOW);
	*mauiFaced.Get(uiWho) = mpcWorld->GetNow();
	*mauiFaced.Get(uiOther) = mpcWorld->GetNow();
	iLevel = GetHeat(uiGang, uiTheirs) + mpcWorld->Random(0, FACE_CHANCE) + (((mpcWorld->GetGangs()->Get(uiGang)->uiKind == GK_Free) || (mpcWorld->GetGangs()->Get(uiTheirs)->uiKind == GK_Free)) ? FACE_FREE : 0);
	Glare(uiWho, uiOther);
	if (iLevel < SHOVES_FROM)
	{
		AddHeat(uiGang, uiTheirs, bLow ? 0 : HEAT_STARE);
		return;
	}
	mpcWorld->Resent(uiWho, uiOther, FIGHT_RESENTED, CTR_Fight);
	if (!bLow && (iLevel >= FIGHTS_FROM) && mpcWorld->GetFights()->Start(uiWho, uiOther))
	{
		AddHeat(uiGang, uiTheirs, HEAT_FIGHT);
		psFeud = Find(uiGang, uiTheirs);
		psFeud->uiFights = (uint8)((psFeud->uiFights < 255) ? psFeud->uiFights + 1 : 255);
		psFeud->uiFought = mpcWorld->GetNow();
		JoinIn(uiWho, uiOther);
		return;
	}
	AddHeat(uiGang, uiTheirs, bLow ? 0 : HEAT_SHOVE);
	uiShoved = mpcWorld->HasNerve(uiOther) ? uiWho : uiOther;
	if (!mpcWorld->HasNerve(uiShoved) && (mpcWorld->Random(0, 99) < SHOVED_RUNS))
	{
		mpcWorld->RunFrom(uiShoved, (uiShoved == uiWho) ? uiOther : uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Others of each side who are there go for each other, two at a time.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFeuds::JoinIn(uint16 uiWho, uint16 uiOther)
{
	uint16	uiMine;
	uint16	uiTheirs;
	int32	iJoined;

	iJoined = 0;
	uiTheirs = 0;
	for (uiMine = 0; (uiMine < mpcWorld->NumWhos()) && (iJoined < JOINS_MOST); uiMine++)
	{
		if ((mpcWorld->GetGangs()->GetOf(uiMine) != mpcWorld->GetGangs()->GetOf(uiWho)) || (uiMine == uiWho) || !mpcWorld->MayFight(uiMine) || !IsFaceToFace(uiMine, uiWho))
		{
			continue;
		}
		while ((uiTheirs < mpcWorld->NumWhos()) && ((mpcWorld->GetGangs()->GetOf(uiTheirs) != mpcWorld->GetGangs()->GetOf(uiOther)) || (uiTheirs == uiOther) || !mpcWorld->MayFight(uiTheirs) || !IsFaceToFace(uiTheirs, uiOther)))
		{
			uiTheirs++;
		}
		if (uiTheirs == mpcWorld->NumWhos())
		{
			return;
		}
		if (mpcWorld->GetFights()->Start(uiMine, uiTheirs))
		{
			*mauiFaced.Get(uiMine) = mpcWorld->GetNow();
			*mauiFaced.Get(uiTheirs) = mpcWorld->GetNow();
			iJoined++;
		}
		uiTheirs++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody who could face one of another gang now.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFeuds::PassMeetings(void)
{
	CArrayTemplate<uint16>	auiOut;
	uint16					uiWho;
	uint16					uiOther;
	size					ui;
	size					uiNext;

	auiOut.Init();
	for (uiWho = 0; (mpcWorld->GetGangs()->Num() > 1) && (uiWho < mpcWorld->NumWhos()); uiWho++)
	{
		if ((mpcWorld->GetGangs()->GetOf(uiWho) != GANG_NONE) && ((uint16)(mpcWorld->GetNow() - *mauiFaced.Get(uiWho)) >= FACE_RESTS) && !mpcWorld->IsHome(uiWho) && mpcWorld->MayFight(uiWho) && (mpcWorld->GetCases()->FindOf(uiWho, CS_Sent) == NULL) && (mpcWorld->GetSteps()->Get(uiWho)->sWant.sReason.uiLevel != BL_Reaction))
		{
			auiOut.Add(&uiWho);
		}
	}
	for (ui = 0; ui < auiOut.NumElements(); ui++)
	{
		uiWho = *auiOut.Get(ui);
		for (uiNext = ui + 1; uiNext < auiOut.NumElements(); uiNext++)
		{
			uiOther = *auiOut.Get(uiNext);
			if (!IsRivals(mpcWorld->GetGangs()->GetOf(uiWho), mpcWorld->GetGangs()->GetOf(uiOther)) || (*mauiFaced.Get(uiWho) == mpcWorld->GetNow()) || (*mauiFaced.Get(uiOther) == mpcWorld->GetNow()) || !IsFaceToFace(uiWho, uiOther) || (mpcWorld->Random(1, FACE_ONE_IN) != 1))
			{
				continue;
			}
			FaceOff(uiWho, uiOther);
		}
	}
	auiOut.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a gang has to pay back for one of its own, or for somebody whom one of its own lives with.  Whoever did it to pay something back has.  It
// isn't gone on with for ever.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFeuds::AddOwed(uint16 uiBy, uint16 uiOn)
{
	SCrime*	psCrime;
	SOwed	sOwed;
	uint16	uiOther;
	uint8	uiRound;

	sOwed.uiOf = mpcWorld->GetGangs()->GetOf(uiBy);
	sOwed.uiGang = mpcWorld->GetGangs()->GetOf(uiOn);
	for (uiOther = (mpcWorld->GetPerson(uiOn)->uiHousehold != BEHAVIOUR_NONE) ? mpcWorld->GetHouseholdOf(uiOn)->uiFirst : (uint16)BEHAVIOUR_NONE; (sOwed.uiGang == GANG_NONE) && (uiOther != BEHAVIOUR_NONE); uiOther = mpcWorld->GetHouseholds()->GetNext(uiOther))
	{
		sOwed.uiGang = mpcWorld->GetGangs()->GetOf(uiOther);
	}
	if (!IsRivals(sOwed.uiOf, sOwed.uiGang))
	{
		return;
	}
	AddHeat(sOwed.uiGang, sOwed.uiOf, HEAT_HURT);
	psCrime = mpcWorld->GetCrimes()->FindBy(uiBy);
	uiRound = (uint8)(((psCrime != NULL) && (psCrime->uiKind == CRM_Revenge)) ? psCrime->uiWhat + 1 : 0);
	if ((uiRound != 0) && (mpcWorld->Random(0, 99) >= (ROUND_ANSWERED >> (uiRound - 1))))
	{
		return;
	}
	sOwed.uiDead = uiOn;
	sOwed.uiBy = uiBy;
	sOwed.uiDay = (uint16)(mpcWorld->GetDay() + mpcWorld->Random(REVENGE_SOONEST, REVENGE_LATEST));
	sOwed.uiRound = uiRound;
	sOwed.uiState = OS_Hurt;
	sOwed.uiTries = 0;
	sOwed.uiPad = 0;
	masOwed.Add(&sOwed);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who'd been hurt has died, whether at once or later.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFeuds::OweFor(uint16 uiDead)
{
	size	ui;

	for (ui = 0; ui < masOwed.NumElements(); ui++)
	{
		if ((masOwed.Get(ui)->uiDead == uiDead) && (masOwed.Get(ui)->uiState == OS_Hurt))
		{
			masOwed.Get(ui)->uiState = OS_Killed;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who'd been hurt is up again, and whatever they die of later is something else.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFeuds::OweNothingFor(uint16 uiWho)
{
	size	ui;

	for (ui = masOwed.NumElements(); ui > 0; ui--)
	{
		if ((masOwed.Get(ui - 1)->uiDead == uiWho) && (masOwed.Get(ui - 1)->uiState == OS_Hurt))
		{
			masOwed.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What there is between any two is less each day, and what's owed is forgotten in the end.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFeuds::Cool(void)
{
	SFeud*	psFeud;
	SOwed*	psOwed;
	size	ui;

	for (ui = masFeuds.NumElements(); ui > 0; ui--)
	{
		psFeud = masFeuds.Get(ui - 1);
		if (psFeud->uiHeat <= HEAT_COOLS)
		{
			masFeuds.RemoveAt(ui - 1);
			continue;
		}
		psFeud->uiHeat -= HEAT_COOLS;
	}
	for (ui = masOwed.NumElements(); ui > 0; ui--)
	{
		psOwed = masOwed.Get(ui - 1);
		if (IsDayPast(mpcWorld->GetDay(), (uint16)(psOwed->uiDay + ((psOwed->uiState == OS_Hurt) ? OWED_HURT_DAYS : REVENGE_DAYS))))
		{
			masOwed.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two of a gang go after whoever killed one of theirs, or another of that gang, once the day's come.  A gang has one at a time to see to.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFeuds::PassRevenge(void)
{
	SOwed*	psOwed;
	SCrime	sCrime;
	size	ui;
	size	uiCrime;
	bool	bOut;

	for (ui = masOwed.NumElements(); ui > 0; ui--)
	{
		psOwed = masOwed.Get(ui - 1);
		if ((psOwed->uiState != OS_Killed) || !IsDayPast(mpcWorld->GetDay(), psOwed->uiDay))
		{
			continue;
		}
		bOut = false;
		for (uiCrime = 0; uiCrime < mpcWorld->GetCrimes()->Num(); uiCrime++)
		{
			bOut = bOut || ((mpcWorld->GetCrimes()->Get(uiCrime)->uiKind == CRM_Revenge) && (mpcWorld->GetGangs()->GetOf(mpcWorld->GetCrimes()->Get(uiCrime)->uiWho) == psOwed->uiGang));
		}
		sCrime.Init(CRM_Revenge);
		if (bOut || !FindRevenge(psOwed, &sCrime))
		{
			continue;
		}
		sCrime.uiWhat = psOwed->uiRound;
		mpcWorld->GetCrimes()->Begin(&sCrime);
		psOwed->uiTries++;
		if (psOwed->uiTries >= REVENGE_TRIES)
		{
			masOwed.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With whatever they have on them.  Whoever has nothing goes for them with their fists.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonFeuds::Avenge(SCrime* psCrime, uint16 uiWho)
{
	uint16	uiThem;
	uint8	uiGang;
	uint8	uiTheirs;
	size	ui;

	uiThem = psCrime->uiAgainst;
	psCrime->uiState = CRS_Away;
	uiGang = mpcWorld->GetGangs()->GetOf(uiWho);
	uiTheirs = mpcWorld->GetGangs()->GetOf(uiThem);
	if (!mpcWorld->IsNearby(uiWho, uiThem) || !mpcWorld->GetWeapons()->MayBeAttacked(uiThem) || (uiGang == GANG_NONE))
	{
		return false;
	}
	if (mpcWorld->GetWeapons()->Get(uiWho) == WE_None)
	{
		return mpcWorld->GetFights()->Start(uiWho, uiThem);
	}
	if (!mpcWorld->GetWeapons()->Use(uiWho, uiThem))
	{
		mpcWorld->GetWeapons()->TakeAim(uiWho, uiThem);
		mpcWorld->RunFrom(uiThem, uiWho);
		return true;
	}
	for (ui = masOwed.NumElements(); ui > 0; ui--)
	{
		if ((masOwed.Get(ui - 1)->uiGang == uiGang) && (masOwed.Get(ui - 1)->uiOf == uiTheirs) && (masOwed.Get(ui - 1)->uiState == OS_Killed))
		{
			masOwed.RemoveAt(ui - 1);
			break;
		}
	}
	mpcWorld->GetWeapons()->TakeAim(uiWho, uiThem);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.
//
//////////////////////////////////////////////////////////////////////////
void CPersonFeuds::Pass(void)
{
	PassMeetings();
	if (mpcWorld->GetMinuteOfDay() == COOLS_AT)
	{
		Cool();
	}
	if ((mpcWorld->GetMinuteOfDay() >= REVENGE_FROM) && (mpcWorld->GetMinuteOfDay() % REVENGE_EACH == 0) && !masOwed.IsEmpty())
	{
		PassRevenge();
	}
}
