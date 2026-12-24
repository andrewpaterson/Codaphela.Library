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
#ifndef __SYNCHRONOUS_DRAM_H__
#define __SYNCHRONOUS_DRAM_H__
#include "BaseLib/ArraySparseTemplate.h"
#include "IntegratedCircuit.h"
#include "GroupPins.h"
#include "ClockEdge.h"


#define SYNCHRONOUS_DRAM_TYPE			"SDRAM"
#define SYNCHRONOUS_DRAM_BANKS			4
#define SYNCHRONOUS_DRAM_ROW_BITS		13
#define SYNCHRONOUS_DRAM_COLUMNS		1024
#define SYNCHRONOUS_DRAM_PIPELINE		2


//The pins of a synchronous DRAM, in order.
enum ESynchronousDRAMRole
{
	SDR_Clock,
	SDR_ClockEnable,
	SDR_Select,
	SDR_RowStrobe,
	SDR_ColumnStrobe,
	SDR_WriteEnable,
	SDR_DataMask,
	SDR_Bank,
	SDR_Address,
	SDR_Data,
	SDR_Count,
};


//One of its banks, and the soonest it can be told to do each thing.
struct SSynchronousDRAMBank
{
	bool	bOpen;
	uint16	uiRow;
	int64	iActivate;
	int64	iColumn;
	int64	iPrecharge;

	void	Init(void);
};


//The reads or writes one command gives, one a clock.
struct SSynchronousDRAMBurst
{
	bool	bReading;
	bool	bWriting;
	uint8	uiBank;
	uint16	uiColumn;
	uint16	uiLength;	//Zero for the whole row, round and round.
	uint16	uiPosition;
	bool	bPrecharge;	//Its bank, once it's over.
};


//What it will drive, a clock or two from now.
struct SSynchronousDRAMOutput
{
	bool	bDriven;
	bool	bKnown;
	uint8	uiValue;
};


//The bytes of a row that has been written to.
struct SSynchronousDRAMRow
{
	uint8	auiBytes[SYNCHRONOUS_DRAM_COLUMNS];
	uint8	auiWritten[SYNCHRONOUS_DRAM_COLUMNS / 8];
};


typedef CArraySparseTemplate<SSynchronousDRAMRow>	CArraySynchronousDRAMRow;


//An AS4C32M8SA-6, a 256 megabit synchronous DRAM: four banks of 8192 rows of 1024 bytes, "BA0" to "BA1", "A0" to "A12" and
//"D0" to "D7".
//
//While "CKE" was high at the clock before, each rise of "CLK" is a command, from active low "CS", "RAS", "CAS" and "WE":
//activate a row, read or write in bursts, stop, precharge, refresh or set the mode.  Its mode must be set before it's read or
//written.  What it reads is at its pins its CAS latency's clocks later; "DQM" high masks a write then and a read two clocks later.
//
//A command its bank isn't ready for, or that comes sooner than the datasheet's least time, does nothing and is counted
//(GetIgnoredCommands).  Its rows needn't be refreshed: what they hold is never lost while it has power.  What it holds as that comes
//is the simulation's power-up state (EPowerUpState).  Its pins are a CGroupPins of GetRoles' roles.
class CSynchronousDRAM : public CIntegratedCircuit
{
CONSTRUCTABLE(CSynchronousDRAM);
protected:
	CArraySynchronousDRAMRow	masRows;	//By bank and row.
	uint32						muiPowerUpSeed;
	bool						mbUnknown;	//What it held as its power came.

	CClockEdge					mcClock;
	bool						mbClockEnabled;
	bool						mbMasked;
	bool						mbModeSet;
	uint16						muiMode;
	SSynchronousDRAMBank		masBanks[SYNCHRONOUS_DRAM_BANKS];
	SSynchronousDRAMBurst		msBurst;
	SSynchronousDRAMOutput		masPipeline[SYNCHRONOUS_DRAM_PIPELINE];
	bool						mbDriving;
	size						muiIgnoredCommands;

public:
			void			Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins);
			void			Class(void) override;
			void			Free(void) override;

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
			bool			GetByte(size uiBank, size uiRow, size uiColumn, uint8* puiValue);  //False if it isn't known.
			size			GetIgnoredCommands(void) const;

	static	size			GetRoles(SGroupPinRole* asRoles);

protected:
			void			ClearRows(void);
			void			SetByte(size uiBank, size uiRow, size uiColumn, uint8 uiValue);
			size			GetLatency(void) const;

			bool			TakeCommand(CTimeline* pcTimeline);
			bool			Activate(int64 iTime, uint8 uiBank, uint16 uiRow);
			bool			Precharge(int64 iTime, size uiFirst, size uiLast);
			bool			StartBurst(int64 iTime, uint8 uiBank, uint32 uiAddress, bool bWrite);
			bool			Refresh(int64 iTime);
			bool			SetMode(int64 iTime, uint32 uiAddress);
			bool			AreBanksIdle(int64 iTime);
			void			DelayBanks(int64 iTime);
			void			EndBurst(void);

			size			GetBurstColumn(void) const;
			void			BurstClock(CTimeline* pcTimeline, bool bMasked);
			void			Drive(CTimeline* pcTimeline, SSynchronousDRAMOutput* psOutput);
};


#endif // __SYNCHRONOUS_DRAM_H__

