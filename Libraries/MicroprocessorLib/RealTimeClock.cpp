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
#include "TickEvent.h"
#include "StateXMLFields.h"
#include "ChipInputs.h"
#include "RealTimeClock.h"


//A BQ4802LY's times at 3.3V, in nanoseconds: its datasheet's most for what it does, and least for what it needs.
#define REAL_TIME_CLOCK_ACCESS			150.0
#define REAL_TIME_CLOCK_DISABLE			60.0
#define REAL_TIME_CLOCK_CHIP_ENABLE		15.0
#define REAL_TIME_CLOCK_WRITE_PULSE		280.0
#define REAL_TIME_CLOCK_DATA_SETUP		80.0
#define REAL_TIME_CLOCK_ADDRESS_SETUP	56.0
#define REAL_TIME_CLOCK_ADDRESS_WRITE	250.0  //To the end of the write.
#define REAL_TIME_CLOCK_RECOVERY		8.0

#define REAL_TIME_CLOCK_SECOND			1000000000LL  //Nanoseconds,
#define REAL_TIME_CLOCK_CRYSTAL			30517.578125  //and the crystal's cycle.

//The bits of its registers.
#define REAL_TIME_CLOCK_PM				0x80
#define REAL_TIME_CLOCK_ALARM_MASKED	0xc0
#define REAL_TIME_CLOCK_RATE			0x0f
#define REAL_TIME_CLOCK_POWER_INTERRUPT	0x02  //In both the enables and the flags, as are the next two.
#define REAL_TIME_CLOCK_PERIOD			0x04
#define REAL_TIME_CLOCK_ALARM			0x08
#define REAL_TIME_CLOCK_BATTERY_GOOD	0x01
#define REAL_TIME_CLOCK_UPDATE_INHIBIT	0x08
#define REAL_TIME_CLOCK_RUN				0x04
#define REAL_TIME_CLOCK_24_HOURS		0x02


//The bits of each register that can be written, in ERealTimeClockRegister's order.
static const uint8 gauiRealTimeClockMasks[REAL_TIME_CLOCK_REGISTERS] = { 0x7f, 0xff, 0x7f, 0xff, 0xbf, 0xff, 0x3f, 0xff, 0x07, 0x1f, 0xff, 0x7f, 0x0f, 0x00, 0x0f, 0xff };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 ToDigits(uint8 uiValue) { return (uint8)(((uiValue / 10) << 4) | (uiValue % 10)); }
static uint8 FromDigits(uint8 uiDigits) { return (uint8)((uiDigits >> 4) * 10 + (uiDigits & 0x0f)); }


