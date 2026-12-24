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
#include "BaseLib/XMLWriter.h"
#include "Timeline.h"
#include "StateXMLFields.h"
#include "ChipInputs.h"
#include "SDCard.h"


//The SD Physical Layer Simplified Specification's times at default speed, in nanoseconds: its data's are the most they take from
//its clock's fall, the rest the least it needs.
#define SD_CARD_OUTPUT_DELAY		14.0
#define SD_CARD_CLOCK_PULSE			10.0
#define SD_CARD_SETUP				5.0
#define SD_CARD_HOLD				5.0

//In clocks.
#define SD_CARD_RESPONSE_DELAY		5
#define SD_CARD_ACCESS_DELAY		8
#define SD_CARD_STATUS_DELAY		2
#define SD_CARD_BUSY				8

#define SD_CARD_COMMAND_BITS		48
#define SD_CARD_IDENTITY_BITS		136
#define SD_CARD_DATA_BITS			(SD_CARD_SECTOR_SIZE * 8)
#define SD_CARD_CRC_BITS			16
#define SD_CARD_STATUS_BITS			5
#define SD_CARD_ADDRESS				0x1234
#define SD_CARD_SECTORS_MULTIPLE	1024  //A high capacity card's size is a multiple of 512KB.

//The bits of its status.
#define SD_CARD_OUT_OF_RANGE		0x80000000
#define SD_CARD_CRC_ERROR			0x00800000
#define SD_CARD_ILLEGAL_COMMAND		0x00400000
#define SD_CARD_READY_FOR_DATA		0x00000100
#define SD_CARD_APPLICATION			0x00000020
#define SD_CARD_STATE_SHIFT			9

//ACMD41's: that it's ready, that it's high capacity (and the host can use one that is), and 2.7V to 3.6V.
#define SD_CARD_POWERED_UP			0x80000000
#define SD_CARD_HIGH_CAPACITY		0x40000000
#define SD_CARD_VOLTAGES			0x00FF8000

//CMD8's 2.7V to 3.6V and its check pattern.
#define SD_CARD_INTERFACE_VOLTAGE	0x100
#define SD_CARD_INTERFACE_MASK		0xF00


//What the card says it is: its maker's number, its name and so on.
static const uint8 gauiSDCardIdentity[15] = { 0x7F, 'C', 'D', 'L', 'O', 'G', 'I', 'C', 0x10, 0, 0, 0, 1, 0x01, 0xAC };


