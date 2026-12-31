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
#include "BaseLib/ErrorTypes.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "CreatureWorld.h"


#define TIE_FEAR		110		//What that takes off how safe they feel.
#define TIE_GROWS		2		//What a while together adds to a feeling.
#define QUARREL_COSTS	-24
#define QUARREL_ONE_IN	24		//Of the whiles together of the hot-tempered.
#define PARTNER_FIRST	40		//How much sooner a partner's sought out than somebody else who's liked as much.
#define REACT_AT		40		//How urgent safety has to be for them to drop what they're doing.
#define DAYS_WELL		120		//That most go before they're ill.
#define SEEK_FAR		20		//Minutes that someone goes to be with somebody.
#define STRENGTH_HOME	6		//Of going home for want of anything to do.


//////////////////////////////////////////////////////////////////////////
//
// All its needs met, grown, with no home, and in nobody's hands now.
//
//////////////////////////////////////////////////////////////////////////
void SCreature::Init(uint16 uiNow)
{
	uint8	ui;

	for (ui = 0; ui < CN_Num; ui++)
	{
		auiLevels[ui] = NEED_MET;
	}
	uiAge = CAG_Grown;
	uiScales = 0;
	iHours = 0;
	uiUnwell = 0;
	uiLife = CLF_Well;
	uiBorn = 0;
	uiHome = BEHAVIOUR_NONE;
	sHome.Init(0, 0);
	uiTended = uiNow;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::Init(uint16 uiWhos, uint32 uiSeed, Ptr<CItemStore> pItems, Ptr<COfferTable> pOffers)
{
	Ptr<CTieTable>	pTies;
	uint16			ui;

	pTies = OPMalloc<CTieTable>(uiWhos);

	PreInit();
	CBehaviourWorld::Init(uiWhos, uiSeed, pItems, pOffers);
	mpTies = pTies;
	mcSteps.Init(this, uiWhos);
	InitUnsavedTurns();
	masCreatures.Init();
	masCreatures.GrowToAtLeastNumElements(uiWhos);
	for (ui = 0; ui < uiWhos; ui++)
	{
		masCreatures.Get(ui)->Init(muiNow);
	}
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::Class(void)
{
	uint8	ui;

	CBehaviourWorld::Class();

	U_Unknown(CArrayTemplate<SCreature>, masCreatures);
	M_Pointer(mpTies);
	U_Unknown(CStepQueue, mcSteps);
	for (ui = 0; ui < DECIDERS_MOST; ui++)
	{
		M_TransientPointer(mapChoosers[ui]);
	}
	U_Unknown(CArrayTemplate<STurn>, masTurns);
	U_Unknown(CArrayUint16, mauiBegun);
	U_UInt16(muiTurnsFrom);
	U_Bool(mbTogether);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::Free(void)
{
	mauiBegun.Kill();
	masTurns.Kill();
	masCreatures.Kill();
	mcSteps.Kill();
	CBehaviourWorld::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::Save(CObjectWriter* pcFile)
{
	ReturnOnFalse(CBehaviourWorld::Save(pcFile));
	ReturnOnFalse(mcSteps.Write(pcFile));
	return masCreatures.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::Load(CObjectReader* pcFile)
{
	InitUnsavedTurns();
	ReturnOnFalse(CBehaviourWorld::Load(pcFile));
	mcSteps.Init(this, 0);
	ReturnOnFalse(mcSteps.Read(pcFile));
	return masCreatures.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::InitUnsavedTurns(void)
{
	uint8	ui;

	for (ui = 0; ui < DECIDERS_MOST; ui++)
	{
		mapChoosers[ui] = NULL;
	}
	masTurns.Init();
	mauiBegun.Init();
	muiTurnsFrom = 0;
	mbTogether = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCreature* CCreatureWorld::GetCreature(uint16 uiWho) { return masCreatures.Get(uiWho); }
CTieTable* CCreatureWorld::GetTies(void) { return &mpTies; }
CStepQueue* CCreatureWorld::GetSteps(void) { return &mcSteps; }


//////////////////////////////////////////////////////////////////////////
//
// How old they are today, and how many days off their next birthday is, 0 for today.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCreatureWorld::GetYears(uint16 uiWho) { return (uint16)(((uint32)GetCreature(uiWho)->uiBorn + muiDay) / DAYS_IN_YEAR); }
uint16 CCreatureWorld::GetDaysToBirthday(uint16 uiWho) { return (uint16)(DAYS_IN_YEAR - 1 - ((uint32)GetCreature(uiWho)->uiBorn + muiDay + DAYS_IN_YEAR - 1) % DAYS_IN_YEAR); }


//////////////////////////////////////////////////////////////////////////
//
// Whether they're up and about, though they may be ill.  Whether they're dead, and lie there still, and whether there's
// nobody who has that number.
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::IsWell(uint16 uiWho) { return GetCreature(uiWho)->uiLife == CLF_Well; }
bool CCreatureWorld::IsDead(uint16 uiWho) { return GetCreature(uiWho)->uiLife == CLF_Dead; }
bool CCreatureWorld::IsGone(uint16 uiWho) { return GetCreature(uiWho)->uiLife == CLF_Gone; }
uint16 CCreatureWorld::GetThem(uint16 uiWho) { return mcSteps.Get(uiWho)->sWant.sReason.uiWho; }


//////////////////////////////////////////////////////////////////////////
//
// At random, most of them neither way on most scales, and a little like one of
// their family, who may be BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::MakePersonality(uint16 uiWho, uint16 uiLike)
{
	SCreature*	psCreature;
	int16		iChance;
	uint8		ui;

	psCreature = GetCreature(uiWho);
	psCreature->uiScales = 0;
	for (ui = 0; ui < CSC_Num; ui++)
	{
		iChance = Random(0, 99);
		if ((uiLike != BEHAVIOUR_NONE) && (iChance < 35))
		{
			psCreature->uiScales = SetScaleSide(psCreature->uiScales, ui, GetScaleSide(GetCreature(uiLike)->uiScales, ui));
		}
		else if (iChance >= 65)
		{
			psCreature->uiScales = SetScaleSide(psCreature->uiScales, ui, (iChance < 83) ? SS_First : SS_Second);
		}
	}
	iChance = Random(0, 99);
	psCreature->iHours = (int8)((iChance < 20) ? NIGHT_OWL : ((iChance < 40) ? -NIGHT_OWL / 2 : 0));
	psCreature->iHours = (int8)(psCreature->iHours + Random(-2, 2));
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute: their needs fall, they go on with what they're doing, and they
// look for something to do if they're free, or now and then for something
// better.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::TakeTurn(uint16 uiWho)
{
	if (!StartTurn(uiWho))
	{
		return;
	}
	if (IsToDecide(uiWho))
	{
		Decide(uiWho);
	}
	EndTurn(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// The same, for everybody from uiFrom up to uiEnd: they all decide from the
// world as it is once the minute's gone by for each, which FindWants may do
// in any order, and then each does it in turn.  Whoever has decided on what
// somebody before them has just taken waits for their next turn.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::TakeTurns(uint16 uiFrom, uint16 uiEnd)
{
	STurn*	psTurn;
	uint16	ui;

	MakeChoosers();
	muiTurnsFrom = uiFrom;
	masTurns.GrowToAtLeastNumElements((size)(uiEnd - uiFrom));
	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		psTurn = masTurns.Get((size)(ui - uiFrom));
		psTurn->bTaken = StartTurn(ui);
		psTurn->bDecides = psTurn->bTaken && IsToDecide(ui);
		if (psTurn->bDecides)
		{
			SettleBefore(ui);
		}
	}
	FindWants(uiFrom, uiEnd);

	mauiBegun.FakeSetUsedElements(0);
	mbTogether = true;
	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		psTurn = masTurns.Get((size)(ui - uiFrom));
		if (!psTurn->bTaken)
		{
			continue;
		}
		if (psTurn->bDecides && !IsOutOfDate(ui, psTurn))
		{
			Act(ui, &psTurn->sWant);
		}
		else if (IsToDecide(ui))
		{
			Decide(ui);
		}
		EndTurn(ui);
	}
	mbTogether = false;
}


//////////////////////////////////////////////////////////////////////////
//
// What comes before they decide.  False if that's all there is to their turn.
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::StartTurn(uint16 uiWho)
{
	PassMinute(uiWho);
	mcSteps.TakeTurn(uiWho);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What comes after, for the next layer to say.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::EndTurn(uint16 uiWho)
{
}


//////////////////////////////////////////////////////////////////////////
//
// A baby is in others' hands.
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::IsToDecide(uint16 uiWho)
{
	return (mcSteps.IsFree(uiWho) || ((uint16)(muiNow + uiWho) % CREATURE_THINKS_EACH == 0)) && (GetCreature(uiWho)->uiAge != CAG_Baby);
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever deciding would find to be over is put away before it, as it changes nothing: it's for the next layer to say.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::SettleBefore(uint16 uiWho)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Of everybody from uiFrom up to uiEnd who's to decide.  The next layer may share them out among threads, each a decider of its own.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::FindWants(uint16 uiFrom, uint16 uiEnd) { FindWantsOf(uiFrom, uiEnd); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::FindWantsOf(uint16 uiFrom, uint16 uiEnd)
{
	STurn*	psTurn;
	uint16	ui;

	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		psTurn = masTurns.Get((size)(ui - muiTurnsFrom));
		if (psTurn->bDecides)
		{
			psTurn->sDoing = *mcSteps.Get(ui);
			FindWantOf(ui, &psTurn->sWant);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd decide otherwise by now: they've been given something else to do, or somebody has begun something who lives with
// them, as those at home see to things between them, or who has to do with whoever they'd have to do with.
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::IsOutOfDate(uint16 uiWho, const STurn* psTurn)
{
	uint16	uiThem;
	uint16	uiHome;
	uint16	uiOther;
	size	ui;

	if (memcmp(&psTurn->sDoing, mcSteps.Get(uiWho), sizeof(SDoing)) != 0)
	{
		return true;
	}
	uiHome = GetCreature(uiWho)->uiHome;
	uiThem = psTurn->sWant.sReason.uiWho;
	for (ui = 0; ui < mauiBegun.NumElements(); ui++)
	{
		uiOther = *mauiBegun.Get(ui);
		if (((uiHome != BEHAVIOUR_NONE) && (GetCreature(uiOther)->uiHome == uiHome)) || ((uiThem != BEHAVIOUR_NONE) && ((uiOther == uiThem) || (GetThem(uiOther) == uiThem))))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::MakeChoosers(void)
{
	uint8	ui;

	if (mapChoosers[0].IsNotNull())
	{
		return;
	}
	for (ui = 0; ui < DECIDERS_MOST; ui++)
	{
		mapChoosers[ui] = OTMalloc<CChooser>();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One who's got to where they were going goes on at once.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::TakeSeenTurn(uint16 uiWho)
{
	if ((mcSteps.Get(uiWho)->uiFlags & DOING_ARRIVED) != 0)
	{
		mcSteps.TakeTurn(uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::Decide(uint16 uiWho)
{
	SWant	sWant;

	if (GetCreature(uiWho)->uiAge == CAG_Baby)
	{
		return;
	}
	SettleBefore(uiWho);
	FindWantOf(uiWho, &sWant);
	Act(uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Only reads the world, whatever FindWant asks, so that others may be at it at the same time.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::FindWantOf(uint16 uiWho, SWant* psWant)
{
	BeginOwnChance(uiWho);
	psWant->Init();
	FindWant(uiWho, psWant);
	EndOwnChance();
}


//////////////////////////////////////////////////////////////////////////
//
// They go on with what they're at if what they want instead has been taken.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::Act(uint16 uiWho, SWant* psWant)
{
	PutOff(uiWho, psWant);
	if (!mcSteps.IsFree(uiWho) && (psWant->sReason.uiLevel == BL_Need) && psWant->sReason.Is(&mcSteps.Get(uiWho)->sWant.sReason))
	{
		return;  //They're seeing to it.  It only gets stronger on the way.
	}
	if ((psWant->uiTask == BEHAVIOUR_NONE) || ((psWant->uiOffer != ITEM_NONE) && !mpOffers->CanTake(psWant->uiOffer, uiWho, muiNow)))
	{
		return;
	}
	if (mcSteps.BreakIn(uiWho, psWant) && Begin(uiWho, psWant) && (psWant->uiTask == CTA_Tend) && (psWant->sReason.uiWho != BEHAVIOUR_NONE))
	{
		GetCreature(psWant->sReason.uiWho)->uiTended = (uint16)(muiNow + CREATURE_TENDED);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::Begin(uint16 uiWho, const SWant* psWant)
{
	ReturnOnFalse(!IsGone(uiWho));
	ReturnOnFalse(mcSteps.Begin(uiWho, psWant));
	if (mbTogether)
	{
		mauiBegun.Add(uiWho);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// They turn to it from whatever they're at.  False if that's stronger, or there's something they've to put down first.
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::BeginNow(uint16 uiWho, const SWant* psWant) { return mcSteps.BreakIn(uiWho, psWant) && mcSteps.Begin(uiWho, psWant); }


//////////////////////////////////////////////////////////////////////////
//
// The same, for what they do because of what somebody else does.
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::React(uint16 uiWho, uint16 uiTask, uint8 uiStrength, uint8 uiKind, uint16 uiOther)
{
	SWant	sWant;

	sWant.Init(uiTask, uiStrength, ITEM_NONE, BL_Reaction, uiKind, uiOther);
	return BeginNow(uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// They drop what they're at for whatever they'd do instead.  False, and they go on with it, if that's the same again or is
// something that they're put off as well.
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::Reconsider(uint16 uiWho)
{
	SWant	sWant;
	SWant	sStrong;
	SWant*	psNow;

	SettleBefore(uiWho);
	FindWantOf(uiWho, &sWant);
	psNow = &mcSteps.Get(uiWho)->sWant;
	if ((sWant.uiTask == BEHAVIOUR_NONE) || ((sWant.uiTask == psNow->uiTask) && (sWant.uiOffer == psNow->uiOffer)) || IsPutOff(uiWho, &sWant))
	{
		return false;
	}
	sStrong = sWant;
	sStrong.uiStrength = 255;
	if (psNow->sReason.uiLevel != BL_Reaction)
	{
		sStrong.sReason.uiLevel = BL_Reaction;		//However badly they want what they're at.
	}
	return mcSteps.BreakIn(uiWho, &sStrong) && Begin(uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's something in the way of what they'd do that they won't face, by the next layer.
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::IsPutOff(uint16 uiWho, const SWant* psWant)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What they do instead, for now, if there is: it's for the next layer to say.  Reconsider doesn't ask, as whoever has nothing better
// to do goes on with what they're at.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::PutOff(uint16 uiWho, SWant* psWant)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The strongest of what they'd do now.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::FindWant(uint16 uiWho, SWant* psWant)
{
	FindReaction(uiWho, psWant);
	FindNeed(uiWho, psWant);
	FindCompany(uiWho, psWant);
	FindYoung(uiWho, psWant);
	if (psWant->uiTask == BEHAVIOUR_NONE)
	{
		if (IsHome(uiWho) || (GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE))
		{
			psWant->Init(CTA_Linger, STRENGTH_IDLE, ITEM_NONE, BL_Task, 0, BEHAVIOUR_NONE);
		}
		else
		{
			psWant->Init(CTA_GoHome, STRENGTH_HOME, ITEM_NONE, BL_Task, 0, BEHAVIOUR_NONE);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The one that's stronger, the first if they're the same.
//
//////////////////////////////////////////////////////////////////////////
void KeepStronger(SWant* psBest, const SWant* psOther)
{
	if ((psOther->uiTask != BEHAVIOUR_NONE) && ((psBest->uiTask == BEHAVIOUR_NONE) || (psOther->uiStrength > psBest->uiStrength)))
	{
		*psBest = *psOther;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They get away from one they avoid, and go home if it's where they are that
// they don't like.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::FindReaction(uint16 uiWho, SWant* psWant)
{
	SCreatureTie*	psTie;
	SWant			sWant;
	uint8			uiUrgency;

	uiUrgency = GetUrgency(uiWho, CN_Safety);
	if ((uiUrgency < REACT_AT) || IsAsleep(uiWho))
	{
		return;
	}
	sWant.Init();
	for (psTie = mpTies->GetFirst(uiWho); psTie != NULL; psTie = mpTies->GetNext(uiWho, psTie))
	{
		if ((psTie->iFeeling <= TIE_AVOIDED) && IsNearby(uiWho, psTie->uiWho))
		{
			sWant.Init(CTA_Leave, uiUrgency, ITEM_NONE, BL_Reaction, CN_Safety, psTie->uiWho);
		}
	}
	if ((sWant.uiTask == BEHAVIOUR_NONE) && !IsHome(uiWho))
	{
		sWant.Init(CTA_GoHome, uiUrgency, ITEM_NONE, BL_Need, CN_Safety, BEHAVIOUR_NONE);
	}
	KeepStronger(psWant, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// The best for them of what's offered where they are, for needs that are as urgent as that.  False if nothing is.
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::ChooseAround(uint16 uiWho, const uint8* puiUrgencies, SWant* psWant)
{
	CChooser*	pcChooser;

	MakeChoosers();
	pcChooser = &mapChoosers[GetDecider()];
	pcChooser->Begin(this, uiWho, GetCreature(uiWho)->auiLevels, puiUrgencies, mcSteps.Get(uiWho)->sWant.uiOffer);
	LookAround(uiWho, pcChooser);
	return pcChooser->Choose(psWant);
}


//////////////////////////////////////////////////////////////////////////
//
// What they'd do of what's offered where they are.  Someone who's worn out and
// has nowhere to lie down dozes.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::FindNeed(uint16 uiWho, SWant* psWant)
{
	SWant	sWant;
	uint8	auiUrgencies[CN_Num];
	uint8	ui;
	bool	bAny;

	bAny = false;
	for (ui = 0; ui < CN_Num; ui++)
	{
		auiUrgencies[ui] = (ui == CN_Safety) ? (uint8)0 : GetUrgency(uiWho, ui);
		bAny = bAny || (auiUrgencies[ui] != 0);
	}
	if (!bAny)
	{
		return;
	}
	if (ChooseAround(uiWho, auiUrgencies, &sWant))
	{
		KeepStronger(psWant, &sWant);
	}
	if ((GetCreature(uiWho)->auiLevels[CN_Tiredness] < 16) && ((psWant->uiTask != CTA_Sleep) || (psWant->uiOffer == ITEM_NONE)))
	{
		sWant.Init(CTA_Doze, auiUrgencies[CN_Tiredness], ITEM_NONE, BL_Need, CN_Tiredness, BEHAVIOUR_NONE);
		KeepStronger(psWant, &sWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One who's liked, near enough and about.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::FindCompany(uint16 uiWho, SWant* psWant)
{
	SCreatureTie*	psTie;
	SWant			sWant;
	uint8			uiUrgency;
	int16			iScore;
	int16			iBest;

	uiUrgency = GetUrgency(uiWho, CN_Company);
	if (uiUrgency == 0)
	{
		return;
	}
	sWant.Init();
	iBest = 0;
	for (psTie = mpTies->GetFirst(uiWho); psTie != NULL; psTie = mpTies->GetNext(uiWho, psTie))
	{
		if ((psTie->iFeeling >= TIE_LIKED) && CanSeekOut(uiWho, psTie->uiWho))
		{
			iScore = (int16)(psTie->iFeeling + ((psTie->uiKind == CTI_Partner) ? PARTNER_FIRST : 0) + Random(0, 40) - GetDistanceTo(uiWho, psTie->uiWho));
			if (iScore > iBest)
			{
				iBest = iScore;
				sWant.Init(CTA_SeekOut, uiUrgency, ITEM_NONE, BL_Tie, CN_Company, psTie->uiWho);
			}
		}
	}
	KeepStronger(psWant, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// One of their family who's too young to see to themselves, and whom nobody
// has in hand.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::FindYoung(uint16 uiWho, SWant* psWant)
{
	SCreature*		psYoung;
	SCreatureTie*	psTie;
	SWant			sWant;
	uint8			uiUrgency;
	uint8			uiNeed;

	if ((GetCreature(uiWho)->uiAge <= CAG_Teen) || !IsHome(uiWho))
	{
		return;
	}
	for (psTie = mpTies->GetFirst(uiWho); psTie != NULL; psTie = mpTies->GetNext(uiWho, psTie))
	{
		if ((psTie->uiKind != CTI_Family) || (GetCreature(psTie->uiWho)->uiAge != CAG_Baby))
		{
			continue;
		}
		psYoung = GetCreature(psTie->uiWho);
		if ((psYoung->uiHome == GetCreature(uiWho)->uiHome) && IsHome(psTie->uiWho) && IsMinutePast(muiNow, psYoung->uiTended))
		{
			for (uiNeed = 0; uiNeed <= CN_Company; uiNeed++)
			{
				uiUrgency = (uiNeed == CN_Tiredness) ? (uint8)0 : GetUrgency(psTie->uiWho, uiNeed);
				if (uiUrgency > NEED_BOTHER * 2)
				{
					sWant.Init(CTA_Tend, RaiseNeed(uiUrgency, 60), ITEM_NONE, BL_Tie, uiNeed, psTie->uiWho);
					KeepStronger(psWant, &sWant);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::IsNight(uint16 uiWho)
{
	return IsCreaturesNight(GetCreature(uiWho)->uiAge, GetCreature(uiWho)->iHours, muiMinute);
}


bool CCreatureWorld::IsHome(uint16 uiWho)
{
	return GetDistance(uiWho, GetPlace(uiWho), GetCreature(uiWho)->sHome) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Lying down, or a baby at night.  Whoever's hurt or dead knows as little of what goes on around them.
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::IsAsleep(uint16 uiWho)
{
	const STaskStep*	psStep;

	if (!IsWell(uiWho) && (GetCreature(uiWho)->uiLife != CLF_Leaving))
	{
		return true;
	}
	if (GetCreature(uiWho)->uiAge == CAG_Baby)
	{
		return IsNight(uiWho);
	}
	psStep = mcSteps.GetStep(uiWho);
	return (psStep != NULL) && (psStep->uiAct == TA_Do) && ((psStep->uiPose & CREATURE_LEGS) == CPO_Lying);
}


//////////////////////////////////////////////////////////////////////////
//
// 0 for what they wouldn't do anything about.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCreatureWorld::GetUrgency(uint16 uiWho, uint8 uiNeed)
{
	SCreature*	psCreature;
	uint8		uiUrgency;

	psCreature = GetCreature(uiWho);
	if (uiNeed == CN_Safety)
	{
		uiUrgency = GetSafetyUrgency(psCreature->auiLevels[CN_Safety], psCreature->uiScales);
	}
	else
	{
		uiUrgency = GetNeedUrgency(&gasCreatureNeeds[uiNeed], psCreature->auiLevels[uiNeed]);
	}
	if (uiNeed == CN_Tiredness)
	{
		uiUrgency = GetTirednessUrgency(uiUrgency, IsNight(uiWho) || (psCreature->uiUnwell != 0));
	}
	return (uiUrgency < NEED_BOTHER) ? (uint8)0 : uiUrgency;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever drinks little, as there's no toilet near where they are.
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::IsHoldingOn(uint16) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// A sleeper gets no more tired, and the rest falls at half the pace or less.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::PassMinute(uint16 uiWho)
{
	SCreature*	psCreature;
	uint8		uiFall;
	uint8		ui;
	bool		bAsleep;

	psCreature = GetCreature(uiWho);
	bAsleep = IsAsleep(uiWho);
	for (ui = 0; ui < CN_Safety; ui++)
	{
		uiFall = GetCreatureFall(ui, psCreature->uiAge, psCreature->uiScales);
		if (bAsleep)
		{
			uiFall = (ui == CN_Tiredness) ? (uint8)0 : (uint8)(uiFall >> ((ui == CN_Toilet) ? 2 : 1));
		}
		else if ((ui == CN_Toilet) && IsHoldingOn(uiWho))
		{
			uiFall = (uint8)(uiFall >> 1);
		}
		psCreature->auiLevels[ui] = LowerNeed(psCreature->auiLevels[ui], GetNeedFall(uiFall, (uint8)(muiMinute % NEED_MINUTES), 1));
	}
	if ((psCreature->uiAge == CAG_Baby) && bAsleep)
	{
		psCreature->auiLevels[CN_Tiredness] = RaiseNeed(psCreature->auiLevels[CN_Tiredness], 1);
	}
	SetSafety(uiWho);

	//Each at a minute of their own, so that it isn't everybody's first thing at midnight.
	if (muiMinute == uiWho % MINUTES_IN_DAY)
	{
		if (psCreature->uiUnwell != 0)
		{
			psCreature->uiUnwell--;
		}
		else if (Random(1, GetDaysWell(uiWho)) == 1)
		{
			psCreature->uiUnwell = (uint8)Random(1, 3);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's as safe as the place is, unless one they avoid is near.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::SetSafety(uint16 uiWho)
{
	SCreatureTie*	psTie;
	uint8			uiLevel;

	uiLevel = GetPlaceSafety(uiWho);
	for (psTie = mpTies->GetFirst(uiWho); psTie != NULL; psTie = mpTies->GetNext(uiWho, psTie))
	{
		if ((psTie->iFeeling <= TIE_AVOIDED) && IsNearby(uiWho, psTie->uiWho))
		{
			uiLevel = LowerNeed(uiLevel, TIE_FEAR);
		}
	}
	GetCreature(uiWho)->auiLevels[CN_Safety] = uiLevel;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::IsNearby(uint16 uiWho, uint16 uiOther)
{
	return IsWell(uiOther) && (GetDistanceTo(uiWho, uiOther) <= TIE_NEARBY);
}


//////////////////////////////////////////////////////////////////////////
//
// They're ill on one day in as many as this: the same everywhere here.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCreatureWorld::GetDaysWell(uint16 uiWho)
{
	return DAYS_WELL;
}


//////////////////////////////////////////////////////////////////////////
//
// What's known of a place: 255 for as safe as can be, which everywhere is
// here.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCreatureWorld::GetPlaceSafety(uint16 uiWho)
{
	return NEED_MET;
}


//////////////////////////////////////////////////////////////////////////
//
// Where they'd go to get away from where they are.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCreatureWorld::GetSafePlace(uint16 uiWho)
{
	return GetCreature(uiWho)->sHome;
}


//////////////////////////////////////////////////////////////////////////
//
// Has the chooser look in each area whose offers they know of.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::LookAround(uint16 uiWho, CChooser* pcChooser)
{
	if (GetCreature(uiWho)->uiHome != BEHAVIOUR_NONE)
	{
		pcChooser->LookIn(GetCreature(uiWho)->uiHome);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd go to be with someone, who has to be awake and not far.
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::CanSeekOut(uint16 uiWho, uint16 uiOther)
{
	return IsWell(uiOther) && !IsAsleep(uiOther) && (GetDistanceTo(uiWho, uiOther) <= SEEK_FAR);
}


//////////////////////////////////////////////////////////////////////////
//
// Less for what's beside one they avoid.
//
//////////////////////////////////////////////////////////////////////////
int16 CCreatureWorld::GetLiking(uint16 uiWho, uint32 uiOffer)
{
	SCreatureTie*	psTie;
	int16			iLiking;

	iLiking = 0;
	for (psTie = mpTies->GetFirst(uiWho); psTie != NULL; psTie = mpTies->GetNext(uiWho, psTie))
	{
		if ((psTie->iFeeling <= TIE_AVOIDED) && (GetDistance(uiWho, GetPlace(psTie->uiWho), mpOffers->Get(uiOffer)->sPlace) <= TIE_NEARBY))
		{
			iLiking = (int16)(iLiking + psTie->iFeeling);
		}
	}
	return iLiking;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const STaskKind* CCreatureWorld::GetTask(uint16 uiTask)
{
	return (uiTask < CTA_Num) ? &gasCreatureTasks[uiTask] : CBehaviourWorld::GetTask(uiTask);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt)
{
	switch (uiAt)
	{
	case CAT_Home:
		psAt->sPlace = GetCreature(uiWho)->sHome;
		return GetCreature(uiWho)->uiHome != BEHAVIOUR_NONE;
	case CAT_Safe:
		psAt->sPlace = GetSafePlace(uiWho);
		return true;
	case CAT_Them:
		if (GetThem(uiWho) == BEHAVIOUR_NONE)
		{
			return false;
		}
		psAt->sPlace = GetPlace(GetThem(uiWho));
		return true;
	default:
		return CBehaviourWorld::FindAt(uiWho, uiAt, psStep, psAt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::DoAct(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer)
{
	SCreature*	psYoung;
	uint16		uiThem;

	uiThem = GetThem(uiWho);
	switch (psStep->uiAct)
	{
	case CAC_Rested:
		Meet(uiWho, CN_Tiredness, 40);
		return true;
	case CAC_Together:
		if ((uiThem == BEHAVIOUR_NONE) || !IsNearby(uiWho, uiThem))
		{
			return false;  //They've gone.
		}
		SpendTime(uiWho, uiThem);
		return true;
	case CAC_Tended:
		if (uiThem == BEHAVIOUR_NONE)
		{
			return false;
		}
		psYoung = GetCreature(uiThem);
		psYoung->auiLevels[CN_Hunger] = NEED_MET;
		psYoung->auiLevels[CN_Toilet] = NEED_MET;
		psYoung->auiLevels[CN_Dirt] = NEED_MET;
		psYoung->auiLevels[CN_Company] = NEED_MET;
		mpTies->Change(uiWho, uiThem, 1, CTR_TimeTogether, muiDay);
		return true;
	default:
		return CBehaviourWorld::DoAct(uiWho, psStep, uiOffer);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Both have had company, and like each other a little more for it unless they
// fall out, as the hot-tempered do.
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::SpendTime(uint16 uiWho, uint16 uiOther)
{
	EScaleSide	eWho;
	EScaleSide	eOther;

	Meet(uiWho, CN_Company, CREATURE_COMPANY);
	Meet(uiOther, CN_Company, CREATURE_COMPANY);
	Meet(uiWho, CN_Fun, CREATURE_FUN);
	Meet(uiOther, CN_Fun, CREATURE_FUN);
	eWho = GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Calm);
	eOther = GetScaleSide(GetCreature(uiOther)->uiScales, CSC_Calm);
	if (((eWho == SS_Second) || (eOther == SS_Second)) && (eWho != SS_First) && (eOther != SS_First) && (Random(1, QUARREL_ONE_IN) == 1))
	{
		mpTies->Change(uiWho, uiOther, QUARREL_COSTS, CTR_Quarrel, muiDay);
		mpTies->Change(uiOther, uiWho, QUARREL_COSTS, CTR_Quarrel, muiDay);
		return;
	}
	mpTies->Change(uiWho, uiOther, TIE_GROWS, CTR_TimeTogether, muiDay);
	mpTies->Change(uiOther, uiWho, TIE_GROWS, CTR_TimeTogether, muiDay);
}


//////////////////////////////////////////////////////////////////////////
//
// A sleeper who's rested gets up once it's morning.
//
//////////////////////////////////////////////////////////////////////////
bool CCreatureWorld::IsEnough(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer)
{
	uint8	uiNeed;

	uiNeed = (uiOffer == ITEM_NONE) ? (uint8)NEED_NONE : mpOffers->Get(uiOffer)->uiNeed;
	if ((uiNeed >= CN_Num) || (GetCreature(uiWho)->auiLevels[uiNeed] < NEED_MET))
	{
		return false;
	}
	return (uiNeed != CN_Tiredness) || !IsNight(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCreatureWorld::Meet(uint16 uiWho, uint8 uiNeed, uint8 uiAmount)
{
	if (uiNeed < CN_Num)
	{
		GetCreature(uiWho)->auiLevels[uiNeed] = RaiseNeed(GetCreature(uiWho)->auiLevels[uiNeed], uiAmount);
	}
}