//////////////////////////////////////////////////////////////////////////
//
// Midnight on Saturday 1 January 2000.
//
//////////////////////////////////////////////////////////////////////////
void SRealTimeClockTime::Init(void)
{
	uiSecond = 0;
	uiMinute = 0;
	uiHour = 0;
	uiDay = 1;
	uiWeekday = 7;
	uiMonth = 1;
	uiYear = 0;
	uiCentury = 20;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int SRealTimeClockTime::GetYear(void) const { return uiCentury * 100 + uiYear; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 SRealTimeClockTime::GetDaysInMonth(void) const
{
	static const uint8	auiDays[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
	bool				bLeap;

	bLeap = ((GetYear() % 4) == 0) && (((GetYear() % 100) != 0) || ((GetYear() % 400) == 0));
	return ((uiMonth >= 1) && (uiMonth <= 12)) ? (uint8)(auiDays[uiMonth - 1] + (((uiMonth == 2) && bLeap) ? 1 : 0)) : 31;
}


//////////////////////////////////////////////////////////////////////////
//
// And on to the next minute, hour, day, month, year and century it ends.
//
//////////////////////////////////////////////////////////////////////////
void SRealTimeClockTime::AddSecond(void)
{
	if (++uiSecond < 60)
	{
		return;
	}
	uiSecond = 0;
	if (++uiMinute < 60)
	{
		return;
	}
	uiMinute = 0;
	if (++uiHour < 24)
	{
		return;
	}
	uiHour = 0;
	uiWeekday = (uint8)((uiWeekday % 7) + 1);
	if (++uiDay <= GetDaysInMonth())
	{
		return;
	}
	uiDay = 1;
	if (++uiMonth <= 12)
	{
		return;
	}
	uiMonth = 1;
	uiYear = (uint8)((uiYear + 1) % 100);
	uiCentury = (uiYear == 0) ? (uint8)((uiCentury + 1) % 100) : uiCentury;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.  What its battery keeps is set here, not each time its power
// comes.
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins)
{
	PreInit();

	pPins->SetOutputDelay(RTR_Data, REAL_TIME_CLOCK_ACCESS);
	pPins->SetOutputDelay(RTR_ChipEnableOut, REAL_TIME_CLOCK_CHIP_ENABLE);
	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	msTime.Init();
	memset(mauiRegisters, 0, sizeof(mauiRegisters));
	mauiRegisters[RTG_Flags] = REAL_TIME_CLOCK_BATTERY_GOOD;
	mauiRegisters[RTG_Control] = REAL_TIME_CLOCK_RUN | REAL_TIME_CLOCK_24_HOURS;
	mbTimeWritten = false;
	CopyTimeToRegisters();
	miProtectTime = NanosecondsToTime((int64)REAL_TIME_CLOCK_PROTECT_TIME);
	miNextSecond = NanosecondsToTime((int64)REAL_TIME_CLOCK_SECOND);
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void CRealTimeClock::Class(void)
{
	CIntegratedCircuit::Class();

	U_Unknown(SRealTimeClockTime, msTime);
	U_Data(uint8[REAL_TIME_CLOCK_REGISTERS], mauiRegisters);
	U_Bool(mbTimeWritten);
	U_Int64(miProtectTime);
	U_Bool(mbProtected);
	U_Int64(miProtectEnd);
	U_Int64(miNextSecond);
	U_Int64(miNextPeriod);
	U_Bool(mbDriving);
	U_Bool(mbReadingFlags);
	U_Bool(mbWriting);
	U_Size(muiIgnoredWrites);
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of its pins (see ERealTimeClockRole), into asRoles.
//
//////////////////////////////////////////////////////////////////////////
size CRealTimeClock::GetRoles(SGroupPinRole* asRoles)
{
	const char*	aszNames[RTR_Count] = { "A", "CS", "OE", "WE", "CEIN", "D", "INT", "RST", "CEOUT" };
	size		i;

	for (i = 0; i < RTR_Count; i++)
	{
		asRoles[i].Init(aszNames[i], 1, (i >= RTR_Interrupt) ? PT_Output : PT_Input, false);
	}
	asRoles[RTR_Address].uiBits = 4;
	asRoles[RTR_Data].uiBits = 8;
	asRoles[RTR_Data].eType = PT_Bidirectional;
	return RTR_Count;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::ResetState(void)
{
	mbProtected = true;
	miProtectEnd = 0;
	miNextPeriod = MAX_INT64;
	mbDriving = false;
	mbReadingFlags = false;
	mbWriting = false;
	muiIgnoredWrites = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The seconds it had no power for are counted.
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::SimulationStarted(CTimeline* pcTimeline)
{
	while (miNextSecond <= pcTimeline->GetTime())
	{
		CountSecond();
	}
	miProtectEnd = pcTimeline->GetTime() + miProtectTime;
	CTickEvent::Schedule(miProtectTime, this, pcTimeline);
	CTickEvent::Schedule(miNextSecond - pcTimeline->GetTime(), this, pcTimeline);
	SetNextPeriod(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// As the supervisor of its board's reset, it can be given a time that a
// simulation gets to sooner.
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::SetProtectTime(int64 iProtectTime)
{
	CTimeline*	pcTimeline;

	pcTimeline = GetTimeline();
	if (mbPowered && mbProtected)
	{
		miProtectEnd += iProtectTime - miProtectTime;
		CTickEvent::Schedule((miProtectEnd > pcTimeline->GetTime()) ? miProtectEnd - pcTimeline->GetTime() : 1, this, pcTimeline);
	}
	miProtectTime = iProtectTime;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::WriteOutputs(CTimeline* pcTimeline)
{
	if (mbProtected)
	{
		GetGroupPins()->GetPin(RTR_Reset, 0)->WriteBool(pcTimeline, false);
	}
	else
	{
		GetGroupPins()->WriteImpedance(pcTimeline, RTR_Reset, 0);
	}
	DriveInterrupt(pcTimeline);
	DriveChipEnable(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::DriveInterrupt(CTimeline* pcTimeline)
{
	if ((mauiRegisters[RTG_Flags] & mauiRegisters[RTG_Enables] & (REAL_TIME_CLOCK_ALARM | REAL_TIME_CLOCK_PERIOD | REAL_TIME_CLOCK_POWER_INTERRUPT)) != 0)
	{
		GetGroupPins()->GetPin(RTR_Interrupt, 0)->WriteBool(pcTimeline, false);
	}
	else
	{
		GetGroupPins()->WriteImpedance(pcTimeline, RTR_Interrupt, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that nothing drives is off.
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::DriveChipEnable(CTimeline* pcTimeline)
{
	GetGroupPins()->WriteBits(pcTimeline, RTR_ChipEnableOut, 0, (mbProtected || !GetGroupPins()->IsLow(pcTimeline, RTR_ChipEnableIn, 0)) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The end of its protection, a second or a period: whichever have come.  A tick
// for one that has since moved does nothing.
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::ExecuteTick(CTimeline* pcTimeline)
{
	int64	iTime;

	iTime = pcTimeline->GetTime();
	if (mbProtected && (iTime >= miProtectEnd))
	{
		mbProtected = false;
		WriteOutputs(pcTimeline);
	}
	if (iTime >= miNextSecond)
	{
		CountSecond();
		CTickEvent::Schedule(miNextSecond - iTime, this, pcTimeline);
		DriveInterrupt(pcTimeline);
		DriveData(pcTimeline);
	}
	if (iTime >= miNextPeriod)
	{
		mauiRegisters[RTG_Flags] |= REAL_TIME_CLOCK_PERIOD;
		SetNextPeriod(pcTimeline);
		DriveInterrupt(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// None if its rate is zero.
//
//////////////////////////////////////////////////////////////////////////
int64 CRealTimeClock::GetPeriod(void) const
{
	uint8	uiRate;

	uiRate = mauiRegisters[RTG_Rates] & REAL_TIME_CLOCK_RATE;
	return (uiRate == 0) ? 0 : NanosecondsToTime(REAL_TIME_CLOCK_CRYSTAL * (float64)(1 << (uiRate - 1)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::SetNextPeriod(CTimeline* pcTimeline)
{
	miNextPeriod = MAX_INT64;
	if (GetPeriod() != 0)
	{
		miNextPeriod = pcTimeline->GetTime() + GetPeriod();
		CTickEvent::Schedule(GetPeriod(), this, pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::CountSecond(void)
{
	msTime.AddSecond();
	miNextSecond += NanosecondsToTime((int64)REAL_TIME_CLOCK_SECOND);
	if (IsAlarm())
	{
		mauiRegisters[RTG_Flags] |= REAL_TIME_CLOCK_ALARM;
	}
	if ((mauiRegisters[RTG_Control] & REAL_TIME_CLOCK_UPDATE_INHIBIT) == 0)
	{
		CopyTimeToRegisters();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An hour as its register has it, in the clock's 12 or 24 hours.
//
//////////////////////////////////////////////////////////////////////////
static uint8 GetHourDigits(uint8 uiHour, bool b24Hours)
{
	if (b24Hours)
	{
		return ToDigits(uiHour);
	}
	return ToDigits((uint8)(((uiHour + 11) % 12) + 1)) | ((uiHour >= 12) ? REAL_TIME_CLOCK_PM : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether each alarm register that isn't masked is the time.
//
//////////////////////////////////////////////////////////////////////////
bool CRealTimeClock::IsAlarm(void) const
{
	uint8	auiTimes[4];
	uint8	uiAlarm;
	size	i;

	auiTimes[0] = ToDigits(msTime.uiSecond);
	auiTimes[1] = ToDigits(msTime.uiMinute);
	auiTimes[2] = GetHourDigits(msTime.uiHour, (mauiRegisters[RTG_Control] & REAL_TIME_CLOCK_24_HOURS) != 0);
	auiTimes[3] = ToDigits(msTime.uiDay);
	for (i = 0; i < 4; i++)
	{
		uiAlarm = mauiRegisters[RTG_SecondsAlarm + i * 2];
		if (((uiAlarm & REAL_TIME_CLOCK_ALARM_MASKED) != REAL_TIME_CLOCK_ALARM_MASKED) && (uiAlarm != auiTimes[i]))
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
void CRealTimeClock::CopyTimeToRegisters(void)
{
	mauiRegisters[RTG_Seconds] = ToDigits(msTime.uiSecond);
	mauiRegisters[RTG_Minutes] = ToDigits(msTime.uiMinute);
	mauiRegisters[RTG_Hours] = GetHourDigits(msTime.uiHour, (mauiRegisters[RTG_Control] & REAL_TIME_CLOCK_24_HOURS) != 0);
	mauiRegisters[RTG_Day] = ToDigits(msTime.uiDay);
	mauiRegisters[RTG_Weekday] = msTime.uiWeekday;
	mauiRegisters[RTG_Month] = ToDigits(msTime.uiMonth);
	mauiRegisters[RTG_Year] = ToDigits(msTime.uiYear);
	mauiRegisters[RTG_Century] = ToDigits(msTime.uiCentury);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::CopyRegistersToTime(void)
{
	uint8	uiHours;

	uiHours = mauiRegisters[RTG_Hours];
	msTime.uiSecond = FromDigits(mauiRegisters[RTG_Seconds]);
	msTime.uiMinute = FromDigits(mauiRegisters[RTG_Minutes]);
	if ((mauiRegisters[RTG_Control] & REAL_TIME_CLOCK_24_HOURS) != 0)
	{
		msTime.uiHour = FromDigits(uiHours);
	}
	else
	{
		msTime.uiHour = (uint8)((FromDigits(uiHours & ~REAL_TIME_CLOCK_PM) % 12) + (((uiHours & REAL_TIME_CLOCK_PM) != 0) ? 12 : 0));
	}
	msTime.uiDay = FromDigits(mauiRegisters[RTG_Day]);
	msTime.uiWeekday = mauiRegisters[RTG_Weekday];
	msTime.uiMonth = FromDigits(mauiRegisters[RTG_Month]);
	msTime.uiYear = FromDigits(mauiRegisters[RTG_Year]);
	msTime.uiCentury = FromDigits(mauiRegisters[RTG_Century]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRealTimeClock::IsWriting(CTimeline* pcTimeline)
{
	return GetGroupPins()->IsLow(pcTimeline, RTR_ChipSelect, 0) && GetGroupPins()->IsLow(pcTimeline, RTR_WriteEnable, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRealTimeClock::IsReading(CTimeline* pcTimeline)
{
	return GetGroupPins()->IsLow(pcTimeline, RTR_ChipSelect, 0) && GetGroupPins()->IsLow(pcTimeline, RTR_OutputEnable, 0) && !GetGroupPins()->IsLow(pcTimeline, RTR_WriteEnable, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The register at the address, not known if the address isn't, or let go of.
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::DriveData(CTimeline* pcTimeline)
{
	uint32	uiAddress;
	bool	bKnown;

	if (!IsReading(pcTimeline))
	{
		if (mbDriving)
		{
			GetGroupPins()->SetOutputDelay(RTR_Data, REAL_TIME_CLOCK_DISABLE);
			GetGroupPins()->WriteImpedance(pcTimeline, RTR_Data, 0);
			GetGroupPins()->SetOutputDelay(RTR_Data, REAL_TIME_CLOCK_ACCESS);
		}
		mbDriving = false;
		return;
	}
	mbDriving = true;
	uiAddress = GetGroupPins()->ReadBits(pcTimeline, RTR_Address, 0, &bKnown);
	if (bKnown)
	{
		GetGroupPins()->WriteBits(pcTimeline, RTR_Data, 0, mauiRegisters[uiAddress]);
	}
	else
	{
		GetGroupPins()->WriteHalf(pcTimeline, RTR_Data, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its flags are cleared as a read of them ends.
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	size	uiRole;
	size	uiGroup;
	size	uiBit;
	bool	bKnown;
	bool	bReadingFlags;
	bool	bWriting;

	if (!GetGroupPins()->FindPin(pcPort, &uiRole, &uiGroup, &uiBit) || (uiRole == RTR_Data))
	{
		return;
	}
	if (uiRole == RTR_ChipEnableIn)
	{
		DriveChipEnable(pcTimeline);
		return;
	}

	bWriting = IsWriting(pcTimeline);
	if (mbWriting && !bWriting)
	{
		TakeWrite(pcTimeline);
	}
	mbWriting = bWriting;

	bReadingFlags = IsReading(pcTimeline) && (GetGroupPins()->ReadBits(pcTimeline, RTR_Address, 0, &bKnown) == RTG_Flags);
	if (mbReadingFlags && !bReadingFlags)
	{
		mauiRegisters[RTG_Flags] &= REAL_TIME_CLOCK_BATTERY_GOOD;
		DriveInterrupt(pcTimeline);
	}
	mbReadingFlags = bReadingFlags;
	DriveData(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// A data bit that isn't known leaves its bit as it was.
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::TakeWrite(CTimeline* pcTimeline)
{
	uint32	uiAddress;
	bool	bKnown;

	uiAddress = GetGroupPins()->ReadBits(pcTimeline, RTR_Address, 0, &bKnown);
	if (mbProtected || !bKnown)
	{
		muiIgnoredWrites++;
		return;
	}
	SetRegister(pcTimeline, uiAddress, (uint8)GetGroupPins()->ReadHeldBits(pcTimeline, RTR_Data, 0, mauiRegisters[uiAddress]));
}


//////////////////////////////////////////////////////////////////////////
//
// A time register is only written while UTI is set.
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::SetRegister(CTimeline* pcTimeline, size uiRegister, uint8 uiValue)
{
	bool	bTime;

	uiValue &= gauiRealTimeClockMasks[uiRegister];
	bTime = (uiRegister == RTG_Seconds) || (uiRegister == RTG_Minutes) || (uiRegister == RTG_Hours) || (uiRegister == RTG_Day) ||
			((uiRegister >= RTG_Weekday) && (uiRegister <= RTG_Year)) || (uiRegister == RTG_Century);
	if (uiRegister == RTG_Control)
	{
		SetControl(uiValue);
	}
	else if (bTime)
	{
		mauiRegisters[uiRegister] = uiValue;
		mbTimeWritten |= (mauiRegisters[RTG_Control] & REAL_TIME_CLOCK_UPDATE_INHIBIT) != 0;
	}
	else if (uiRegister != RTG_Flags)
	{
		mauiRegisters[uiRegister] = uiValue;
		if (uiRegister == RTG_Rates)
		{
			SetNextPeriod(pcTimeline);
		}
		DriveInterrupt(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::SetControl(uint8 uiValue)
{
	bool	bInhibited;

	bInhibited = (mauiRegisters[RTG_Control] & REAL_TIME_CLOCK_UPDATE_INHIBIT) != 0;
	mauiRegisters[RTG_Control] = uiValue;
	if (bInhibited && ((uiValue & REAL_TIME_CLOCK_UPDATE_INHIBIT) == 0))
	{
		if (mbTimeWritten)
		{
			CopyRegistersToTime();
		}
		mbTimeWritten = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::GetChipInputs(CChipInputs* pcInputs)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;
	size			i;

	pcPins = GetGroupPins();
	pcInputs->AddControls(pcPins, RTR_ChipSelect, RTR_WriteEnable);
	for (i = 0; i < 2; i++)
	{
		sTake.Init(pcPins->GetPin((i == 0) ? RTR_WriteEnable : RTR_ChipSelect, 0), true);
		sTake.OnlyWhile(pcPins->GetPin((i == 0) ? RTR_ChipSelect : RTR_WriteEnable, 0), false);
		pcInputs->AddTaken(pcPins, RTR_Address, 0, &sTake);
		pcInputs->AddTaken(pcPins, RTR_Data, 0, &sTake);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A write begins as the later of its two enables goes low and ends as either
// goes high.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: a write begins and ends as a CMemoryChip's does, but its times are its own.
void CRealTimeClock::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	CGroupPins*		pcPins;
	SChipInputTake	sEnd;
	SChipInputTake	sBegin;
	size			i;

	pcPins = GetGroupPins();
	for (i = 0; i < 2; i++)
	{
		sEnd.Init(pcPins->GetPin((i == 0) ? RTR_WriteEnable : RTR_ChipSelect, 0), true);
		sEnd.OnlyWhile(pcPins->GetPin((i == 0) ? RTR_ChipSelect : RTR_WriteEnable, 0), false);
		pcInputs->AddTimes(pcPins, RTR_Data, 0, &sEnd, REAL_TIME_CLOCK_DATA_SETUP, 0.0);
		pcInputs->AddPulse(&sEnd, REAL_TIME_CLOCK_WRITE_PULSE);
		pcInputs->AddSteady(pcPins, RTR_Address, 0, &sEnd, REAL_TIME_CLOCK_ADDRESS_WRITE, REAL_TIME_CLOCK_RECOVERY);
		sBegin = sEnd;
		sBegin.bRising = false;
		pcInputs->AddTimes(pcPins, RTR_Address, 0, &sBegin, REAL_TIME_CLOCK_ADDRESS_SETUP, -1.0);
	}
}


//What it remembers but for its registers, the time and the times of its ticks.
static const SStateXMLField gasRealTimeClockTimeFields[] =
{
	STATE_XML_FIELD(SRealTimeClockTime, uiSecond, "second", SXFT_Unsigned),
	STATE_XML_FIELD(SRealTimeClockTime, uiMinute, "minute", SXFT_Unsigned),
	STATE_XML_FIELD(SRealTimeClockTime, uiHour, "hour", SXFT_Unsigned),
	STATE_XML_FIELD(SRealTimeClockTime, uiDay, "day", SXFT_Unsigned),
	STATE_XML_FIELD(SRealTimeClockTime, uiWeekday, "weekday", SXFT_Unsigned),
	STATE_XML_FIELD(SRealTimeClockTime, uiMonth, "month", SXFT_Unsigned),
	STATE_XML_FIELD(SRealTimeClockTime, uiYear, "year", SXFT_Unsigned),
	STATE_XML_FIELD(SRealTimeClockTime, uiCentury, "century", SXFT_Unsigned),
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRealTimeClock::SaveXML(CXMLWriter* pcWriter)
{
	SaveStateBytes(pcWriter, "registers", mauiRegisters, REAL_TIME_CLOCK_REGISTERS);
	SaveStateXMLFields(pcWriter, gasRealTimeClockTimeFields, sizeof(gasRealTimeClockTimeFields) / sizeof(SStateXMLField), &msTime);
	pcWriter->Attribute("timeWritten", mbTimeWritten);
	pcWriter->Attribute("protected", mbProtected);
	pcWriter->Attribute("protectEnd", miProtectEnd);
	pcWriter->Attribute("nextSecond", miNextSecond);
	pcWriter->Attribute("nextPeriod", miNextPeriod);
	pcWriter->Attribute("driving", mbDriving);
	pcWriter->Attribute("readingFlags", mbReadingFlags);
	pcWriter->Attribute("writing", mbWriting);
	pcWriter->Attribute("ignoredWrites", (int64)muiIgnoredWrites);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRealTimeClock::LoadXML(CMarkupTag* pcTag)
{
	int64	iIgnoredWrites;

	if (!LoadStateBytes(pcTag, "registers", mauiRegisters, REAL_TIME_CLOCK_REGISTERS) ||
		!LoadStateXMLFields(pcTag, gasRealTimeClockTimeFields, sizeof(gasRealTimeClockTimeFields) / sizeof(SStateXMLField), &msTime) ||
		!LoadStateBool(pcTag, "timeWritten", &mbTimeWritten) || !LoadStateBool(pcTag, "protected", &mbProtected) ||
		!LoadStateInt64(pcTag, "protectEnd", 0, MAX_INT64, &miProtectEnd) || !LoadStateInt64(pcTag, "nextSecond", 0, MAX_INT64, &miNextSecond) ||
		!LoadStateInt64(pcTag, "nextPeriod", 0, MAX_INT64, &miNextPeriod) || !LoadStateBool(pcTag, "driving", &mbDriving) ||
		!LoadStateBool(pcTag, "readingFlags", &mbReadingFlags) || !LoadStateBool(pcTag, "writing", &mbWriting) ||
		!LoadStateInt64(pcTag, "ignoredWrites", 0, MAX_INT64, &iIgnoredWrites))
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
const char* CRealTimeClock::GetType(void) { return REAL_TIME_CLOCK_TYPE; }
const char* CRealTimeClock::GetStateXMLName(void) const { return "RealTimeClockState"; }
CGroupPins* CRealTimeClock::GetGroupPins(void) { return (CGroupPins*)&mpPins; }
uint8 CRealTimeClock::GetRegister(ERealTimeClockRegister eRegister) const { return mauiRegisters[eRegister]; }
size CRealTimeClock::GetIgnoredWrites(void) const { return muiIgnoredWrites; }

