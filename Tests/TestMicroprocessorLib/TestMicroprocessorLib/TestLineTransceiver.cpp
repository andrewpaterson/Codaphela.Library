#include "MicroprocessorLib/LineTransceiver.h"
#include "TestGroupChip.h"


typedef SGroupChipTest<CLineTransceiver>	SLineTransceiverTest;


//////////////////////////////////////////////////////////////////////////
//
//
// A driver's line is at the RS-232 levels, the other way up, and a receiver
// takes them back to its own supply's.  One of its lines with nothing on it is
// low, so its output is high.
//
//
//////////////////////////////////////////////////////////////////////////
void TestLineTransceiverLevels(void)
{
	SLineTransceiverTest	sTest;
	uint32					auiValues[LTR_Count] = { 1, 0, 0, 0 };
	int64					iTime;

	sTest.Init(auiValues, 2);
	AssertString("RS-232 Transceiver", sTest.pcChip->GetType());
	sTest.Start();
	sTest.LetGo(LTR_ReceiverIn, 1);
	sTest.Run(5000);
	iTime = sTest.cBoard.mpcTimeline->GetTime();
	AssertTrue(sTest.Trace(LTR_DriverOut)->GetVoltage(iTime) < -5.0f);
	AssertInt(TV_High, sTest.Level(LTR_ReceiverOut, 0, 0));
	AssertInt(TV_High, sTest.Level(LTR_ReceiverOut, 0, 1));

	sTest.Drive(LTR_DriverIn, 0);
	sTest.Drive(LTR_ReceiverIn, 1);
	sTest.Run(5000);
	iTime = sTest.cBoard.mpcTimeline->GetTime();
	AssertTrue(sTest.Trace(LTR_DriverOut)->GetVoltage(iTime) > 5.0f);
	AssertTrue(sTest.Trace(LTR_DriverOut, 0, 1)->GetVoltage(iTime) < -5.0f);
	AssertInt(TV_Low, sTest.Level(LTR_ReceiverOut, 0, 0));
	AssertInt(TV_High, sTest.Level(LTR_ReceiverOut, 0, 1));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// Two of them joined line to line, as two computers are: what one sends the
// other receives.
//
//
//////////////////////////////////////////////////////////////////////////
void TestLineTransceiverLine(void)
{
	SLineTransceiverTest	sTest;
	uint32					auiValues[LTR_Count] = { 1, 0, 0, 0 };
	size					i;

	sTest.Init(auiValues, 2);
	sTest.pcPins->GetPin(LTR_ReceiverIn, 1)->Disconnect(sTest.cBoard.mpcTimeline);
	sTest.pcPins->GetPin(LTR_ReceiverIn, 1)->Connect(sTest.Trace(LTR_DriverOut));
	sTest.Start();
	for (i = 0; i < 4; i++)
	{
		sTest.Drive(LTR_DriverIn, (uint32)(i & 1));
		sTest.Run(5000);
		AssertInt((int)(i & 1), sTest.Read(LTR_ReceiverOut, 1));
	}
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLineTransceiver(void)
{
	BeginTests();

	TestLineTransceiverLevels();
	TestLineTransceiverLine();

	TestStatistics();
}

