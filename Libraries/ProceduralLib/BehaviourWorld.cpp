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
#include "BaseLib/HashOf.h"
#include "StandardLib/ClassDefines.h"
#include "BehaviourWorld.h"


//////////////////////////////////////////////////////////////////////////
//
// uiWhos: how many there are who decide.  They're all at place 0, 0.
//
//////////////////////////////////////////////////////////////////////////
void CBehaviourWorld::Init(uint16 uiWhos, uint32 uiSeed, Ptr<CItemStore> pItems, Ptr<COfferTable> pOffers)
{
	PreInit();
	mpItems = pItems;
	mpOffers = pOffers;
	masPlaces.Init();
	masPlaces.GrowToAtLeastNumElements(uiWhos, true, 0);
	mcRandom.Init(uiSeed);
	muiSeed = HashMix32(uiSeed + 1);
	memset(masChances, 0, sizeof(masChances));
	SetTime(0, 0);
	muiTick = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBehaviourWorld::Class(void)
{
	M_Pointer(mpItems);
	M_Pointer(mpOffers);
	U_Unknown(CArrayTemplate<SPlace>, masPlaces);
	U_Unknown(CRandom, mcRandom);
	U_Unknown(SOwnChance, masChances);
	U_UInt32(muiSeed);
	U_UInt16(muiNow);
	U_UInt16(muiMinute);
	U_UInt16(muiDay);
	U_UInt8(muiTick);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBehaviourWorld::Free(void)
{
	mcRandom.Kill();
	masPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Chance begins again from a number that's saved, here as in whatever reads
// it, so both go on the same way.
//
//////////////////////////////////////////////////////////////////////////
bool CBehaviourWorld::Save(CObjectWriter* pcFile)
{
	uint32	uiSeed;

	uiSeed = ((uint32)(uint16)mcRandom.Next(0, 0x7fff) << 16) | (uint32)(uint16)mcRandom.Next(0, 0x7fff);
	mcRandom.Init(uiSeed);
	ReturnOnFalse(masPlaces.Write(pcFile));
	return pcFile->WriteInt32(uiSeed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CBehaviourWorld::Load(CObjectReader* pcFile)
{
	uint32	uiSeed;

	memset(masChances, 0, sizeof(masChances));
	ReturnOnFalse(masPlaces.Read(pcFile));
	ReturnOnFalse(pcFile->ReadInt32(&uiSeed));
	mcRandom.Init(uiSeed);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CItemStore* CBehaviourWorld::GetItems(void) { return &mpItems; }
COfferTable* CBehaviourWorld::GetOffers(void) { return &mpOffers; }
uint16 CBehaviourWorld::NumWhos(void) { return (uint16)masPlaces.NumElements(); }
SPlace CBehaviourWorld::GetPlace(uint16 uiWho) { return *masPlaces.Get(uiWho); }
void CBehaviourWorld::SetPlace(uint16 uiWho, SPlace sPlace) { *masPlaces.Get(uiWho) = sPlace; }


//////////////////////////////////////////////////////////////////////////
//
// Now is the minutes that have gone by since day 0, in 16 bits (see
// IsMinutePast).
//
//////////////////////////////////////////////////////////////////////////
uint16 CBehaviourWorld::GetNow(void) { return muiNow; }
uint8 CBehaviourWorld::GetTick(void) { return muiTick; }
uint32 CBehaviourWorld::GetSeed(void) const { return muiSeed; }
void CBehaviourWorld::SetTick(uint8 uiTick) { muiTick = uiTick; }
uint16 CBehaviourWorld::GetMinuteOfDay(void) { return muiMinute; }
uint16 CBehaviourWorld::GetDay(void) { return muiDay; }
uint16 CBehaviourWorld::GetDaysSince(uint16 uiDay) { return (uint16)(muiDay - uiDay); }


//////////////////////////////////////////////////////////////////////////
//
// Before anyone has begun on anything: what's held or being done is until a
// minute of the old time.
//
//////////////////////////////////////////////////////////////////////////
void CBehaviourWorld::SetTime(uint16 uiDay, uint16 uiMinute)
{
	muiDay = uiDay;
	muiMinute = uiMinute;
	muiNow = (uint16)((uint32)uiDay * MINUTES_IN_DAY + uiMinute);
}


//////////////////////////////////////////////////////////////////////////
//
// From the one source that everybody shares, but for whoever's deciding.
//
//////////////////////////////////////////////////////////////////////////
int16 CBehaviourWorld::Random(int16 iMin, int16 iMaxInclusive)
{
	SOwnChance*	psChance;

	psChance = &masChances[GetDecider()];
	if (psChance->bOwn)
	{
		psChance->uiState = HashMix32(psChance->uiState + 0x9e3779b9);
		return (int16)(iMin + (int32)(((psChance->uiState >> 16) * (uint32)((int32)iMaxInclusive - iMin + 1)) >> 16));
	}
	return (int16)mcRandom.Next(iMin, iMaxInclusive);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBehaviourWorld::BeginOwnChance(uint16 uiWho)
{
	SOwnChance*	psChance;

	psChance = &masChances[GetDecider()];
	psChance->uiState = HashMix32(GetDaySeed(uiWho) + muiMinute);
	psChance->bOwn = true;
}


void CBehaviourWorld::EndOwnChance(void) { masChances[GetDecider()].bOwn = false; }


//////////////////////////////////////////////////////////////////////////
//
// Which of those who may decide at the same time is asking, for what each
// has its own of: under DECIDERS_MOST.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBehaviourWorld::GetDecider(void) { return 0; }


//////////////////////////////////////////////////////////////////////////
//
// A number that's the same for someone all day long, for what has a chance
// of happening in it to be asked about more than once.
//
//////////////////////////////////////////////////////////////////////////
uint32 CBehaviourWorld::GetDaySeed(uint16 uiWho)
{
	return HashMix32(muiSeed ^ (((uint32)muiDay << 16) | uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute, before anyone's turn in it.
//
//////////////////////////////////////////////////////////////////////////
void CBehaviourWorld::NextMinute(void)
{
	muiNow++;
	muiMinute++;
	if (muiMinute == MINUTES_IN_DAY)
	{
		muiMinute = 0;
		muiDay++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Someone's turn, which comes once a minute, and the one that those who are
// seen have every tick as well.
//
//////////////////////////////////////////////////////////////////////////
void CBehaviourWorld::TakeTurn(uint16 uiWho)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody from uiFrom up to uiEnd takes a turn.
//
//////////////////////////////////////////////////////////////////////////
void CBehaviourWorld::TakeTurns(uint16 uiFrom, uint16 uiEnd)
{
	uint16	ui;

	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		TakeTurn(ui);
	}
}


void CBehaviourWorld::TakeSeenTurn(uint16 uiWho)
{
}


//////////////////////////////////////////////////////////////////////////
//
// How many minutes they'd be in getting there, or as good as: more for a way
// or an end they'd keep away from.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBehaviourWorld::GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo)
{
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// From where they are to where another is.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBehaviourWorld::GetDistanceTo(uint16 uiWho, uint16 uiOther) { return GetDistance(uiWho, GetPlace(uiWho), GetPlace(uiOther)); }


//////////////////////////////////////////////////////////////////////////
//
// Where someone is who has been on the way for uiMinutes of uiAll.
//
//////////////////////////////////////////////////////////////////////////
SPlace CBehaviourWorld::GetPlaceOnWay(uint16 uiWho, SPlace sFrom, SPlace sTo, uint16 uiMinutes, uint16 uiAll)
{
	return (uiMinutes >= uiAll) ? sTo : sFrom;
}


//////////////////////////////////////////////////////////////////////////
//
// How much more, or less if it's under 0, someone likes an offer than its
// need and distance say, on the scale of an urgency.
//
//////////////////////////////////////////////////////////////////////////
int16 CBehaviourWorld::GetLiking(uint16 uiWho, uint32 uiOffer)
{
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's for the likes of them.
//
//////////////////////////////////////////////////////////////////////////
bool CBehaviourWorld::MayTake(uint16 uiWho, uint32 uiOffer)
{
	return mpOffers->Get(uiOffer)->uiRole == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Each layer has its own table of tasks, and passes on a number that isn't
// one of its own.
//
//////////////////////////////////////////////////////////////////////////
const STaskKind* CBehaviourWorld::GetTask(uint16 uiTask)
{
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a step that's done at uiAt, one of its layer's own (AT_Own), is
// done.  False if there's nowhere.
//
//////////////////////////////////////////////////////////////////////////
bool CBehaviourWorld::FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Does an act of its layer's own (TA_OwnAct), at the end of its step.  False
// if it can't be done.
//
//////////////////////////////////////////////////////////////////////////
bool CBehaviourWorld::DoAct(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they stop a step that goes on until they've had enough (TS_Until).
//
//////////////////////////////////////////////////////////////////////////
bool CBehaviourWorld::IsEnough(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A need of theirs is met by so much.
//
//////////////////////////////////////////////////////////////////////////
void CBehaviourWorld::Meet(uint16 uiWho, uint8 uiNeed, uint8 uiAmount)
{
}


//////////////////////////////////////////////////////////////////////////
//
// How much of its need an offer meets for somebody who stays to the end: the same for everybody, unless a world has a reason.
//
//////////////////////////////////////////////////////////////////////////
uint8 CBehaviourWorld::GetAmount(uint16 uiWho, SOffer* psOffer) { return psOffer->uiAmount; }


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who's going round goes on to another place (TS_AGAIN).
//
//////////////////////////////////////////////////////////////////////////
bool CBehaviourWorld::IsMore(uint16 uiWho) { return false; }

