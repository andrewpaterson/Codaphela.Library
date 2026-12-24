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
#include "LongTime.h"
#include "Timeline.h"
#include "StateXMLFields.h"
#include "ChipInputs.h"
#include "SynchronousDRAM.h"


//An AS4C32M8SA-6's times, in nanoseconds: its data's are the most they take from its clock, the rest the least it needs.
#define SDRAM_ACCESS_2			6.0  //At each CAS latency.
#define SDRAM_ACCESS_3			5.0
#define SDRAM_DISABLE			5.0
#define SDRAM_SETUP				1.5
#define SDRAM_HOLD				0.8
#define SDRAM_CLOCK_PULSE		2.0
#define SDRAM_ROW_CYCLE			60.0
#define SDRAM_ROW_TO_COLUMN		18.0
#define SDRAM_PRECHARGE			18.0
#define SDRAM_ROW_TO_ROW		12.0
#define SDRAM_ROW_ACTIVE		42.0
#define SDRAM_WRITE_RECOVERY	12.0
#define SDRAM_MODE_CYCLE		12.0
#define SDRAM_TOLERANCE			0.1  //A clock whose cycles make exactly the time may be a little out.

//The mode's bits, and the address bit that asks a read or a write to precharge its bank, or a precharge to do them all.
#define SDRAM_MODE_LENGTH		0x007
#define SDRAM_MODE_INTERLEAVE	0x008
#define SDRAM_MODE_FULL_PAGE	0x007
#define SDRAM_MODE_MAX_LENGTH	0x003
#define SDRAM_MODE_LATENCY		4
#define SDRAM_MODE_SINGLE_WRITE	0x200
#define SDRAM_MODE_TEST			0x180
#define SDRAM_PRECHARGE_BIT		0x400

