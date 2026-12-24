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
#ifndef __SD_CARD_H__
#define __SD_CARD_H__
#include "BaseLib/ArrayUint8.h"
#include "BaseLib/ArraySparseTemplate.h"
#include "IntegratedCircuit.h"
#include "GroupPins.h"
#include "ClockEdge.h"


#define SD_CARD_TYPE			"SD Card"
#define SD_CARD_SECTOR_SIZE		512
#define SD_CARD_LINES			4


//The pins of an SD card, in order.
enum ESDCardRole
{
	SDCR_Clock,
	SDCR_Command,
	SDCR_Data,
	SDCR_Count,
};


enum ESDCardState
{
	SDCS_Idle,
	SDCS_Ready,
	SDCS_Identification,
	SDCS_StandBy,
	SDCS_Transfer,
	SDCS_SendingData,
	SDCS_ReceivingData,
	SDCS_Programming,
	SDCS_Inactive,
};


struct SSDCardSector
{
	uint8	auiBytes[SD_CARD_SECTOR_SIZE];
};


typedef CArraySparseTemplate<SSDCardSector>	CArraySDCardSector;


//Where it is in a command, its response and a block.  uiDataClocks counts a block's clocks: its start bit, its bits, its CRC and
//its end bit.
struct SSDCardProgress
{
	uint8	uiState;  //An ESDCardState.
	bool	bApplicationCommand;
	bool	bWide;  //All four of its data lines, not DAT0 alone.
	uint32	uiErrors;  //The status bits it has yet to send.

	uint8	auiCommand[6];
	uint8	uiCommandBits;
	uint8	auiResponse[17];
	uint8	uiResponseBits;
	uint8	uiResponseSent;
	uint8	uiResponseDelay;

	uint32	uiSector;
	bool	bMultiple;
	uint32	uiDataDelay;
	uint32	uiDataClocks;
	uint8	auiData[SD_CARD_SECTOR_SIZE];
	uint8	auiCRC[SD_CARD_LINES * 2];
	bool	bCRCGood;
	uint8	uiStatusSent;  //Of a written block: its token, and then the clocks it's busy for.
};


//A high capacity SD card on its SD bus, "CLK", "CMD" and "DAT0" to "DAT3", or its socket with no card in it until it's given its
//contents (SetContents), its bytes from its first sector.  With none it drives nothing.
//
//It takes CMD and DAT as CLK rises and changes what it drives as CLK falls, 14ns after it, at default speed: up to 25MHz.
//It does CMD0, 2, 3, 7, 8, 12, 13, 17, 18, 24 and 55, and ACMD6 and 41; any other isn't answered and is an error in its next
//response, as is one with a bad CRC.  Its response starts 5 clocks after a command and a block 8 clocks after the response, or
//after the block before it.  A block written is answered with whether its CRCs were right and is busy for 8 clocks, where a real
//card takes up to 250ms; one with a bad CRC isn't written.  A real card's times aren't a number of clocks: that a block starts on
//an odd or an even one is only this model's.
//
//CMD0 with DAT3 low is a real one's change to its SPI bus, which this hasn't: it answers nothing more.  High speed (CMD6), 1.8V
//and the card's registers but its status aren't modelled.  Its contents aren't saved with a simulation, but the sectors written
//are.  Its pins are a CGroupPins of GetRoles' roles.
class CSDCard : public CIntegratedCircuit
{
CONSTRUCTABLE(CSDCard);
protected:
	CArrayUint8			mauiContents;
	CArraySDCardSector	masWritten;
	CClockEdge			mcClock;
	SSDCardProgress		msProgress;

public:
			void			Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins);
			void			Class(void) override;
			void			Free(void) override;
			void			SetContents(uint8* puiContents, size uiSize);

	virtual void			SimulationStarted(CTimeline* pcTimeline) override;
	virtual void			WriteOutputs(CTimeline* pcTimeline) override;
	virtual void			InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort) override;
	virtual void			GetChipInputs(CChipInputs* pcInputs) override;
	virtual void			GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes) override;
	virtual const char*		GetType(void) override;
	virtual const char*		GetStateXMLName(void) const override;
	virtual void			SaveXML(CXMLWriter* pcWriter) override;
	virtual bool			LoadXML(CMarkupTag* pcTag) override;
	virtual void			ResetState(void) override;

			CGroupPins*		GetGroupPins(void);
			bool			HasCard(void);
			size			GetNumSectors(void);
			void			GetSector(size uiSector, uint8* puiBytes);

	static	size			GetRoles(SGroupPinRole* asRoles);

protected:
			void			ClearWritten(void);
			void			SetState(ESDCardState eState);

			void			TakeCommandBit(bool bBit, bool bData3Low);
			void			TakeCommand(uint8 uiIndex, uint32 uiArgument);
			bool			TakeApplicationCommand(uint8 uiIndex, uint32 uiArgument);
			void			StartBlock(uint8 uiIndex, uint32 uiSector);
			void			Respond(uint8 uiIndex, uint32 uiContent, bool bCRC);
			void			RespondStatus(uint8 uiIndex);
			void			RespondIdentity(void);
			uint32			GetStatus(void);
			void			SendResponse(CTimeline* pcTimeline);

			void			StartData(uint32 uiDelay);
			size			GetDataBits(void) const;
			void			AddToCRCs(uint32 uiLines);
			uint32			TakeFromCRCs(void);
			void			SendData(CTimeline* pcTimeline);
			void			TakeData(uint32 uiLines);
			void			SendWriteStatus(CTimeline* pcTimeline);
			void			WriteLines(CTimeline* pcTimeline, uint32 uiLines);
};


#endif // __SD_CARD_H__

