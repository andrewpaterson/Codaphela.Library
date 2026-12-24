#include "MicroprocessorLib/BusBuffer.h"
#include "MicroprocessorLib/BusSwitch.h"
#include "MicroprocessorLib/GroupPins.h"
#include "MicroprocessorLib/LongTime.h"
#include "MicroprocessorLib/PowerSource.h"
#include "MicroprocessorLib/Pull.h"
#include "MicroprocessorLib/Register.h"
#include "MicroprocessorLib/SignalWatch.h"
#include "MicroprocessorLib/Voltage.h"
#include "MicroprocessorLib/W65C816Chip.h"
#include "TestCircuitBoard.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A board, watched, whose chips' inputs are let go of and driven at will.
//
//////////////////////////////////////////////////////////////////////////
struct SWatchTest
{
	CTestBoard		cBoard;
	CSignalWatch	cWatch;

	void Init(void)
	{
		cBoard.Init();
		cWatch.Init();
	}

	void Kill(void)
	{
		cWatch.Kill();
		cBoard.Kill();
	}

	//An output on the trace, driving bValue.
	CLogicPort* Output(CTrace* pcTrace, bool bValue)
	{
		CConstant*	pcConstant;

		pcConstant = &OTMalloc<CConstant>(cBoard.mpcTop, "", OTMalloc<CConstantPins>(cBoard.mpcFamily, (size)1), bValue ? 1 : 0);
		cBoard.Power(pcConstant);
		pcConstant->GetConstantPins()->GetOutput(0)->Connect(pcTrace);
		return pcConstant->GetConstantPins()->GetOutput(0);
	}

	CRegister* Register(bool bTransparent, CTrace* pcData, CTrace* pcClock, CTrace* pcEnable)
	{
		SGroupPinRole	asRoles[4];
		size			uiRoles;
		CRegister*		pcRegister;

		uiRoles = CRegister::GetRoles(asRoles, 1, bTransparent, false);
		pcRegister = &OTMalloc<CRegister>(cBoard.mpcTop, "U1", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, cBoard.mpcFamily), bTransparent, false);
		cBoard.Power(pcRegister);
		pcRegister->GetGroupPins()->GetPin(RR_Data, 0)->Connect(pcData);
		pcRegister->GetGroupPins()->GetPin(RR_Clock, 0)->Connect(pcClock);
		pcRegister->GetGroupPins()->GetPin(RR_OutputEnable, 0)->Connect(pcEnable);
		return pcRegister;
	}

	void Start(void)
	{
		cBoard.Start();
		cBoard.Run();
		cWatch.Start(cBoard.mpSimulation->GetCircuit(), cBoard.mpcTimeline);
	}

	void Run(float64 fNanoseconds)
	{
		cBoard.mpcTimeline->RunToTime(NanosecondsToTime(fNanoseconds));
	}

	void Write(CLogicPort* pcPort, bool bValue) { pcPort->WriteBool(cBoard.mpcTimeline, bValue); }
	void LetGo(CLogicPort* pcPort) { pcPort->WriteImpedance(cBoard.mpcTimeline); }
	float64 Longest(size uiFight) { return TimeToNanoseconds(cWatch.GetFight(uiFight)->iLongest); }
};


