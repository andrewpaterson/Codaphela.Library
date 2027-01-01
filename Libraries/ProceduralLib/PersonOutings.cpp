//////////////////////////////////////////////////////////////////////////
//
// ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **
// 
// Copyright (c) 2026 Andrew Paterson
// 
// This file is part of The Codaphela Project: Codaphela ProceduralLib
// 
// Codaphela ProceduralLib is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// Codaphela ProceduralLib is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
// 
// You should have received a copy of the GNU Lesser General Public License
// along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.
// 
// ** ------------------------------------------------------------------------
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "PersonWorld.h"


#define SMOKE_STRENGTH		45
#define DRINK_STRENGTH		44
#define GAMBLE_STRENGTH		43
#define HAIR_STRENGTH		32
#define PRAY_STRENGTH		33
#define PRAY_DAYS			3		//From one time to the next.
#define MEDIC_STRENGTH		95
#define WARD_STRENGTH		170
#define MONEY_STRENGTH		70
#define HABIT_FAR			75		//Minutes.  The longest walk that's worth it for a habit.
#define REDEEM_STRENGTH		30
#define GO_OUT_FREE			180		//Minutes before they're due anywhere that somebody still goes out.
#define HAIR_HOURS			331		//One of these is when somebody's hair wants cutting.  It isn't a number of days, so that it's another hour each time.
#define WIN_CHANCE			45		//Of 100, at cards.
#define FRIEND_THERE		14
#define NOISE_LIKED			12
#define MONEY_NONE_LEFT		12
#define MONEY_FOR_RENT		150		//With this in hand and rent owed, nobody pawns anything.
#define BUY_STRENGTH		29
#define GIFT_STRENGTH		60		//It has to be there for the day.
#define BANK_STRENGTH		28
#define BANK_KEENEST		14		//How much stronger that is at most,
#define BANK_KEENER			300		//by one for each of these at home.
#define BANK_ON_WAY			85		//With all that money on them.
#define BANK_FAR			180		//Minutes.  There aren't many.
#define LOAN_FROM			9		//The hour that the first of them see about a loan,
#define LOAN_HOURS			6		//and how many hours it is till the last do.
#define LOAN_ASKED			21		//Days till they ask what they'd be lent again.
#define DEALER_FAR			240		//Nor car dealers.
#define SELL_CAR_STRENGTH	71		//Before anything's pawned.
#define BUY_CAR_STRENGTH	31
#define CAR_FREE			360		//Minutes before they're due anywhere that they go to one.
#define CAR_TIRED			110		//Whoever's wearier than this leaves it for another day, as it takes hours.
#define FETCH_CAR_STRENGTH	74		//Of getting their own back from where it was left.
#define CAR_ON_WAY			85		//With the car, or with the money for one.
#define TIE_NEW				12


//What's played for money, one as often as another.
static const uint16	gauiGambles[] = {PTA_PlayCards, PTA_PlayCards, PTA_PlayRoulette, PTA_PlayBandit};


