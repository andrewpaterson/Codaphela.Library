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
#include "CreatureTasks.h"
#include "PersonWorld.h"


#define HOBBY_SECOND_1_IN	2		//Have two.
#define MACHINES_STRENGTH	31
#define MACHINES_DAYS		2		//One day in so many.
#define MACHINES_FROM		10		//Hours that they'd go between.
#define MACHINES_UNTIL		22
#define POOL_DAYS			3		//The same, for pool.
#define POOL_FROM			15
#define POOL_UNTIL			24


//Who has a hobby: how many of a hundred or so, and how many more of those who are to one side of a scale.
struct SHobbyKind
{
	const char*	szName;
	uint8		uiAges;
	uint8		uiWeight;
	uint8		uiScale;		//ECreatureScale,
	uint8		uiSide;			//EScaleSide of it,
	uint8		uiMore;			//and this much more.
	uint8		uiOwnScale;		//EPersonScale, and the same.
	uint8		uiOwnSide;
	uint8		uiOwnMore;
	uint16		uiTask;			//What they pick sooner than others do, or BEHAVIOUR_NONE,
	uint8		uiLiking;		//by this much, against how far off it is and what it costs.
};


//In the order of EPersonHobby.
static const SHobbyKind	gasHobbies[PHB_Num] =
{
//	 Name					Ages						Weight	Scale		Side		More	Own scale		Side		More	Task,				Liking
	{"Plays chess",			FOR_TEENS_UP,				14,		CSC_Calm,	SS_First,	10,		PSC_Driven,		SS_First,	6,		BEHAVIOUR_NONE,	0},
	{"Plays cards",			0,							0,		CSC_Calm,	SS_Neither,	0,		PSC_Thrifty,	SS_Neither,	0,		BEHAVIOUR_NONE,	0},	//By their habits.
	{"Gardens",				FOR_GROWN,					14,		CSC_Calm,	SS_First,	8,		PSC_Tidy,		SS_First,	10,		BEHAVIOUR_NONE,	0},
	{"Plays arcade games",	FOR_ALL,					14,		CSC_Lively,	SS_First,	10,		PSC_Driven,		SS_Second,	6,		PTA_PlayMachine,	12},
	{"Reads",				FOR_ALL,					16,		CSC_Lively,	SS_Second,	12,		PSC_Tidy,		SS_Neither,	0,		PTA_Read,	45},
	{"Jogs",				FOR_TEENS_UP,				7,		CSC_Lively,	SS_First,	12,		PSC_Driven,		SS_First,	12,		BEHAVIOUR_NONE,	0},
	{"Loves music",			FOR_ALL,					16,		CSC_Sociable,	SS_First,	8,	PSC_Tidy,		SS_Neither,	0,		PTA_Music,	45},
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetHobbyName(EPersonHobby eHobby) { return gasHobbies[eHobby].szName; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonHobbies::Init(CPersonWorld* pcWorld)
{
	CPersonTopic::Init(pcWorld);
	mauiHobbies.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonHobbies::Kill(void)
{
	mauiHobbies.Kill();
	CPersonTopic::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHobbies::Write(CFileWriter* pcFile) { return mauiHobbies.Write(pcFile); }
bool CPersonHobbies::Read(CFileReader* pcFile) { return mauiHobbies.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonHobbies::Forget(uint16 uiWho)
{
	if (uiWho < mauiHobbies.NumElements())
	{
		*mauiHobbies.Get(uiWho) = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHobbies::Has(uint16 uiWho, EPersonHobby eHobby) { return (uiWho < mauiHobbies.NumElements()) && ((*mauiHobbies.Get(uiWho) & (1 << eHobby)) != 0); }


//////////////////////////////////////////////////////////////////////////
//
// How likely one is to be theirs, against the others that they haven't got.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonHobbies::GetWeight(uint16 uiWho, EPersonHobby eHobby)
{
	const SHobbyKind*	psKind;
	int32				iWeight;

	psKind = &gasHobbies[eHobby];
	if (((psKind->uiAges & (1 << mpcWorld->GetCreature(uiWho)->uiAge)) == 0) || Has(uiWho, eHobby))
	{
		return 0;
	}
	iWeight = psKind->uiWeight;
	iWeight += ((psKind->uiSide != SS_Neither) && (GetScaleSide(mpcWorld->GetCreature(uiWho)->uiScales, psKind->uiScale) == psKind->uiSide)) ? psKind->uiMore : 0;
	iWeight += ((psKind->uiOwnSide != SS_Neither) && (GetScaleSide(mpcWorld->GetPerson(uiWho)->uiScales, psKind->uiOwnScale) == psKind->uiOwnSide)) ? psKind->uiOwnMore : 0;
	return iWeight;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonHobbies::Add(uint16 uiWho, uint32 uiChance)
{
	int32	iPick;
	int32	iAll;
	uint8	ui;

	iAll = 0;
	for (ui = 0; ui < PHB_Num; ui++)
	{
		iAll += GetWeight(uiWho, (EPersonHobby)ui);
	}
	iPick = (iAll != 0) ? (int32)(uiChance % (uint32)iAll) : 0;
	for (ui = 0; ui < PHB_Num; ui++)
	{
		iPick -= GetWeight(uiWho, (EPersonHobby)ui);
		if (iPick < 0)
		{
			*mauiHobbies.Get(uiWho) = (uint8)(*mauiHobbies.Get(uiWho) | (1 << ui));
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One or two, by what they're like and how old they are.  No random number's drawn for them, or it would change all that comes after.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHobbies::Choose(uint16 uiWho)
{
	uint32	uiChance;
	uint8	uiNone;

	uiNone = 0;
	while (mauiHobbies.NumElements() <= uiWho)
	{
		mauiHobbies.Add(&uiNone);
	}
	*mauiHobbies.Get(uiWho) = 0;
	if (mpcWorld->GetCreature(uiWho)->uiAge == CAG_Baby)
	{
		return;
	}
	uiChance = HashMix32(mpcWorld->GetSeed() * 613 + uiWho + (uint32)mpcWorld->GetDay() * 65537u);
	if ((mpcWorld->GetPerson(uiWho)->uiHabits & HABIT_GAMBLES) != 0)
	{
		*mauiHobbies.Get(uiWho) = 1 << PHB_Cards;
	}
	else
	{
		Add(uiWho, uiChance);
	}
	if ((uiChance >> 16) % HOBBY_SECOND_1_IN == 0)
	{
		Add(uiWho, HashMix32(uiChance));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How much more they like to do something than somebody would whose hobby it isn't.
//
//////////////////////////////////////////////////////////////////////////
int16 CPersonHobbies::GetLiking(uint16 uiWho, uint16 uiTask)
{
	uint8	ui;

	for (ui = 0; ui < PHB_Num; ui++)
	{
		if ((gasHobbies[ui].uiTask == uiTask) && Has(uiWho, (EPersonHobby)ui))
		{
			return gasHobbies[ui].uiLiking;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// An hour of one day in uiDays, one of their own.  uiFor tells one thing that it's for from another.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonHobbies::IsHourFor(uint16 uiWho, uint32 uiFor, uint32 uiDays, uint32 uiFrom, uint32 uiUntil)
{
	uint32	uiChance;

	uiChance = HashMix32(HashMix32(mpcWorld->GetSeed() * uiFor + uiWho) + mpcWorld->GetDay());
	return (uiChance % uiDays == 0) && (mpcWorld->GetMinuteOfDay() / 60 == (int32)(uiFrom + (uiChance >> 8) % (uiUntil - uiFrom)));
}


//////////////////////////////////////////////////////////////////////////
//
// A games hall, for whoever likes the machines, or pinball where they can have a drink with it, and pool for whoever likes a bar.
//
//////////////////////////////////////////////////////////////////////////
void CPersonHobbies::FindWant(uint16 uiWho, SWant* psWant)
{
	if (((mpcWorld->GetPerson(uiWho)->uiHabits & HABIT_DRINKS) != 0) && IsHourFor(uiWho, 1283, POOL_DAYS, POOL_FROM, POOL_UNTIL))
	{
		mpcWorld->WantOffer(uiWho, PTA_PlayPool, MACHINES_STRENGTH, BL_Need, CN_Fun, psWant);
	}
	if (!Has(uiWho, PHB_Arcade) || !IsHourFor(uiWho, 617, MACHINES_DAYS, MACHINES_FROM, MACHINES_UNTIL))
	{
		return;
	}
	if (((mpcWorld->GetDay() + uiWho) % 4 != 0) || !IsTaskForAge(PTA_PlayPinball, mpcWorld->GetCreature(uiWho)->uiAge) || !mpcWorld->WantOffer(uiWho, PTA_PlayPinball, MACHINES_STRENGTH, BL_Need, CN_Fun, psWant))
	{
		mpcWorld->WantOffer(uiWho, PTA_PlayMachine, MACHINES_STRENGTH, BL_Need, CN_Fun, psWant);
	}
}

