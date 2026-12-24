#include "BaseLib/Logger.h"
#include "MicroprocessorLib/SynchronousDRAM.h"
#include "TestGroupChip.h"


//The commands, RAS, CAS and WE as they're driven.
enum ESDRAMTestCommand
{
	STC_Mode = 0,
	STC_Refresh,
	STC_Precharge,
	STC_Activate,
	STC_Write,
	STC_Read,
	STC_Stop,
	STC_None,
};


#define SDRAM_TEST_LATENCY_2	0x20
#define SDRAM_TEST_LATENCY_3	0x30
#define SDRAM_TEST_ALL_BANKS	0x400


//////////////////////////////////////////////////////////////////////////
//
//
// An SDRAM on a 50MHz clock the test cycles.
//
//
//////////////////////////////////////////////////////////////////////////
struct SSDRAMTest : public SGroupChipTest<CSynchronousDRAM>
{
	void Init(void)
	{
		uint32	auiValues[SDR_Count] = { 0, 1, 0, 1, 1, 1, 0, 0, 0, 0 };

		SGroupChipTest<CSynchronousDRAM>::Init(auiValues);
	}

	//Its pins changed while the clock is low, and then a cycle of it that ends just before the next does.
	void Command(ESDRAMTestCommand eCommand, uint32 uiAddress = 0, uint32 uiBank = 0, int iData = -1)
	{
		Drive(SDR_RowStrobe, (eCommand >> 2) & 1);
		Drive(SDR_ColumnStrobe, (eCommand >> 1) & 1);
		Drive(SDR_WriteEnable, eCommand & 1);
		Drive(SDR_Address, uiAddress);
		Drive(SDR_Bank, uiBank);
		if (iData == -1)
		{
			LetGo(SDR_Data);
		}
		else
		{
			Drive(SDR_Data, (uint32)iData);
		}
		Run(5);
		Drive(SDR_Clock, 1);
		Run(10);
		Drive(SDR_Clock, 0);
		Run(5);
	}

	void Wait(size uiClocks)
	{
		size	i;

		for (i = 0; i < uiClocks; i++)
		{
			Command(STC_None);
		}
	}

	//What a clock samples: the level just before it.
	int ReadClock(void)
	{
		Command(STC_None);
		return Read(SDR_Data);
	}

