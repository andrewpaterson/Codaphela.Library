#include "BaseLib/XMLWriter.h"
#include "BaseLib/Logger.h"
#include "MicroprocessorLib/GroupPins.h"
#include "MicroprocessorLib/LongTime.h"
#include "MicroprocessorLib/LTC6903.h"
#include "TestCircuitBoard.h"
#include "TestGroupBus.h"
#include "TestLib/Assert.h"


//6.5MHz: OCT 12 and DAC 707, the datasheet's own example, with both outputs running.
#define LTC6903_TEST_6_5_MHZ	((12 << 12) | (707 << 2))


//////////////////////////////////////////////////////////////////////////
//
// An LTC6903 with each of its inputs driven, SEN and OE high.
//
//////////////////////////////////////////////////////////////////////////
struct SLTC6903Test
{
	CTestBoard		cBoard;
	CLTC6903*		pcOscillator;
	SGroupTestBus	sInputs;
	CTrace*			pcClock;
	CTrace*			pcClockInverse;

	void Init(void)
	{
		SGroupPinRole	asRoles[LTCR_Count];
		size			uiRoles;
		CGroupPins*		pcPins;
		size			i;

		cBoard.Init();
		uiRoles = CLTC6903::GetRoles(asRoles);
		pcOscillator = &OTMalloc<CLTC6903>(cBoard.mpcTop, "U1", OTMalloc<CGroupPins>(1, asRoles, uiRoles, cBoard.mpcFamily));
		pcPins = pcOscillator->GetGroupPins();
		cBoard.Power(pcOscillator);
		sInputs.Init(&cBoard, "I", (1 << LTCR_SerialEnable) | (1 << LTCR_OutputEnable), LTCR_Clock);
		for (i = 0; i < LTCR_Clock; i++)
		{
			pcPins->GetPin(i, 0)->Connect(sInputs.apcTraces[i]);
		}
		pcClock = cBoard.NewTrace();
		pcPins->GetPin(LTCR_Clock, 0)->Connect(pcClock);
		pcClockInverse = cBoard.NewTrace();
		pcPins->GetPin(LTCR_ClockInverse, 0)->Connect(pcClockInverse);
		cBoard.Start();
		Run(50);
	}

	void Run(float64 fNanoseconds)
	{
		cBoard.mpcTimeline->RunToTime(NanosecondsToTime(fNanoseconds));
	}

	void Drive(ELTC6903Role eRole, bool bHigh)
	{
		cBoard.Write(sInputs.apcBits[eRole], bHigh);
		Run(25);
	}

	//The value's lowest uiBits, highest first, with SEN low for them all.
	void Send(uint32 uiValue, size uiBits)
	{
		size	i;

		Drive(LTCR_SerialEnable, false);
		for (i = 0; i < uiBits; i++)
		{
			SendBit(((uiValue >> (uiBits - 1 - i)) & 1) != 0);
		}
		Drive(LTCR_SerialEnable, true);
	}

	void SendBit(bool bHigh)
	{
		Drive(LTCR_SerialData, bHigh);
		Drive(LTCR_SerialClock, true);
		//Told again of a clock that is still high, as a rise in two steps tells it, it shifts nothing more.
		pcOscillator->InputTransition(cBoard.mpcTimeline, pcOscillator->GetGroupPins()->GetPin(LTCR_SerialClock, 0));
		Drive(LTCR_SerialClock, false);
	}

	//How often the trace goes high in the time, and whether the two outputs are ever high together, looked at each
	//nanosecond.
	size CountRises(CTrace* pcTrace, size uiNanoseconds, bool* pbBothHigh)
	{
		size	uiRises;
		size	i;
		bool	bHigh;
		bool	bWasHigh;

		uiRises = 0;
		*pbBothHigh = false;
		bWasHigh = (cBoard.Value(pcTrace) == TV_High);
		for (i = 0; i < uiNanoseconds; i++)
		{
			Run(1);
			bHigh = (cBoard.Value(pcTrace) == TV_High);
			uiRises += (bHigh && !bWasHigh) ? 1 : 0;
			bWasHigh = bHigh;
			*pbBothHigh |= (cBoard.Value(pcClock) == TV_High) && (cBoard.Value(pcClockInverse) == TV_High);
		}
		return uiRises;
	}

	void Kill(void)
	{
		cBoard.Kill();
	}
};


