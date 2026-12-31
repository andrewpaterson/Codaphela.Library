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
size CPersonWorld::NumFeuds(void) const { return masFeuds.NumElements(); }
SFeud* CPersonWorld::GetFeud(size uiFeud) { return masFeuds.Get(uiFeud); }
size CPersonWorld::NumOwed(void) const { return masOwed.NumElements(); }
SOwed* CPersonWorld::GetOwed(size uiOwed) { return masOwed.Get(uiOwed); }


//////////////////////////////////////////////////////////////////////////
//
// The number of whoever owns it or is paid by it, from 1, or 0.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetGangSide(uint8 uiGang) { return (uint16)((GetGangs()->Get(uiGang)->uiKind == GK_Free) ? GetGangs()->Get(uiGang)->uiPays : GetGangs()->Get(uiGang)->uiFrom + 1); }


//////////////////////////////////////////////////////////////////////////
//
// Those who run a family fight nobody themselves, and gangs of one family leave each other alone.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsRivals(uint8 uiGang, uint8 uiOther)
{
	if ((uiGang == GANG_NONE) || (uiOther == GANG_NONE) || (uiGang == uiOther) || (GetGangs()->Get(uiGang)->uiKind == GK_Family) || (GetGangs()->Get(uiOther)->uiKind == GK_Family))
	{
		return false;
	}
	return (GetGangSide(uiGang) == 0) || (GetGangSide(uiGang) != GetGangSide(uiOther));
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if they've nothing against each other.
//
//////////////////////////////////////////////////////////////////////////
SFeud* CPersonWorld::FindFeud(uint8 uiGang, uint8 uiOther)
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
uint8 CPersonWorld::GetHeat(uint8 uiGang, uint8 uiOther)
{
	SFeud*	psFeud;

	psFeud = FindFeud(uiGang, uiOther);
	return (uint8)((psFeud != NULL) ? psFeud->uiHeat : 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::AddHeat(uint8 uiGang, uint8 uiOther, uint8 uiBy)
{
	SFeud*	psFeud;
	SFeud	sFeud;

	if (!IsRivals(uiGang, uiOther))
	{
		return;
	}
	psFeud = FindFeud(uiGang, uiOther);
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
void CPersonWorld::EndFeud(uint8 uiGang, uint8 uiOther)
{
	SOwed*	psOwed;
	size	ui;

	for (ui = masFeuds.NumElements(); ui > 0; ui--)
	{
		if (masFeuds.Get(ui - 1) == FindFeud(uiGang, uiOther))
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
bool CPersonWorld::IsFaceToFace(uint16 uiWho, uint16 uiOther) { return !IsHome(uiWho) && !IsHome(uiOther) && IsNearby(uiWho, uiOther); }
void CPersonWorld::Glare(uint16, uint16) {}
void CPersonWorld::GangWon(uint8, uint8) {}
bool CPersonWorld::FindRevenge(SOwed*, SCrime*) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// A stare, a shove or a fight, by how much there is between their gangs already.  Any of it makes that worse, but after a fight both lie low for
// most of a day, and nothing gets worse then.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FaceOff(uint16 uiWho, uint16 uiOther)
{
	uint16	uiShoved;
	uint8	uiGang;
	uint8	uiTheirs;
	SFeud*	psFeud;
	int32	iLevel;
	bool	bLow;

	uiGang = GetGangs()->GetOf(uiWho);
	uiTheirs = GetGangs()->GetOf(uiOther);
	psFeud = FindFeud(uiGang, uiTheirs);
	bLow = (psFeud != NULL) && (psFeud->uiFights != 0) && ((uint16)(muiNow - psFeud->uiFought) < LIES_LOW);
	*mauiFaced.Get(uiWho) = muiNow;
	*mauiFaced.Get(uiOther) = muiNow;
	iLevel = GetHeat(uiGang, uiTheirs) + Random(0, FACE_CHANCE) + (((GetGangs()->Get(uiGang)->uiKind == GK_Free) || (GetGangs()->Get(uiTheirs)->uiKind == GK_Free)) ? FACE_FREE : 0);
	Glare(uiWho, uiOther);
	if (iLevel < SHOVES_FROM)
	{
		AddHeat(uiGang, uiTheirs, bLow ? 0 : HEAT_STARE);
		return;
	}
	Resent(uiWho, uiOther, FIGHT_RESENTED, CTR_Fight);
	if (!bLow && (iLevel >= FIGHTS_FROM) && GetFights()->Start(uiWho, uiOther))
	{
		AddHeat(uiGang, uiTheirs, HEAT_FIGHT);
		psFeud = FindFeud(uiGang, uiTheirs);
		psFeud->uiFights = (uint8)((psFeud->uiFights < 255) ? psFeud->uiFights + 1 : 255);
		psFeud->uiFought = muiNow;
		JoinIn(uiWho, uiOther);
		return;
	}
	AddHeat(uiGang, uiTheirs, bLow ? 0 : HEAT_SHOVE);
	uiShoved = HasNerve(uiOther) ? uiWho : uiOther;
	if (!HasNerve(uiShoved) && (Random(0, 99) < SHOVED_RUNS))
	{
		RunFrom(uiShoved, (uiShoved == uiWho) ? uiOther : uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Others of each side who are there go for each other, two at a time.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::JoinIn(uint16 uiWho, uint16 uiOther)
{
	uint16	uiMine;
	uint16	uiTheirs;
	int32	iJoined;

	iJoined = 0;
	uiTheirs = 0;
	for (uiMine = 0; (uiMine < NumWhos()) && (iJoined < JOINS_MOST); uiMine++)
	{
		if ((GetGangs()->GetOf(uiMine) != GetGangs()->GetOf(uiWho)) || (uiMine == uiWho) || !MayFight(uiMine) || !IsFaceToFace(uiMine, uiWho))
		{
			continue;
		}
		while ((uiTheirs < NumWhos()) && ((GetGangs()->GetOf(uiTheirs) != GetGangs()->GetOf(uiOther)) || (uiTheirs == uiOther) || !MayFight(uiTheirs) || !IsFaceToFace(uiTheirs, uiOther)))
		{
			uiTheirs++;
		}
		if (uiTheirs == NumWhos())
		{
			return;
		}
		if (GetFights()->Start(uiMine, uiTheirs))
		{
			*mauiFaced.Get(uiMine) = muiNow;
			*mauiFaced.Get(uiTheirs) = muiNow;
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
void CPersonWorld::PassMeetings(void)
{
	CArrayTemplate<uint16>	auiOut;
	uint16					uiWho;
	uint16					uiOther;
	size					ui;
	size					uiNext;

	auiOut.Init();
	for (uiWho = 0; (GetGangs()->Num() > 1) && (uiWho < NumWhos()); uiWho++)
	{
		if ((GetGangs()->GetOf(uiWho) != GANG_NONE) && ((uint16)(muiNow - *mauiFaced.Get(uiWho)) >= FACE_RESTS) && !IsHome(uiWho) && MayFight(uiWho) && (FindCaseOf(uiWho, CS_Sent) == NULL) && (mpSteps->Get(uiWho)->sWant.sReason.uiLevel != BL_Reaction))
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
			if (!IsRivals(GetGangs()->GetOf(uiWho), GetGangs()->GetOf(uiOther)) || (*mauiFaced.Get(uiWho) == muiNow) || (*mauiFaced.Get(uiOther) == muiNow) || !IsFaceToFace(uiWho, uiOther) || (Random(1, FACE_ONE_IN) != 1))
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
void CPersonWorld::AddOwed(uint16 uiBy, uint16 uiOn)
{
	SCrime*	psCrime;
	SOwed	sOwed;
	uint16	uiOther;
	uint8	uiRound;

	sOwed.uiOf = GetGangs()->GetOf(uiBy);
	sOwed.uiGang = GetGangs()->GetOf(uiOn);
	for (uiOther = (GetPerson(uiOn)->uiHousehold != BEHAVIOUR_NONE) ? GetHouseholdOf(uiOn)->uiFirst : (uint16)BEHAVIOUR_NONE; (sOwed.uiGang == GANG_NONE) && (uiOther != BEHAVIOUR_NONE); uiOther = mpHouseholds->GetNext(uiOther))
	{
		sOwed.uiGang = GetGangs()->GetOf(uiOther);
	}
	if (!IsRivals(sOwed.uiOf, sOwed.uiGang))
	{
		return;
	}
	AddHeat(sOwed.uiGang, sOwed.uiOf, HEAT_HURT);
	psCrime = FindCrimeBy(uiBy);
	uiRound = (uint8)(((psCrime != NULL) && (psCrime->uiKind == CRM_Revenge)) ? psCrime->uiWhat + 1 : 0);
	if ((uiRound != 0) && (Random(0, 99) >= (ROUND_ANSWERED >> (uiRound - 1))))
	{
		return;
	}
	sOwed.uiDead = uiOn;
	sOwed.uiBy = uiBy;
	sOwed.uiDay = (uint16)(muiDay + Random(REVENGE_SOONEST, REVENGE_LATEST));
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
void CPersonWorld::OweFor(uint16 uiDead)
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
// What there is between any two is less each day, and what's owed is forgotten in the end.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::CoolFeuds(void)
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
		if ((int16)(muiDay - psOwed->uiDay) >= ((psOwed->uiState == OS_Hurt) ? OWED_HURT_DAYS : REVENGE_DAYS))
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
void CPersonWorld::PassRevenge(void)
{
	SOwed*	psOwed;
	SCrime	sCrime;
	size	ui;
	size	uiCrime;
	bool	bOut;

	for (ui = masOwed.NumElements(); ui > 0; ui--)
	{
		psOwed = masOwed.Get(ui - 1);
		if ((psOwed->uiState != OS_Killed) || ((int16)(muiDay - psOwed->uiDay) < 0))
		{
			continue;
		}
		bOut = false;
		for (uiCrime = 0; uiCrime < masCrimes.NumElements(); uiCrime++)
		{
			bOut = bOut || ((masCrimes.Get(uiCrime)->uiKind == CRM_Revenge) && (GetGangs()->GetOf(masCrimes.Get(uiCrime)->uiWho) == psOwed->uiGang));
		}
		sCrime.Init(CRM_Revenge);
		if (bOut || !FindRevenge(psOwed, &sCrime))
		{
			continue;
		}
		sCrime.uiWhat = psOwed->uiRound;
		BeginCrime(&sCrime);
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
bool CPersonWorld::Avenge(SCrime* psCrime, uint16 uiWho)
{
	uint16	uiThem;
	uint8	uiGang;
	uint8	uiTheirs;
	size	ui;

	uiThem = psCrime->uiAgainst;
	psCrime->uiState = CRS_Away;
	uiGang = GetGangs()->GetOf(uiWho);
	uiTheirs = GetGangs()->GetOf(uiThem);
	if (!IsNearby(uiWho, uiThem) || !MayBeAttacked(uiThem) || (uiGang == GANG_NONE))
	{
		return false;
	}
	if (GetWeapon(uiWho) == WE_None)
	{
		return GetFights()->Start(uiWho, uiThem);
	}
	if (!UseWeapon(uiWho, uiThem))
	{
		TakeAim(uiWho, uiThem);
		RunFrom(uiThem, uiWho);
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
	TakeAim(uiWho, uiThem);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PassFeuds(void)
{
	PassMeetings();
	if (muiMinute == COOLS_AT)
	{
		CoolFeuds();
	}
	if ((muiMinute >= REVENGE_FROM) && (muiMinute % REVENGE_EACH == 0) && !masOwed.IsEmpty())
	{
		PassRevenge();
	}
}