//The commands, as RAS, CAS and WE are high.
#define SDRAM_COMMAND_MODE		0
#define SDRAM_COMMAND_REFRESH	1
#define SDRAM_COMMAND_PRECHARGE	2
#define SDRAM_COMMAND_ACTIVATE	3
#define SDRAM_COMMAND_WRITE		4
#define SDRAM_COMMAND_READ		5
#define SDRAM_COMMAND_STOP		6


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int64 AddSynchronousDRAMTime(int64 iTime, float64 fNanoseconds) { return iTime + NanosecondsToTime(fNanoseconds - SDRAM_TOLERANCE); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SSynchronousDRAMBank::Init(void)
{
	bOpen = false;
	uiRow = 0;
	iActivate = 0;
	iColumn = 0;
	iPrecharge = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.
//
//////////////////////////////////////////////////////////////////////////
void CSynchronousDRAM::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins)
{
	PreInit();

	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	masRows.Init();
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void CSynchronousDRAM::Class(void)
{
	CIntegratedCircuit::Class();

	U_Unknown(CArraySynchronousDRAMRow, masRows);
	U_UInt32(muiPowerUpSeed);
	U_Bool(mbUnknown);
	U_Unknown(CClockEdge, mcClock);
	U_Bool(mbClockEnabled);
	U_Bool(mbMasked);
	U_Bool(mbModeSet);
	U_UInt16(muiMode);
	U_Unknown(SSynchronousDRAMBank[SYNCHRONOUS_DRAM_BANKS], masBanks);
	U_Unknown(SSynchronousDRAMBurst, msBurst);
	U_Unknown(SSynchronousDRAMOutput[SYNCHRONOUS_DRAM_PIPELINE], masPipeline);
	U_Bool(mbDriving);
	U_Size(muiIgnoredCommands);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSynchronousDRAM::Free(void)
{
	masRows.Kill();
	CIntegratedCircuit::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of its pins (see ESynchronousDRAMRole), into asRoles.
//
//////////////////////////////////////////////////////////////////////////
size CSynchronousDRAM::GetRoles(SGroupPinRole* asRoles)
{
	const char*	aszNames[SDR_Count] = { "CLK", "CKE", "CS", "RAS", "CAS", "WE", "DQM", "BA", "A", "D" };
	size		i;

	for (i = 0; i < SDR_Count; i++)
	{
		asRoles[i].Init(aszNames[i], 1, PT_Input, false);
	}
	asRoles[SDR_Bank].uiBits = 2;
	asRoles[SDR_Address].uiBits = SYNCHRONOUS_DRAM_ROW_BITS;
	asRoles[SDR_Data].uiBits = 8;
	asRoles[SDR_Data].eType = PT_Bidirectional;
	return SDR_Count;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSynchronousDRAM::ClearRows(void)
{
	masRows.Kill();
	masRows.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSynchronousDRAM::ResetState(void)
{
	size	i;

	ClearRows();
	muiPowerUpSeed = PowerUpBits(32);
	mbUnknown = IsPowerUpUnknown();
	mcClock.Init();
	mbClockEnabled = false;
	mbMasked = false;
	mbModeSet = false;
	muiMode = 0;
	for (i = 0; i < SYNCHRONOUS_DRAM_BANKS; i++)
	{
		masBanks[i].Init();
	}
	memset(&msBurst, 0, sizeof(msBurst));
	memset(masPipeline, 0, sizeof(masPipeline));
	mbDriving = false;
	muiIgnoredCommands = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSynchronousDRAM::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSynchronousDRAM::WriteOutputs(CTimeline* pcTimeline)
{
	GetGroupPins()->WriteImpedance(pcTimeline, SDR_Data, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// One that hasn't been written is mixed from the seed and its address (zero for
// a seed of zero), so that only rows that are written take memory.
//
//////////////////////////////////////////////////////////////////////////
bool CSynchronousDRAM::GetByte(size uiBank, size uiRow, size uiColumn, uint8* puiValue)
{
	SSynchronousDRAMRow*	psRow;
	uint32					uiMixed;
	size					uiIndex;

	uiIndex = (uiBank << SYNCHRONOUS_DRAM_ROW_BITS) | uiRow;
	psRow = masRows.Get(uiIndex);
	if ((psRow != NULL) && (((psRow->auiWritten[uiColumn / 8] >> (uiColumn % 8)) & 1) != 0))
	{
		*puiValue = psRow->auiBytes[uiColumn];
		return true;
	}
	uiMixed = 0;
	if (muiPowerUpSeed != 0)
	{
		uiMixed = (muiPowerUpSeed ^ (uint32)(uiIndex * SYNCHRONOUS_DRAM_COLUMNS + uiColumn)) * 0x9e3779b1u;
		uiMixed = (uiMixed ^ (uiMixed >> 15)) * 0x85ebca77u;
	}
	*puiValue = (uint8)(uiMixed >> 24);
	return !mbUnknown;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSynchronousDRAM::SetByte(size uiBank, size uiRow, size uiColumn, uint8 uiValue)
{
	SSynchronousDRAMRow*	psRow;
	size					uiIndex;

	uiIndex = (uiBank << SYNCHRONOUS_DRAM_ROW_BITS) | uiRow;
	psRow = masRows.Get(uiIndex);
	if (psRow == NULL)
	{
		psRow = masRows.Set(uiIndex);
		memset(psRow, 0, sizeof(SSynchronousDRAMRow));
	}
	psRow->auiBytes[uiColumn] = uiValue;
	psRow->auiWritten[uiColumn / 8] |= 1 << (uiColumn % 8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSynchronousDRAM::GetLatency(void) const { return (muiMode >> SDRAM_MODE_LATENCY) & 7; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSynchronousDRAM::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	SSynchronousDRAMOutput	sOutput;
	bool					bEnabled;
	bool					bMasked;
	size					i;

	if ((pcPort != GetGroupPins()->GetPin(SDR_Clock, 0)) || !mcClock.Rises(pcPort->Read(pcTimeline)))
	{
		return;
	}
	bEnabled = mbClockEnabled;
	mbClockEnabled = GetGroupPins()->IsHigh(pcTimeline, SDR_ClockEnable, 0);
	if (!bEnabled)
	{
		return;
	}

	sOutput = masPipeline[0];
	for (i = 1; i < SYNCHRONOUS_DRAM_PIPELINE; i++)
	{
		masPipeline[i - 1] = masPipeline[i];
	}
	masPipeline[SYNCHRONOUS_DRAM_PIPELINE - 1].bDriven = false;
	sOutput.bDriven &= !mbMasked;

	bMasked = !GetGroupPins()->IsLow(pcTimeline, SDR_DataMask, 0);
	if (!TakeCommand(pcTimeline))
	{
		muiIgnoredCommands++;
	}
	BurstClock(pcTimeline, bMasked);
	mbMasked = bMasked;
	Drive(pcTimeline, &sOutput);
}


//////////////////////////////////////////////////////////////////////////
//
// False if it isn't one that can be done now.  A pin nothing drives is taken as
// high.
//
//////////////////////////////////////////////////////////////////////////
bool CSynchronousDRAM::TakeCommand(CTimeline* pcTimeline)
{
	CGroupPins*		pcPins;
	uint32			uiAddress;
	uint8			uiBank;
	uint8			uiCommand;
	int64			iTime;
	bool			bAddressKnown;
	bool			bBankKnown;
	bool			bAll;

	pcPins = GetGroupPins();
	if (!pcPins->IsLow(pcTimeline, SDR_Select, 0))
	{
		return true;
	}
	iTime = pcTimeline->GetTime();
	uiCommand = (uint8)((pcPins->IsLow(pcTimeline, SDR_RowStrobe, 0) ? 0 : 4) | (pcPins->IsLow(pcTimeline, SDR_ColumnStrobe, 0) ? 0 : 2) |
						(pcPins->IsLow(pcTimeline, SDR_WriteEnable, 0) ? 0 : 1));
	uiAddress = pcPins->ReadBits(pcTimeline, SDR_Address, 0, &bAddressKnown);
	uiBank = (uint8)pcPins->ReadBits(pcTimeline, SDR_Bank, 0, &bBankKnown);
	bAll = (uiAddress & SDRAM_PRECHARGE_BIT) != 0;
	switch (uiCommand)
	{
	case SDRAM_COMMAND_MODE:		return bAddressKnown && SetMode(iTime, uiAddress);
	case SDRAM_COMMAND_REFRESH:		return Refresh(iTime);
	case SDRAM_COMMAND_PRECHARGE:	return (bAll || bBankKnown) && Precharge(iTime, bAll ? 0 : uiBank, bAll ? SYNCHRONOUS_DRAM_BANKS - 1 : uiBank);
	case SDRAM_COMMAND_ACTIVATE:	return bAddressKnown && bBankKnown && Activate(iTime, uiBank, (uint16)uiAddress);
	case SDRAM_COMMAND_WRITE:
	case SDRAM_COMMAND_READ:		return bAddressKnown && bBankKnown && StartBurst(iTime, uiBank, uiAddress, uiCommand == SDRAM_COMMAND_WRITE);
	case SDRAM_COMMAND_STOP:		EndBurst();		return true;
	default:						return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The other banks can't be activated straight after.
//
//////////////////////////////////////////////////////////////////////////
bool CSynchronousDRAM::Activate(int64 iTime, uint8 uiBank, uint16 uiRow)
{
	SSynchronousDRAMBank*	psBank;
	size					i;

	psBank = &masBanks[uiBank];
	if (psBank->bOpen || (iTime < psBank->iActivate))
	{
		return false;
	}
	for (i = 0; i < SYNCHRONOUS_DRAM_BANKS; i++)
	{
		masBanks[i].iActivate = Max(masBanks[i].iActivate, AddSynchronousDRAMTime(iTime, SDRAM_ROW_TO_ROW));
	}
	psBank->bOpen = true;
	psBank->uiRow = uiRow;
	psBank->iActivate = AddSynchronousDRAMTime(iTime, SDRAM_ROW_CYCLE);
	psBank->iColumn = AddSynchronousDRAMTime(iTime, SDRAM_ROW_TO_COLUMN);
	psBank->iPrecharge = AddSynchronousDRAMTime(iTime, SDRAM_ROW_ACTIVE);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Of a bank that isn't open it does nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CSynchronousDRAM::Precharge(int64 iTime, size uiFirst, size uiLast)
{
	size	i;
	bool	bResult;

	bResult = true;
	for (i = uiFirst; i <= uiLast; i++)
	{
		if (!masBanks[i].bOpen)
		{
			continue;
		}
		if (iTime < masBanks[i].iPrecharge)
		{
			bResult = false;
			continue;
		}
		masBanks[i].bOpen = false;
		masBanks[i].iActivate = Max(masBanks[i].iActivate, AddSynchronousDRAMTime(iTime, SDRAM_PRECHARGE));
		if (msBurst.uiBank == i)
		{
			msBurst.bReading = false;
			msBurst.bWriting = false;
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// In place of any burst there is, whose bank stays open.
//
//////////////////////////////////////////////////////////////////////////
bool CSynchronousDRAM::StartBurst(int64 iTime, uint8 uiBank, uint32 uiAddress, bool bWrite)
{
	uint16	uiLength;

	if (!mbModeSet || !masBanks[uiBank].bOpen || (iTime < masBanks[uiBank].iColumn))
	{
		return false;
	}
	uiLength = ((muiMode & SDRAM_MODE_LENGTH) == SDRAM_MODE_FULL_PAGE) ? 0 : (uint16)(1 << (muiMode & SDRAM_MODE_LENGTH));
	msBurst.bReading = !bWrite;
	msBurst.bWriting = bWrite;
	msBurst.uiBank = uiBank;
	msBurst.uiColumn = (uint16)(uiAddress & (SYNCHRONOUS_DRAM_COLUMNS - 1));
	msBurst.uiLength = (bWrite && ((muiMode & SDRAM_MODE_SINGLE_WRITE) != 0)) ? 1 : uiLength;
	msBurst.uiPosition = 0;
	msBurst.bPrecharge = (uiAddress & SDRAM_PRECHARGE_BIT) != 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A burst that precharges its bank can't be stopped.
//
//////////////////////////////////////////////////////////////////////////
void CSynchronousDRAM::EndBurst(void)
{
	if (!msBurst.bPrecharge)
	{
		msBurst.bReading = false;
		msBurst.bWriting = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSynchronousDRAM::AreBanksIdle(int64 iTime)
{
	size	i;

	for (i = 0; i < SYNCHRONOUS_DRAM_BANKS; i++)
	{
		if (masBanks[i].bOpen || (iTime < masBanks[i].iActivate))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// None of them does anything until iTime.
//
//////////////////////////////////////////////////////////////////////////
void CSynchronousDRAM::DelayBanks(int64 iTime)
{
	size	i;

	for (i = 0; i < SYNCHRONOUS_DRAM_BANKS; i++)
	{
		masBanks[i].iActivate = iTime;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSynchronousDRAM::Refresh(int64 iTime)
{
	if (!AreBanksIdle(iTime))
	{
		return false;
	}
	DelayBanks(AddSynchronousDRAMTime(iTime, SDRAM_ROW_CYCLE));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Its latency is two or three clocks and its bursts one, two, four or eight
// long, or the whole row in order.
//
//////////////////////////////////////////////////////////////////////////
bool CSynchronousDRAM::SetMode(int64 iTime, uint32 uiAddress)
{
	uint32	uiLength;
	uint32	uiLatency;

	uiLength = uiAddress & SDRAM_MODE_LENGTH;
	uiLatency = (uiAddress >> SDRAM_MODE_LATENCY) & 7;
	if (!AreBanksIdle(iTime) || ((uiAddress & SDRAM_MODE_TEST) != 0) || (uiLatency < 2) || (uiLatency > 3) ||
		((uiLength > SDRAM_MODE_MAX_LENGTH) && ((uiLength != SDRAM_MODE_FULL_PAGE) || ((uiAddress & SDRAM_MODE_INTERLEAVE) != 0))))
	{
		return false;
	}
	muiMode = (uint16)uiAddress;
	mbModeSet = true;
	DelayBanks(AddSynchronousDRAMTime(iTime, SDRAM_MODE_CYCLE));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Round the burst's own block of the row.
//
//////////////////////////////////////////////////////////////////////////
size CSynchronousDRAM::GetBurstColumn(void) const
{
	size	uiMask;

	uiMask = (msBurst.uiLength == 0) ? SYNCHRONOUS_DRAM_COLUMNS - 1 : msBurst.uiLength - 1;
	if ((muiMode & SDRAM_MODE_INTERLEAVE) != 0)
	{
		return msBurst.uiColumn ^ msBurst.uiPosition;
	}
	return (msBurst.uiColumn & ~uiMask) | ((msBurst.uiColumn + msBurst.uiPosition) & uiMask);
}


//////////////////////////////////////////////////////////////////////////
//
// The burst's next byte, into the pipeline or from the pins.  A bit that isn't
// known is written as it was.
//
//////////////////////////////////////////////////////////////////////////
void CSynchronousDRAM::BurstClock(CTimeline* pcTimeline, bool bMasked)
{
	SSynchronousDRAMOutput*		psOutput;
	SSynchronousDRAMBank*		psBank;
	uint8						uiValue;
	int64						iPrecharge;

	if (!msBurst.bReading && !msBurst.bWriting)
	{
		return;
	}
	psBank = &masBanks[msBurst.uiBank];
	iPrecharge = pcTimeline->GetTime();
	if (msBurst.bReading)
	{
		psOutput = &masPipeline[GetLatency() - 2];
		psOutput->bDriven = true;
		psOutput->bKnown = GetByte(msBurst.uiBank, psBank->uiRow, GetBurstColumn(), &psOutput->uiValue);
	}
	else
	{
		if (!bMasked)
		{
			GetByte(msBurst.uiBank, psBank->uiRow, GetBurstColumn(), &uiValue);
			uiValue = (uint8)GetGroupPins()->ReadHeldBits(pcTimeline, SDR_Data, 0, uiValue);
			SetByte(msBurst.uiBank, psBank->uiRow, GetBurstColumn(), uiValue);
		}
		iPrecharge = AddSynchronousDRAMTime(iPrecharge, SDRAM_WRITE_RECOVERY);
	}
	psBank->iPrecharge = Max(psBank->iPrecharge, iPrecharge);

	msBurst.uiPosition = (uint16)((msBurst.uiPosition + 1) % SYNCHRONOUS_DRAM_COLUMNS);
	if (msBurst.uiPosition == msBurst.uiLength)
	{
		msBurst.bReading = false;
		msBurst.bWriting = false;
		if (msBurst.bPrecharge)
		{
			psBank->bOpen = false;
			psBank->iActivate = Max(psBank->iActivate, AddSynchronousDRAMTime(psBank->iPrecharge, SDRAM_PRECHARGE));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSynchronousDRAM::Drive(CTimeline* pcTimeline, SSynchronousDRAMOutput* psOutput)
{
	CGroupPins*		pcPins;

	pcPins = GetGroupPins();
	if (!psOutput->bDriven)
	{
		if (mbDriving)
		{
			pcPins->SetOutputDelay(SDR_Data, SDRAM_DISABLE);
			pcPins->WriteImpedance(pcTimeline, SDR_Data, 0);
		}
		mbDriving = false;
		return;
	}
	mbDriving = true;
	pcPins->SetOutputDelay(SDR_Data, (GetLatency() == 2) ? SDRAM_ACCESS_2 : SDRAM_ACCESS_3);
	if (psOutput->bKnown)
	{
		pcPins->WriteBits(pcTimeline, SDR_Data, 0, psOutput->uiValue);
	}
	else
	{
		pcPins->WriteHalf(pcTimeline, SDR_Data, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All of them as its clock rises.  Which of its data that is only its commands
// say, so only the first of a write's is told of.
//
//////////////////////////////////////////////////////////////////////////
static void GetSynchronousDRAMTake(CGroupPins* pcPins, size uiRole, SChipInputTake* psTake)
{
	psTake->Init(pcPins->GetPin(SDR_Clock, 0), true);
	if (uiRole >= SDR_RowStrobe)
	{
		psTake->OnlyWhile(pcPins->GetPin(SDR_Select, 0), false);
	}
	if (uiRole == SDR_Data)
	{
		psTake->OnlyWhile(pcPins->GetPin(SDR_ColumnStrobe, 0), false);
		psTake->OnlyWhile(pcPins->GetPin(SDR_WriteEnable, 0), false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSynchronousDRAM::GetChipInputs(CChipInputs* pcInputs)
{
	SChipInputTake	sTake;
	size			i;

	pcInputs->AddControls(GetGroupPins(), SDR_Clock, SDR_ClockEnable);
	for (i = SDR_Select; i < SDR_Count; i++)
	{
		GetSynchronousDRAMTake(GetGroupPins(), i, &sTake);
		pcInputs->AddTaken(GetGroupPins(), i, 0, &sTake);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSynchronousDRAM::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	SChipInputTake	sTake;
	size			i;

	pcInputs->AddClock(GetGroupPins()->GetPin(SDR_Clock, 0), SDRAM_CLOCK_PULSE, SDRAM_CLOCK_PULSE);
	for (i = SDR_ClockEnable; i < SDR_Count; i++)
	{
		GetSynchronousDRAMTake(GetGroupPins(), i, &sTake);
		pcInputs->AddTimes(GetGroupPins(), i, 0, &sTake, SDRAM_SETUP, SDRAM_HOLD);
	}
}


static const SStateXMLField gasSynchronousDRAMBankFields[] =
{
	STATE_XML_FIELD(SSynchronousDRAMBank, bOpen, "open", SXFT_Bool),
	STATE_XML_FIELD(SSynchronousDRAMBank, uiRow, "row", SXFT_Unsigned),
	STATE_XML_FIELD(SSynchronousDRAMBank, iActivate, "activate", SXFT_Signed),
	STATE_XML_FIELD(SSynchronousDRAMBank, iColumn, "column", SXFT_Signed),
	STATE_XML_FIELD(SSynchronousDRAMBank, iPrecharge, "precharge", SXFT_Signed),
};

static const SStateXMLField gasSynchronousDRAMBurstFields[] =
{
	STATE_XML_FIELD(SSynchronousDRAMBurst, bReading, "burstReading", SXFT_Bool),
	STATE_XML_FIELD(SSynchronousDRAMBurst, bWriting, "burstWriting", SXFT_Bool),
	STATE_XML_FIELD(SSynchronousDRAMBurst, uiBank, "burstBank", SXFT_Unsigned),
	STATE_XML_FIELD(SSynchronousDRAMBurst, uiColumn, "burstColumn", SXFT_Unsigned),
	STATE_XML_FIELD(SSynchronousDRAMBurst, uiLength, "burstLength", SXFT_Unsigned),
	STATE_XML_FIELD(SSynchronousDRAMBurst, uiPosition, "burstPosition", SXFT_Unsigned),
	STATE_XML_FIELD(SSynchronousDRAMBurst, bPrecharge, "burstPrecharge", SXFT_Bool),
};

static const SStateXMLField gasSynchronousDRAMOutputFields[] =
{
	STATE_XML_FIELD(SSynchronousDRAMOutput, bDriven, "driven", SXFT_Bool),
	STATE_XML_FIELD(SSynchronousDRAMOutput, bKnown, "known", SXFT_Bool),
	STATE_XML_FIELD(SSynchronousDRAMOutput, uiValue, "value", SXFT_Unsigned),
};

#define SDRAM_NUM_FIELDS(asFields)	(sizeof(asFields) / sizeof(SStateXMLField))


//////////////////////////////////////////////////////////////////////////
//
// Of its rows, those written.
//
//////////////////////////////////////////////////////////////////////////
void CSynchronousDRAM::SaveXML(CXMLWriter* pcWriter)
{
	SSynchronousDRAMRow*	psRow;
	size					i;

	pcWriter->Attribute("seed", (int64)muiPowerUpSeed);
	pcWriter->Attribute("unknown", mbUnknown);
	mcClock.SaveXML(pcWriter, "clock");
	pcWriter->Attribute("clockEnabled", mbClockEnabled);
	pcWriter->Attribute("masked", mbMasked);
	pcWriter->Attribute("modeSet", mbModeSet);
	pcWriter->Attribute("mode", (int64)muiMode);
	pcWriter->Attribute("driving", mbDriving);
	pcWriter->Attribute("ignoredCommands", (int64)muiIgnoredCommands);
	SaveStateXMLFields(pcWriter, gasSynchronousDRAMBurstFields, SDRAM_NUM_FIELDS(gasSynchronousDRAMBurstFields), &msBurst);
	for (i = 0; i < SYNCHRONOUS_DRAM_BANKS; i++)
	{
		pcWriter->Begin("Bank");
		SaveStateXMLFields(pcWriter, gasSynchronousDRAMBankFields, SDRAM_NUM_FIELDS(gasSynchronousDRAMBankFields), &masBanks[i]);
		pcWriter->End();
	}
	for (i = 0; i < SYNCHRONOUS_DRAM_PIPELINE; i++)
	{
		pcWriter->Begin("Output");
		SaveStateXMLFields(pcWriter, gasSynchronousDRAMOutputFields, SDRAM_NUM_FIELDS(gasSynchronousDRAMOutputFields), &masPipeline[i]);
		pcWriter->End();
	}
	for (i = 0; i < ((size)SYNCHRONOUS_DRAM_BANKS << SYNCHRONOUS_DRAM_ROW_BITS); i++)
	{
		psRow = masRows.Get(i);
		if (psRow != NULL)
		{
			pcWriter->Begin("Row");
			pcWriter->Attribute("index", (int64)i);
			SaveStateBytes(pcWriter, "written", psRow->auiWritten, sizeof(psRow->auiWritten));
			SaveStateBytes(pcWriter, "bytes", psRow->auiBytes, sizeof(psRow->auiBytes));
			pcWriter->End();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSynchronousDRAM::LoadXML(CMarkupTag* pcTag)
{
	STagIterator			sIter;
	CMarkupTag*				pcChild;
	SSynchronousDRAMRow*	psRow;
	int64					iSeed;
	int64					iMode;
	int64					iIgnored;
	int64					iIndex;
	size					i;

	if (!LoadStateInt64(pcTag, "seed", 0, 0xffffffffLL, &iSeed) || !LoadStateBool(pcTag, "unknown", &mbUnknown) || !mcClock.LoadXML(pcTag, "clock") ||
		!LoadStateBool(pcTag, "clockEnabled", &mbClockEnabled) || !LoadStateBool(pcTag, "masked", &mbMasked) || !LoadStateBool(pcTag, "modeSet", &mbModeSet) ||
		!LoadStateInt64(pcTag, "mode", 0, 0x1fff, &iMode) || !LoadStateBool(pcTag, "driving", &mbDriving) ||
		!LoadStateInt64(pcTag, "ignoredCommands", 0, MAX_INT64, &iIgnored) ||
		!LoadStateXMLFields(pcTag, gasSynchronousDRAMBurstFields, SDRAM_NUM_FIELDS(gasSynchronousDRAMBurstFields), &msBurst))
	{
		return false;
	}
	muiPowerUpSeed = (uint32)iSeed;
	muiMode = (uint16)iMode;
	muiIgnoredCommands = (size)iIgnored;
	if ((mbModeSet && ((GetLatency() < 2) || (GetLatency() > 3))) || (msBurst.uiBank >= SYNCHRONOUS_DRAM_BANKS) || (msBurst.uiColumn >= SYNCHRONOUS_DRAM_COLUMNS) ||
		(msBurst.uiPosition >= SYNCHRONOUS_DRAM_COLUMNS) || (!mbModeSet && (msBurst.bReading || msBurst.bWriting)))
	{
		return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] has a mode or a burst it can't have.", NULL);
	}

	i = 0;
	for (pcChild = pcTag->GetTag("Bank", &sIter); (pcChild != NULL) && (i < SYNCHRONOUS_DRAM_BANKS); pcChild = pcTag->GetNextTag(&sIter))
	{
		if (!LoadStateXMLFields(pcChild, gasSynchronousDRAMBankFields, SDRAM_NUM_FIELDS(gasSynchronousDRAMBankFields), &masBanks[i++]))
		{
			return false;
		}
	}
	i = 0;
	for (pcChild = pcTag->GetTag("Output", &sIter); (pcChild != NULL) && (i < SYNCHRONOUS_DRAM_PIPELINE); pcChild = pcTag->GetNextTag(&sIter))
	{
		if (!LoadStateXMLFields(pcChild, gasSynchronousDRAMOutputFields, SDRAM_NUM_FIELDS(gasSynchronousDRAMOutputFields), &masPipeline[i++]))
		{
			return false;
		}
	}
	ClearRows();
	for (pcChild = pcTag->GetTag("Row", &sIter); pcChild != NULL; pcChild = pcTag->GetNextTag(&sIter))
	{
		if (!LoadStateInt64(pcChild, "index", 0, (SYNCHRONOUS_DRAM_BANKS << SYNCHRONOUS_DRAM_ROW_BITS) - 1, &iIndex))
		{
			return false;
		}
		psRow = masRows.Set((size)iIndex);
		if (!LoadStateBytes(pcChild, "written", psRow->auiWritten, sizeof(psRow->auiWritten)) || !LoadStateBytes(pcChild, "bytes", psRow->auiBytes, sizeof(psRow->auiBytes)))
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
const char* CSynchronousDRAM::GetType(void) { return SYNCHRONOUS_DRAM_TYPE; }
const char* CSynchronousDRAM::GetStateXMLName(void) const { return "SDRAMState"; }
CGroupPins* CSynchronousDRAM::GetGroupPins(void) { return (CGroupPins*)&mpPins; }
size CSynchronousDRAM::GetIgnoredCommands(void) const { return muiIgnoredCommands; }

