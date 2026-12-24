#include "BaseLib/Logger.h"
#include "MicroprocessorLib/RealTimeClock.h"
#include "TestGroupChip.h"


#define REAL_TIME_CLOCK_TEST_PROTECT	100000  //Nanoseconds.


//////////////////////////////////////////////////////////////////////////
//
//
// A clock whose chip select, output and write enables are off, protected only
// for REAL_TIME_CLOCK_TEST_PROTECT.
//
//
//////////////////////////////////////////////////////////////////////////
struct SRealTimeClockTest : public SGroupChipTest<CRealTimeClock>
{
	void Init(void)
	{
		uint32	auiValues[RTR_Count] = { 0, 1, 1, 1, 0, 0, 0, 0, 0 };

		SGroupChipTest<CRealTimeClock>::Init(auiValues);
		pcPins->GetPin(RTR_Interrupt, 0)->SetPullUp(4700);
		pcPins->GetPin(RTR_Reset, 0)->SetPullUp(4700);
		pcChip->SetProtectTime(NanosecondsToTime((int64)REAL_TIME_CLOCK_TEST_PROTECT));
	}

	int ReadRegister(ERealTimeClockRegister eRegister)
	{
		int		iValue;

		Drive(RTR_Address, eRegister);
		Drive(RTR_ChipSelect, 0);
		Drive(RTR_OutputEnable, 0);
		Run(200);
		iValue = Read(RTR_Data);
		Drive(RTR_OutputEnable, 1);
		Drive(RTR_ChipSelect, 1);
		Run(100);
		return iValue;
	}

	void WriteRegister(ERealTimeClockRegister eRegister, uint8 uiValue)
	{
		Drive(RTR_Address, eRegister);
		Drive(RTR_ChipSelect, 0);
		Run(60);
		Drive(RTR_WriteEnable, 0);
		Drive(RTR_Data, uiValue);
		Run(300);
		Drive(RTR_WriteEnable, 1);
		Run(20);
		LetGo(RTR_Data);
		Drive(RTR_ChipSelect, 1);
		Run(50);
	}