//////////////////////////////////////////////////////////////////////////
//
// Two outputs that drive a trace to different levels fight, for as long as
// they do, however many times; two that agree don't, nor does one with a
// pull.  The longest is kept.
//
//////////////////////////////////////////////////////////////////////////
void TestSignalWatchFight(void)
{
	SWatchTest		sTest;
	CTrace*			pcTrace;
	CLogicPort*		pcOut1;
	CLogicPort*		pcOut2;
	CPull*			pcPull;

	sTest.Init();
	pcTrace = sTest.cBoard.NewTrace();
	pcOut1 = sTest.Output(pcTrace, true);
	pcOut2 = sTest.Output(pcTrace, true);
	pcPull = &OTMalloc<CPull>(sTest.cBoard.mpcTop, "R1", 1000.0f);
	pcPull->GetSupplyPort()->Connect(sTest.cBoard.mpcVCC);
	pcPull->GetSignalPort()->Connect(pcTrace);
	sTest.Start();
	AssertSize(0, sTest.cWatch.NumFights());

	sTest.Write(pcOut1, false);
	sTest.Run(20);
	sTest.LetGo(pcOut2);
	sTest.Run(20);
	AssertSize(1, sTest.cWatch.NumFights());
	AssertPointer(pcOut1, sTest.cWatch.GetFight(0)->pcPort);
	AssertPointer(pcOut2, sTest.cWatch.GetFight(0)->pcOther);
	AssertTrue((sTest.Longest(0) > 15) && (sTest.Longest(0) < 21));

	//Shorter, so the longest is still the first.
	sTest.Write(pcOut2, true);
	sTest.Run(5);
	sTest.LetGo(pcOut2);
	sTest.Run(20);
	AssertSize(1, sTest.cWatch.NumFights());
	AssertTrue(sTest.Longest(0) > 15);

	//One that isn't over is as long as the watch was there.
	sTest.Write(pcOut2, true);
	sTest.Run(60);
	sTest.cWatch.Stop();
	AssertTrue((sTest.Longest(0) > 50) && (sTest.Longest(0) < 61));
	AssertLong(0, sTest.cWatch.GetFight(0)->iLongestAssumed);
	sTest.Run(60);
	AssertTrue(sTest.Longest(0) < 61);

	//One there once the circuit has settled is there for good.
	sTest.cWatch.Settled();
	AssertTrue(sTest.Longest(0) < 61);
	sTest.cWatch.Start(sTest.cBoard.mpSimulation->GetCircuit(), sTest.cBoard.mpcTimeline);
	sTest.cWatch.Settled();
	AssertLong(SIGNAL_LASTING, sTest.cWatch.GetFight(0)->iLongest);
	sTest.Write(pcOut2, false);
	sTest.Run(20);
	sTest.cWatch.Stop();
	AssertSize(1, sTest.cWatch.NumFights());
	AssertLong(SIGNAL_LASTING, sTest.cWatch.GetFight(0)->iLongest);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A fight that ends as a port lets go whose time to is assumed is kept
// apart from the others.
//
//////////////////////////////////////////////////////////////////////////
void TestSignalWatchAssumed(void)
{
	SWatchTest		sTest;
	CTrace*			pcTrace;
	CLogicPort*		pcOut1;
	CLogicPort*		pcOut2;

	sTest.Init();
	pcTrace = sTest.cBoard.NewTrace();
	pcOut1 = sTest.Output(pcTrace, true);
	pcOut2 = sTest.Output(pcTrace, false);
	pcOut1->SetLetGoAssumed(true);
	sTest.Start();
	AssertSize(1, sTest.cWatch.NumFights());
	sTest.Run(30);
	sTest.LetGo(pcOut1);
	sTest.Run(10);
	AssertLong(0, sTest.cWatch.GetFight(0)->iLongest);
	AssertDouble(30.0, TimeToNanoseconds(sTest.cWatch.GetFight(0)->iLongestAssumed), 1);

	sTest.Write(pcOut1, true);
	sTest.Run(20);
	sTest.LetGo(pcOut2);
	sTest.Run(10);
	AssertTrue(sTest.cWatch.GetFight(0)->iLongest > 0);
	AssertDouble(30.0, TimeToNanoseconds(sTest.cWatch.GetFight(0)->iLongestAssumed), 1);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An output that drives a supply's trace to another level fights the
// supply.  What drives the circuit from outside is left out.
//
//////////////////////////////////////////////////////////////////////////
void TestSignalWatchSupply(void)
{
	SWatchTest		sTest;
	CLogicPort*		pcOut;
	CTrace*			pcTrace;
	CLogicPort*		pcOutside;

	sTest.Init();
	pcOut = sTest.Output(sTest.cBoard.mpcGND, false);
	pcTrace = sTest.cBoard.NewTrace();
	sTest.Output(pcTrace, true);
	pcOutside = sTest.Output(pcTrace, false);
	sTest.cWatch.LeaveOut(pcOutside->GetPins()->GetIntegratedCircuit());
	sTest.Start();
	AssertSize(0, sTest.cWatch.NumFights());

	sTest.Write(pcOut, true);
	sTest.Run(10);
	sTest.Write(pcOutside, true);
	sTest.Write(pcOutside, false);
	sTest.Run(10);
	sTest.cWatch.Stop();
	AssertSize(1, sTest.cWatch.NumFights());
	AssertPointer(pcOut, sTest.cWatch.GetFight(0)->pcPort);
	AssertFalse(sTest.cWatch.GetFight(0)->pcOther->IsLogicPort());
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two outputs on either side of a switch fight while it's on.
//
//////////////////////////////////////////////////////////////////////////
void TestSignalWatchSwitch(void)
{
	SWatchTest		sTest;
	SGroupPinRole	asRoles[4];
	size			uiRoles;
	CBusSwitch*		pcSwitch;
	CTrace*			pcA;
	CTrace*			pcB;
	CTrace*			pcEnable;
	CLogicPort*		pcOutA;
	CLogicPort*		pcOutB;
	CLogicPort*		pcOE;

	sTest.Init();
	pcA = sTest.cBoard.NewTrace();
	pcB = sTest.cBoard.NewTrace();
	pcEnable = sTest.cBoard.NewTrace();
	pcOutA = sTest.Output(pcA, true);
	pcOutB = sTest.Output(pcB, false);
	pcOE = sTest.Output(pcEnable, true);
	uiRoles = CBusSwitch::GetRoles(asRoles, 1, 0, true);
	pcSwitch = &OTMalloc<CBusSwitch>(sTest.cBoard.mpcTop, "U1", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, sTest.cBoard.mcStore.Get("PI3B")), false, false, false);
	sTest.cBoard.Power(pcSwitch);
	pcSwitch->GetGroupPins()->GetPin(BSR_A, 0)->Connect(pcA);
	pcSwitch->GetGroupPins()->GetPin(BSR_B, 0)->Connect(pcB);
	pcSwitch->GetGroupPins()->GetPin(BSR_Enable, 0)->Connect(pcEnable);
	sTest.Start();
	AssertSize(0, sTest.cWatch.NumFights());

	sTest.Write(pcOE, false);
	sTest.Run(30);
	AssertSize(1, sTest.cWatch.NumFights());
	AssertTrue(sTest.cWatch.GetFight(0)->iStarted > 0);
	sTest.Write(pcOE, true);
	sTest.Run(30);
	AssertTrue(sTest.cWatch.GetFight(0)->iStarted < 0);
	AssertTrue((sTest.Longest(0) > 20) && (sTest.Longest(0) < 40));
	AssertTrue(((sTest.cWatch.GetFight(0)->pcPort == pcOutA) && (sTest.cWatch.GetFight(0)->pcOther == pcOutB)) || ((sTest.cWatch.GetFight(0)->pcPort == pcOutB) && (sTest.cWatch.GetFight(0)->pcOther == pcOutA)));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An enable that nothing drives for longer than its trace holds its level
// floats; one let go for a moment doesn't, nor one pulled, on a trace that
// goes out of the circuit, or with no output on it at all.
//
//////////////////////////////////////////////////////////////////////////
void TestSignalWatchControls(void)
{
	SWatchTest		sTest;
	CTrace*			pcData;
	CTrace*			pcClock;
	CTrace*			pcEnable;
	CTrace*			pcOutside;
	CTrace*			pcNothing;
	CLogicPort*		pcEnableOut;
	CLogicPort*		pcOutsideOut;
	CRegister*		pcRegister;

	sTest.Init();
	pcData = sTest.cBoard.Input("D", true);
	pcClock = sTest.cBoard.Input("CP", false);
	pcEnable = sTest.cBoard.NewTrace();
	pcOutside = sTest.cBoard.NewTrace();
	pcNothing = sTest.cBoard.NewTrace();
	pcEnableOut = sTest.Output(pcEnable, false);
	pcOutsideOut = sTest.Output(pcOutside, false);
	pcRegister = sTest.Register(false, pcData, pcClock, pcEnable);
	sTest.Register(false, pcData, pcOutside, pcNothing);
	sTest.cWatch.LeaveOut(pcOutside);
	sTest.Start();

	sTest.LetGo(pcOutsideOut);
	sTest.LetGo(pcEnableOut);
	sTest.Run(5);
	sTest.Write(pcEnableOut, false);
	sTest.Run(50);
	AssertSize(0, sTest.cWatch.NumFloats());

	sTest.LetGo(pcEnableOut);
	sTest.Run(50);
	sTest.Write(pcEnableOut, false);
	sTest.Run(20);
	AssertSize(1, sTest.cWatch.NumFloats());
	AssertPointer(pcRegister->GetGroupPins()->GetPin(RR_OutputEnable, 0), sTest.cWatch.GetFloat(0)->pcPort);
	AssertNull(sTest.cWatch.GetFloat(0)->pcClock);
	AssertTrue((sTest.cWatch.GetFloat(0)->iLongest > NanosecondsToTime(45.0)) && (sTest.cWatch.GetFloat(0)->iLongest < NanosecondsToTime(55.0)));

	sTest.LetGo(pcEnableOut);
	sTest.Run(100);
	sTest.cWatch.Stop();
	AssertSize(1, sTest.cWatch.NumFloats());
	AssertTrue(sTest.cWatch.GetFloat(0)->iLongest > NanosecondsToTime(90.0));
	sTest.cWatch.Start(sTest.cBoard.mpSimulation->GetCircuit(), sTest.cBoard.mpcTimeline);
	sTest.cWatch.Settled();
	AssertSize(1, sTest.cWatch.NumFloats());
	AssertLong(SIGNAL_LASTING, sTest.cWatch.GetFloat(0)->iLongest);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Data that nothing drives as a register's clock rises, or a latch's enable
// falls, floats; before or after doesn't matter, nor does data let go as
// the clock changes.
//
//////////////////////////////////////////////////////////////////////////
void TestSignalWatchTaken(void)
{
	SWatchTest		sTest;
	CTrace*			pcData;
	CTrace*			pcClock;
	CTrace*			pcEnable;
	CLogicPort*		pcDataOut;
	CLogicPort*		pcClockOut;
	CRegister*		pcRegister;
	size			i;

	for (i = 0; i < 2; i++)
	{
		sTest.Init();
		pcData = sTest.cBoard.NewTrace();
		pcClock = sTest.cBoard.NewTrace();
		pcEnable = sTest.cBoard.Input("OE", false);
		pcDataOut = sTest.Output(pcData, true);
		pcClockOut = sTest.Output(pcClock, i == 1);
		pcRegister = sTest.Register(i == 1, pcData, pcClock, pcEnable);
		sTest.Start();

		//The other way, with nothing on the data.
		sTest.Write(pcClockOut, i == 0);
		sTest.Run(20);
		sTest.LetGo(pcDataOut);
		sTest.Run(50);
		sTest.Write(pcClockOut, i == 1);
		sTest.Run(50);
		AssertSize(0, sTest.cWatch.NumFloats());

		//Let go only as the clock changes.
		sTest.Write(pcDataOut, true);
		sTest.Run(20);
		sTest.Write(pcClockOut, i == 0);
		sTest.LetGo(pcDataOut);
		sTest.Run(50);
		AssertSize(0, sTest.cWatch.NumFloats());

		sTest.Write(pcClockOut, i == 1);
		sTest.Run(50);
		sTest.Write(pcClockOut, i == 0);
		sTest.Run(50);
		AssertSize(1, sTest.cWatch.NumFloats());
		AssertPointer(pcRegister->GetGroupPins()->GetPin(RR_Data, 0), sTest.cWatch.GetFloat(0)->pcPort);
		AssertPointer(pcRegister->GetGroupPins()->GetPin(RR_Clock, 0), sTest.cWatch.GetFloat(0)->pcClock);
		sTest.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An output that drives to what isn't known, as nothing drives its chip's
// input, hasn't let go, nor may one have whose enable isn't known.
//
//////////////////////////////////////////////////////////////////////////
void TestSignalWatchUnknown(void)
{
	SWatchTest		sTest;
	SGroupPinRole	asRoles[4];
	size			uiRoles;
	CBusBuffer*		pcBuffer;
	CTrace*			pcIn;
	CTrace*			pcOE;
	CTrace*			pcEnable;
	CLogicPort*		pcInOut;
	CLogicPort*		pcOEOut;

	sTest.Init();
	pcIn = sTest.cBoard.NewTrace();
	pcOE = sTest.cBoard.NewTrace();
	pcEnable = sTest.cBoard.NewTrace();
	pcInOut = sTest.Output(pcIn, false);
	pcOEOut = sTest.Output(pcOE, false);
	uiRoles = CBusBuffer::GetRoles(asRoles, 1, 1);
	pcBuffer = &OTMalloc<CBusBuffer>(sTest.cBoard.mpcTop, "U2", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, sTest.cBoard.mpcFamily), false);
	sTest.cBoard.Power(pcBuffer);
	pcBuffer->GetGroupPins()->GetPin((size)0, 0)->Connect(pcIn);
	pcBuffer->GetGroupPins()->GetPin(1, 0)->Connect(pcEnable);
	pcBuffer->GetGroupPins()->GetPin(2, 0)->Connect(pcOE);
	sTest.Register(false, sTest.cBoard.Input("D", true), sTest.cBoard.Input("CP", false), pcEnable);
	sTest.cWatch.LeaveOut(pcOE);
	sTest.Start();

	sTest.LetGo(pcInOut);
	sTest.Run(50);
	AssertInt(PW_Unknown, pcBuffer->GetGroupPins()->GetPin(1, 0)->GetWritten());
	sTest.LetGo(pcOEOut);
	sTest.Run(50);
	sTest.cWatch.Stop();
	AssertSize(0, sTest.cWatch.NumFloats());

	sTest.Write(pcOEOut, true);
	sTest.cWatch.Start(sTest.cBoard.mpSimulation->GetCircuit(), sTest.cBoard.mpcTimeline);
	sTest.Write(pcInOut, true);
	sTest.Run(20);
	sTest.Write(pcOEOut, false);
	sTest.Run(20);
	sTest.Write(pcOEOut, true);
	sTest.Run(50);
	sTest.cWatch.Stop();
	AssertInt(PW_Impedance, pcBuffer->GetGroupPins()->GetPin(1, 0)->GetWritten());
	AssertSize(1, sTest.cWatch.NumFloats());
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An output through a resistor drives its trace alone, after the time the
// resistor takes to charge it, but loses to one that isn't.  They still
// fight.
//
//////////////////////////////////////////////////////////////////////////
void TestSignalWatchSeriesResistor(void)
{
	SWatchTest		sTest;
	CTrace*			pcTrace;
	CLogicPort*		pcStrong;
	CLogicPort*		pcWeak;
	CLogicPort*		pcRead;
	float32			fResistance;

	sTest.Init();
	pcTrace = sTest.cBoard.NewTrace();
	pcStrong = sTest.Output(pcTrace, false);
	pcWeak = sTest.Output(pcTrace, false);
	pcWeak->SetSeriesResistance(1000.0f);
	pcRead = sTest.Register(false, pcTrace, sTest.cBoard.Input("CP", false), sTest.cBoard.Input("OE", false))->GetGroupPins()->GetPin(RR_Data, 0);
	sTest.Start();
	AssertSize(0, sTest.cWatch.NumFights());

	sTest.Write(pcWeak, true);
	sTest.Run(30);
	AssertTrue(pcRead->Read(sTest.cBoard.mpcTimeline).IsLow());
	AssertSize(1, sTest.cWatch.NumFights());
	AssertTrue(IsVoltage(pcWeak->GetDrive(sTest.cBoard.mpcTimeline->GetTime(), &fResistance)));
	AssertFloat(1000.0f, fResistance, 1);

	//Alone, 3pF through 1000 ohms.
	sTest.LetGo(pcStrong);
	sTest.Run(0.5);
	AssertTrue(pcRead->Read(sTest.cBoard.mpcTimeline).IsLow());
	sTest.Run(30);
	AssertTrue(pcRead->Read(sTest.cBoard.mpcTimeline).IsHigh());
	AssertTrue((sTest.Longest(0) > 20) && (sTest.Longest(0) < 31));
	sTest.Write(pcWeak, false);
	sTest.Run(30);
	AssertTrue(pcRead->Read(sTest.cBoard.mpcTimeline).IsLow());

	//From nothing driving it.
	sTest.LetGo(pcWeak);
	sTest.Run(30);
	AssertFalse(IsVoltage(pcTrace->GetVoltage(sTest.cBoard.mpcTimeline->GetTime())));
	sTest.Write(pcWeak, true);
	sTest.Run(30);
	AssertTrue(pcRead->Read(sTest.cBoard.mpcTimeline).IsHigh());
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The processor takes its data as PHI2 falls, once for each kind of address
// the cycle may have.
//
//////////////////////////////////////////////////////////////////////////
void TestSignalWatchProcessor(void)
{
	SWatchTest			sTest;
	CChipInputs			cInputs;
	CW65C816Chip*		pcChip;
	CLogicPort*			pcPort;
	size				i;

	sTest.Init();
	pcChip = &OTMalloc<CW65C816Chip>(sTest.cBoard.mpcTop, "MPU", OTMalloc<CW65C816ChipPins>(sTest.cBoard.mpcFamily));
	cInputs.Init();
	pcChip->GetChipInputs(&cInputs);
	AssertSize(7, cInputs.NumControls());
	AssertSize(16, cInputs.NumTaken());
	for (i = 0; i < cInputs.NumTaken(); i++)
	{
		pcPort = cInputs.GetTaken(i)->pcPort;
		AssertPointer(pcChip->GetChipPins()->GetData()->GetPort(i % 8), pcPort);
		AssertPointer(pcChip->GetChipPins()->GetPHI2(), cInputs.GetTaken(i)->sTake.pcClock);
		AssertFalse(cInputs.GetTaken(i)->sTake.bRising);
		AssertFalse(pcPort->IsLetGoAssumed());
	}
	cInputs.Kill();
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSignalWatch(void)
{
	BeginTests();

	TestSignalWatchFight();
	TestSignalWatchAssumed();
	TestSignalWatchSupply();
	TestSignalWatchSwitch();
	TestSignalWatchControls();
	TestSignalWatchTaken();
	TestSignalWatchUnknown();
	TestSignalWatchSeriesResistor();
	TestSignalWatchProcessor();

	TestStatistics();
}

