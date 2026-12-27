#include "MicroprocessorLib/Pull.h"
#include "MicroprocessorLib/LongTime.h"
#include "MicroprocessorLib/PowerOutPort.h"
#include "MicroprocessorLib/PowerSource.h"
#include "MicroprocessorLib/Voltage.h"
#include "TestCircuitBoard.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A pull of fResistance from pcSupply to pcSignal.
//
//////////////////////////////////////////////////////////////////////////
CPull* TestPullAdd(CTestBoard* pcBoard, CTrace* pcSupply, CTrace* pcSignal, float32 fResistance)
{
	CPull*	pcPull;

	pcPull = &OTMalloc<CPull>(pcBoard->mpcTop, "R1", fResistance);
	pcPull->GetSupplyPort()->Connect(pcSupply);
	pcPull->GetSignalPort()->Connect(pcSignal);
	return pcPull;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 TestPullVoltage(CTestBoard* pcBoard, CTrace* pcTrace)
{
	return pcTrace->GetVoltage(pcBoard->mpcTimeline->GetTime());
}


//////////////////////////////////////////////////////////////////////////
//
// A line nothing drives is held at its pull's supply, and a chip reading
// it sees that as it starts; two pulls divide.
//
//////////////////////////////////////////////////////////////////////////
void TestPullHolds(void)
{
	CTestBoard	cBoard;
	CTrace*		pcLine;
	CTrace*		pcOut;
	CTrace*		pcDivided;
	CPull*		pcPull;

	cBoard.Init();
	pcLine = cBoard.NewTrace();
	pcPull = TestPullAdd(&cBoard, cBoard.mpcVCC, pcLine, 10000.0f);
	AssertString(PULL_PIN_SIGNAL, pcPull->GetSignalPort()->GetName());
	AssertFloat(10000.0f, pcPull->GetSignalPort()->GetResistance(), 1);
	pcOut = cBoard.Not(pcLine);
	pcDivided = cBoard.NewTrace();
	TestPullAdd(&cBoard, cBoard.mpcVCC, pcDivided, 10000.0f);
	TestPullAdd(&cBoard, cBoard.mpcGND, pcDivided, 10000.0f);
	cBoard.Start();
	cBoard.Run();
	AssertFloat(3.3f, TestPullVoltage(&cBoard, pcLine), 3);
	AssertFalse(pcLine->HasStrongDriver(cBoard.mpcTimeline->GetTime()));
	AssertInt(TV_Low, cBoard.Value(pcOut));
	AssertFloat(1.65f, TestPullVoltage(&cBoard, pcDivided), 3);

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Runs the board on for iNanoseconds.
//
//////////////////////////////////////////////////////////////////////////
void TestPullRunFor(CTestBoard* pcBoard, int64 iNanoseconds)
{
	pcBoard->mpcTimeline->RunToTime(NanosecondsToTime(iNanoseconds));
}


//////////////////////////////////////////////////////////////////////////
//
// An output driving a pulled-up line low wins; let go, the line curves
// back to the pull (10k into the trace's 3pF, 30ns) and its reader is
// told; driven low again it slews from the pulled level, so the reader
// sees the fall.  Driven high from the pulled 3.3V it falls to its 3.1V,
// never below VIH: no transition.
//
//////////////////////////////////////////////////////////////////////////
void TestPullStrongWins(void)
{
	CTestBoard		cBoard;
	CTrace*			pcLine;
	CTrace*			pcOut;
	CConstant*		pcDriver;
	CLogicPort*		pcOutput;

	cBoard.Init();
	pcDriver = cBoard.Input("A", 0, 1, &pcLine);
	pcOutput = pcDriver->GetConstantPins()->GetOutput(0);
	TestPullAdd(&cBoard, cBoard.mpcVCC, pcLine, 10000.0f);
	pcOut = cBoard.Not(pcLine);
	cBoard.Start();
	cBoard.Run();
	AssertTrue(TestPullVoltage(&cBoard, pcLine) < 0.3f);
	AssertTrue(pcLine->HasStrongDriver(cBoard.mpcTimeline->GetTime()));
	AssertInt(TV_High, cBoard.Value(pcOut));

	pcOutput->WriteImpedance(cBoard.mpcTimeline);
	cBoard.Run();
	TestPullRunFor(&cBoard, 200);
	AssertFloat(3.3f, TestPullVoltage(&cBoard, pcLine), 3);
	AssertInt(TV_Low, cBoard.Value(pcOut));

	pcOutput->Write(cBoard.mpcTimeline, false);
	cBoard.Run();
	AssertInt(TV_Low, cBoard.Value(pcLine));
	AssertInt(TV_High, cBoard.Value(pcOut));

	pcOutput->WriteImpedance(cBoard.mpcTimeline);
	cBoard.Run();
	TestPullRunFor(&cBoard, 200);
	pcOutput->Write(cBoard.mpcTimeline, true);
	cBoard.Run();
	AssertFloat(3.1f, TestPullVoltage(&cBoard, pcLine), 2);
	AssertInt(TV_Low, cBoard.Value(pcOut));

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An open drain output with a pull-up: let go, it pulls its line to its
// VCC, weakly, so another output driving the line low wins.
//
//////////////////////////////////////////////////////////////////////////
void TestPullOpenDrain(void)
{
	CTestBoard		cBoard;
	CTrace*			pcLine;
	CTrace*			pcOther;
	CConstant*		pcDriver;
	CConstant*		pcSecond;
	CLogicPort*		pcOutput;
	float32			fResistance;

	cBoard.Init();
	pcDriver = cBoard.Input("RST", 0, 1, &pcLine);
	pcOutput = pcDriver->GetConstantPins()->GetOutput(0);
	pcOutput->SetPullUp(5500.0f);
	AssertFloat(5500.0f, pcOutput->GetPullUp(), 1);
	pcSecond = cBoard.Input("Button", 1, 1, &pcOther);
	cBoard.Start();
	cBoard.Run();
	AssertInt(TV_Low, cBoard.Value(pcLine));

	pcOutput->WriteImpedance(cBoard.mpcTimeline);
	cBoard.Run();
	TestPullRunFor(&cBoard, 100);
	AssertFloat(3.3f, pcOutput->GetDrive(cBoard.mpcTimeline->GetTime(), &fResistance), 3);
	AssertFloat(5500.0f, fResistance, 1);
	AssertFloat(3.3f, TestPullVoltage(&cBoard, pcLine), 3);

	pcSecond->GetConstantPins()->GetOutput(0)->Disconnect(cBoard.mpcTimeline);
	AssertTrue(pcSecond->GetConstantPins()->GetOutput(0)->ConnectLive(pcLine, cBoard.mpcTimeline));
	cBoard.Write(pcSecond, false);
	cBoard.Run();
	AssertInt(TV_Low, cBoard.Value(pcLine));

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A port with a pull-down holds a trace nothing drives low, and loses to
// what drives it.
//
//////////////////////////////////////////////////////////////////////////
void TestPullDown(void)
{
	CTestBoard		cBoard;
	CTrace*			pcLine;
	CConstant*		pcDriver;
	CLogicPort*		pcOutput;
	float32			fResistance;

	cBoard.Init();
	pcDriver = cBoard.Input("RIN", 1, 1, &pcLine);
	pcOutput = pcDriver->GetConstantPins()->GetOutput(0);
	pcOutput->SetPullDown(5000.0f);
	cBoard.Start();
	cBoard.Run();
	AssertInt(TV_High, cBoard.Value(pcLine));

	pcOutput->WriteImpedance(cBoard.mpcTimeline);
	cBoard.Run();
	TestPullRunFor(&cBoard, 100);
	AssertFloat(0.0f, pcOutput->GetDrive(cBoard.mpcTimeline->GetTime(), &fResistance), 3);
	AssertFloat(5000.0f, fResistance, 1);
	AssertFloat(0.0f, TestPullVoltage(&cBoard, pcLine), 3);
	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A line pulled up to a rail that ramps 0.1V every 100ns: the line
// follows each step along a 30ns curve (10k into 3pF), so it only reaches
// 2.0V, its reader's VIH, as it curves to the next step, 2.1V, a few ns
// after 2.1us, and the reader sees it go high then.
//
//////////////////////////////////////////////////////////////////////////
void TestPullRamp(void)
{
	CTestBoard		cBoard;
	CTrace*			pcRail;
	CTrace*			pcLine;
	CTrace*			pcOut;
	CPowerSource*	pcRamp;
	int64			iStep;

	cBoard.Init();
	pcRail = cBoard.NewTrace();
	pcRamp = &OTMalloc<CPowerSource>(cBoard.mpcTop, "Ramp", 3.3f);
	pcRamp->SetRiseTime(NanosecondsToTime((int64)3300));
	pcRamp->GetPowerOutPort()->Connect(pcRail);
	pcLine = cBoard.NewTrace();
	TestPullAdd(&cBoard, pcRail, pcLine, 10000.0f);
	pcOut = cBoard.Not(pcLine);
	iStep = NanosecondsToTime((int64)100);
	cBoard.Start();

	cBoard.mpcTimeline->RunToTime(19 * iStep + NanosecondsToTime((int64)50));
	AssertInt(TV_High, cBoard.Value(pcOut));
	cBoard.mpcTimeline->RunToTime(iStep);
	AssertTrue(TestPullVoltage(&cBoard, pcLine) < 2.0f);
	AssertInt(TV_High, cBoard.Value(pcOut));
	cBoard.mpcTimeline->RunToTime(NanosecondsToTime((int64)130));
	AssertTrue(TestPullVoltage(&cBoard, pcLine) > 2.0f);
	AssertInt(TV_Low, cBoard.Value(pcOut));

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The reader's own VCC ramps as well, the line's rail iLater ns behind it,
// and once both have arrived the reader sees the line high.  About 890ns
// behind, VCC steps, and VIH with it, while the line is on its curve up to
// VIH: the time worked out before the step is too early.
//
//////////////////////////////////////////////////////////////////////////
void TestPullRampBehindVCC(int64 iLater)
{
	CTestBoard		cBoard;
	CTrace*			pcRail;
	CTrace*			pcLine;
	CTrace*			pcOut;
	CPowerSource*	pcRamp;

	cBoard.Init();
	cBoard.mpcPower->SetRiseTime(NanosecondsToTime((int64)3300));
	pcRail = cBoard.NewTrace();
	pcRamp = &OTMalloc<CPowerSource>(cBoard.mpcTop, "Ramp", 3.3f);
	pcRamp->SetRiseTime(NanosecondsToTime((int64)3300));
	pcRamp->GetPowerOutPort()->Connect(pcRail);
	pcLine = cBoard.NewTrace();
	TestPullAdd(&cBoard, pcRail, pcLine, 10000.0f);
	pcOut = cBoard.Not(pcLine);
	cBoard.Start();
	cBoard.mpcPower->Switch(cBoard.mpcTimeline, false);
	pcRamp->Switch(cBoard.mpcTimeline, false);
	cBoard.Run();

	cBoard.mpcPower->Switch(cBoard.mpcTimeline, true);
	cBoard.mpcTimeline->RunToTime(NanosecondsToTime(iLater));
	pcRamp->Switch(cBoard.mpcTimeline, true);
	cBoard.Run();
	TestPullRunFor(&cBoard, 200);
	AssertFloat(3.3f, TestPullVoltage(&cBoard, pcLine), 3);
	AssertInt(TV_Low, cBoard.Value(pcOut));

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pull whose rail steps every 10us, long enough for each step's curve to
// end, 150ns on: the rail's step to 2.0V, its reader's VIH, ends 0.7% short
// of it, and the reader is told once the line has arrived.
//
//////////////////////////////////////////////////////////////////////////
void TestPullRampToThreshold(void)
{
	CTestBoard		cBoard;
	CTrace*			pcRail;
	CTrace*			pcLine;
	CTrace*			pcOut;
	CPowerSource*	pcRamp;
	int64			iStep;

	cBoard.Init();
	pcRail = cBoard.NewTrace();
	pcRamp = &OTMalloc<CPowerSource>(cBoard.mpcTop, "Ramp", 3.3f);
	pcRamp->SetRiseTime(NanosecondsToTime((int64)330000));
	pcRamp->GetPowerOutPort()->Connect(pcRail);
	pcLine = cBoard.NewTrace();
	TestPullAdd(&cBoard, pcRail, pcLine, 10000.0f);
	pcOut = cBoard.Not(pcLine);
	iStep = NanosecondsToTime((int64)10000);
	cBoard.Start();

	cBoard.mpcTimeline->RunToTime(20 * iStep + NanosecondsToTime((int64)100));
	AssertInt(TV_High, cBoard.Value(pcOut));
	TestPullRunFor(&cBoard, 200);
	AssertFloat(2.0f, TestPullVoltage(&cBoard, pcLine), 3);
	AssertInt(TV_Low, cBoard.Value(pcOut));
	cBoard.mpcTimeline->RunToTime(20 * iStep);
	AssertInt(TV_Low, cBoard.Value(pcOut));

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The two ramps every 5ns apart over two of VCC's 100ns steps.
//
//////////////////////////////////////////////////////////////////////////
void TestPullRampsApart(void)
{
	int64	i;

	for (i = 800; i <= 1000; i += 5)
	{
		TestPullRampBehindVCC(i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A 10k pull-up on a line of 10pF, driven low (0.2V) and let go: it
// curves to 3.3V with a time constant of 100ns, at 3.3 - 3.1 / e =
// 2.160V one time constant on, and its reader sees it pass VIH, 2.0V, at
// 100 x ln(3.1 / 1.3) = 86.9ns.  Written low again 50ns into the curve,
// at 3.3 - 3.1 x e^-0.5 = 1.420V, the driver slews down from where the
// curve is after its 1.45ns hold, 3.3 - 3.1 x e^-0.5145 = 1.447V.
//
//////////////////////////////////////////////////////////////////////////
void TestPullRelease(void)
{
	CTestBoard		cBoard;
	CTrace*			pcLine;
	CTrace*			pcOut;
	CConstant*		pcDriver;
	CLogicPort*		pcOutput;
	CPortOutput*	pcCurve;
	int64			iRelease;
	int64			iCrossing;

	cBoard.Init();
	pcDriver = cBoard.Input("A", 0, 1, &pcLine);
	pcOutput = pcDriver->GetConstantPins()->GetOutput(0);
	pcLine->SetCapacitance(10e-12f);
	TestPullAdd(&cBoard, cBoard.mpcVCC, pcLine, 10000.0f);
	pcOut = cBoard.Not(pcLine);
	cBoard.Start();
	cBoard.Run();
	AssertFloat(0.2f, TestPullVoltage(&cBoard, pcLine), 3);

	pcOutput->WriteImpedance(cBoard.mpcTimeline);
	TestPullRunFor(&cBoard, 1);
	pcCurve = pcLine->GetWeakCurve();
	AssertTrue(pcCurve->IsCurve());
	iRelease = pcCurve->GetTime();
	AssertFloat(0.2f, pcCurve->GetStartVoltage(), 3);
	AssertFloat(3.3f, pcCurve->GetEndVoltage(), 3);
	AssertTrue((pcCurve->GetTimeConstant() >= NanosecondsToTime((int64)100) - 1) && (pcCurve->GetTimeConstant() <= NanosecondsToTime((int64)100) + 1));

	iCrossing = iRelease + NanosecondsToTime(86.9);
	cBoard.mpcTimeline->RunToTime(iCrossing - NanosecondsToTime(0.5) - cBoard.mpcTimeline->GetTime());
	AssertFalse(cBoard.Value(pcLine) == TV_High);
	AssertInt(TV_High, cBoard.Value(pcOut));
	cBoard.mpcTimeline->RunToTime(NanosecondsToTime((int64)1));
	AssertInt(TV_High, cBoard.Value(pcLine));
	cBoard.mpcTimeline->RunToTime(iRelease + NanosecondsToTime((int64)100) - cBoard.mpcTimeline->GetTime());
	AssertFloat(2.160f, TestPullVoltage(&cBoard, pcLine), 3);
	AssertInt(TV_Low, cBoard.Value(pcOut));
	cBoard.Kill();

	cBoard.Init();
	pcDriver = cBoard.Input("A", 0, 1, &pcLine);
	pcOutput = pcDriver->GetConstantPins()->GetOutput(0);
	pcLine->SetCapacitance(10e-12f);
	TestPullAdd(&cBoard, cBoard.mpcVCC, pcLine, 10000.0f);
	cBoard.Start();
	cBoard.Run();
	pcOutput->WriteImpedance(cBoard.mpcTimeline);
	TestPullRunFor(&cBoard, 1);
	iRelease = pcLine->GetWeakCurve()->GetTime();
	cBoard.mpcTimeline->RunToTime(iRelease + NanosecondsToTime((int64)50) - cBoard.mpcTimeline->GetTime());
	AssertFloat(1.420f, TestPullVoltage(&cBoard, pcLine), 3);
	pcOutput->Write(cBoard.mpcTimeline, false);
	TestPullRunFor(&cBoard, 2);
	AssertTrue(pcOutput->GetOutput()->IsSlew());
	AssertFloat(1.447f, pcOutput->GetOutput()->GetStartVoltage(), 3);
	AssertFalse(pcLine->GetWeakCurve()->IsSlew());
	cBoard.Run();
	AssertFloat(0.2f, TestPullVoltage(&cBoard, pcLine), 3);

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An output with a resistor in series: a chip on its trace sees it go low,
// and then high, before the curve of the last change is over.
//
//////////////////////////////////////////////////////////////////////////
void TestPullSeriesOutput(void)
{
	CTestBoard		cBoard;
	CConstant*		pcDriver;
	CLogicPort*		pcOut;
	CTrace*			pcTrace;
	CTrace*			pcNot;
	size			i;
	bool			bHigh;

	cBoard.Init();
	pcDriver = cBoard.Input("A", 0, 1, &pcTrace);
	pcOut = pcDriver->GetConstantPins()->GetOutput(0);
	pcOut->SetSeriesResistance(1000.0f);
	pcTrace->SetCapacitance(10e-12f);
	pcNot = cBoard.Not(pcTrace);
	cBoard.Start();
	cBoard.Run();
	AssertInt(TV_High, cBoard.Value(pcNot));

	for (i = 0; i < 4; i++)
	{
		bHigh = (i % 2) == 0;
		cBoard.Write(pcDriver, bHigh);
		cBoard.mpcTimeline->RunToTime(NanosecondsToTime((int64)30));
		AssertTrue(pcTrace->GetVoltage(cBoard.mpcTimeline->GetTime()) != (bHigh ? 3.1f : 0.2f));
		AssertInt(bHigh ? TV_Low : TV_High, cBoard.Value(pcNot));
	}

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A trace's voltage is kept while its driver holds it still, and is worked out
// again once the driver changes: as it's written, through a resistor put in
// series with it, and as its output is replaced, as loading a saved one does.
//
//////////////////////////////////////////////////////////////////////////
void TestPullSteadyDriver(void)
{
	CTestBoard		cBoard;
	CTrace*			pcLine;
	CConstant*		pcDriver;
	CLogicPort*		pcOutput;
	CPortOutput		cOutput;

	cBoard.Init();
	pcDriver = cBoard.Input("A", 0, 1, &pcLine);
	pcOutput = pcDriver->GetConstantPins()->GetOutput(0);
	TestPullAdd(&cBoard, cBoard.mpcVCC, pcLine, 10000.0f);
	cBoard.Start();
	cBoard.Run();
	AssertFloat(0.2f, TestPullVoltage(&cBoard, pcLine), 3);
	AssertFloat(0.2f, TestPullVoltage(&cBoard, pcLine), 3);

	pcOutput->Write(cBoard.mpcTimeline, true);
	cBoard.Run();
	AssertFloat(3.1f, TestPullVoltage(&cBoard, pcLine), 3);
	AssertTrue(pcLine->HasStrongDriver(cBoard.mpcTimeline->GetTime()));

	cOutput.InitDrive(cBoard.mpcTimeline->GetTime(), 1.0f);
	*pcOutput->GetOutput() = cOutput;
	pcOutput->OutputChanged();
	AssertFloat(1.0f, TestPullVoltage(&cBoard, pcLine), 3);

	//Now it divides with the pull.
	pcOutput->SetSeriesResistance(10000.0f);
	AssertFalse(pcLine->HasStrongDriver(cBoard.mpcTimeline->GetTime()));
	AssertFloat((3.3f + 1.0f) / 2.0f, TestPullVoltage(&cBoard, pcLine), 3);

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A trace that one output slews is at what that output is at, whichever way
// through time it's read.  Another output joining in is averaged with it, and
// once that is taken off, the trace is the first one's alone.
//
//////////////////////////////////////////////////////////////////////////
void TestPullSlewingDriver(void)
{
	CTestBoard		cBoard;
	CTrace*			pcLine;
	CTrace*			pcOther;
	CLogicPort*		pcOutput;
	CLogicPort*		pcSecond;
	int64			iTime;
	int64			iStart;
	int64			iSlew;
	float32			fHalfway;
	int				i;

	cBoard.Init();
	pcOutput = cBoard.Input("A", 0, 1, &pcLine)->GetConstantPins()->GetOutput(0);
	pcSecond = cBoard.Input("B", 0, 1, &pcOther)->GetConstantPins()->GetOutput(0);
	TestPullAdd(&cBoard, cBoard.mpcVCC, pcLine, 10000.0f);
	cBoard.Start();
	cBoard.Run();

	pcOutput->Write(cBoard.mpcTimeline, true);
	while (!pcOutput->GetOutput()->IsSlew())
	{
		AssertTrue(cBoard.mpcTimeline->RunSimultaneous());
	}
	iStart = cBoard.mpcTimeline->GetTime();
	iSlew = pcOutput->GetOutput()->GetSlewTime();
	for (i = 0; i <= 8; i++)
	{
		iTime = iStart + iSlew * i / 8;
		AssertFloat(pcOutput->GetVoltageOut(iTime), pcLine->GetVoltage(iTime), 4);
	}
	for (i = 8; i >= 0; i--)
	{
		iTime = iStart + iSlew * i / 8;
		AssertFloat(pcOutput->GetVoltageOut(iTime), pcLine->GetVoltage(iTime), 4);
	}

	iTime = iStart + iSlew / 2;
	fHalfway = pcLine->GetVoltage(iTime);
	pcSecond->Disconnect(cBoard.mpcTimeline);
	pcSecond->Connect(pcLine);
	AssertFloat((fHalfway + 0.2f) / 2.0f, pcLine->GetVoltage(iTime), 3);
	pcSecond->Disconnect(cBoard.mpcTimeline);
	AssertFloat(fHalfway, pcLine->GetVoltage(iTime), 3);

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A port that drives a trace, taken off it, no longer does, though it still
// drives: an output, a supply, and one of two outputs.
//
//////////////////////////////////////////////////////////////////////////
void TestPullDriverTakenOff(void)
{
	CTestBoard		cBoard;
	CTrace*			pcLine;
	CTrace*			pcOther;
	CTrace*			pcRail;
	CLogicPort*		pcOutput;
	CLogicPort*		pcSecond;
	CPowerSource*	pcSource;

	cBoard.Init();
	pcOutput = cBoard.Input("A", 1, 1, &pcLine)->GetConstantPins()->GetOutput(0);
	pcSecond = cBoard.Input("B", 1, 1, &pcOther)->GetConstantPins()->GetOutput(0);
	pcRail = cBoard.NewTrace();
	pcSource = &OTMalloc<CPowerSource>(cBoard.mpcTop, "5V", 5.0f);
	pcSource->GetPowerOutPort()->Connect(pcRail);
	cBoard.Start();
	cBoard.Run();
	AssertFloat(3.1f, TestPullVoltage(&cBoard, pcLine), 3);
	AssertFloat(5.0f, TestPullVoltage(&cBoard, pcRail), 3);
	AssertTrue(pcRail->HasSupply());

	pcSource->GetPowerOutPort()->Disconnect(cBoard.mpcTimeline);
	AssertFalse(pcRail->HasSupply());
	AssertSize(0, pcRail->NumDrivers());
	AssertFalse(IsVoltage(TestPullVoltage(&cBoard, pcRail)));

	pcSecond->Disconnect(cBoard.mpcTimeline);
	AssertSize(0, pcOther->NumDrivers());
	AssertFalse(IsVoltage(TestPullVoltage(&cBoard, pcOther)));
	pcSecond->Connect(pcLine);
	AssertSize(2, pcLine->NumDrivers());
	pcOutput->Disconnect(cBoard.mpcTimeline);
	AssertSize(1, pcLine->NumDrivers());
	AssertPointer(pcSecond, pcLine->GetDriver(0));
	AssertFloat(3.1f, TestPullVoltage(&cBoard, pcLine), 3);

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPull(void)
{
	BeginTests();

	TestPullHolds();
	TestPullStrongWins();
	TestPullOpenDrain();
	TestPullDown();
	TestPullRamp();
	TestPullRampsApart();
	TestPullRampToThreshold();
	TestPullRelease();
	TestPullSeriesOutput();
	TestPullSteadyDriver();
	TestPullSlewingDriver();
	TestPullDriverTakenOff();

	TestStatistics();
}
