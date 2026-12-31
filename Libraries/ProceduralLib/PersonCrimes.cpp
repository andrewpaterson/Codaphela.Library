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
#include "BaseLib/HashOf.h"
#include "PersonWorld.h"


#define CRIME_PEOPLE		10000		//How many a town has for the numbers in gasCrimes to be its own.
#define CRIME_PARTS			20			//What each of their auiParts adds up to.
#define CRIME_PART_MINUTES	(4 * 60)
#define CRIME_DUE_MOST		3			//Of one kind, that nobody's been found for yet.
#define CRIME_TRIED_EACH	5			//Minutes between one look for somebody and the next.
#define CRIME_STRENGTH		230			//They don't think of their bed until it's done.
#define CRIME_NEEDED		200			//How strong what they're at may be, at most, for them to leave it for this.
#define SELL_STRENGTH		72			//Of getting rid of what they stole.
#define CRIME_FREE			90			//Minutes until they're due somewhere, at least.
#define CRIME_POOR			12
#define PRONE_GANG			5			//How much likelier it is of somebody in a gang.
#define GANG_PART			40			//Of 100 that they get for it, what goes to that.
#define CAUGHT_DAYS			4			//That nobody tries anything again for after they've been caught.
#define RECORD_DAYS			60			//That it counts against them for, the next time.
#define ROBBED_DAYS			21			//That whoever was robbed isn't again.
#define UNSAFE_DAYS			5			//That they feel it for.
#define MUG_FAR				1			//Minutes: how near is near enough.
#define MUG_NERVE			30			//Of 100 who'd stand up to somebody, how many do to a robber,
#define MUG_NO_NERVE		3			//and of those who wouldn't.
#define MUG_AT_BLADE		2			//One in so many of those still does to one who has something in their hand,
#define MUG_AT_GUN			6			//or a gun,
#define MUG_USES			60			//and of 100 of these so many are hurt with it.
#define MUG_RUNS			22			//Of 100 who don't, how many run.
#define MUG_ANGER			6			//Minutes until somebody who wouldn't hand anything over has to have gone for them.
#define MUG_MOST			250			//Cash.
#define MUG_THING			50			//Of 100, how often something small's taken as well.
#define CAR_AWAY			300			//Minutes until whoever stole a car has left it.


//How much of something there is in a big town.
struct SCrimeTerms
{
	uint8	uiADay;			//That are tried,
	uint8	uiOneIn;		//or one of them in so many days.
	uint8	auiParts[MINUTES_IN_DAY / CRIME_PART_MINUTES];		//When, in CRIME_PARTS-ths of the day's.
	uint8	uiMinutes;		//That they'd try for.
};


static const SCrimeTerms gasCrimes[CRM_Num] =
{
	{ 11,	1,	{ 6, 0, 1, 1, 3, 9 },	60 },		//Two in three come off.
	{ 20,	1,	{ 0, 0, 5, 7, 7, 1 },	60 },		//Four in five do.
	{ 8,	1,	{ 1, 0, 6, 6, 3, 4 },	120 },		//Three in four do.
	{ 4,	1,	{ 7, 1, 1, 1, 2, 8 },	120 },		//The same.
	{ 0,	1,	{ 0, 0, 5, 10, 5, 0 },	90 },
	{ 0,	1,	{ 0, 0, 0, 5, 5, 10 },	60 },
	{ 25,	1,	{ 0, 3, 5, 5, 6, 1 },	60 },		//One in five is noticed there and then.
	{ 1,	2,	{ 1, 0, 0, 0, 9, 10 },	0 },
	{ 1,	7,	{ 0, 0, 13, 7, 0, 0 },	0 },
};


//What comes of being caught.
struct SSentence
{
	uint8	uiFine;
	uint8	uiHoursLeast;		//In a cell.
	uint8	uiHoursMost;
	uint8	uiDaysLeast;		//In prison, instead of that.
	uint8	uiDaysMost;
};


#define SENTENCES		3		//The first time, the second, and any after that.
#define FINE_NOT_HELD	40		//For somebody who'd be held, but is that ill or there's nowhere.


