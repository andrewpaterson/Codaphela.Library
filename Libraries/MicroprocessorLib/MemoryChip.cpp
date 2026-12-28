/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela MicroprocessorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MicroprocessorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MicroprocessorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MarkupTag.h"
#include "BaseLib/MersenneTwister.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/XMLWriter.h"
#include "LongTime.h"
#include "StateXMLFields.h"
#include "TickEvent.h"
#include "Timeline.h"
#include "VoltageConfigurationSource.h"
#include "ChipInputs.h"
#include "PartTimes.h"
#include "MemoryChip.h"


//The most bytes in one of a saved SRAM's elements.
#define MEMORY_CHIP_RUN_BYTES	32


//What each role's maiChanged is saved as.
static const char*	gaszMemoryChipChangedNames[MCR_Data] = {"addressTime", "chipEnableTime", "outputEnableTime", "writeEnableTime"};

//What each role's maiLevels is saved as.
static const char*	gaszMemoryChipLevelNames[MCR_Data] = {"addressLevels", "chipEnableLevel", "outputEnableLevel", "writeEnableLevel"};


class CSubcircuitSimulation;


//////////////////////////////////////////////////////////////////////////
//
// In nanoseconds.
//
//////////////////////////////////////////////////////////////////////////
void SMemoryChipTimes::Init(float64 fAddressAccess, float64 fChipEnableAccess, float64 fOutputEnableAccess, float64 fChipDisable, float64 fOutputDisable, float64 fWriteDisable)
{
	iAddressAccess = NanosecondsToTime(fAddressAccess);
	iChipEnableAccess = NanosecondsToTime(fChipEnableAccess);
	iOutputEnableAccess = NanosecondsToTime(fOutputEnableAccess);
	iChipDisable = NanosecondsToTime(fChipDisable);
	iOutputDisable = NanosecondsToTime(fOutputDisable);
	iWriteDisable = NanosecondsToTime(fWriteDisable);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMemoryWriteTimes::Init(void) { Init(PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMemoryWriteTimes::Init(float32 fTheAddressSetup, float32 fTheAddressHold, float32 fTheDataSetup, float32 fThePulse, float32 fTheEnabledPulse)
{
	fAddressSetup = fTheAddressSetup;
	fAddressHold = fTheAddressHold;
	fDataSetup = fTheDataSetup;
	fPulse = fThePulse;
	fEnabledPulse = fTheEnabledPulse;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.  As big as its pins' address reaches.
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins, bool bFlash, SMemoryChipTimes* psTimes)
{
	size	uiSize;

	PreInit();

	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	mbFlash = bFlash;
	msTimes = *psTimes;
	msWriteTimes.Init();
	muiPowerUpSeed = 0;
	mbUnknown = false;
	mbDriving = false;
	muiIgnoredWrites = 0;
	uiSize = (size)1 << pPins->GetBitCount(MCR_Address);
	mauiContents.Init();
	mauiBytes.Init();
	mauiBytes.GrowToAtLeastNumElements(uiSize, true, mbFlash ? MEMORY_CHIP_BLANK : 0);
	mabWritten.Init();
	if (!mbFlash)
	{
		mabWritten.GrowTo(uiSize);
	}
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void CMemoryChip::Class(void)
{
	CIntegratedCircuit::Class();

	U_Bool(mbFlash);
	U_Unknown(SMemoryChipTimes, msTimes);
	U_Unknown(SMemoryWriteTimes, msWriteTimes);
	U_Unknown(CArrayUint8, mauiContents);
	U_Unknown(CArrayUint8, mauiBytes);
	U_Unknown(CArrayBit, mabWritten);
	U_UInt32(muiPowerUpSeed);
	U_Bool(mbUnknown);
	U_Data(int64[MCR_Data], maiChanged);
	U_Data(int64[MCR_Data], maiLevels);
	U_Bool(mbDriving);
	U_Size(muiIgnoredWrites);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::Free(void)
{
	mabWritten.Kill();
	mauiBytes.Kill();
	mauiContents.Kill();
	CIntegratedCircuit::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// What it holds from address zero, as it comes: copied, and no more of it
// than the memory is big.
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::SetContents(uint8* puiContents, size uiSize)
{
	uiSize = (uiSize < GetSize()) ? uiSize : GetSize();
	mauiContents.ReInit();
	if (uiSize != 0)
	{
		mauiContents.GrowToAtLeastNumElements(uiSize);
		memcpy(mauiContents.GetData(), puiContents, uiSize);
	}
	if (mbFlash)
	{
		memset(mauiBytes.GetData(), MEMORY_CHIP_BLANK, GetSize());
		if (uiSize != 0)
		{
			memcpy(mauiBytes.GetData(), mauiContents.GetData(), uiSize);
		}
	}
	else
	{
		FillPowerUp();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of a memory's pins (see EMemoryChipRole), into asRoles.
//
//////////////////////////////////////////////////////////////////////////
size CMemoryChip::GetRoles(SGroupPinRole* asRoles, size uiAddressBits)
{
	const char*	aszNames[MCR_Count] = {"A", "CE", "OE", "WE", "D"};
	size		i;

	for (i = 0; i < MCR_Count; i++)
	{
		asRoles[i].Init(aszNames[i], 1, PT_Input, false);
	}
	asRoles[MCR_Address].uiBits = uiAddressBits;
	asRoles[MCR_Data].uiBits = MEMORY_CHIP_DATA_BITS;
	asRoles[MCR_Data].eType = PT_Bidirectional;
	return MCR_Count;
}


//////////////////////////////////////////////////////////////////////////
//
// As its power comes.  An SRAM has lost what was written; what it holds in
// its place is one draw from the simulation's power-up bits, so a big memory
// takes no more of them than a register.
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::ResetState(void)
{
	size	i;

	for (i = 0; i < MCR_Data; i++)
	{
		maiChanged[i] = 0;
		maiLevels[i] = MEMORY_CHIP_NO_LEVELS;
	}
	mbDriving = false;
	muiIgnoredWrites = 0;
	if (!mbFlash)
	{
		muiPowerUpSeed = PowerUpBits(32);
		mbUnknown = IsPowerUpUnknown();
		FillPowerUp();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An SRAM's bytes from its seed (zero for all low), and its contents.
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::FillPowerUp(void)
{
	CMersenneTwister	cRandom;
	size				i;

	mabWritten.Zero();
	if (muiPowerUpSeed == 0)
	{
		memset(mauiBytes.GetData(), 0, GetSize());
	}
	else
	{
		cRandom.Init(muiPowerUpSeed);
		for (i = 0; i < GetSize(); i++)
		{
			mauiBytes.SetValue(i, (uint8)(cRandom.Next() >> 24));
		}
		cRandom.Kill();
	}
	if (mauiContents.NumElements() != 0)
	{
		memcpy(mauiBytes.GetData(), mauiContents.GetData(), mauiContents.NumElements());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
// As if its address and enables had all just changed.
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::WriteOutputs(CTimeline* pcTimeline)
{
	size	i;

	for (i = 0; i < MCR_Data; i++)
	{
		maiChanged[i] = pcTimeline->GetTime();
		maiLevels[i] = ReadLevels(pcTimeline, i);
	}
	ScheduleOutputs(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// The address and the data are taken as whichever of chip enable and write
// enable rises first does.
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::GetChipInputs(CChipInputs* pcInputs)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;
	size			i;

	pcPins = GetGroupPins();
	pcInputs->AddControls(pcPins, MCR_ChipEnable, MCR_WriteEnable);
	for (i = 0; i < 2; i++)
	{
		sTake.Init(pcPins->GetPin((i == 0) ? MCR_WriteEnable : MCR_ChipEnable, 0), true);
		sTake.OnlyWhile(pcPins->GetPin((i == 0) ? MCR_ChipEnable : MCR_WriteEnable, 0), false);
		pcInputs->AddTaken(pcPins, MCR_Address, 0, &sTake);
		pcInputs->AddTaken(pcPins, MCR_Data, 0, &sTake);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A write begins as the later of the chip and write enables goes low, and ends as
// either goes high.
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	CGroupPins*		pcPins;
	SChipInputTake	sEnd;
	SChipInputTake	sBegin;
	size			i;

	pcPins = GetGroupPins();
	for (i = 0; i < 2; i++)
	{
		sEnd.Init(pcPins->GetPin((i == 0) ? MCR_WriteEnable : MCR_ChipEnable, 0), true);
		sEnd.OnlyWhile(pcPins->GetPin((i == 0) ? MCR_ChipEnable : MCR_WriteEnable, 0), false);
		pcInputs->AddTimes(pcPins, MCR_Data, 0, &sEnd, msWriteTimes.fDataSetup, PART_NO_TIME);
		pcInputs->AddPulse(&sEnd, msWriteTimes.fPulse);
		pcInputs->AddPulse(&sEnd, msWriteTimes.fEnabledPulse, pcPins->GetPin(MCR_OutputEnable, 0));
		if (mbFlash)
		{
			sBegin = sEnd;
			sBegin.bRising = false;
			pcInputs->AddTimes(pcPins, MCR_Address, 0, &sBegin, msWriteTimes.fAddressSetup, msWriteTimes.fAddressHold);
		}
		else
		{
			pcInputs->AddSteady(pcPins, MCR_Address, 0, &sEnd, msWriteTimes.fAddressSetup, PART_NO_TIME);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::SetWriteTimes(const SMemoryWriteTimes* psTimes) { msWriteTimes = *psTimes; }


//////////////////////////////////////////////////////////////////////////
//
// A transition that leaves its role's pins at the levels they had changes
// nothing, and isn't a time anything is counted from: a slew that another
// replaced still gives its transition, so a bus let go and driven again at
// the same levels has them long after.
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	size	uiRole;
	size	uiGroup;
	size	uiBit;
	int64	iLevels;

	if (!GetGroupPins()->FindPin(pcPort, &uiRole, &uiGroup, &uiBit))
	{
		return;
	}

	if (uiRole != MCR_Data)
	{
		iLevels = ReadLevels(pcTimeline, uiRole);
		if ((iLevels != MEMORY_CHIP_NO_LEVELS) && (iLevels == maiLevels[uiRole]))
		{
			return;
		}
		maiLevels[uiRole] = iLevels;
		maiChanged[uiRole] = pcTimeline->GetTime();
	}
	if (IsWriting(pcTimeline))
	{
		if (!mbFlash)
		{
			TakeData(pcTimeline);
		}
		else if ((uiRole == MCR_WriteEnable) || (uiRole == MCR_ChipEnable))
		{
			muiIgnoredWrites++;
		}
	}
	if (uiRole != MCR_Data)
	{
		ScheduleOutputs(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The role's pins, bit 0 its first; MEMORY_CHIP_NO_LEVELS if any is neither
// high nor low.
//
//////////////////////////////////////////////////////////////////////////
int64 CMemoryChip::ReadLevels(CTimeline* pcTimeline, size uiRole)
{
	uint32	uiLevels;
	bool	bAllDriven;

	uiLevels = GetGroupPins()->ReadBits(pcTimeline, uiRole, 0, &bAllDriven);
	return bAllDriven ? (int64)uiLevels : MEMORY_CHIP_NO_LEVELS;
}


//////////////////////////////////////////////////////////////////////////
//
// An enable nothing drives is off.
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryChip::IsReading(CTimeline* pcTimeline)
{
	CGroupPins*		pcPins;

	pcPins = GetGroupPins();
	return pcPins->IsLow(pcTimeline, MCR_ChipEnable, 0) && pcPins->IsLow(pcTimeline, MCR_OutputEnable, 0) && !pcPins->IsLow(pcTimeline, MCR_WriteEnable, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryChip::IsWriting(CTimeline* pcTimeline)
{
	return GetGroupPins()->IsLow(pcTimeline, MCR_ChipEnable, 0) && GetGroupPins()->IsLow(pcTimeline, MCR_WriteEnable, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Each data bit that's high or low, into the byte at the address.  Nothing's
// taken while the address isn't settled, and a byte that isn't known needs
// every bit to become so.
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::TakeData(CTimeline* pcTimeline)
{
	size	uiAddress;
	bool	bKnown;
	bool	bAllDriven;

	uiAddress = GetGroupPins()->ReadBits(pcTimeline, MCR_Address, 0, &bKnown);
	GetGroupPins()->ReadBits(pcTimeline, MCR_Data, 0, &bAllDriven);
	if (bKnown && (bAllDriven || IsKnown(uiAddress)))
	{
		SetByte(uiAddress, (uint8)GetGroupPins()->ReadHeldBits(pcTimeline, MCR_Data, 0, GetByte(uiAddress)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// When the byte at the address is at the pins, reading: the slowest access.
//
//////////////////////////////////////////////////////////////////////////
int64 CMemoryChip::GetValidTime(void)
{
	int64	iTime;
	int64	iOther;

	iTime = maiChanged[MCR_Address] + msTimes.iAddressAccess;
	iOther = maiChanged[MCR_ChipEnable] + msTimes.iChipEnableAccess;
	iTime = (iOther > iTime) ? iOther : iTime;
	iOther = maiChanged[MCR_OutputEnable] + msTimes.iOutputEnableAccess;
	iTime = (iOther > iTime) ? iOther : iTime;
	iOther = maiChanged[MCR_WriteEnable] + msTimes.iOutputEnableAccess;
	return (iOther > iTime) ? iOther : iTime;
}


//////////////////////////////////////////////////////////////////////////
//
// When the outputs are off, not reading: the first of the pins that turn them
// off to have done it.
//
//////////////////////////////////////////////////////////////////////////
int64 CMemoryChip::GetOffTime(CTimeline* pcTimeline)
{
	CGroupPins*		pcPins;
	int64			iTime;
	int64			iOther;

	pcPins = GetGroupPins();
	iTime = MAX_INT64;
	if (!pcPins->IsLow(pcTimeline, MCR_ChipEnable, 0))
	{
		iTime = maiChanged[MCR_ChipEnable] + msTimes.iChipDisable;
	}
	if (!pcPins->IsLow(pcTimeline, MCR_OutputEnable, 0))
	{
		iOther = maiChanged[MCR_OutputEnable] + msTimes.iOutputDisable;
		iTime = (iOther < iTime) ? iOther : iTime;
	}
	if (pcPins->IsLow(pcTimeline, MCR_WriteEnable, 0))
	{
		iOther = maiChanged[MCR_WriteEnable] + msTimes.iWriteDisable;
		iTime = (iOther < iTime) ? iOther : iTime;
	}
	return iTime;
}


//////////////////////////////////////////////////////////////////////////
//
// How long the family's output takes from being written to halfway between
// its levels, which an access time already has in it.
//
//////////////////////////////////////////////////////////////////////////
int64 CMemoryChip::GetDriveTime(CTimeline* pcTimeline)
{
	CVoltageConfigurationSource*	pcSource;
	float32							fVcc;
	float32							fLow;
	float32							fHigh;

	pcSource = GetVoltageConfigurationSource();
	fVcc = GetVCC(pcTimeline->GetTime());
	fLow = pcSource->GetVoltageOut(false, fVcc);
	fHigh = pcSource->GetVoltageOut(true, fVcc);
	return pcSource->CalculateHoldTime(fHigh, fLow, fVcc) + (int64)((fHigh - fLow) / 2 / pcSource->GetVoltsPerTimeLowToHigh(fVcc));
}


//////////////////////////////////////////////////////////////////////////
//
// One tick for when the outputs next change, in place of any already coming:
// an address that changes again before its data is out never gives it.
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::ScheduleOutputs(CTimeline* pcTimeline)
{
	int64	iTime;

	CIntegratedCircuit::Disconnect(pcTimeline);
	if (IsReading(pcTimeline))
	{
		iTime = GetValidTime() - GetDriveTime(pcTimeline);
	}
	else if (mbDriving)
	{
		iTime = GetOffTime(pcTimeline);
	}
	else
	{
		return;
	}

	if (iTime > pcTimeline->GetTime())
	{
		CTickEvent::Schedule(iTime - pcTimeline->GetTime(), this, pcTimeline);
	}
	else
	{
		DriveOutputs(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::ExecuteTick(CTimeline* pcTimeline)
{
	DriveOutputs(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::DriveOutputs(CTimeline* pcTimeline)
{
	size	uiAddress;
	bool	bKnown;

	mbDriving = IsReading(pcTimeline);
	if (!mbDriving)
	{
		GetGroupPins()->WriteImpedance(pcTimeline, MCR_Data, 0);
		return;
	}
	uiAddress = GetGroupPins()->ReadBits(pcTimeline, MCR_Address, 0, &bKnown);
	if (bKnown && IsKnown(uiAddress))
	{
		GetGroupPins()->WriteBits(pcTimeline, MCR_Data, 0, GetByte(uiAddress));
	}
	else
	{
		GetGroupPins()->WriteHalf(pcTimeline, MCR_Data, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CMemoryChip::GetType(void) { return mbFlash ? FLASH_TYPE : SRAM_TYPE; }
CGroupPins* CMemoryChip::GetGroupPins(void) { return (CGroupPins*)&mpPins; }
bool CMemoryChip::IsFlash(void) const { return mbFlash; }
size CMemoryChip::GetSize(void) const { return mauiBytes.NumElements(); }
uint8 CMemoryChip::GetByte(size uiAddress) { return mauiBytes.GetValue(uiAddress); }
size CMemoryChip::GetIgnoredWrites(void) const { return muiIgnoredWrites; }
const char* CMemoryChip::GetStateXMLName(void) const { return mbFlash ? "FlashState" : "SRAMState"; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::SetByte(size uiAddress, uint8 uiValue)
{
	mauiBytes.SetValue(uiAddress, uiValue);
	if (!mbFlash)
	{
		mabWritten.Set(uiAddress, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryChip::IsKnown(size uiAddress)
{
	return !mbUnknown || (uiAddress < mauiContents.NumElements()) || mabWritten.Get(uiAddress);
}


//////////////////////////////////////////////////////////////////////////
//
// What a flash holds isn't state: only when its pins changed and what they
// then were, for an access under way.
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::SaveXML(CXMLWriter* pcWriter)
{
	size	i;

	for (i = 0; i < MCR_Data; i++)
	{
		pcWriter->Attribute(gaszMemoryChipChangedNames[i], maiChanged[i]);
	}
	for (i = 0; i < MCR_Data; i++)
	{
		pcWriter->Attribute(gaszMemoryChipLevelNames[i], maiLevels[i]);
	}
	pcWriter->Attribute("driving", mbDriving);
	if (mbFlash)
	{
		pcWriter->Attribute("ignoredWrites", (int64)muiIgnoredWrites);
	}
	else
	{
		SaveWritten(pcWriter);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The seed and the bytes written, in "Written" elements of up to
// MEMORY_CHIP_RUN_BYTES each.
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::SaveWritten(CXMLWriter* pcWriter)
{
	lsize	uiAddress;
	lsize	uiEnd;

	pcWriter->Attribute("seed", (int64)muiPowerUpSeed);
	pcWriter->Attribute("unknown", mbUnknown);
	uiAddress = mabWritten.FindSet(0);
	while (uiAddress != ARRAY_LARGE_ELEMENT_NOT_FOUND)
	{
		uiEnd = mabWritten.FindClear(uiAddress);
		uiEnd = (uiEnd < GetSize()) ? uiEnd : GetSize();
		uiEnd = (uiEnd - uiAddress > MEMORY_CHIP_RUN_BYTES) ? uiAddress + MEMORY_CHIP_RUN_BYTES : uiEnd;
		SaveWrittenRun(pcWriter, (size)uiAddress, (size)(uiEnd - uiAddress));
		uiAddress = (uiEnd < GetSize()) ? mabWritten.FindSet(uiEnd) : ARRAY_LARGE_ELEMENT_NOT_FOUND;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryChip::SaveWrittenRun(CXMLWriter* pcWriter, size uiAddress, size uiCount)
{
	CChars	szBytes;
	size	i;

	szBytes.Init();
	for (i = 0; i < uiCount; i++)
	{
		szBytes.AppendHex(GetByte(uiAddress + i), 2);
	}
	pcWriter->Begin("Written");
	pcWriter->Attribute("address", (int64)uiAddress);
	pcWriter->Attribute("bytes", szBytes.Text());
	pcWriter->End();
	szBytes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A state saved before the pins' levels were kept has none of them: each
// role's next transition is then a change.
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryChip::LoadXML(CMarkupTag* pcTag)
{
	int64	iIgnoredWrites;
	size	i;

	for (i = 0; i < MCR_Data; i++)
	{
		if (!LoadStateInt64(pcTag, gaszMemoryChipChangedNames[i], 0, MAX_INT64, &maiChanged[i]))
		{
			return false;
		}
	}
	for (i = 0; i < MCR_Data; i++)
	{
		if (!pcTag->GetInt64Attribute(gaszMemoryChipLevelNames[i], &maiLevels[i]))
		{
			maiLevels[i] = MEMORY_CHIP_NO_LEVELS;
		}
	}
	if (!pcTag->GetBoolAttribute("driving", &mbDriving))
	{
		return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] needs a true or false driving.", NULL);
	}
	if (!mbFlash)
	{
		return LoadWritten(pcTag);
	}
	if (!LoadStateInt64(pcTag, "ignoredWrites", 0, MAX_INT64, &iIgnoredWrites))
	{
		return false;
	}
	muiIgnoredWrites = (size)iIgnoredWrites;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryChip::LoadWritten(CMarkupTag* pcTag)
{
	int64			iSeed;
	bool			bUnknown;
	STagIterator	sIter;
	CMarkupTag*		pcWritten;

	if (!LoadStateInt64(pcTag, "seed", 0, 0xFFFFFFFFLL, &iSeed))
	{
		return false;
	}
	if (!pcTag->GetBoolAttribute("unknown", &bUnknown))
	{
		return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] needs a true or false unknown.", NULL);
	}

	muiPowerUpSeed = (uint32)iSeed;
	mbUnknown = bUnknown;
	FillPowerUp();
	for (pcWritten = pcTag->GetTag("Written", &sIter); pcWritten != NULL; pcWritten = pcTag->GetNextTag(&sIter))
	{
		if (!LoadWrittenRun(pcWritten))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryChip::LoadWrittenRun(CMarkupTag* pcTag)
{
	int64		iAddress;
	const char*	szBytes;
	size		uiCount;
	size		uiHigh;
	size		uiLow;
	size		i;

	if (!LoadStateInt64(pcTag, "address", 0, (int64)GetSize() - 1, &iAddress))
	{
		return false;
	}
	szBytes = pcTag->GetStringAttribute("bytes");
	uiCount = StrEmpty(szBytes) ? 0 : StrLen(szBytes) / 2;
	if ((uiCount == 0) || ((StrLen(szBytes) % 2) != 0) || (uiCount > GetSize() - (size)iAddress))
	{
		return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] needs bytes, two hexadecimal digits each, that fit in the memory.", NULL);
	}
	for (i = 0; i < uiCount; i++)
	{
		uiHigh = GetCharHex(szBytes[i * 2]);
		uiLow = GetCharHex(szBytes[i * 2 + 1]);
		if ((uiHigh == MAX_SIZE) || (uiLow == MAX_SIZE))
		{
			return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "]'s bytes aren't all hexadecimal digits.", NULL);
		}
		SetByte((size)iAddress + i, (uint8)((uiHigh << 4) | uiLow));
	}
	return true;
}

