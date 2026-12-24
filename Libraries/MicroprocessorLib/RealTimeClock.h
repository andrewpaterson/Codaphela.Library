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
#ifndef __REAL_TIME_CLOCK_H__
#define __REAL_TIME_CLOCK_H__
#include "IntegratedCircuit.h"
#include "GroupPins.h"


#define REAL_TIME_CLOCK_TYPE			"Real Time Clock"
#define REAL_TIME_CLOCK_REGISTERS		16
#define REAL_TIME_CLOCK_PROTECT_TIME	330000000  //Nanoseconds, a BQ4802LY's typical time.


//The pins of a real time clock, in order.
enum ERealTimeClockRole
{
	RTR_Address,
	RTR_ChipSelect,
	RTR_OutputEnable,
	RTR_WriteEnable,
	RTR_ChipEnableIn,
	RTR_Data,
	RTR_Interrupt,
	RTR_Reset,
	RTR_ChipEnableOut,
	RTR_Count,
};


//A BQ4802LY's registers.
enum ERealTimeClockRegister
{
	RTG_Seconds,
	RTG_SecondsAlarm,
	RTG_Minutes,
	RTG_MinutesAlarm,
	RTG_Hours,
	RTG_HoursAlarm,
	RTG_Day,
	RTG_DayAlarm,
	RTG_Weekday,
	RTG_Month,
	RTG_Year,
	RTG_Rates,
	RTG_Enables,
	RTG_Flags,
	RTG_Control,
	RTG_Century,
};


//The time a clock counts.  Its hours are 0 to 23 and its Sunday is 1.
struct SRealTimeClockTime
{
	uint8	uiSecond;
	uint8	uiMinute;
	uint8	uiHour;
	uint8	uiDay;
	uint8	uiWeekday;
	uint8	uiMonth;
	uint8	uiYear;
	uint8	uiCentury;

	void	Init(void);
	void	AddSecond(void);
	int		GetYear(void) const;
	uint8	GetDaysInMonth(void) const;
};


//A BQ4802LY, sixteen registers of BCD digits and control bits at "A0" to "A3" that are read and written as an SRAM is, with
//active low "CS", "OE" and "WE", and data "D0" to "D7".  A write is taken as it ends.  Each second its counters are copied to
//the registers, unless UTI is set; clearing UTI copies the time the other way if any of it has been written.
//
//Active low "INT" pulls low for an alarm or a periodic interrupt that is enabled, until the flags are read.  It is open drain,
//as is "RST", low from power up until the chip has been write protected for its protect time.  "CEOUT" is "CEIN", or high until
//then.
//
//Its crystal and its battery are taken as there and good: its counters keep their time and its registers what they hold while
//it has no power.  It starts at midnight on Saturday 1 January 2000.  Its daylight saving, its watchdog, its battery's supply for
//an SRAM and its power fail interrupt aren't simulated.  Its pins are a CGroupPins of GetRoles' roles.
class CRealTimeClock : public CIntegratedCircuit
{
CONSTRUCTABLE(CRealTimeClock);
protected:
	SRealTimeClockTime	msTime;
	uint8				mauiRegisters[REAL_TIME_CLOCK_REGISTERS];
	bool				mbTimeWritten;  //Since UTI was set.

	int64				miProtectTime;
	bool				mbProtected;
	int64				miProtectEnd;
	int64				miNextSecond;
	int64				miNextPeriod;  //MAX_INT64 for none.

	bool				mbDriving;
	bool				mbReadingFlags;
	bool				mbWriting;
	size				muiIgnoredWrites;

public:
			void			Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins);
			void			Class(void) override;

	virtual void			SimulationStarted(CTimeline* pcTimeline) override;
	virtual void			WriteOutputs(CTimeline* pcTimeline) override;
	virtual void			InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort) override;
	virtual void			ExecuteTick(CTimeline* pcTimeline) override;
	virtual void			GetChipInputs(CChipInputs* pcInputs) override;
	virtual void			GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes) override;
	virtual const char*		GetType(void) override;
	virtual const char*		GetStateXMLName(void) const override;
	virtual void			SaveXML(CXMLWriter* pcWriter) override;
	virtual bool			LoadXML(CMarkupTag* pcTag) override;
	virtual void			ResetState(void) override;

			CGroupPins*		GetGroupPins(void);
			void			SetProtectTime(int64 iProtectTime);
			uint8			GetRegister(ERealTimeClockRegister eRegister) const;
			size			GetIgnoredWrites(void) const;  //While it was protected, or to an address that wasn't known.

	static	size			GetRoles(SGroupPinRole* asRoles);

protected:
			bool			IsWriting(CTimeline* pcTimeline);
			bool			IsReading(CTimeline* pcTimeline);
			void			DriveData(CTimeline* pcTimeline);
			void			TakeWrite(CTimeline* pcTimeline);
			void			SetRegister(CTimeline* pcTimeline, size uiRegister, uint8 uiValue);
			void			SetControl(uint8 uiValue);
			void			CopyTimeToRegisters(void);
			void			CopyRegistersToTime(void);
			void			CountSecond(void);
			bool			IsAlarm(void) const;
			int64			GetPeriod(void) const;
			void			SetNextPeriod(CTimeline* pcTimeline);
			void			DriveInterrupt(CTimeline* pcTimeline);
			void			DriveChipEnable(CTimeline* pcTimeline);
};


#endif // __REAL_TIME_CLOCK_H__