static const SSentence gaasSentences[CK_Num][SENTENCES] =
{
	{ { 40, 0, 0, 0, 0 },	{ 0, 6, 12, 0, 0 },	{ 0, 0, 0, 2, 4 } },		//As for what's taken from a shop.
	{ { 0, 4, 10, 0, 0 },	{ 0, 4, 10, 0, 0 },	{ 0, 0, 0, 2, 3 } },
	{ { 0, 12, 24, 0, 0 },	{ 0, 0, 0, 4, 8 },	{ 0, 0, 0, 7, 14 } },
	{ { 40, 0, 0, 0, 0 },	{ 0, 6, 12, 0, 0 },	{ 0, 0, 0, 2, 4 } },
	{ { 0, 0, 0, 3, 6 },	{ 0, 0, 0, 6, 10 },	{ 0, 0, 0, 8, 14 } },
	{ { 0, 10, 20, 0, 0 },	{ 0, 0, 0, 3, 6 },	{ 0, 0, 0, 6, 12 } },
	{ { 0, 0, 0, 6, 12 },	{ 0, 0, 0, 10, 18 },	{ 0, 0, 0, 16, 28 } },
	{ { 0, 0, 0, 28, 40 },	{ 0, 0, 0, 40, 60 },	{ 0, 0, 0, 60, 80 } },
	{ { 0, 0, 0, 3, 6 },	{ 0, 0, 0, 6, 10 },	{ 0, 0, 0, 8, 14 } },
	{ { 120, 0, 0, 0, 0 },	{ 120, 0, 0, 0, 0 },	{ 0, 0, 0, 3, 6 } },
	{ { 0, 10, 20, 0, 0 },	{ 0, 0, 0, 3, 6 },	{ 0, 0, 0, 6, 12 } },
	{ { 0, 0, 0, 10, 16 },	{ 0, 0, 0, 16, 24 },	{ 0, 0, 0, 24, 40 } },
	{ { 0, 0, 0, 10, 16 },	{ 0, 0, 0, 16, 24 },	{ 0, 0, 0, 24, 40 } },
	{ { 0, 0, 0, 16, 26 },	{ 0, 0, 0, 26, 40 },	{ 0, 0, 0, 40, 60 } },
};