//////////////////////////////////////////////////////////////////////////
//
// Whether they've nowhere to be for a while and are up and well.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsFreeToGo(uint16 uiWho)
{
	if ((GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || (GetCreature(uiWho)->uiAge < CAG_Teen) || (GetCreature(uiWho)->uiUnwell != 0) || IsNight(uiWho))
	{
		return false;
	}
	return GetGrief()->StaysHome(uiWho) || (!GetWork()->IsDue(uiWho, 0) && !GetWork()->IsDue(uiWho, GO_OUT_FREE / 2) && !GetWork()->IsDue(uiWho, GO_OUT_FREE));
}


//////////////////////////////////////////////////////////////////////////
//
// The town's best offer of a task, which they keep to once they've begun.  False
// if there's none or it's too far for what it is, if they haven't the money or if
// something else comes first.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::WantOffer(uint16 uiWho, uint16 uiTask, uint8 uiStrength, EBehaviourLevel eLevel, uint8 uiWhat, SWant* psWant)
{
	SWant	sWant;
	uint32	uiOffer;
	uint16	uiFar;

	if ((psWant->uiTask != BEHAVIOUR_NONE) && (psWant->uiStrength >= uiStrength))
	{
		return false;
	}
	if (mcSteps.Get(uiWho)->sWant.uiTask == uiTask)
	{
		uiOffer = mcSteps.Get(uiWho)->sWant.uiOffer;
	}
	else
	{
		uiOffer = FindOffer(uiWho, uiTask);
		if ((uiOffer == ITEM_NONE) || (GetHouseholdOf(uiWho)->iMoney < (int32)GetPrice(uiOffer)))
		{
			return false;
		}
		uiFar = (uint16)(IsCarTask(uiTask) ? DEALER_FAR : (((uiTask == PTA_Bank) || (uiTask == PTA_SeeAboutLoan)) ? BANK_FAR : HABIT_FAR));
		if (((uiStrength < MONEY_STRENGTH) || IsCarTask(uiTask)) && (GetDistance(uiWho, GetPlace(uiWho), mpOffers->Get(uiOffer)->sPlace) > uiFar))
		{
			return false;
		}
	}
	sWant.Init(uiTask, uiStrength, uiOffer, eLevel, uiWhat, BEHAVIOUR_NONE);
	KeepStronger(psWant, &sWant);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A smoke by the door of where they live, a drink at a bar once a day, cards or
// another game in a back room every other one, a prayer at a shrine now and then, and once in a while
// a haircut.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindHabit(uint16 uiWho, SWant* psWant)
{
	SPerson*	psPerson;
	SWant		sWant;
	uint16		uiGame;

	psPerson = GetPerson(uiWho);
	if (((psPerson->uiHabits & HABIT_SMOKES) != 0) && IsMinutePast(muiNow, (uint16)(psPerson->uiSmoked + SMOKE_EACH)) && IsHome(uiWho) && !IsNight(uiWho))
	{
		sWant.Init(PTA_Smoke, SMOKE_STRENGTH, ITEM_NONE, BL_Need, CN_Fun, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
	}
	if (!IsFreeToGo(uiWho))
	{
		return;
	}
	if (((psPerson->uiHabits & HABIT_DRANK) == 0) && (((psPerson->uiHabits & HABIT_DRINKS) != 0) || GetGrief()->DrinksItOff(uiWho)))
	{
		WantOffer(uiWho, PTA_Drink, DRINK_STRENGTH, BL_Need, CN_Company, psWant);
	}
	if (((psPerson->uiHabits & (HABIT_GAMBLES | HABIT_GAMBLED)) == HABIT_GAMBLES) && (((muiDay + uiWho) & 1) == 0))
	{
		uiGame = gauiGambles[HashMix32(muiDay * 769 + uiWho) % (sizeof(gauiGambles) / sizeof(uint16))];
		if (!WantOffer(uiWho, uiGame, GAMBLE_STRENGTH, BL_Need, CN_Fun, psWant) && (uiGame != PTA_PlayCards))
		{
			WantOffer(uiWho, PTA_PlayCards, GAMBLE_STRENGTH, BL_Need, CN_Fun, psWant);
		}
	}
	GetHobbies()->FindWant(uiWho, psWant);
	if (((psPerson->uiHabits & (HABIT_PRAYS | HABIT_PRAYED)) == HABIT_PRAYS) && ((uint16)(muiDay + uiWho) % PRAY_DAYS == 0))
	{
		WantOffer(uiWho, PTA_Pray, PRAY_STRENGTH, BL_Duty, PDU_Prayers, psWant);
	}
	if ((uint16)(muiDay * 24 + muiMinute / 60 + uiWho) % HAIR_HOURS == 0)
	{
		WantOffer(uiWho, PTA_Haircut, HAIR_STRENGTH, BL_Duty, PDU_Hair, psWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's very ill goes to a hospital and lies in a bed there, and whoever's ill
// to a clinic.  They buy something for it if that's all they can pay for.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindCare(uint16 uiWho, SWant* psWant)
{
	bool	bInBed;

	bInBed = mcSteps.Get(uiWho)->sWant.uiTask == PTA_LieInWard;
	if ((GetCreature(uiWho)->uiUnwell == 0) || (GetCreature(uiWho)->uiAge < CAG_Teen) || (GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) || (IsNight(uiWho) && !bInBed))
	{
		return;
	}
	if ((GetCreature(uiWho)->uiUnwell >= WARD_UNWELL) && WantOffer(uiWho, PTA_LieInWard, WARD_STRENGTH, BL_Duty, PDU_Unwell, psWant))
	{
		return;
	}
	if ((mcSteps.Get(uiWho)->sWant.uiTask == PTA_BuyMedicine) || !WantOffer(uiWho, PTA_SeeMedic, MEDIC_STRENGTH, BL_Duty, PDU_Unwell, psWant))
	{
		WantOffer(uiWho, PTA_BuyMedicine, MEDIC_STRENGTH, BL_Duty, PDU_Unwell, psWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Something to buy, for themselves or for whoever has a birthday.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::WantThing(uint16 uiWho, SWant* psWant)
{
	bool	bGift;

	if (!GetBelongings()->IsTimeToBuy(uiWho))
	{
		return;
	}
	bGift = (GetLending()->FindGiftFor(uiWho) != BEHAVIOUR_NONE);
	WantOffer(uiWho, PTA_BuyThing, (uint8)(bGift ? GIFT_STRENGTH : BUY_STRENGTH), BL_Duty, (uint8)(bGift ? PDU_Gift : PDU_Thing), psWant);
}


//////////////////////////////////////////////////////////////////////////
//
// The first of a household pawns something when there's nothing left or the rent's
// owed, and gets it back when they can.  With nothing more to pawn there's the
// moneylender.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindMoney(uint16 uiWho, SWant* psWant)
{
	SHousehold*	psHousehold;
	uint32		uiPledge;
	uint16		uiHousehold;

	if (!IsFreeToGo(uiWho) || (GetCreature(uiWho)->uiAge < CAG_Grown))
	{
		return;
	}
	psHousehold = GetHouseholdOf(uiWho);
	if (psHousehold->uiFirst != uiWho)
	{
		if (psHousehold->iMoney >= MONEY_NONE_LEFT)
		{
			WantThing(uiWho, psWant);
		}
		return;
	}
	uiHousehold = GetPerson(uiWho)->uiHousehold;
	uiPledge = (psHousehold->uiWeeksOwed == 0) ? GetBelongings()->FindToRedeem(uiHousehold) : ITEM_NONE;
	if (uiPledge != ITEM_NONE)
	{
		WantOffer(uiWho, PTA_Redeem, REDEEM_STRENGTH, BL_Duty, PDU_Money, psWant);
	}
	else if ((psHousehold->iMoney >= MONEY_NONE_LEFT) && ((psHousehold->uiWeeksOwed == 0) || (psHousehold->iMoney >= MONEY_FOR_RENT)))
	{
		WantThing(uiWho, psWant);
	}
	else if ((mcSteps.Get(uiWho)->sWant.uiTask == PTA_Pawn) || (GetBelongings()->FindToPawn(uiWho) != ITEM_NONE))
	{
		WantOffer(uiWho, PTA_Pawn, MONEY_STRENGTH, BL_Duty, PDU_Money, psWant);
	}
	else if (psHousehold->uiDebt == 0)
	{
		WantOffer(uiWho, PTA_BorrowMoney, MONEY_STRENGTH, BL_Duty, PDU_Money, psWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Anybody grown who's at home takes what's too much to have there to the bank, or fetches some, unless another of them is at it.
// The more there is the sooner they go, and once they're on their way they see it through.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindBank(uint16 uiWho, SWant* psWant)
{
	uint16	uiHousehold;
	uint16	uiThem;
	uint16	uiKeen;

	uiHousehold = GetPerson(uiWho)->uiHousehold;
	if (uiHousehold == BEHAVIOUR_NONE)
	{
		return;
	}
	if (mcSteps.Get(uiWho)->sWant.uiTask == PTA_Bank)
	{
		WantOffer(uiWho, PTA_Bank, BANK_ON_WAY, BL_Duty, PDU_Bank, psWant);
		return;
	}
	if ((GetCreature(uiWho)->uiAge < CAG_Grown) || !IsHome(uiWho) || !IsFreeToGo(uiWho) || !mpHouseholds->IsTimeToBank(uiHousehold, uiWho))
	{
		return;
	}
	for (uiThem = GetHouseholdOf(uiWho)->uiFirst; uiThem != BEHAVIOUR_NONE; uiThem = mpHouseholds->GetNext(uiThem))
	{
		if (mcSteps.Get(uiThem)->sWant.uiTask == PTA_Bank)
		{
			return;
		}
	}
	uiKeen = (uint16)(GetHouseholdOf(uiWho)->uiAtHome / BANK_KEENER);
	uiKeen = (uiKeen < BANK_KEENEST) ? uiKeen : (uint16)BANK_KEENEST;
	WantOffer(uiWho, PTA_Bank, (uint8)(BANK_STRENGTH + uiKeen), BL_Duty, PDU_Bank, psWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever a household's first is sees a bank about what was lent for their home on one day of the week, if they've more than they live on, and
// pays off some of it.  Those who've saved as much as they'd need to move up from a home that's let to them go and ask what they'd be lent, now
// and then.  It's within one hour of the day, so nobody's back home in time to go again.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindLoan(uint16 uiWho, SWant* psWant)
{
	SHousehold*	psHousehold;
	uint16		uiHousehold;
	bool		bGoes;

	uiHousehold = GetPerson(uiWho)->uiHousehold;
	if ((uiHousehold == BEHAVIOUR_NONE) || (GetCreature(uiWho)->uiAge < CAG_Grown) || !IsFreeToGo(uiWho) || (muiMinute / 60 != LOAN_FROM + uiHousehold % LOAN_HOURS))
	{
		return;
	}
	psHousehold = GetHouseholdOf(uiWho);
	if ((psHousehold->uiFirst != uiWho) || (psHousehold->uiDwelling == BEHAVIOUR_NONE))
	{
		return;
	}
	if (psHousehold->iLoan > 0)
	{
		bGoes = ((GetDay() + uiHousehold) % DAYS_IN_WEEK == 0) && (mpHouseholds->GetLoanToPayOff(uiHousehold) >= (int32)psHousehold->uiLoanWeek);
	}
	else
	{
		bGoes = ((GetDay() + uiHousehold) % LOAN_ASKED == 0) && (mpHouseholds->GetDwelling(psHousehold->uiDwelling)->iPrice == 0) && (psHousehold->iMoney >= (int32)mpHouseholds->GetDwelling(psHousehold->uiDwelling)->uiRent * RENT_WEEKS_SAVED);
	}
	if (bGoes)
	{
		WantOffer(uiWho, PTA_SeeAboutLoan, BANK_STRENGTH, BL_Duty, PDU_Bank, psWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::PayOffLoan(uint16 uiHousehold)
{
	int32	iPaid;

	iPaid = mpHouseholds->GetLoanToPayOff(uiHousehold);
	if ((iPaid > 0) && mpHouseholds->Spend(uiHousehold, iPaid))
	{
		mpHouseholds->Get(uiHousehold)->iLoan -= iPaid;
		MoneyMoved(uiHousehold, BEHAVIOUR_NONE, -iPaid, MW_Bank);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever of a household is free takes a car that they can't keep to a dealer, buys one that they need, or fetches theirs once it's been
// found, one of them at a time.  Once they're on their way they see it through, until it's home.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::FindCar(uint16 uiWho, SWant* psWant)
{
	SWant	sWant;
	uint16	uiHousehold;
	uint16	uiTask;
	uint16	uiThem;

	uiHousehold = GetPerson(uiWho)->uiHousehold;
	if (uiHousehold == BEHAVIOUR_NONE)
	{
		return;
	}
	uiTask = mcSteps.Get(uiWho)->sWant.uiTask;
	sWant.Init(PTA_FetchCar, CAR_ON_WAY, ITEM_NONE, BL_Duty, PDU_Car, BEHAVIOUR_NONE);
	if (uiTask == PTA_FetchCar)
	{
		KeepStronger(psWant, &sWant);
		return;
	}
	if (IsCarTask(uiTask))
	{
		WantOffer(uiWho, uiTask, CAR_ON_WAY, BL_Duty, PDU_Car, psWant);
		return;
	}
	if ((GetCreature(uiWho)->uiAge < CAG_Grown) || (GetCreature(uiWho)->auiLevels[CN_Tiredness] < CAR_TIRED) || !IsFreeToGo(uiWho) || GetWork()->IsDue(uiWho, CAR_FREE - GO_OUT_FREE / 2) || GetWork()->IsDue(uiWho, CAR_FREE))
	{
		return;
	}
	for (uiThem = GetHouseholdOf(uiWho)->uiFirst; uiThem != BEHAVIOUR_NONE; uiThem = mpHouseholds->GetNext(uiThem))
	{
		if (IsCarTask(mcSteps.Get(uiThem)->sWant.uiTask) || (mcSteps.Get(uiThem)->sWant.uiTask == PTA_FetchCar))
		{
			return;
		}
	}
	if (IsCarToFetch(uiHousehold))
	{
		sWant.uiStrength = FETCH_CAR_STRENGTH;
		KeepStronger(psWant, &sWant);
		return;
	}
	if (IsCarToSell(uiHousehold))
	{
		WantOffer(uiWho, PTA_SellCar, SELL_CAR_STRENGTH, BL_Duty, PDU_Car, psWant);
	}
	else if (IsTimeToBuyCar(uiHousehold))
	{
		WantOffer(uiWho, PTA_BuyCar, BUY_CAR_STRENGTH, BL_Duty, PDU_Car, psWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's better where a friend's at it already, and by how much noise they like.
//
//////////////////////////////////////////////////////////////////////////
int16 CPersonWorld::GetSocialLiking(uint16 uiWho, uint32 uiOffer)
{
	SCreatureTie*	psTie;
	EScaleSide		eLively;
	int16			iLiking;

	eLively = GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Lively);
	iLiking = (int16)((eLively == SS_First) ? NOISE_LIKED : ((eLively == SS_Second) ? -NOISE_LIKED : 0));
	for (psTie = mpTies->GetFirst(uiWho); psTie != NULL; psTie = mpTies->GetNext(uiWho, psTie))
	{
		if ((psTie->iFeeling < TIE_LIKED) || !IsTaskSocial(mcSteps.Get(psTie->uiWho)->sWant.uiTask))
		{
			continue;
		}
		if (GetDistance(uiWho, GetPlace(psTie->uiWho), mpOffers->Get(uiOffer)->sPlace) <= TIE_NEARBY)
		{
			return (int16)(iLiking + FRIEND_THERE);
		}
	}
	return iLiking;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::DoOuting(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer)
{
	SPerson*	psPerson;

	psPerson = GetPerson(uiWho);
	switch (psStep->uiAct)
	{
	case PAC_ServeDrink:
		return mpItems->AddCarried(PIT_Drink, 0, uiWho) != ITEM_NONE;
	case PAC_Drank:
		psPerson->uiHabits |= HABIT_DRANK;
		Meet(uiWho, CN_Fun, CREATURE_FUN);
		return true;
	case PAC_Cards:
		psPerson->uiHabits |= HABIT_GAMBLED;
		if ((uiOffer != ITEM_NONE) && (Random(0, 99) < WIN_CHANCE))
		{
			EarnCash(uiWho, (uint16)(GetPrice(uiOffer) * 2));
		}
		return true;
	case PAC_Treated:
		GetCreature(uiWho)->uiUnwell = 0;
		return true;
	case PAC_Medicine:
		GetCreature(uiWho)->uiUnwell = (uint8)(GetCreature(uiWho)->uiUnwell >> 1);
		return true;
	case PAC_Prayed:
		psPerson->uiHabits |= HABIT_PRAYED;
		Meet(uiWho, CN_Fun, CREATURE_FUN);
		return true;
	case PAC_Borrow:
		if (GetHouseholdOf(uiWho)->uiDebt == 0)
		{
			EarnCash(uiWho, LOAN);
			GetHouseholdOf(uiWho)->uiDebt = LOAN_OWED;
		}
		return true;
	case PAC_FetchCash:
		mpHouseholds->TakeCash(psPerson->uiHousehold, uiWho);
		return true;
	case PAC_Bank:
		mpHouseholds->Bank(psPerson->uiHousehold, uiWho);
		return true;
	case PAC_PayLoan:
		PayOffLoan(psPerson->uiHousehold);
		return true;
	case PAC_Mix:
		Mix(uiWho);
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They've company of somebody who's there for the same, and two who didn't know
// each other do from then on.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::Mix(uint16 uiWho)
{
	uint16	uiOther;

	uiOther = FindCompanion(uiWho);
	if ((uiOther == BEHAVIOUR_NONE) || (uiOther == uiWho))
	{
		return;
	}
	if (mpTies->Find(uiWho, uiOther) == NULL)
	{
		mpTies->Add(uiWho, uiOther, PTI_Friend, TIE_NEW, CTR_TimeTogether, muiDay);
	}
	if (mpTies->Find(uiOther, uiWho) == NULL)
	{
		mpTies->Add(uiOther, uiWho, PTI_Friend, TIE_NEW, CTR_TimeTogether, muiDay);
	}
	SpendTime(uiWho, uiOther);
}


//////////////////////////////////////////////////////////////////////////
//
// The best offer of a task that the town has open for someone, or ITEM_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint32 CPersonWorld::FindOffer(uint16 uiWho, uint16 uiTask)
{
	return ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's where they are and there for the same, by the town.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::FindCompanion(uint16 uiWho)
{
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Of a machine that isn't their own, by the town.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPersonWorld::GetWashPrice(uint16 uiWho)
{
	return 0;
}