//////////////////////////////////////////////////////////////////////////
//
// x^7 + x^3 + 1 over the bytes, from their highest bits.
//
//////////////////////////////////////////////////////////////////////////
static uint8 GetSDCardCRC7(const uint8* puiBytes, size uiCount)
{
	size	i;
	uint8	uiCRC;

	uiCRC = 0;
	for (i = 0; i < uiCount * 8; i++)
	{
		uiCRC = (uint8)(uiCRC << 1);
		if ((((uiCRC >> 7) ^ (puiBytes[i / 8] >> (7 - i % 8))) & 1) != 0)
		{
			uiCRC ^= 0x09;
		}
		uiCRC &= 0x7F;
	}
	return uiCRC;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins)
{
	PreInit();

	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	pPins->SetOutputDelay(SDCR_Command, SD_CARD_OUTPUT_DELAY);
	pPins->SetOutputDelay(SDCR_Data, SD_CARD_OUTPUT_DELAY);
	mauiContents.Init();
	masWritten.Init();
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void CSDCard::Class(void)
{
	CIntegratedCircuit::Class();

	U_Unknown(CArrayUint8, mauiContents);
	U_Unknown(CArraySDCardSector, masWritten);
	U_Unknown(CClockEdge, mcClock);
	U_Unknown(SSDCardProgress, msProgress);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::Free(void)
{
	masWritten.Kill();
	mauiContents.Kill();
	CIntegratedCircuit::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// A card of those bytes is put in the socket, or with none the one there is
// taken out.
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::SetContents(uint8* puiContents, size uiSize)
{
	mauiContents.ReInit();
	if (uiSize != 0)
	{
		mauiContents.GrowToAtLeastNumElements(uiSize);
		memcpy(mauiContents.GetData(), puiContents, uiSize);
	}
	ResetState();
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of its pins (see ESDCardRole), into asRoles.
//
//////////////////////////////////////////////////////////////////////////
size CSDCard::GetRoles(SGroupPinRole* asRoles)
{
	asRoles[SDCR_Clock].Init("CLK", 1, PT_Input, false);
	asRoles[SDCR_Command].Init("CMD", 1, PT_Bidirectional, false);
	asRoles[SDCR_Data].Init("DAT", SD_CARD_LINES, PT_Bidirectional, false);
	return SDCR_Count;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::ClearWritten(void)
{
	masWritten.Kill();
	masWritten.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::ResetState(void)
{
	ClearWritten();
	mcClock.Init();
	memset(&msProgress, 0, sizeof(msProgress));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::WriteOutputs(CTimeline* pcTimeline)
{
	GetGroupPins()->WriteImpedance(pcTimeline, SDCR_Command, 0);
	GetGroupPins()->WriteImpedance(pcTimeline, SDCR_Data, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSDCard::GetNumSectors(void)
{
	size	uiSectors;

	uiSectors = (mauiContents.NumElements() + SD_CARD_SECTOR_SIZE - 1) / SD_CARD_SECTOR_SIZE;
	return (uiSectors + SD_CARD_SECTORS_MULTIPLE - 1) / SD_CARD_SECTORS_MULTIPLE * SD_CARD_SECTORS_MULTIPLE;
}


//////////////////////////////////////////////////////////////////////////
//
// As it was last written, or as the card's contents have it: zero past their
// end.
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::GetSector(size uiSector, uint8* puiBytes)
{
	SSDCardSector*	psWritten;
	size			uiOffset;

	psWritten = masWritten.Get(uiSector);
	if (psWritten != NULL)
	{
		memcpy(puiBytes, psWritten->auiBytes, SD_CARD_SECTOR_SIZE);
		return;
	}
	memset(puiBytes, 0, SD_CARD_SECTOR_SIZE);
	uiOffset = uiSector * SD_CARD_SECTOR_SIZE;
	if (uiOffset < mauiContents.NumElements())
	{
		memcpy(puiBytes, mauiContents.GetData() + uiOffset, Min((size)SD_CARD_SECTOR_SIZE, mauiContents.NumElements() - uiOffset));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A line nothing drives is high, as each is pulled up.
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	CGroupPins*		pcPins;
	STraceValue		sValue;
	uint32			uiLines;
	size			i;

	pcPins = GetGroupPins();
	if ((pcPort != pcPins->GetPin(SDCR_Clock, 0)) || !HasCard() || (msProgress.uiState == SDCS_Inactive))
	{
		return;
	}
	sValue = pcPort->Read(pcTimeline);
	if (!mcClock.Changes(sValue))
	{
		return;
	}
	if (!mcClock.IsHigh())
	{
		SendResponse(pcTimeline);
		SendData(pcTimeline);
		SendWriteStatus(pcTimeline);
		return;
	}
	uiLines = 0;
	for (i = 0; i < SD_CARD_LINES; i++)
	{
		uiLines |= pcPins->IsLow(pcTimeline, SDCR_Data, 0, i) ? 0 : (1 << i);
	}
	TakeData(uiLines);
	if (msProgress.uiResponseSent == msProgress.uiResponseBits)
	{
		TakeCommandBit(!pcPins->IsLow(pcTimeline, SDCR_Command, 0), (uiLines & 8) == 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A command is a zero, a one, its index's 6 bits, its argument's 32, their
// CRC's 7 and a one.  One without its ones isn't a command, and is no error.
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::TakeCommandBit(bool bBit, bool bData3Low)
{
	uint8*	puiCommand;
	uint8	uiIndex;
	uint32	uiArgument;
	bool	bApplication;

	if ((msProgress.uiCommandBits == 0) && bBit)
	{
		return;
	}
	puiCommand = msProgress.auiCommand;
	puiCommand[msProgress.uiCommandBits / 8] = (uint8)((puiCommand[msProgress.uiCommandBits / 8] << 1) | (bBit ? 1 : 0));
	msProgress.uiCommandBits++;
	if (msProgress.uiCommandBits < SD_CARD_COMMAND_BITS)
	{
		return;
	}
	msProgress.uiCommandBits = 0;
	if (((puiCommand[0] & 0xC0) != 0x40) || ((puiCommand[5] & 1) == 0))
	{
		return;
	}
	if ((puiCommand[5] >> 1) != GetSDCardCRC7(puiCommand, 5))
	{
		msProgress.uiErrors |= SD_CARD_CRC_ERROR;
		return;
	}
	uiIndex = puiCommand[0] & 0x3F;
	uiArgument = ((uint32)puiCommand[1] << 24) | ((uint32)puiCommand[2] << 16) | ((uint32)puiCommand[3] << 8) | puiCommand[4];
	if ((uiIndex == 0) && bData3Low)
	{
		SetState(SDCS_Inactive);
		return;
	}
	bApplication = msProgress.bApplicationCommand;
	if (!bApplication || !TakeApplicationCommand(uiIndex, uiArgument))
	{
		TakeCommand(uiIndex, uiArgument);
	}
	if (bApplication && (uiIndex != 55))
	{
		msProgress.bApplicationCommand = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::SetState(ESDCardState eState) { msProgress.uiState = (uint8)eState; }


//////////////////////////////////////////////////////////////////////////
//
// One it can't do in the state it's in is illegal, and isn't answered.  A
// response has the state it was in as the command came.
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::TakeCommand(uint8 uiIndex, uint32 uiArgument)
{
	bool	bAddressed;

	bAddressed = (uiArgument >> 16) == SD_CARD_ADDRESS;
	switch (uiIndex)
	{
	case 0:
		memset(&msProgress, 0, sizeof(msProgress));
		//It may be part way through a block: SendData lets go of DAT.
		msProgress.uiDataClocks = 1;
		return;
	case 2:
		if (msProgress.uiState == SDCS_Ready)
		{
			RespondIdentity();
			SetState(SDCS_Identification);
			return;
		}
		break;
	case 3:
		if ((msProgress.uiState == SDCS_Identification) || (msProgress.uiState == SDCS_StandBy))
		{
			Respond(3, ((uint32)SD_CARD_ADDRESS << 16) | (GetStatus() & 0x1FFF), true);
			SetState(SDCS_StandBy);
			return;
		}
		break;
	case 7:
		if ((msProgress.uiState != SDCS_StandBy) && (msProgress.uiState != SDCS_Transfer))
		{
			break;
		}
		if (bAddressed)
		{
			RespondStatus(7);
		}
		SetState(bAddressed ? SDCS_Transfer : SDCS_StandBy);
		return;
	case 8:
		if (msProgress.uiState != SDCS_Idle)
		{
			break;
		}
		if ((uiArgument & SD_CARD_INTERFACE_MASK) == SD_CARD_INTERFACE_VOLTAGE)
		{
			Respond(8, uiArgument & 0xFFF, true);
		}
		return;
	case 12:
		if (msProgress.uiState == SDCS_SendingData)
		{
			RespondStatus(12);
			SetState(SDCS_Transfer);
			return;
		}
		break;
	case 13:
		if (msProgress.uiState < SDCS_StandBy)
		{
			break;
		}
		if (bAddressed)
		{
			RespondStatus(13);
		}
		return;
	case 17:
	case 18:
	case 24:
		if (msProgress.uiState == SDCS_Transfer)
		{
			StartBlock(uiIndex, uiArgument);
			return;
		}
		break;
	case 55:
		if ((msProgress.uiState < SDCS_StandBy) || bAddressed)
		{
			msProgress.bApplicationCommand = true;
			RespondStatus(55);
		}
		return;
	}
	msProgress.uiErrors |= SD_CARD_ILLEGAL_COMMAND;
}


//////////////////////////////////////////////////////////////////////////
//
// After CMD55.  False if it isn't an application's, and so is an ordinary one.
//
//////////////////////////////////////////////////////////////////////////
bool CSDCard::TakeApplicationCommand(uint8 uiIndex, uint32 uiArgument)
{
	bool	bReady;

	if (uiIndex == 41)
	{
		if (msProgress.uiState > SDCS_Ready)
		{
			msProgress.uiErrors |= SD_CARD_ILLEGAL_COMMAND;
			return true;
		}
		//A host that can't use a high capacity card never has it ready, and one that gives no voltage only asks.
		bReady = ((uiArgument & SD_CARD_HIGH_CAPACITY) != 0) && ((uiArgument & SD_CARD_VOLTAGES) != 0);
		Respond(0x3F, SD_CARD_VOLTAGES | (bReady ? (SD_CARD_POWERED_UP | SD_CARD_HIGH_CAPACITY) : 0), false);
		if (bReady)
		{
			SetState(SDCS_Ready);
		}
		return true;
	}
	if ((uiIndex == 6) && (msProgress.uiState == SDCS_Transfer))
	{
		RespondStatus(6);
		msProgress.bWide = (uiArgument & 3) == 2;
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::StartBlock(uint8 uiIndex, uint32 uiSector)
{
	if (uiSector >= GetNumSectors())
	{
		msProgress.uiErrors |= SD_CARD_OUT_OF_RANGE;
		RespondStatus(uiIndex);
		return;
	}
	RespondStatus(uiIndex);
	msProgress.uiSector = uiSector;
	msProgress.bMultiple = uiIndex == 18;
	SetState((uiIndex == 24) ? SDCS_ReceivingData : SDCS_SendingData);
	StartData(SD_CARD_ACCESS_DELAY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CSDCard::GetStatus(void)
{
	uint32	uiStatus;

	uiStatus = msProgress.uiErrors | ((uint32)msProgress.uiState << SD_CARD_STATE_SHIFT);
	uiStatus |= (msProgress.uiState != SDCS_Programming) ? SD_CARD_READY_FOR_DATA : 0;
	uiStatus |= msProgress.bApplicationCommand ? SD_CARD_APPLICATION : 0;
	return uiStatus;
}


//////////////////////////////////////////////////////////////////////////
//
// Two zeros, its index, 32 bits, their CRC, or all ones for none, and a one.
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::Respond(uint8 uiIndex, uint32 uiContent, bool bCRC)
{
	uint8*	puiResponse;
	size	i;

	puiResponse = msProgress.auiResponse;
	puiResponse[0] = uiIndex;
	for (i = 0; i < 4; i++)
	{
		puiResponse[1 + i] = (uint8)(uiContent >> (24 - i * 8));
	}
	puiResponse[5] = bCRC ? (uint8)((GetSDCardCRC7(puiResponse, 5) << 1) | 1) : 0xFF;
	msProgress.uiResponseBits = SD_CARD_COMMAND_BITS;
	msProgress.uiResponseSent = 0;
	msProgress.uiResponseDelay = SD_CARD_RESPONSE_DELAY;
}


//////////////////////////////////////////////////////////////////////////
//
// Its errors are told of once.
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::RespondStatus(uint8 uiIndex)
{
	Respond(uiIndex, GetStatus(), true);
	msProgress.uiErrors = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::RespondIdentity(void)
{
	msProgress.auiResponse[0] = 0x3F;
	memcpy(&msProgress.auiResponse[1], gauiSDCardIdentity, sizeof(gauiSDCardIdentity));
	msProgress.auiResponse[16] = (uint8)((GetSDCardCRC7(gauiSDCardIdentity, sizeof(gauiSDCardIdentity)) << 1) | 1);
	msProgress.uiResponseBits = SD_CARD_IDENTITY_BITS;
	msProgress.uiResponseSent = 0;
	msProgress.uiResponseDelay = SD_CARD_RESPONSE_DELAY;
}


//////////////////////////////////////////////////////////////////////////
//
// The response's next bit as the clock falls, and CMD let go of after its last.
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::SendResponse(CTimeline* pcTimeline)
{
	uint32	uiBit;

	if (msProgress.uiResponseBits == 0)
	{
		return;
	}
	if (msProgress.uiResponseDelay != 0)
	{
		msProgress.uiResponseDelay--;
		return;
	}
	if (msProgress.uiResponseSent == msProgress.uiResponseBits)
	{
		msProgress.uiResponseBits = 0;
		msProgress.uiResponseSent = 0;
		GetGroupPins()->WriteImpedance(pcTimeline, SDCR_Command, 0);
		return;
	}
	uiBit = (msProgress.auiResponse[msProgress.uiResponseSent / 8] >> (7 - msProgress.uiResponseSent % 8)) & 1;
	GetGroupPins()->WriteBits(pcTimeline, SDCR_Command, 0, uiBit);
	msProgress.uiResponseSent++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::StartData(uint32 uiDelay)
{
	msProgress.uiDataDelay = uiDelay;
	msProgress.uiDataClocks = 0;
	msProgress.bCRCGood = true;
	msProgress.uiStatusSent = 0;
	memset(msProgress.auiCRC, 0, sizeof(msProgress.auiCRC));
	if (msProgress.uiState == SDCS_SendingData)
	{
		GetSector(msProgress.uiSector, msProgress.auiData);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a block's bits go each clock.
//
//////////////////////////////////////////////////////////////////////////
size CSDCard::GetDataBits(void) const { return msProgress.bWide ? SD_CARD_LINES : 1; }


//////////////////////////////////////////////////////////////////////////
//
// Each line has a CRC of its own bits, x^16 + x^12 + x^5 + 1.
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::AddToCRCs(uint32 uiLines)
{
	uint32	uiCRC;
	size	i;

	for (i = 0; i < GetDataBits(); i++)
	{
		uiCRC = ((uint32)msProgress.auiCRC[i * 2] << 8) | msProgress.auiCRC[i * 2 + 1];
		uiCRC = (((uiCRC >> 15) ^ (uiLines >> i)) & 1) ? ((uiCRC << 1) ^ 0x1021) : (uiCRC << 1);
		msProgress.auiCRC[i * 2] = (uint8)(uiCRC >> 8);
		msProgress.auiCRC[i * 2 + 1] = (uint8)uiCRC;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The next bit of each line's CRC.
//
//////////////////////////////////////////////////////////////////////////
uint32 CSDCard::TakeFromCRCs(void)
{
	uint32	uiLines;
	size	i;

	uiLines = 0;
	for (i = 0; i < GetDataBits(); i++)
	{
		uiLines |= (uint32)(msProgress.auiCRC[i * 2] >> 7) << i;
		msProgress.auiCRC[i * 2] = (uint8)((msProgress.auiCRC[i * 2] << 1) | (msProgress.auiCRC[i * 2 + 1] >> 7));
		msProgress.auiCRC[i * 2 + 1] = (uint8)(msProgress.auiCRC[i * 2 + 1] << 1);
	}
	return uiLines;
}


//////////////////////////////////////////////////////////////////////////
//
// DAT0 alone, or all four.
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::WriteLines(CTimeline* pcTimeline, uint32 uiLines)
{
	SKnownBits	sBits;

	sBits.Init(uiLines);
	GetGroupPins()->WriteKnownBits(pcTimeline, SDCR_Data, 0, &sBits, msProgress.bWide ? 0xF : 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The block's next clock as it falls, once the response has gone.
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::SendData(CTimeline* pcTimeline)
{
	size	uiBits;
	size	uiClocks;
	size	uiBit;
	uint32	uiLines;

	if (msProgress.uiState != SDCS_SendingData)
	{
		if ((msProgress.uiState < SDCS_SendingData) && (msProgress.uiDataClocks != 0))
		{
			//The clock after its last, or a command stopped it.
			msProgress.uiDataClocks = 0;
			GetGroupPins()->WriteImpedance(pcTimeline, SDCR_Data, 0);
		}
		return;
	}
	if ((msProgress.uiDataClocks == 0) && ((msProgress.uiResponseBits != 0) || (msProgress.uiDataDelay != 0)))
	{
		msProgress.uiDataDelay -= (msProgress.uiResponseBits != 0) ? 0 : 1;
		return;
	}
	uiBits = GetDataBits();
	uiClocks = SD_CARD_DATA_BITS / uiBits;
	if (msProgress.uiDataClocks == 0)
	{
		uiLines = 0;
	}
	else if (msProgress.uiDataClocks <= uiClocks)
	{
		uiBit = (msProgress.uiDataClocks - 1) * uiBits;
		uiLines = (msProgress.auiData[uiBit / 8] >> (8 - uiBits - uiBit % 8)) & ((1 << uiBits) - 1);
		AddToCRCs(uiLines);
	}
	else if (msProgress.uiDataClocks <= uiClocks + SD_CARD_CRC_BITS)
	{
		uiLines = TakeFromCRCs();
	}
	else if (msProgress.uiDataClocks == uiClocks + SD_CARD_CRC_BITS + 1)
	{
		uiLines = 0xF;
		if (!msProgress.bMultiple || (msProgress.uiSector + 1 >= GetNumSectors()))
		{
			SetState(SDCS_Transfer);
		}
	}
	else
	{
		msProgress.uiSector++;
		StartData(SD_CARD_ACCESS_DELAY - 1);
		GetGroupPins()->WriteImpedance(pcTimeline, SDCR_Data, 0);
		return;
	}
	WriteLines(pcTimeline, uiLines);
	msProgress.uiDataClocks++;
}


//////////////////////////////////////////////////////////////////////////
//
// The next clock of a block written to it, once its start bit has come.
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::TakeData(uint32 uiLines)
{
	size	uiBits;
	size	uiClocks;
	uint8*	puiByte;

	if ((msProgress.uiState != SDCS_ReceivingData) || ((msProgress.uiDataClocks == 0) && ((msProgress.uiResponseBits != 0) || ((uiLines & 1) != 0))))
	{
		return;
	}
	uiBits = GetDataBits();
	uiClocks = SD_CARD_DATA_BITS / uiBits;
	uiLines &= (1 << uiBits) - 1;
	if (msProgress.uiDataClocks > uiClocks + SD_CARD_CRC_BITS)
	{
		msProgress.bCRCGood &= uiLines == (uint32)((1 << uiBits) - 1);
		if (msProgress.bCRCGood)
		{
			memcpy(masWritten.Set(msProgress.uiSector)->auiBytes, msProgress.auiData, SD_CARD_SECTOR_SIZE);
		}
		SetState(SDCS_Programming);
		msProgress.uiDataDelay = SD_CARD_STATUS_DELAY;
		return;
	}
	if (msProgress.uiDataClocks > uiClocks)
	{
		msProgress.bCRCGood &= TakeFromCRCs() == uiLines;
	}
	else if (msProgress.uiDataClocks > 0)
	{
		puiByte = &msProgress.auiData[(msProgress.uiDataClocks - 1) * uiBits / 8];
		*puiByte = (uint8)((*puiByte << uiBits) | uiLines);
		AddToCRCs(uiLines);
	}
	msProgress.uiDataClocks++;
}


//////////////////////////////////////////////////////////////////////////
//
// On DAT0, as the clock falls: a zero, 010 for a block that's right or 101 for
// one with a bad CRC, a one, and then low for as long as it's busy.
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::SendWriteStatus(CTimeline* pcTimeline)
{
	SKnownBits	sBits;
	uint32		uiToken;

	if (msProgress.uiState != SDCS_Programming)
	{
		return;
	}
	if (msProgress.uiDataDelay != 0)
	{
		msProgress.uiDataDelay--;
		return;
	}
	if (msProgress.uiStatusSent == SD_CARD_STATUS_BITS + SD_CARD_BUSY)
	{
		//SendData lets go of it at the next.
		SetState(SDCS_Transfer);
		sBits.Init(1);
	}
	else
	{
		uiToken = msProgress.bCRCGood ? 0x05 : 0x0B;
		sBits.Init((msProgress.uiStatusSent < SD_CARD_STATUS_BITS) ? ((uiToken >> (SD_CARD_STATUS_BITS - 1 - msProgress.uiStatusSent)) & 1) : 0);
		msProgress.uiStatusSent++;
	}
	GetGroupPins()->WriteKnownBits(pcTimeline, SDCR_Data, 0, &sBits, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::GetChipInputs(CChipInputs* pcInputs)
{
	SChipInputTake	sTake;

	if (!HasCard())
	{
		return;
	}
	pcInputs->AddControls(GetGroupPins(), SDCR_Clock, SDCR_Clock);
	sTake.Init(GetGroupPins()->GetPin(SDCR_Clock, 0), true);
	pcInputs->AddTaken(GetGroupPins(), SDCR_Command, 0, &sTake);
	pcInputs->AddTaken(GetGroupPins(), SDCR_Data, 0, &sTake);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	SChipInputTake	sTake;

	if (!HasCard())
	{
		return;
	}
	sTake.Init(GetGroupPins()->GetPin(SDCR_Clock, 0), true);
	pcInputs->AddClock(sTake.pcClock, SD_CARD_CLOCK_PULSE, SD_CARD_CLOCK_PULSE);
	pcInputs->AddTimes(GetGroupPins(), SDCR_Command, 0, &sTake, SD_CARD_SETUP, SD_CARD_HOLD);
	pcInputs->AddTimes(GetGroupPins(), SDCR_Data, 0, &sTake, SD_CARD_SETUP, SD_CARD_HOLD);
}


static const SStateXMLField gasSDCardFields[] =
{
	STATE_XML_FIELD(SSDCardProgress, uiState, "state", SXFT_Unsigned),
	STATE_XML_FIELD(SSDCardProgress, bApplicationCommand, "applicationCommand", SXFT_Bool),
	STATE_XML_FIELD(SSDCardProgress, bWide, "wide", SXFT_Bool),
	STATE_XML_FIELD(SSDCardProgress, uiErrors, "errors", SXFT_Unsigned),
	STATE_XML_FIELD(SSDCardProgress, auiCommand, "command", SXFT_Bytes),
	STATE_XML_FIELD(SSDCardProgress, uiCommandBits, "commandBits", SXFT_Unsigned),
	STATE_XML_FIELD(SSDCardProgress, auiResponse, "response", SXFT_Bytes),
	STATE_XML_FIELD(SSDCardProgress, uiResponseBits, "responseBits", SXFT_Unsigned),
	STATE_XML_FIELD(SSDCardProgress, uiResponseSent, "responseSent", SXFT_Unsigned),
	STATE_XML_FIELD(SSDCardProgress, uiResponseDelay, "responseDelay", SXFT_Unsigned),
	STATE_XML_FIELD(SSDCardProgress, uiSector, "sector", SXFT_Unsigned),
	STATE_XML_FIELD(SSDCardProgress, bMultiple, "multiple", SXFT_Bool),
	STATE_XML_FIELD(SSDCardProgress, uiDataDelay, "dataDelay", SXFT_Unsigned),
	STATE_XML_FIELD(SSDCardProgress, uiDataClocks, "dataClocks", SXFT_Unsigned),
	STATE_XML_FIELD(SSDCardProgress, auiCRC, "dataCRC", SXFT_Bytes),
	STATE_XML_FIELD(SSDCardProgress, bCRCGood, "dataCRCGood", SXFT_Bool),
	STATE_XML_FIELD(SSDCardProgress, uiStatusSent, "statusSent", SXFT_Unsigned),
};

#define SD_CARD_NUM_FIELDS	(sizeof(gasSDCardFields) / sizeof(SStateXMLField))


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSDCard::SaveXML(CXMLWriter* pcWriter)
{
	SSDCardSector*	psSector;
	size			i;

	mcClock.SaveXML(pcWriter, "clock");
	SaveStateXMLFields(pcWriter, gasSDCardFields, SD_CARD_NUM_FIELDS, &msProgress);
	SaveStateBytes(pcWriter, "data", msProgress.auiData, SD_CARD_SECTOR_SIZE);
	for (i = 0; i < GetNumSectors(); i++)
	{
		psSector = masWritten.Get(i);
		if (psSector != NULL)
		{
			pcWriter->Begin("Sector");
			pcWriter->Attribute("index", (int64)i);
			SaveStateBytes(pcWriter, "bytes", psSector->auiBytes, SD_CARD_SECTOR_SIZE);
			pcWriter->End();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSDCard::LoadXML(CMarkupTag* pcTag)
{
	STagIterator	sIter;
	CMarkupTag*		pcChild;
	int64			iIndex;

	if (!mcClock.LoadXML(pcTag, "clock") || !LoadStateXMLFields(pcTag, gasSDCardFields, SD_CARD_NUM_FIELDS, &msProgress) ||
		!LoadStateBytes(pcTag, "data", msProgress.auiData, SD_CARD_SECTOR_SIZE))
	{
		return false;
	}
	if ((msProgress.uiState > SDCS_Inactive) || (msProgress.uiCommandBits >= SD_CARD_COMMAND_BITS) || (msProgress.uiResponseBits > SD_CARD_IDENTITY_BITS) ||
		(msProgress.uiResponseSent > msProgress.uiResponseBits) || (msProgress.uiDataClocks > SD_CARD_DATA_BITS / GetDataBits() + SD_CARD_CRC_BITS + 2))
	{
		return gcLogger.Error2(__METHOD__, " [", pcTag->GetName(), "] has a command, a response or a block it can't have.", NULL);
	}
	ClearWritten();
	for (pcChild = pcTag->GetTag("Sector", &sIter); pcChild != NULL; pcChild = pcTag->GetNextTag(&sIter))
	{
		if (!LoadStateInt64(pcChild, "index", 0, 0xFFFFFFFFLL, &iIndex) || !LoadStateBytes(pcChild, "bytes", masWritten.Set((size)iIndex)->auiBytes, SD_CARD_SECTOR_SIZE))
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
const char* CSDCard::GetType(void) { return SD_CARD_TYPE; }
const char* CSDCard::GetStateXMLName(void) const { return "SDCardState"; }
CGroupPins* CSDCard::GetGroupPins(void) { return (CGroupPins*)&mpPins; }
bool CSDCard::HasCard(void) { return mauiContents.NumElements() != 0; }