#define CELL_HOURS_LEAST	20		//For somebody who'd go to prison, where there's none.
#define CELL_HOURS_MOST		30
#define PRISON_WAY_MOST		600		//Minutes over what the way there takes.  They get off if they aren't there by then.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SCrime::Init(uint8 uiSetKind)
{
	sPlace.Init(0, 0);
	uiWho = BEHAVIOUR_NONE;
	uiWith = BEHAVIOUR_NONE;
	uiAgainst = BEHAVIOUR_NONE;
	uiWhat = BEHAVIOUR_NONE;
	uiUntil = 0;
	uiHow = WI_None;
	uiKind = uiSetKind;
	uiState = CRS_Going;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCrimes::Init(CPersonWorld* pcWorld)
{
	mpcWorld = pcWorld;
	masCrimes.Init();
	masRobbed.Init();
	masRecords.Init();
	mauiCrimesDue.Init();
	mauiCrimeMarks.Init();
	mauiCrimesDue.GrowToAtLeastNumElements(CRM_Num);
	mauiCrimesDue.Zero();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCrimes::Kill(void)
{
	mauiCrimeMarks.Kill();
	mauiCrimesDue.Kill();
	masRecords.Kill();
	masRobbed.Kill();
	masCrimes.Kill();
	mpcWorld = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::Write(CFileWriter* pcFile) { return masCrimes.Write(pcFile) && masRobbed.Write(pcFile) && masRecords.Write(pcFile) && mauiCrimesDue.Write(pcFile); }
bool CPersonCrimes::Read(CFileReader* pcFile) { return masCrimes.Read(pcFile) && masRobbed.Read(pcFile) && masRecords.Read(pcFile) && mauiCrimesDue.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPersonCrimes::Num(void) const { return masCrimes.NumElements(); }
SCrime* CPersonCrimes::Get(size uiCrime) { return masCrimes.Get(uiCrime); }
size CPersonCrimes::NumRobbed(void) const { return masRobbed.NumElements(); }
SRobbed* CPersonCrimes::GetRobbed(size uiRobbed) { return masRobbed.Get(uiRobbed); }


//////////////////////////////////////////////////////////////////////////
//
// What somebody has to do with it by themselves, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SCrime* CPersonCrimes::FindBy(uint16 uiWho)
{
	SCrime*	psCrime;
	size	ui;

	if ((*mauiCrimeMarks.Get(uiWho) & CMK_Crime) == 0)
	{
		return NULL;
	}
	for (ui = 0; ui < masCrimes.NumElements(); ui++)
	{
		psCrime = masCrimes.Get(ui);
		if ((psCrime->uiWho == uiWho) || (psCrime->uiWith == uiWho))
		{
			return psCrime;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's already after them.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::IsAimedAt(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masCrimes.NumElements(); ui++)
	{
		if (masCrimes.Get(ui)->uiAgainst == uiWho)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What's known of each at a glance, so that nobody looks through all of it to find that they've nothing to do with any.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCrimes::MarkAll(void)
{
	SCrime*		psCrime;
	SRobbed*	psRobbed;
	size		ui;
	size		uiHand;

	mauiCrimeMarks.Zero();
	for (ui = 0; ui < mpcWorld->GetJobs()->Num(); ui++)
	{
		for (uiHand = 0; uiHand < JOB_HANDS; uiHand++)
		{
			if (mpcWorld->GetJobs()->Get(ui)->asHands[uiHand].uiWho != BEHAVIOUR_NONE)
			{
				*mauiCrimeMarks.Get(mpcWorld->GetJobs()->Get(ui)->asHands[uiHand].uiWho) |= CMK_Job;
			}
		}
	}
	for (ui = 0; ui < masCrimes.NumElements(); ui++)
	{
		psCrime = masCrimes.Get(ui);
		*mauiCrimeMarks.Get(psCrime->uiWho) |= CMK_Crime;
		if (psCrime->uiWith != BEHAVIOUR_NONE)
		{
			*mauiCrimeMarks.Get(psCrime->uiWith) |= CMK_Crime;
		}
	}
	for (ui = 0; ui < masRobbed.NumElements(); ui++)
	{
		psRobbed = masRobbed.Get(ui);
		*mauiCrimeMarks.Get(psRobbed->uiWho) |= (uint8)(CMK_Robbed | ((((uint16)(mpcWorld->GetDay() - psRobbed->uiDay) < UNSAFE_DAYS) && (psRobbed->uiHow == WI_None) && (psRobbed->uiNotices == 0)) ? CMK_Unsafe : 0) | ((psRobbed->uiKind == CRM_HomeRobbery) ? CMK_Awake | CMK_Unsafe : 0));
	}
	for (ui = 0; ui < mpcWorld->GetPrison()->Num(); ui++)
	{
		*mauiCrimeMarks.Get(mpcWorld->GetPrison()->Get(ui)->uiWho) |= CMK_Prison;
		if (mpcWorld->GetPrison()->Get(ui)->uiVisitor != BEHAVIOUR_NONE)
		{
			*mauiCrimeMarks.Get(mpcWorld->GetPrison()->Get(ui)->uiVisitor) |= CMK_Visits;
		}
	}
	for (ui = 0; ui < mpcWorld->GetStealing()->Num(); ui++)
	{
		if (mpcWorld->GetStealing()->IsToSell(mpcWorld->GetStealing()->Get(ui)))
		{
			*mauiCrimeMarks.Get(mpcWorld->GetStealing()->Get(ui)->uiBy) |= CMK_Loot;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What there is about somebody, by CMK_..., without looking through it all.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::IsMarked(uint16 uiWho, uint8 uiMark) { return (*mauiCrimeMarks.Get(uiWho) & uiMark) != 0; }
void CPersonCrimes::Mark(uint16 uiWho, uint8 uiMark) { *mauiCrimeMarks.Get(uiWho) |= uiMark; }
void CPersonCrimes::Unmark(uint16 uiWho, uint8 uiMark) { *mauiCrimeMarks.Get(uiWho) &= (uint8)~uiMark; }


//////////////////////////////////////////////////////////////////////////
//
// Whether they were robbed not long ago, and aren't to be again.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::IsRobbedLately(uint16 uiWho) { return (*mauiCrimeMarks.Get(uiWho) & CMK_Robbed) != 0; }
bool CPersonCrimes::FeelsUnsafe(uint16 uiWho) { return (*mauiCrimeMarks.Get(uiWho) & CMK_Unsafe) != 0; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SRobbed* CPersonCrimes::AddRobbed(uint16 uiWho, uint8 uiKind)
{
	SRobbed	sRobbed;

	sRobbed.uiWho = uiWho;
	sRobbed.uiHousehold = mpcWorld->GetPerson(uiWho)->uiHousehold;
	sRobbed.uiDay = mpcWorld->GetDay();
	sRobbed.uiKind = uiKind;
	sRobbed.uiHow = WI_None;
	sRobbed.uiNotices = 0;
	sRobbed.uiBy = BEHAVIOUR_NONE;
	masRobbed.Add(&sRobbed);
	*mauiCrimeMarks.Get(uiWho) |= CMK_Robbed | CMK_Unsafe;
	return masRobbed.Tail();
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.  How many are tried is drawn first, and then somebody's found for each: so there are as many in a day as there should be,
// whoever's about.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCrimes::Pass(void)
{
	uint8*	puiDue;
	uint16	uiWho;
	size	ui;
	uint8	uiKind;

	for (ui = masCrimes.NumElements(); ui > 0; ui--)
	{
		uiWho = masCrimes.Get(ui - 1)->uiWho;
		if (!PassOne(masCrimes.Get(ui - 1)) && (ui <= masCrimes.NumElements()) && (masCrimes.Get(ui - 1)->uiWho == uiWho))		//It's forgotten already if they died of it.
		{
			masCrimes.RemoveAt(ui - 1);
		}
	}
	for (ui = masRobbed.NumElements(); ui > 0; ui--)
	{
		if ((uint16)(mpcWorld->GetDay() - masRobbed.Get(ui - 1)->uiDay) >= ROBBED_DAYS)
		{
			masRobbed.RemoveAt(ui - 1);
		}
	}
	for (ui = masRecords.NumElements(); ui > 0; ui--)
	{
		if ((uint16)(mpcWorld->GetDay() - masRecords.Get(ui - 1)->uiDay) >= RECORD_DAYS)
		{
			masRecords.RemoveAt(ui - 1);
		}
	}
	mpcWorld->GetStealing()->Pass();
	mpcWorld->GetBurglaries()->Pass();
	PassPicked();
	MarkAll();
	for (uiKind = 0; uiKind < CRM_Num; uiKind++)
	{
		puiDue = mauiCrimesDue.Get(uiKind);
		*puiDue = (uint8)(*puiDue + ((IsDue(uiKind) && (*puiDue < CRIME_DUE_MOST)) ? 1 : 0));
		if ((*puiDue > 0) && ((mpcWorld->GetMinuteOfDay() + uiKind) % CRIME_TRIED_EACH == 0) && Try(uiKind))
		{
			(*puiDue)--;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By chance, and not by Random, so that nothing else hangs on it.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::IsDue(uint8 uiKind)
{
	const SCrimeTerms*	psTerms;
	uint32				uiChance;

	psTerms = &gasCrimes[uiKind];
	uiChance = (uint32)mpcWorld->NumWhos() * psTerms->uiADay * psTerms->auiParts[mpcWorld->GetMinuteOfDay() / CRIME_PART_MINUTES];
	return HashMix32(mpcWorld->GetSeed() * 31 + ((uint32)mpcWorld->GetDay() * MINUTES_IN_DAY + mpcWorld->GetMinuteOfDay()) * CRM_Num + uiKind) % ((uint32)CRIME_PEOPLE * CRIME_PARTS * CRIME_PART_MINUTES * psTerms->uiOneIn) < uiChance;
}


//////////////////////////////////////////////////////////////////////////
//
// False if there's nobody for it now.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::Try(uint8 uiKind)
{
	SCrime	sCrime;

	if (uiKind >= CRM_HomeRobbery)
	{
		return mpcWorld->GetJobs()->Try(uiKind);
	}
	sCrime.Init(uiKind);
	if (!Find(&sCrime))
	{
		return false;
	}
	if ((uiKind == CRM_PickPocket) && (sCrime.uiState == CRS_At))
	{
		PickInPassing(&sCrime);
		return true;
	}
	Begin(&sCrime);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's to do it knows of it from now on.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCrimes::Begin(SCrime* psCrime)
{
	psCrime->uiUntil = (uint16)(mpcWorld->GetNow() + gasCrimes[psCrime->uiKind].uiMinutes);
	masCrimes.Add(psCrime);
	*mauiCrimeMarks.Get(psCrime->uiWho) |= CMK_Crime;
	mpcWorld->Decide(psCrime->uiWho);
	if (psCrime->uiWith != BEHAVIOUR_NONE)
	{
		*mauiCrimeMarks.Get(psCrime->uiWith) |= CMK_Crime;
		mpcWorld->Decide(psCrime->uiWith);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Who'd do it, to whom and where, by the town.  False if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::Find(SCrime*) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// Whether they're well, awake and with nothing to do that can't wait.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::IsFree(uint16 uiWho)
{
	SCreature*	psCreature;
	SDoing*		psDoing;

	psCreature = mpcWorld->GetCreature(uiWho);
	if ((psCreature->uiAge != CAG_Grown) || (psCreature->uiLife != CLF_Well) || (psCreature->uiUnwell != 0) || (mpcWorld->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || ((*mauiCrimeMarks.Get(uiWho) & (CMK_Crime | CMK_Job)) != 0) || (mpcWorld->GetGrief()->GetSadness(uiWho) != 0))
	{
		return false;
	}
	if (mpcWorld->IsAsleep(uiWho) || mpcWorld->GetWork()->IsWorking(uiWho) || mpcWorld->GetFights()->IsFighting(uiWho) || mpcWorld->GetWork()->IsDue(uiWho, 0) || mpcWorld->GetWork()->IsDue(uiWho, CRIME_FREE) || IsBusyWithLaw(uiWho) || (mpcWorld->GetHeld(uiWho) != BEHAVIOUR_NONE))
	{
		return false;
	}
	psDoing = mpcWorld->GetSteps()->Get(uiWho);
	return (psDoing->sWant.sReason.uiLevel != BL_Reaction) && (mpcWorld->GetSteps()->IsFree(uiWho) || (psDoing->sWant.uiStrength <= CRIME_NEEDED));
}


//////////////////////////////////////////////////////////////////////////
//
// How likely it is of them, or 0 if they never would, can't now or have somewhere to be.  It's the crooked, more so if they've nothing or no
// work, whoever's in a gang, and now and then somebody else who has nothing.  The young never do, nor those who run a family, nor whoever was
// caught not long ago.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonCrimes::GetProneness(uint16 uiWho)
{
	SCrimeRecord*	psRecord;
	EScaleSide		eHonest;
	uint8			uiGang;
	bool			bPoor;

	eHonest = GetScaleSide(mpcWorld->GetPerson(uiWho)->uiScales, PSC_Honest);
	uiGang = mpcWorld->GetGangs()->GetOf(uiWho);
	if ((eHonest == SS_First) || (mpcWorld->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || ((uiGang != GANG_NONE) && (mpcWorld->GetGangs()->Get(uiGang)->uiKind == GK_Family)))
	{
		return 0;
	}
	bPoor = mpcWorld->GetHouseholdOf(uiWho)->iMoney < CRIME_POOR;
	if (((eHonest != SS_Second) && !bPoor && (uiGang == GANG_NONE)) || !IsFree(uiWho))
	{
		return 0;
	}
	psRecord = FindRecord(uiWho);
	if ((psRecord != NULL) && ((uint16)(mpcWorld->GetDay() - psRecord->uiDay) < CAUGHT_DAYS))
	{
		return 0;
	}
	return (uint8)(((eHonest == SS_Second) ? 4 + (bPoor ? 4 : 0) + (mpcWorld->GetWork()->IsJob(uiWho) ? 0 : 2) : 1) + ((uiGang != GANG_NONE) ? PRONE_GANG : 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're wanted, held, in prison or an officer who's sent, or have seen something that they mean to tell of.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::IsBusyWithLaw(uint16 uiWho)
{
	SCase*	psCase;
	uint8	ui;

	for (ui = 0; ui < mpcWorld->GetCases()->Num(); ui++)
	{
		psCase = mpcWorld->GetCases()->Get(ui);
		if ((psCase->uiWho == uiWho) || (psCase->uiOfficer == uiWho) || ((psCase->uiTells == uiWho) && (psCase->uiState == CS_Seen)))
		{
			return true;
		}
	}
	return mpcWorld->GetPrison()->IsIn(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody robs the young, whoever's just been robbed, the police or a medic, nor whoever's at prayer or with somebody who has died.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::MayBeRobbed(uint16 uiWho)
{
	uint8	uiDress;

	if ((mpcWorld->GetCreature(uiWho)->uiAge < CAG_Grown) || (mpcWorld->GetCreature(uiWho)->uiLife != CLF_Well) || (mpcWorld->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || IsRobbedLately(uiWho) || mpcWorld->IsAsleep(uiWho) || mpcWorld->IsHome(uiWho) || mpcWorld->GetFights()->IsFighting(uiWho) || mpcWorld->GetCases()->IsLockedUp(uiWho))
	{
		return false;
	}
	uiDress = mpcWorld->GetPerson(uiWho)->uiDress;
	return !IsDressOfLaw(uiDress) && (uiDress != PDR_Warder) && !mpcWorld->GetWeapons()->IsLeftAlone(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// False once there's nothing more to it.  Whoever wouldn't hand anything over goes for the robber, as soon as they're not in the road.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::PassOne(SCrime* psCrime)
{
	uint16	uiTask;

	if ((mpcWorld->GetCreature(psCrime->uiWho)->uiLife != CLF_Well) || (mpcWorld->GetCases()->FindOf(psCrime->uiWho, CS_Caught) != NULL) || IsMinutePast(mpcWorld->GetNow(), psCrime->uiUntil))
	{
		return false;
	}
	if (mpcWorld->GetBurglaries()->IsWalkedInOn(psCrime))
	{
		return false;
	}
	if (psCrime->uiState == CRS_Refused)
	{
		return !mpcWorld->GetFights()->Start(psCrime->uiAgainst, psCrime->uiWho);
	}
	if ((psCrime->uiState == CRS_Chased) && (mpcWorld->GetSteps()->Get(psCrime->uiAgainst)->sWant.uiTask != PTA_RunAfter))
	{
		psCrime->uiState = CRS_Away;
	}
	uiTask = mpcWorld->GetSteps()->Get(psCrime->uiWho)->sWant.uiTask;
	return (psCrime->uiState == CRS_Going) || IsCrimeTask(uiTask);
}


//////////////////////////////////////////////////////////////////////////
//
// What they've made up their mind to do.  Once it's done they only get away.  With nothing like that on, they may sell what they stole.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCrimes::FindWant(uint16 uiWho, SWant* psWant)
{
	static const uint16	auiTasks[CRM_Num] = { PTA_Mug, PTA_ShopTheft, PTA_Burgle, PTA_StealCar, PTA_Protection, PTA_Avenge, PTA_PickPocket, PTA_Job, PTA_Job };
	SCrime*				psCrime;
	SWant				sWant;
	bool				bDoes;

	psCrime = FindBy(uiWho);
	if ((psCrime == NULL) && (((*mauiCrimeMarks.Get(uiWho) & CMK_Loot) != 0) || (mpcWorld->GetSteps()->Get(uiWho)->sWant.uiTask == PTA_SellStolen)) && mpcWorld->IsFreeToGo(uiWho))
	{
		mpcWorld->WantOffer(uiWho, PTA_SellStolen, SELL_STRENGTH, BL_Duty, PDU_Money, psWant);
		return;
	}
	if ((psCrime == NULL) || (psCrime->uiState > CRS_At))
	{
		return;
	}
	bDoes = (psCrime->uiWho == uiWho) || (psCrime->uiKind == CRM_Revenge);
	sWant.Init((uint16)(bDoes ? auiTasks[psCrime->uiKind] : (uint16)PTA_LookOut), CRIME_STRENGTH, ITEM_NONE, BL_Duty, PDU_Crime, bDoes ? psCrime->uiAgainst : psCrime->uiWho);
	KeepStronger(psWant, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// A robber goes on after whoever it is as they move, and leaves it if they've got to where they can't be robbed.  So does a pickpocket, who
// leaves it too if they've got on something.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCrimes::Stalk(uint16 uiWho)
{
	SDoing*	psDoing;
	SCrime*	psCrime;
	uint16	uiThem;

	psDoing = mpcWorld->GetSteps()->Get(uiWho);
	psCrime = FindBy(uiWho);
	uiThem = psDoing->sWant.sReason.uiWho;
	if ((psDoing->uiStep != 0) || (psCrime == NULL) || (uiThem == BEHAVIOUR_NONE))
	{
		return;
	}
	if (!MayBeRobbed(uiThem) || ((psCrime->uiKind == CRM_PickPocket) && !mpcWorld->GetCases()->MayBeCaught(uiThem)))
	{
		psCrime->uiState = CRS_Away;
		mpcWorld->GetSteps()->Drop(mpcWorld, uiWho);
		return;
	}
	if (mpcWorld->GetDistance(uiWho, mpcWorld->GetPlace(uiWho), mpcWorld->GetPlace(uiThem)) <= MUG_FAR)
	{
		psDoing->sPlace = mpcWorld->GetPlace(((psDoing->uiFlags & DOING_SEEN) != 0) ? uiWho : uiThem);	//Whoever's seen gets there by themselves.
		mpcWorld->GetSteps()->Arrive(uiWho);
		return;
	}
	mpcWorld->GetSteps()->Aim(mpcWorld, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::Do(uint16 uiWho, const STaskStep* psStep)
{
	SCrime*	psCrime;

	psCrime = FindBy(uiWho);
	if (psStep->uiAct == PAC_SellStolen)
	{
		return mpcWorld->GetStealing()->Sell(uiWho);
	}
	if (psStep->uiAct == PAC_JobCar)
	{
		return mpcWorld->GetJobs()->StartCar(uiWho);
	}
	if ((psStep->uiAct == PAC_Stow) && (mpcWorld->GetJobs()->FindOf(uiWho) != NULL))
	{
		return mpcWorld->Unpack(uiWho) || mpcWorld->GetBelongings()->PutAway(uiWho);
	}
	if (psCrime == NULL)
	{
		return false;
	}
	switch (psStep->uiAct)
	{
	case PAC_HoldUp:
		return HoldUp(psCrime);
	case PAC_Rob:
		return RobThem(psCrime);
	case PAC_PickPocket:
		return PickPocket(psCrime);
	case PAC_TakeUnpaid:
		return mpcWorld->GetStealing()->TakeUnpaid(psCrime);
	case PAC_OpenUp:
		return mpcWorld->GetBurglaries()->OpenUp(psCrime);
	case PAC_Ransack:
		return mpcWorld->GetBurglaries()->Ransack(psCrime);
	case PAC_Stow:
		return mpcWorld->Unpack(uiWho) || mpcWorld->GetBelongings()->PutAway(uiWho);
	case PAC_TakeCar:
		return TakeCar(psCrime);
	case PAC_Protection:
		return AskProtection(psCrime);
	case PAC_Avenge:
		return mpcWorld->GetFeuds()->Avenge(psCrime, uiWho);
	case PAC_LeaveCar:
		psCrime->uiState = CRS_Away;
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Most stand still and hand over what they have.  Some run, and a few won't have it: fewer of them when the robber shows a weapon, which may
// then be used.  Whoever has a worse one than the robber, and the nerve, shows that.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::HoldUp(SCrime* psCrime)
{
	SWant	sWant;
	uint16	uiWho;
	uint16	uiThem;
	int32	iNerve;

	uiWho = psCrime->uiWho;		//Whoever dies of it has their crimes forgotten, so psCrime isn't looked at once anybody may have.
	uiThem = psCrime->uiAgainst;
	if (!mpcWorld->IsNearby(uiWho, uiThem) || !MayBeRobbed(uiThem))
	{
		psCrime->uiState = CRS_Away;
		return false;
	}
	if ((mpcWorld->GetWeapons()->Get(uiThem) > mpcWorld->GetWeapons()->Get(uiWho)) && mpcWorld->HasNerve(uiThem))
	{
		psCrime->uiState = CRS_Away;
		mpcWorld->GetCases()->Add(uiWho, uiThem, CK_Mugging, true);
		AddRobbed(uiThem, CRM_Mugging);
		if (mpcWorld->GetWeapons()->Threaten(uiThem, uiWho) || !mpcWorld->GetWeapons()->Use(uiThem, uiWho))
		{
			mpcWorld->GetSteps()->Drop(mpcWorld, uiWho);		//They're in the middle of it.
			mpcWorld->RunFrom(uiWho, uiThem);
		}
		mpcWorld->GetWeapons()->TakeAim(uiThem, uiWho);
		return false;
	}
	iNerve = mpcWorld->HasNerve(uiThem) ? MUG_NERVE : MUG_NO_NERVE;
	iNerve = (mpcWorld->GetWeapons()->Get(uiWho) == WE_None) ? iNerve : iNerve / ((mpcWorld->GetWeapons()->Get(uiWho) >= WE_Pistol) ? MUG_AT_GUN : MUG_AT_BLADE);
	if (mpcWorld->Random(0, 99) < iNerve)
	{
		if ((mpcWorld->GetWeapons()->Get(uiWho) != WE_None) && (mpcWorld->Random(0, 99) < MUG_USES))
		{
			psCrime->uiState = CRS_Away;
			AddRobbed(uiThem, CRM_Mugging);
			if (!mpcWorld->GetWeapons()->Use(uiWho, uiThem))
			{
				mpcWorld->GetCases()->Add(uiWho, uiThem, CK_Mugging, true);		//Whoever's hit has a worse case than that.
			}
			return false;
		}
		psCrime->uiState = CRS_Refused;
		psCrime->uiUntil = (uint16)(mpcWorld->GetNow() + MUG_ANGER);
		mpcWorld->GetCases()->Add(uiWho, uiThem, CK_Mugging, true);
		AddRobbed(uiThem, CRM_Mugging);
		return false;
	}
	if (mpcWorld->Random(0, 99) < MUG_RUNS)
	{
		psCrime->uiState = CRS_Away;
		mpcWorld->GetCases()->Add(uiWho, uiThem, CK_Mugging, true);
		AddRobbed(uiThem, CRM_Mugging);
		mpcWorld->RunFrom(uiThem, uiWho);
		return false;
	}
	sWant.Init(PTA_HandOver, FIGHT_STRENGTH, ITEM_NONE, BL_Reaction, PDU_Robbed, uiWho);
	if (!mpcWorld->GetSteps()->BreakIn(mpcWorld, uiThem, &sWant) || !mpcWorld->GetSteps()->Begin(mpcWorld, uiThem, &sWant))
	{
		return false;		//They've something to put down first.
	}
	psCrime->uiState = CRS_At;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Their gang has its part of what they've just got from a crime.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCrimes::ShareWithGang(uint16 uiWho, uint16 uiMoney)
{
	uint16	uiPart;

	uiPart = (uint16)((mpcWorld->GetGangs()->GetOf(uiWho) != GANG_NONE) ? (int32)uiMoney * GANG_PART / 100 : 0);
	if ((uiPart != 0) && mpcWorld->PayFor(uiWho, uiPart, MW_Person))
	{
		mpcWorld->GetGangs()->Get(mpcWorld->GetGangs()->GetOf(uiWho))->iMoney += uiPart;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For a town that has shops.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::AskProtection(SCrime*) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// All the cash they've on them, and often something small of theirs.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::RobThem(SCrime* psCrime)
{
	uint16	uiThem;
	uint16	uiMoney;

	uiThem = psCrime->uiAgainst;
	psCrime->uiState = CRS_Away;
	if (!mpcWorld->IsNearby(psCrime->uiWho, uiThem) || (mpcWorld->GetPerson(uiThem)->uiHousehold == BEHAVIOUR_NONE))
	{
		return false;
	}
	uiMoney = mpcWorld->GetHouseholds()->Rob(mpcWorld->GetPerson(uiThem)->uiHousehold, uiThem, MUG_MOST);
	if (uiMoney > 0)
	{
		mpcWorld->EarnCash(psCrime->uiWho, uiMoney, MW_Person);
		ShareWithGang(psCrime->uiWho, uiMoney);
	}
	if (mpcWorld->Random(0, 99) < MUG_THING)
	{
		TakeSmall(psCrime->uiWho, uiThem);
	}
	mpcWorld->GetCases()->Add(psCrime->uiWho, uiThem, CK_Mugging, true);
	AddRobbed(uiThem, CRM_Mugging);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Something that they've on them, such as a watch.  It's still theirs.  False if they've nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::TakeSmall(uint16 uiWho, uint16 uiFrom)
{
	SThingTerms	sTerms;
	uint32		uiItem;
	uint16		uiHousehold;

	uiHousehold = mpcWorld->GetPerson(uiFrom)->uiHousehold;
	for (uiItem = mpcWorld->GetItems()->GetFirstHeld(mpcWorld->GetHouseholds()->Get(uiHousehold)->uiThings); uiItem != ITEM_NONE; uiItem = mpcWorld->GetItems()->GetNext(uiItem))
	{
		if ((mpcWorld->GetItems()->GetOwner(uiItem) == uiFrom) && mpcWorld->GetBelongings()->GetTerms(mpcWorld->GetItems()->GetState(uiItem), &sTerms) && (sTerms.uiSize == TZ_Pocket) && mpcWorld->GetItems()->PickUp(uiItem, uiWho))
		{
			mpcWorld->GetStealing()->Add(uiItem, uiWho, uiFrom, BEHAVIOUR_NONE);
			mpcWorld->GetBelongings()->Changed(uiHousehold);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How a town lets somebody into a car that isn't theirs, an EWayIn.  WI_None if they can't.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonCrimes::StartCar(SCrime*) { return WI_None; }


//////////////////////////////////////////////////////////////////////////
//
// Somebody may see it, whether they get in or not.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::TakeCar(SCrime* psCrime)
{
	psCrime->uiHow = StartCar(psCrime);
	mpcWorld->GetCases()->Add(psCrime->uiWho, psCrime->uiAgainst, CK_CarTheft, false);
	if (psCrime->uiHow == WI_None)
	{
		psCrime->uiState = CRS_Away;
		return false;
	}
	psCrime->uiState = CRS_At;
	psCrime->uiUntil = (uint16)(mpcWorld->GetNow() + CAR_AWAY);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What the police have caught them for before, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SCrimeRecord* CPersonCrimes::FindRecord(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masRecords.NumElements(); ui++)
	{
		if (masRecords.Get(ui)->uiWho == uiWho)
		{
			return masRecords.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// They've been caught once more.  How often that is now.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonCrimes::AddRecord(uint16 uiWho, uint8 uiCase)
{
	SCrimeRecord*	psRecord;
	SCrimeRecord	sRecord;

	psRecord = FindRecord(uiWho);
	if (psRecord == NULL)
	{
		sRecord.uiWho = uiWho;
		sRecord.uiTimes = 0;
		masRecords.Add(&sRecord);
		psRecord = masRecords.Get(masRecords.NumElements() - 1);
	}
	psRecord->uiDay = mpcWorld->GetDay();
	psRecord->uiCase = uiCase;
	psRecord->uiTimes = (uint8)((psRecord->uiTimes < UINT8_MAX) ? psRecord->uiTimes + 1 : psRecord->uiTimes);
	return psRecord->uiTimes;
}


//////////////////////////////////////////////////////////////////////////
//
// What's to become of somebody who's been caught, by what it was and how often it's been: a fine there and then, some hours in a cell or
// some days in prison, by way of a cell if nobody there can bring them to it.  Where there's no prison, or if they'd leave children with nobody, it's a day in a cell.  False if they're let go, fined.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonCrimes::Sentence(SCase* psCase)
{
	const SSentence*	psSentence;
	SPlace				sCell;
	uint16				uiMinutes;
	uint8				uiTimes;

	uiTimes = AddRecord(psCase->uiWho, psCase->uiKind);
	psSentence = &gaasSentences[psCase->uiKind][((uiTimes < SENTENCES) ? uiTimes : SENTENCES) - 1];
	psCase->uiDays = 0;
	psCase->uiMove = CM_None;
	if (mpcWorld->GetCases()->IsInCare(psCase->uiWho) || (psSentence->uiFine != 0))
	{
		Fine(psCase->uiWho, psSentence->uiFine);
		return false;
	}
	if ((psSentence->uiDaysMost != 0) && mpcWorld->GetPrison()->MayGo(psCase->uiWho) && mpcWorld->GetCases()->FindCell(psCase->uiWho, &psCase->sPlace, true))
	{
		psCase->uiDays = (uint16)mpcWorld->Random(psSentence->uiDaysLeast, psSentence->uiDaysMost);
		uiMinutes = PRISON_WAY_MOST;		//The rest of it's counted from when they're there.
		if (!mpcWorld->GetCases()->CanBringThere(psCase->uiOfficer, psCase->sPlace) && mpcWorld->GetCases()->FindCell(psCase->uiWho, &sCell, false))
		{
			psCase->sPlace = sCell;
			psCase->uiMove = CM_Waits;
			uiMinutes = (uint16)mpcWorld->Random(CELL_HOURS_LEAST * 60, CELL_HOURS_MOST * 60);	//That's all of it, if nobody ever comes.
		}
	}
	else if (mpcWorld->GetCases()->FindCell(psCase->uiWho, &psCase->sPlace, false))
	{
		uiMinutes = (uint16)((psSentence->uiDaysMost != 0) ? mpcWorld->Random(CELL_HOURS_LEAST * 60, CELL_HOURS_MOST * 60) : mpcWorld->Random(psSentence->uiHoursLeast * 60, psSentence->uiHoursMost * 60));
	}
	else
	{
		Fine(psCase->uiWho, psSentence->uiFine);
		return false;
	}
	psCase->uiUntil = (uint16)(mpcWorld->GetNow() + mpcWorld->GetDistance(psCase->uiWho, mpcWorld->GetPlace(psCase->uiWho), psCase->sPlace) + uiMinutes);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonCrimes::Fine(uint16 uiWho, uint16 uiFine) { mpcWorld->PayFor(uiWho, (uiFine != 0) ? uiFine : (uint16)FINE_NOT_HELD, MW_City); }


//////////////////////////////////////////////////////////////////////////
//
// Somebody else may have their number.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCrimes::Forget(uint16 uiWho)
{
	SCrime*	psCrime;
	size	ui;

	for (ui = masCrimes.NumElements(); ui > 0; ui--)
	{
		psCrime = masCrimes.Get(ui - 1);
		if ((psCrime->uiWho == uiWho) || (psCrime->uiAgainst == uiWho))
		{
			masCrimes.RemoveAt(ui - 1);
		}
		else if (psCrime->uiWith == uiWho)
		{
			psCrime->uiWith = BEHAVIOUR_NONE;
		}
	}
	for (ui = masRobbed.NumElements(); ui > 0; ui--)
	{
		if (masRobbed.Get(ui - 1)->uiWho == uiWho)
		{
			masRobbed.RemoveAt(ui - 1);
		}
		else if (masRobbed.Get(ui - 1)->uiBy == uiWho)
		{
			masRobbed.Get(ui - 1)->uiBy = BEHAVIOUR_NONE;
		}
	}
	for (ui = masRecords.NumElements(); ui > 0; ui--)
	{
		if (masRecords.Get(ui - 1)->uiWho == uiWho)
		{
			masRecords.RemoveAt(ui - 1);
		}
	}
	mpcWorld->GetStealing()->Forget(uiWho);
	MarkAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Once the world has its people.  What's marked of them isn't saved, as it's all in the lists.
//
//////////////////////////////////////////////////////////////////////////
void CPersonCrimes::Start(void)
{
	mauiCrimeMarks.GrowToAtLeastNumElements(mpcWorld->NumWhos());
	MarkAll();
}
