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
#ifndef __MEMORY_CHIP_H__
#define __MEMORY_CHIP_H__
#include "BaseLib/ArrayBit.h"
#include "BaseLib/ArrayUint8.h"
#include "IntegratedCircuit.h"
#include "GroupPins.h"


#define SRAM_TYPE					"SRAM"
#define FLASH_TYPE					"Flash"
#define MEMORY_CHIP_MAX_ADDRESS		24
#define MEMORY_CHIP_DATA_BITS		8
#define MEMORY_CHIP_BLANK			0xff
#define MEMORY_CHIP_NO_LEVELS		(-1)


//The pins of a memory, in order.
enum EMemoryChipRole
{
	MCR_Address,
	MCR_ChipEnable,
	MCR_OutputEnable,
	MCR_WriteEnable,
	MCR_Data,
	MCR_Count,
};


//A memory's datasheet times: from an address, or a chip or output enable going low, to its data being valid; and from a
//chip or output enable going high, or write enable going low, to its outputs being off.
struct SMemoryChipTimes
{
	int64	iAddressAccess;
	int64	iChipEnableAccess;
	int64	iOutputEnableAccess;
	int64	iChipDisable;
	int64	iOutputDisable;
	int64	iWriteDisable;

	void	Init(float64 fAddressAccess, float64 fChipEnableAccess, float64 fOutputEnableAccess, float64 fChipDisable, float64 fOutputDisable, float64 fWriteDisable);
};


//The least a write needs, in nanoseconds, PART_NO_TIME for what isn't known.  A write is while CE and WE are both low.  Its
//data and an SRAM's address needn't be held after it, and an SRAM's address mayn't change during it; a flash takes the
//address as it begins.
struct SMemoryWriteTimes
{
	float32		fAddressSetup;  //Before it ends, or for a flash before it begins.
	float32		fAddressHold;  //After it begins, a flash's.
	float32		fDataSetup;
	float32		fPulse;
	float32		fEnabledPulse;  //While OE is low too.

	void	Init(void);
	void	Init(float32 fTheAddressSetup, float32 fTheAddressHold, float32 fTheDataSetup, float32 fThePulse, float32 fTheEnabledPulse);
};


//A memory of bytes, an SRAM or a flash, with the pins they all have: "A0" up, active low "CE", "OE" and "WE", and "D0"
//to "D7" both ways.  It drives the byte at its address while CE and OE are low and WE isn't, the datasheet's times after
//what changed last; until then it drives what it did.  A transition that leaves a role's pins at the levels they had
//isn't a change: a slew another replaced still gives its transition.  An address that isn't all high or low, or a byte
//that isn't known, is read as VCC/2.
//
//While CE and WE are low an SRAM takes each data bit that's high or low into the byte at its address.  A flash is
//read only: a write to it, a program or erase command, changes nothing and is counted (GetIgnoredWrites).
//
//An SRAM's bytes are the simulation's power-up state (EPowerUpState) each time its power comes, but for the contents it
//was given (SetContents), which it has then too.  A flash keeps its contents, $FF where it was given none.  Its contents
//aren't saved with a simulation: an SRAM saves the bytes written since its power came and the seed the others were drawn
//from.  Its pins are a CGroupPins of GetRoles' roles.
class CMemoryChip : public CIntegratedCircuit
{
CONSTRUCTABLE(CMemoryChip);
protected:
	bool				mbFlash;
	SMemoryChipTimes	msTimes;
	SMemoryWriteTimes	msWriteTimes;
	CArrayUint8			mauiContents;  //What it was given, from address zero.
	CArrayUint8			mauiBytes;
	CArrayBit			mabWritten;    //An SRAM's bytes written since its power came.
	uint32				muiPowerUpSeed;
	bool				mbUnknown;     //An SRAM's bytes that aren't its contents or written aren't known.

	int64				maiChanged[MCR_Data];  //When a pin of each role before the data last changed.
	int64				maiLevels[MCR_Data];   //Each of those roles' pins as its last change left them, MEMORY_CHIP_NO_LEVELS if not all high or low.
	bool				mbDriving;
	size				muiIgnoredWrites;

public:
			void			Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins, bool bFlash, SMemoryChipTimes* psTimes);
			void			Class(void) override;
			void			Free(void) override;
			void			SetContents(uint8* puiContents, size uiSize);
			void			SetWriteTimes(const SMemoryWriteTimes* psTimes);

	virtual void			ExecuteTick(CTimeline* pcTimeline);
	virtual void			SimulationStarted(CTimeline* pcTimeline);
	virtual void			WriteOutputs(CTimeline* pcTimeline);
	virtual void			InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort);
	virtual void			GetChipInputs(CChipInputs* pcInputs);
	virtual void			GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes) override;
	virtual const char*		GetType(void);
	virtual const char*		GetStateXMLName(void) const;
	virtual void			SaveXML(CXMLWriter* pcWriter);
	virtual bool			LoadXML(CMarkupTag* pcTag);
	virtual void			ResetState(void);

			CGroupPins*		GetGroupPins(void);
			//noinspection UnusedLibraryFunction: used by TestLogicimLib's TestMemoryView, which the analysed solutions don't build.
			bool			IsFlash(void) const;
			size			GetSize(void) const;
			uint8			GetByte(size uiAddress);
			void			SetByte(size uiAddress, uint8 uiValue);
			bool			IsKnown(size uiAddress);
			size			GetIgnoredWrites(void) const;

	static	size			GetRoles(SGroupPinRole* asRoles, size uiAddressBits);

protected:
			void			FillPowerUp(void);
			bool			IsReading(CTimeline* pcTimeline);
			bool			IsWriting(CTimeline* pcTimeline);
			int64			ReadLevels(CTimeline* pcTimeline, size uiRole);
			void			TakeData(CTimeline* pcTimeline);
			int64			GetValidTime(void);
			int64			GetOffTime(CTimeline* pcTimeline);
			int64			GetDriveTime(CTimeline* pcTimeline);
			void			ScheduleOutputs(CTimeline* pcTimeline);
			void			DriveOutputs(CTimeline* pcTimeline);
			void			SaveWritten(CXMLWriter* pcWriter);
			void			SaveWrittenRun(CXMLWriter* pcWriter, size uiAddress, size uiCount);
			bool			LoadWritten(CMarkupTag* pcTag);
			bool			LoadWrittenRun(CMarkupTag* pcTag);
};


#endif // __MEMORY_CHIP_H__