//////////////////////////////////////////////////////////////////////////
//
// 1.039kHz from power up, both outputs running, the one the other's
// opposite.
//
//////////////////////////////////////////////////////////////////////////
void TestLTC6903PowerUp(void)
{
	SLTC6903Test	sTest;

	sTest.Init();
	AssertString("LTC6903", sTest.pcOscillator->GetType());
	AssertDouble(1039, sTest.pcOscillator->GetFrequency(), 3);
	AssertTrue(sTest.pcOscillator->IsRunning());
	AssertInt(TV_Low, sTest.cBoard.Value(sTest.pcClock));
	AssertInt(TV_High, sTest.cBoard.Value(sTest.pcClockInverse));
	sTest.Run(481000);
	AssertInt(TV_Low, sTest.cBoard.Value(sTest.pcClock));
	sTest.Run(1000);
	AssertInt(TV_High, sTest.cBoard.Value(sTest.pcClock));
	AssertInt(TV_Low, sTest.cBoard.Value(sTest.pcClockInverse));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A frequency sent to it.  Its eight high bits alone can be, a ninth bit
// changes nothing, and nothing past the sixteenth or with SEN high does.
//
//////////////////////////////////////////////////////////////////////////
void TestLTC6903Serial(void)
{
	SLTC6903Test	sTest;
	bool			bBothHigh;

	sTest.Init();
	sTest.Send(LTC6903_TEST_6_5_MHZ, 16);
	AssertInt(LTC6903_TEST_6_5_MHZ, sTest.pcOscillator->GetRegister());
	AssertDouble(6500, sTest.pcOscillator->GetFrequency() / 1000, 0);
	AssertSize(65, sTest.CountRises(sTest.pcClock, 10000, &bBothHigh));
	AssertFalse(bBothHigh);
	AssertSize(65, sTest.CountRises(sTest.pcClockInverse, 10000, &bBothHigh));

	sTest.Send(0xD1, 8);
	AssertInt(0xD100 | (LTC6903_TEST_6_5_MHZ & 0xff), sTest.pcOscillator->GetRegister());
	sTest.Send(0x101, 9);
	AssertInt(0x8000 | (LTC6903_TEST_6_5_MHZ & 0xff), sTest.pcOscillator->GetRegister());
	sTest.Send(0x91FC0, 20);
	AssertInt(0x91FC, sTest.pcOscillator->GetRegister());
	sTest.SendBit(true);
	sTest.SendBit(true);
	AssertInt(0x91FC, sTest.pcOscillator->GetRegister());

	//A transfer given up part way is forgotten.
	sTest.Send(0x7, 3);
	sTest.Send(0xA3, 8);
	AssertInt(0xA3FC, sTest.pcOscillator->GetRegister());
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The outputs the register's last two bits and OE let run; the others are
// low.  Powered down it stops, and starts again.
//
//////////////////////////////////////////////////////////////////////////
void TestLTC6903Outputs(void)
{
	SLTC6903Test	sTest;
	bool			bBothHigh;
	size			i;

	sTest.Init();
	for (i = 0; i < 4; i++)
	{
		sTest.Send(LTC6903_TEST_6_5_MHZ | (uint32)i, 16);
		sTest.Run(20);
		AssertSize((i & 1) ? 0 : 13, sTest.CountRises(sTest.pcClock, 2000, &bBothHigh));
		AssertSize((i & 2) ? 0 : 13, sTest.CountRises(sTest.pcClockInverse, 2000, &bBothHigh));
	}
	AssertFalse(sTest.pcOscillator->IsRunning());
	AssertSize(0, sTest.pcOscillator->NumEvents());
	AssertInt(TV_Low, sTest.cBoard.Value(sTest.pcClock));
	AssertInt(TV_Low, sTest.cBoard.Value(sTest.pcClockInverse));

	sTest.Send(LTC6903_TEST_6_5_MHZ, 16);
	AssertSize(13, sTest.CountRises(sTest.pcClock, 2000, &bBothHigh));
	sTest.Drive(LTCR_OutputEnable, false);
	AssertSize(0, sTest.CountRises(sTest.pcClock, 2000, &bBothHigh));
	AssertSize(0, sTest.CountRises(sTest.pcClockInverse, 2000, &bBothHigh));
	AssertInt(TV_Low, sTest.cBoard.Value(sTest.pcClockInverse));
	sTest.Drive(LTCR_OutputEnable, true);
	AssertSize(13, sTest.CountRises(sTest.pcClock, 2000, &bBothHigh));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Its register and a transfer part way through come back as they were.
//
//////////////////////////////////////////////////////////////////////////
void TestLTC6903State(void)
{
	SLTC6903Test	sTest;
	CXMLWriter		cWriter;
	SLogConfig		sLogConfig;
	size			i;

	sTest.Init();
	sTest.Send(LTC6903_TEST_6_5_MHZ, 16);
	sTest.Drive(LTCR_SerialEnable, false);
	for (i = 0; i < 5; i++)
	{
		sTest.SendBit(true);
	}
	cWriter.Init();
	cWriter.Begin(sTest.pcOscillator->GetStateXMLName());
	sTest.pcOscillator->SaveXML(&cWriter);
	cWriter.End();
	sTest.Kill();

	sTest.Init();
	sTest.Drive(LTCR_SerialEnable, false);
	AssertTrue(LoadTestChipState(cWriter.GetText(), sTest.pcOscillator));
	cWriter.Kill();
	AssertInt(LTC6903_TEST_6_5_MHZ, sTest.pcOscillator->GetRegister());
	for (i = 0; i < 3; i++)
	{
		sTest.SendBit(false);
	}
	AssertInt(0xF800 | (LTC6903_TEST_6_5_MHZ & 0xff), sTest.pcOscillator->GetRegister());

	gcLogger.GetConfig(&sLogConfig);
	gcLogger.SetSilent();
	AssertFalse(LoadTestChipState("<LTC6903State register=\"65536\" shift=\"0\" shifted=\"0\" high=\"false\"/>", sTest.pcOscillator));
	AssertFalse(LoadTestChipState("<LTC6903State register=\"0\" shift=\"0\" shifted=\"17\" high=\"false\"/>", sTest.pcOscillator));
	AssertFalse(LoadTestChipState("<LTC6903State register=\"0\" shift=\"0\" shifted=\"0\"/>", sTest.pcOscillator));
	gcLogger.SetConfig(&sLogConfig);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLTC6903(void)
{
	BeginTests();

	TestLTC6903PowerUp();
	TestLTC6903Serial();
	TestLTC6903Outputs();
	TestLTC6903State();

	TestStatistics();
}