	void PowerUp(uint32 uiMode)
	{
		Start();
		Wait(4);
		Command(STC_Precharge, SDRAM_TEST_ALL_BANKS);
		Wait(1);
		Command(STC_Refresh);
		Wait(3);
		Command(STC_Refresh);
		Wait(3);
		Command(STC_Mode, uiMode);
		Wait(1);
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
// A burst of four written and read back with a latency of three clocks, round
// its own block of four, and the pins let go of after it.
//
//
//////////////////////////////////////////////////////////////////////////
void TestSynchronousDRAMBurst(void)
{
	SSDRAMTest	sTest;
	float64		fTime;

	sTest.Init();
	AssertString("SDRAM", sTest.pcChip->GetType());
	sTest.PowerUp(SDRAM_TEST_LATENCY_3 | 2);
	sTest.Command(STC_Activate, 0x1234, 2);
	sTest.Wait(1);
	sTest.Command(STC_Write, 0x3FE, 2, 0x11);
	sTest.Command(STC_None, 0, 0, 0x22);
	sTest.Command(STC_None, 0, 0, 0x33);
	sTest.Command(STC_None, 0, 0, 0x44);
	sTest.Command(STC_None, 0, 0, 0x55);
	sTest.Command(STC_Read, 0x3FC, 2);
	AssertInt(TV_Undriven, sTest.Level(SDR_Data));
	sTest.Wait(1);
	AssertInt(TV_Undriven, sTest.Level(SDR_Data));
	AssertInt(0x33, sTest.ReadClock());
	AssertInt(0x44, sTest.ReadClock());
	AssertInt(0x11, sTest.ReadClock());
	AssertInt(0x22, sTest.ReadClock());
	sTest.Wait(1);
	AssertInt(TV_Undriven, sTest.Level(SDR_Data));
	AssertSize(0, sTest.pcChip->GetIgnoredCommands());

	//Its latency is from the clock that the read is at to the one that samples the data.
	sTest.Command(STC_Read, 0x3FE, 2);
	sTest.Wait(1);
	sTest.Drive(SDR_Clock, 1);
	fTime = sTest.TimeTo(SDR_Data, TV_High, 20);
	AssertTrue((fTime > 4) && (fTime < 8));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// With a latency of two, a write of one byte however long its bursts are, a
// read that's stopped and one that precharges its bank.
//
//
//////////////////////////////////////////////////////////////////////////
void TestSynchronousDRAMSingle(void)
{
	SSDRAMTest	sTest;

	sTest.Init();
	sTest.PowerUp(SDRAM_TEST_LATENCY_2 | 0x200 | 3);
	sTest.Command(STC_Activate, 1, 0);
	sTest.Command(STC_Activate, 2, 1);
	sTest.Command(STC_Write, 8, 0, 0xA0);
	sTest.Command(STC_Write, 9, 0, 0xA1);
	sTest.Command(STC_Write, 8, 1, 0xB0);
	sTest.Command(STC_None, 0, 0, 0xFF);
	sTest.Command(STC_Read, 8, 0);
	sTest.Command(STC_None);
	AssertInt(0xA0, sTest.Read(SDR_Data));
	sTest.Command(STC_Stop);
	AssertInt(0xA1, sTest.Read(SDR_Data));
	sTest.Wait(1);
	AssertInt(TV_Undriven, sTest.Level(SDR_Data));

	sTest.Command(STC_Read, 8 | SDRAM_TEST_ALL_BANKS, 1);
	AssertInt(0xB0, sTest.ReadClock());
	sTest.Wait(12);
	AssertSize(0, sTest.pcChip->GetIgnoredCommands());
	sTest.Command(STC_Read, 8, 1);
	AssertSize(1, sTest.pcChip->GetIgnoredCommands());
	sTest.Command(STC_Activate, 3, 1);
	AssertSize(1, sTest.pcChip->GetIgnoredCommands());
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// DQM masks a write at its clock and a read two clocks later, and with CKE low
// the next clock does nothing.
//
//
//////////////////////////////////////////////////////////////////////////
void TestSynchronousDRAMMask(void)
{
	SSDRAMTest	sTest;
	uint8		uiValue;

	sTest.Init();
	sTest.PowerUp(SDRAM_TEST_LATENCY_2 | 2);
	sTest.Command(STC_Activate, 1, 0);
	sTest.Command(STC_Write, 0, 0, 0x10);
	sTest.Drive(SDR_DataMask, 1);
	sTest.Command(STC_None, 0, 0, 0x20);
	sTest.Drive(SDR_DataMask, 0);
	sTest.Command(STC_None, 0, 0, 0x30);
	sTest.Drive(SDR_ClockEnable, 0);
	sTest.Command(STC_None, 0, 0, 0x40);
	sTest.Drive(SDR_ClockEnable, 1);
	sTest.Command(STC_None, 0, 0, 0x50);
	sTest.Wait(1);
	AssertTrue(sTest.pcChip->GetByte(0, 1, 0, &uiValue));
	AssertInt(0x10, uiValue);
	AssertTrue(sTest.pcChip->GetByte(0, 1, 1, &uiValue));
	AssertInt(0x00, uiValue);
	AssertTrue(sTest.pcChip->GetByte(0, 1, 2, &uiValue));
	AssertInt(0x30, uiValue);
	AssertTrue(sTest.pcChip->GetByte(0, 1, 3, &uiValue));
	AssertInt(0x40, uiValue);

	sTest.Drive(SDR_DataMask, 1);
	sTest.Command(STC_Read, 0, 0);
	sTest.Drive(SDR_DataMask, 0);
	sTest.Command(STC_None);
	AssertInt(TV_Undriven, sTest.Level(SDR_Data));
	AssertInt(0x00, sTest.ReadClock());
	AssertInt(0x30, sTest.ReadClock());
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// What it isn't ready for does nothing: a read before the mode is set, a row
// activated twice, a read too soon after its row, a mode with no latency and a
// refresh with a row open.
//
//
//////////////////////////////////////////////////////////////////////////
void TestSynchronousDRAMIgnored(void)
{
	SSDRAMTest	sTest;

	sTest.Init();
	sTest.Start();
	sTest.Wait(4);
	sTest.Command(STC_Activate, 1, 0);
	sTest.Wait(1);
	sTest.Command(STC_Read, 0, 0);
	AssertSize(1, sTest.pcChip->GetIgnoredCommands());
	sTest.Wait(4);
	sTest.Command(STC_Activate, 2, 0);
	AssertSize(2, sTest.pcChip->GetIgnoredCommands());
	sTest.Command(STC_Refresh);
	AssertSize(3, sTest.pcChip->GetIgnoredCommands());
	sTest.Command(STC_Precharge, 0, 0);
	sTest.Wait(1);
	sTest.Command(STC_Mode, 0x02);
	AssertSize(4, sTest.pcChip->GetIgnoredCommands());
	sTest.Command(STC_Mode, SDRAM_TEST_LATENCY_2);
	sTest.Wait(1);
	AssertSize(4, sTest.pcChip->GetIgnoredCommands());

	sTest.Command(STC_Refresh);
	sTest.Command(STC_Activate, 1, 0);
	AssertSize(5, sTest.pcChip->GetIgnoredCommands());
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// The rows it was written, its mode and a burst part way through.
//
//
//////////////////////////////////////////////////////////////////////////
void TestSynchronousDRAMState(void)
{
	SSDRAMTest	sTest;
	CXMLWriter	cWriter;
	SLogConfig	sLogConfig;

	sTest.Init();
	sTest.PowerUp(SDRAM_TEST_LATENCY_2 | 2);
	sTest.Command(STC_Activate, 0x1FFF, 3);
	sTest.Command(STC_Write, 0, 3, 0x12);
	sTest.Command(STC_None, 0, 0, 0x34);
	sTest.Command(STC_None, 0, 0, 0x56);
	sTest.Command(STC_None, 0, 0, 0x78);
	sTest.Command(STC_Read, 0, 3);
	sTest.Save(&cWriter);
	sTest.Kill();

	sTest.Init();
	sTest.Start();
	AssertTrue(LoadTestChipState(cWriter.GetText(), sTest.pcChip));
	cWriter.Kill();
	AssertInt(0x12, sTest.ReadClock());
	AssertInt(0x34, sTest.ReadClock());
	AssertInt(0x56, sTest.ReadClock());
	AssertInt(0x78, sTest.ReadClock());

	gcLogger.GetConfig(&sLogConfig);
	gcLogger.SetSilent();
	AssertFalse(LoadTestChipState("<SDRAMState seed=\"0\"/>", sTest.pcChip));
	gcLogger.SetConfig(&sLogConfig);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSynchronousDRAM(void)
{
	BeginTests();

	TestSynchronousDRAMBurst();
	TestSynchronousDRAMSingle();
	TestSynchronousDRAMMask();
	TestSynchronousDRAMIgnored();
	TestSynchronousDRAMState();

	TestStatistics();
}