	//Each in BCD, the hour of 24 or 12.
	void SetTime(uint8 uiHour, uint8 uiMinute, uint8 uiSecond, uint8 uiControl)
	{
		WriteRegister(RTG_Control, uiControl | 0x08);
		WriteRegister(RTG_Hours, uiHour);
		WriteRegister(RTG_Minutes, uiMinute);
		WriteRegister(RTG_Seconds, uiSecond);
		WriteRegister(RTG_Control, uiControl);
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
// As its power comes it holds RST low, and takes no writes, for its protect
// time.  Its time counts from midnight, 1 January 2000.
//
//
//////////////////////////////////////////////////////////////////////////
void TestRealTimeClockPowerUp(void)
{
	SRealTimeClockTest	sTest;

	sTest.Init();
	AssertString("Real Time Clock", sTest.pcChip->GetType());
	sTest.Start();
	sTest.Run(1000);
	AssertInt(TV_Low, sTest.Level(RTR_Reset));
	AssertInt(TV_High, sTest.Level(RTR_ChipEnableOut));
	AssertInt(0x00, sTest.ReadRegister(RTG_Seconds));
	AssertInt(0x07, sTest.ReadRegister(RTG_Weekday));
	AssertInt(0x20, sTest.ReadRegister(RTG_Century));
	sTest.WriteRegister(RTG_SecondsAlarm, 0x12);
	AssertSize(1, sTest.pcChip->GetIgnoredWrites());
	AssertInt(0x00, sTest.ReadRegister(RTG_SecondsAlarm));

	sTest.Run(REAL_TIME_CLOCK_TEST_PROTECT);
	AssertInt(TV_High, sTest.Level(RTR_Reset));
	AssertInt(TV_Low, sTest.Level(RTR_ChipEnableOut));
	AssertInt(TV_High, sTest.Level(RTR_Interrupt));
	sTest.WriteRegister(RTG_SecondsAlarm, 0x12);
	AssertInt(0x12, sTest.ReadRegister(RTG_SecondsAlarm));
	AssertSize(1, sTest.pcChip->GetIgnoredWrites());
	AssertTrue(sTest.Level(RTR_Data) == TV_Undriven);

	sTest.Run(3000000000.0);
	AssertInt(0x03, sTest.ReadRegister(RTG_Seconds));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// An access is the datasheet's 150ns from the address or an enable, and its
// data goes 60ns after.
//
//
//////////////////////////////////////////////////////////////////////////
void TestRealTimeClockTimes(void)
{
	SRealTimeClockTest	sTest;
	float64				fTime;

	sTest.Init();
	sTest.Start();
	sTest.Run(1000);
	sTest.Drive(RTR_Address, RTG_Day);
	sTest.Drive(RTR_ChipSelect, 0);
	sTest.Run(10);
	sTest.Drive(RTR_OutputEnable, 0);
	fTime = sTest.TimeTo(RTR_Data, TV_High, 300);
	AssertTrue((fTime > 149) && (fTime < 154));
	sTest.Run(50);
	AssertInt(0x01, sTest.Read(RTR_Data));
	sTest.Drive(RTR_OutputEnable, 1);
	fTime = sTest.TimeTo(RTR_Data, TV_Undriven, 300);
	AssertTrue((fTime >= 60) && (fTime < 65));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// A date set while its updates are inhibited, that goes on to the next century
// a second after they aren't, in 24 hours and in 12.  Those read meanwhile
// stay.
//
//
//////////////////////////////////////////////////////////////////////////
void TestRealTimeClockCount(void)
{
	SRealTimeClockTest	sTest;

	sTest.Init();
	sTest.Start();
	sTest.Run(REAL_TIME_CLOCK_TEST_PROTECT + 1000);
	sTest.WriteRegister(RTG_Control, 0x0e);
	sTest.WriteRegister(RTG_Day, 0x31);
	sTest.WriteRegister(RTG_Month, 0x12);
	sTest.WriteRegister(RTG_Year, 0x99);
	sTest.WriteRegister(RTG_Century, 0x19);
	sTest.WriteRegister(RTG_Weekday, 0x06);
	sTest.SetTime(0x23, 0x59, 0x59, 0x06);
	AssertInt(0x23, sTest.ReadRegister(RTG_Hours));
	sTest.Run(1000000000.0);
	AssertInt(0x00, sTest.ReadRegister(RTG_Seconds));
	AssertInt(0x00, sTest.ReadRegister(RTG_Minutes));
	AssertInt(0x00, sTest.ReadRegister(RTG_Hours));
	AssertInt(0x01, sTest.ReadRegister(RTG_Day));
	AssertInt(0x07, sTest.ReadRegister(RTG_Weekday));
	AssertInt(0x01, sTest.ReadRegister(RTG_Month));
	AssertInt(0x00, sTest.ReadRegister(RTG_Year));
	AssertInt(0x20, sTest.ReadRegister(RTG_Century));

	sTest.SetTime(0x11, 0x59, 0x59, 0x04);
	AssertInt(0x11, sTest.ReadRegister(RTG_Hours));
	sTest.Run(1000000000.0);
	AssertInt(0x92, sTest.ReadRegister(RTG_Hours));

	sTest.WriteRegister(RTG_Control, 0x0c);
	sTest.Run(5000000000.0);
	AssertInt(0x00, sTest.ReadRegister(RTG_Seconds));
	sTest.WriteRegister(RTG_Control, 0x04);
	sTest.Run(1000000000.0);
	AssertInt(0x06, sTest.ReadRegister(RTG_Seconds));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// The end of February, in a leap year and not.
//
//
//////////////////////////////////////////////////////////////////////////
void TestRealTimeClockDays(void)
{
	SRealTimeClockTime	sTime;

	sTime.Init();
	sTime.uiMonth = 2;
	AssertInt(29, sTime.GetDaysInMonth());
	sTime.uiYear = 26;
	AssertInt(28, sTime.GetDaysInMonth());
	sTime.uiYear = 0;
	sTime.uiCentury = 21;
	AssertInt(28, sTime.GetDaysInMonth());
	sTime.uiMonth = 4;
	AssertInt(30, sTime.GetDaysInMonth());
}


//////////////////////////////////////////////////////////////////////////
//
//
// INT goes low for an alarm and a period that are enabled, and is let go of
// when the flags are read, which clears them.
//
//
//////////////////////////////////////////////////////////////////////////
void TestRealTimeClockInterrupts(void)
{
	SRealTimeClockTest	sTest;

	sTest.Init();
	sTest.Start();
	sTest.Run(REAL_TIME_CLOCK_TEST_PROTECT + 1000);
	sTest.WriteRegister(RTG_SecondsAlarm, 0x02);
	sTest.WriteRegister(RTG_MinutesAlarm, 0xc0);
	sTest.WriteRegister(RTG_HoursAlarm, 0xc0);
	sTest.WriteRegister(RTG_DayAlarm, 0xc0);
	sTest.WriteRegister(RTG_Enables, 0x08);
	sTest.Run(1000000000.0);
	AssertInt(TV_High, sTest.Level(RTR_Interrupt));
	sTest.Run(1000000000.0);
	AssertInt(TV_Low, sTest.Level(RTR_Interrupt));
	AssertInt(0x09, sTest.ReadRegister(RTG_Flags));
	sTest.Run(100);
	AssertInt(TV_High, sTest.Level(RTR_Interrupt));
	AssertInt(0x01, sTest.ReadRegister(RTG_Flags));

	sTest.WriteRegister(RTG_Enables, 0x04);
	sTest.WriteRegister(RTG_Rates, 0x03);
	sTest.Run(110000);
	AssertInt(TV_High, sTest.Level(RTR_Interrupt));
	sTest.Run(15000);
	AssertInt(TV_Low, sTest.Level(RTR_Interrupt));
	AssertInt(0x05, sTest.ReadRegister(RTG_Flags));
	sTest.Run(100);
	AssertInt(TV_High, sTest.Level(RTR_Interrupt));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRealTimeClockState(void)
{
	SRealTimeClockTest	sTest;
	CXMLWriter			cWriter;
	SLogConfig			sLogConfig;

	sTest.Init();
	sTest.Start();
	sTest.Run(REAL_TIME_CLOCK_TEST_PROTECT + 1000);
	sTest.SetTime(0x12, 0x34, 0x56, 0x06);
	sTest.WriteRegister(RTG_MinutesAlarm, 0x78);
	sTest.Save(&cWriter);
	sTest.Kill();

	sTest.Init();
	sTest.Start();
	sTest.Run(1000);
	AssertTrue(LoadTestChipState(cWriter.GetText(), sTest.pcChip));
	cWriter.Kill();
	AssertInt(0x12, sTest.ReadRegister(RTG_Hours));
	AssertInt(0x34, sTest.ReadRegister(RTG_Minutes));
	AssertInt(0x56, sTest.ReadRegister(RTG_Seconds));
	AssertInt(0x78, sTest.ReadRegister(RTG_MinutesAlarm));

	gcLogger.GetConfig(&sLogConfig);
	gcLogger.SetSilent();
	AssertFalse(LoadTestChipState("<RealTimeClockState registers=\"00\"/>", sTest.pcChip));
	gcLogger.SetConfig(&sLogConfig);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRealTimeClock(void)
{
	BeginTests();

	TestRealTimeClockPowerUp();
	TestRealTimeClockTimes();
	TestRealTimeClockCount();
	TestRealTimeClockDays();
	TestRealTimeClockInterrupts();
	TestRealTimeClockState();

	TestStatistics();
}

