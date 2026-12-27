#include "MicroprocessorLib/PowerOutPort.h"
#include "MicroprocessorLib/GroupPins.h"
#include "MicroprocessorLib/Register.h"
#include "MicroprocessorLib/ResetSupervisor.h"
#include "MicroprocessorLib/LongTime.h"
#include "MicroprocessorLib/PowerInPort.h"
#include "MicroprocessorLib/PowerPinNames.h"
#include "TestCircuitBoard.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// An inverter of a low input, its GND wired but not its VCC, with its
// output on a new trace.
//
//////////////////////////////////////////////////////////////////////////
CInverter* TestPowerUnpoweredInverter(CTestBoard* pcBoard, CTrace** ppcOut)
{
	CInverter*	pcInverter;

	pcInverter = &OTMalloc<CInverter>(pcBoard->mpcTop, "U1", OTMalloc<CBufferPins>(1, pcBoard->mpcFamily));
	pcInverter->GetPins()->GetVoltageGround()->Connect(pcBoard->mpcGND);
	pcInverter->GetBufferPins()->GetInput(0)->Connect(pcBoard->Input("A", false));
	*ppcOut = pcBoard->NewTrace();
	pcInverter->GetBufferPins()->GetOutput(0)->Connect(*ppcOut);
	return pcInverter;
}


//////////////////////////////////////////////////////////////////////////
//
// A chip starts when its VCC is wired while the simulation runs, reading
// the input that is already low, and stops driving when it is cut.
//
//////////////////////////////////////////////////////////////////////////
void TestPowerWiredWhileRunning(void)
{
	CTestBoard		cBoard;
	CInverter*		pcInverter;
	CTrace*			pcOut;
	CPowerInPort*	pcVCC;

	cBoard.Init();
	pcInverter = TestPowerUnpoweredInverter(&cBoard, &pcOut);
	pcVCC = pcInverter->GetPins()->GetVoltageCommon();
	cBoard.Start();
	cBoard.Run();
	AssertFalse(pcInverter->IsPowered(cBoard.mpcTimeline->GetTime()));
	AssertInt(TV_Undriven, cBoard.Value(pcOut));

	AssertTrue(pcVCC->ConnectLive(cBoard.mpcVCC, cBoard.mpcTimeline));
	cBoard.Run();
	AssertTrue(pcInverter->IsPowered(cBoard.mpcTimeline->GetTime()));
	AssertInt(TV_High, cBoard.Value(pcOut));

	pcVCC->Disconnect(cBoard.mpcTimeline);
	cBoard.Run();
	AssertInt(TV_Undriven, cBoard.Value(pcOut));

	AssertTrue(pcVCC->ConnectLive(cBoard.mpcVCC, cBoard.mpcTimeline));
	cBoard.Run();
	AssertInt(TV_High, cBoard.Value(pcOut));

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// LVC works from 1.8V: on a 1.5V supply the inverter has no power and
// drives nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestPowerBelowWorkingVoltage(void)
{
	CTestBoard		cBoard;
	CInverter*		pcInverter;
	CTrace*			pcOut;
	CTrace*			pcLowRail;
	CPowerSource*	pcLowSupply;

	cBoard.Init();
	pcInverter = TestPowerUnpoweredInverter(&cBoard, &pcOut);
	pcLowRail = cBoard.NewTrace();
	pcLowSupply = &OTMalloc<CPowerSource>(cBoard.mpcTop, "Low", 1.5f);
	pcLowSupply->GetPowerOutPort()->Connect(pcLowRail);
	pcInverter->GetPins()->GetVoltageCommon()->Connect(pcLowRail);
	cBoard.Start();
	cBoard.Run();
	AssertFalse(pcInverter->IsPowered(cBoard.mpcTimeline->GetTime()));
	AssertInt(TV_Undriven, cBoard.Value(pcOut));

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The trace's voltage now.
//
//////////////////////////////////////////////////////////////////////////
float32 TestPowerVoltage(CTestBoard* pcBoard, CTrace* pcTrace)
{
	return pcTrace->GetVoltage(pcBoard->mpcTimeline->GetTime());
}


//////////////////////////////////////////////////////////////////////////
//
// VCC rises 0.1V every 100ns.  The constant and the inverter come alive
// at LVC's lowest VCC, 1.8V, the inverter's output high at 1.8V's VOH,
// and the output rises with the rail to 3.3V's.
//
//////////////////////////////////////////////////////////////////////////
void TestPowerRamp(void)
{
	CTestBoard		cBoard;
	CTrace*			pcOut;
	int64			iStep;
	CPowerOutPort*	pcPort;

	cBoard.Init();
	pcPort = cBoard.mpcPower->GetPowerOutPort();
	cBoard.mpcPower->SetRiseTime(NanosecondsToTime((int64)3300));
	iStep = NanosecondsToTime((int64)100);
	AssertLong(iStep, pcPort->CalculateStepTime());
	pcOut = cBoard.Not(cBoard.Input("A", false));
	cBoard.Start();
	AssertFloat(0.0f, TestPowerVoltage(&cBoard, cBoard.mpcVCC), 3);
	AssertTrue(pcPort->IsOn());

	cBoard.mpcTimeline->RunToTime(17 * iStep + NanosecondsToTime((int64)50));
	AssertFloat(1.7f, TestPowerVoltage(&cBoard, cBoard.mpcVCC), 3);
	AssertInt(TV_Undriven, cBoard.Value(pcOut));

	cBoard.mpcTimeline->RunToTime(iStep);
	AssertFloat(1.8f, TestPowerVoltage(&cBoard, cBoard.mpcVCC), 3);
	AssertFloat(1.6f, TestPowerVoltage(&cBoard, pcOut), 2);

	cBoard.mpcTimeline->RunToTime(15 * iStep);
	AssertFloat(3.3f, TestPowerVoltage(&cBoard, cBoard.mpcVCC), 3);
	AssertFloat(3.1f, TestPowerVoltage(&cBoard, pcOut), 2);
	AssertInt(TV_High, cBoard.Value(pcOut));

	cBoard.Run();
	AssertFloat(3.3f, TestPowerVoltage(&cBoard, cBoard.mpcVCC), 3);
	AssertFloat(3.1f, TestPowerVoltage(&cBoard, pcOut), 2);

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Switched off, VCC falls 0.1V every 100ns and the inverter stops
// driving once it is below 1.8V.  Switched on again it rises from where
// it is.
//
//////////////////////////////////////////////////////////////////////////
void TestPowerSwitchedOff(void)
{
	CTestBoard	cBoard;
	CTrace*		pcOut;
	int64		iStep;

	cBoard.Init();
	cBoard.mpcPower->SetRiseTime(NanosecondsToTime((int64)3300));
	iStep = NanosecondsToTime((int64)100);
	pcOut = cBoard.Not(cBoard.Input("A", false));
	cBoard.Start();
	cBoard.Run();
	AssertInt(TV_High, cBoard.Value(pcOut));

	cBoard.mpcPower->Switch(cBoard.mpcTimeline, false);
	AssertFalse(cBoard.mpcPower->IsOn());
	cBoard.mpcTimeline->RunToTime(15 * iStep + NanosecondsToTime((int64)50));
	AssertFloat(1.8f, TestPowerVoltage(&cBoard, cBoard.mpcVCC), 3);
	AssertFloat(1.6f, TestPowerVoltage(&cBoard, pcOut), 2);
	cBoard.mpcTimeline->RunToTime(iStep);
	AssertFloat(1.7f, TestPowerVoltage(&cBoard, cBoard.mpcVCC), 3);
	AssertInt(TV_Undriven, cBoard.Value(pcOut));

	cBoard.mpcPower->Switch(cBoard.mpcTimeline, true);
	cBoard.mpcTimeline->RunToTime(iStep + NanosecondsToTime((int64)50));
	AssertFloat(1.8f, TestPowerVoltage(&cBoard, cBoard.mpcVCC), 3);
	AssertFloat(1.6f, TestPowerVoltage(&cBoard, pcOut), 2);

	cBoard.Run();
	AssertFloat(3.3f, TestPowerVoltage(&cBoard, cBoard.mpcVCC), 3);
	AssertInt(TV_High, cBoard.Value(pcOut));

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A buffer powered from VCC with its input tied to a second rail that
// ramps: low from the start, which it reads as it starts, high once the
// rail reaches VIH, 2.0V, and low again once it falls to VIL, 0.8V;
// between them the input is unsettled and changes nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestPowerTiedInput(void)
{
	CTestBoard		cBoard;
	CTrace*			pcRail;
	CTrace*			pcOut;
	CPowerSource*	pcRamp;
	int64			iStep;
	int64			iSettle;

	cBoard.Init();
	pcRail = cBoard.NewTrace();
	pcRamp = &OTMalloc<CPowerSource>(cBoard.mpcTop, "Ramp", 3.3f);
	pcRamp->SetRiseTime(NanosecondsToTime((int64)3300));
	pcRamp->GetPowerOutPort()->Connect(pcRail);
	iStep = NanosecondsToTime((int64)100);
	iSettle = NanosecondsToTime((int64)50);
	pcOut = cBoard.Buffer(pcRail, false);
	cBoard.Start();

	cBoard.mpcTimeline->RunToTime(19 * iStep + iSettle);
	AssertInt(TV_Low, cBoard.Value(pcOut));
	cBoard.mpcTimeline->RunToTime(iStep);
	AssertFloat(2.0f, TestPowerVoltage(&cBoard, pcRail), 3);
	AssertInt(TV_High, cBoard.Value(pcOut));
	cBoard.Run();

	pcRamp->Switch(cBoard.mpcTimeline, false);
	cBoard.mpcTimeline->RunToTime(24 * iStep + iSettle);
	AssertFloat(0.9f, TestPowerVoltage(&cBoard, pcRail), 3);
	AssertInt(TV_High, cBoard.Value(pcOut));
	cBoard.mpcTimeline->RunToTime(iStep);
	AssertInt(TV_Low, cBoard.Value(pcOut));

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A 3.3V regulator with a 1.1V dropout, grounded, fed by a rail rising
// 0.1V every 100ns to 5V: on, at once, once its feed reaches 4.4V, and off
// again as the feed falls below it.
//
//////////////////////////////////////////////////////////////////////////
void TestPowerRegulator(void)
{
	CTestBoard		cBoard;
	CTrace*			pcFeed;
	CTrace*			pcRail;
	CTrace*			pcGround;
	CPowerSource*	pcSupply;
	CPowerSource*	pcGroundSupply;
	CPowerSource*	pcRegulator;
	int64			iStep;

	cBoard.Init();
	pcFeed = cBoard.NewTrace();
	pcRail = cBoard.NewTrace();
	pcGround = cBoard.NewTrace();
	pcRegulator = &OTMalloc<CPowerSource>(cBoard.mpcTop, "Regulator", 3.3f);
	pcRegulator->SetFeed(1.1f);
	pcRegulator->GetFeedPort()->Connect(pcFeed);
	pcRegulator->GetGroundPort()->Connect(pcGround);
	pcRegulator->GetPowerOutPort()->Connect(pcRail);
	pcGroundSupply = &OTMalloc<CPowerSource>(cBoard.mpcTop, "Ground", 0.0f);
	pcGroundSupply->GetPowerOutPort()->Connect(pcGround);
	pcSupply = &OTMalloc<CPowerSource>(cBoard.mpcTop, "Supply", 5.0f);
	pcSupply->SetRiseTime(NanosecondsToTime((int64)5000));
	pcSupply->GetPowerOutPort()->Connect(pcFeed);
	iStep = NanosecondsToTime((int64)100);
	AssertString(POWER_PIN_FEED, pcRegulator->GetFeedPort()->GetName());
	AssertString(POWER_PIN_GND, pcRegulator->GetGroundPort()->GetName());
	AssertFloat(1.1f, pcRegulator->GetDropout(), 3);
	cBoard.Start();
	AssertFloat(0.0f, TestPowerVoltage(&cBoard, pcRail), 3);

	cBoard.mpcTimeline->RunToTime(43 * iStep + 2);
	AssertFloat(4.3f, TestPowerVoltage(&cBoard, pcFeed), 3);
	AssertFalse(pcRegulator->IsOn());
	AssertFloat(0.0f, TestPowerVoltage(&cBoard, pcRail), 3);
	cBoard.mpcTimeline->RunToTime(2 * iStep);
	AssertTrue(pcRegulator->IsOn());
	AssertFloat(3.3f, TestPowerVoltage(&cBoard, pcRail), 3);
	cBoard.Run();
	AssertFloat(5.0f, TestPowerVoltage(&cBoard, pcFeed), 3);

	pcSupply->Switch(cBoard.mpcTimeline, false);
	cBoard.mpcTimeline->RunToTime(5 * iStep + 2);
	AssertFloat(4.5f, TestPowerVoltage(&cBoard, pcFeed), 3);
	AssertTrue(pcRegulator->IsOn());
	cBoard.mpcTimeline->RunToTime(2 * iStep);
	AssertFalse(pcRegulator->IsOn());
	AssertFloat(0.0f, TestPowerVoltage(&cBoard, pcRail), 3);

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A 3.3V regulator on a 5V feed stays off with nothing on its GND, and
// with its GND at 5V; it comes on once its GND is at 0V.
//
//////////////////////////////////////////////////////////////////////////
void TestPowerRegulatorGround(void)
{
	CTestBoard		cBoard;
	CTrace*			pcFeed;
	CTrace*			pcRail;
	CTrace*			pcGround;
	CPowerSource*	pcSupply;
	CPowerSource*	pcRegulator;

	cBoard.Init();
	pcFeed = cBoard.NewTrace();
	pcRail = cBoard.NewTrace();
	pcGround = cBoard.NewTrace();
	pcRegulator = &OTMalloc<CPowerSource>(cBoard.mpcTop, "Regulator", 3.3f);
	pcRegulator->SetFeed(1.1f);
	pcRegulator->GetFeedPort()->Connect(pcFeed);
	pcRegulator->GetGroundPort()->Connect(pcGround);
	pcRegulator->GetPowerOutPort()->Connect(pcRail);
	pcSupply = &OTMalloc<CPowerSource>(cBoard.mpcTop, "Supply", 5.0f);
	pcSupply->GetPowerOutPort()->Connect(pcFeed);
	cBoard.Start();
	cBoard.Run();
	AssertFloat(5.0f, TestPowerVoltage(&cBoard, pcFeed), 3);
	AssertFalse(pcRegulator->IsOn());
	AssertFloat(0.0f, TestPowerVoltage(&cBoard, pcRail), 3);
	cBoard.Kill();

	cBoard.Init();
	pcFeed = cBoard.NewTrace();
	pcRail = cBoard.NewTrace();
	pcRegulator = &OTMalloc<CPowerSource>(cBoard.mpcTop, "Regulator", 3.3f);
	pcRegulator->SetFeed(1.1f);
	pcRegulator->GetFeedPort()->Connect(pcFeed);
	pcRegulator->GetGroundPort()->Connect(pcFeed);
	pcRegulator->GetPowerOutPort()->Connect(pcRail);
	pcSupply = &OTMalloc<CPowerSource>(cBoard.mpcTop, "Supply", 5.0f);
	pcSupply->GetPowerOutPort()->Connect(pcFeed);
	cBoard.Start();
	cBoard.Run();
	AssertFalse(pcRegulator->IsOn());
	AssertFloat(0.0f, TestPowerVoltage(&cBoard, pcRail), 3);
	cBoard.Kill();

	cBoard.Init();
	pcFeed = cBoard.NewTrace();
	pcRail = cBoard.NewTrace();
	pcGround = cBoard.NewTrace();
	pcRegulator = &OTMalloc<CPowerSource>(cBoard.mpcTop, "Regulator", 3.3f);
	pcRegulator->SetFeed(1.1f);
	pcRegulator->GetFeedPort()->Connect(pcFeed);
	pcRegulator->GetGroundPort()->Connect(pcGround);
	pcRegulator->GetPowerOutPort()->Connect(pcRail);
	pcSupply = &OTMalloc<CPowerSource>(cBoard.mpcTop, "Supply", 5.0f);
	pcSupply->GetPowerOutPort()->Connect(pcFeed);
	pcSupply = &OTMalloc<CPowerSource>(cBoard.mpcTop, "Ground", 0.0f);
	pcSupply->GetPowerOutPort()->Connect(pcGround);
	cBoard.Start();
	cBoard.Run();
	AssertTrue(pcRegulator->IsOn());
	AssertFloat(3.3f, TestPowerVoltage(&cBoard, pcRail), 3);
	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A 74LVC574 holding 8 bits, its clock and output enable low and 0x5A on
// its data, its outputs on new traces.
//
//////////////////////////////////////////////////////////////////////////
CRegister* TestPowerRegister(CTestBoard* pcBoard, CConstant** ppcData, CConstant** ppcClock, CTrace** apcQ)
{
	SGroupPinRole	asRoles[8];
	size			uiRoles;
	CRegister*		pcRegister;
	CGroupPins*		pcPins;
	CTrace*			apcData[8];
	CTrace*			pcClock;
	size			i;

	uiRoles = CRegister::GetRoles(asRoles, 8, false);
	pcRegister = &OTMalloc<CRegister>(pcBoard->mpcTop, "U1", OTMalloc<CGroupPins>(1, asRoles, uiRoles, pcBoard->mpcFamily), false);
	pcPins = pcRegister->GetGroupPins();
	pcBoard->Power(pcRegister);
	*ppcData = pcBoard->Input("D", 0x5A, 8, apcData);
	*ppcClock = pcBoard->Input("CP", 0, 1, &pcClock);
	pcPins->GetPin(RR_Clock, 0)->Connect(pcClock);
	pcPins->GetPin(RR_OutputEnable, 0)->Connect(pcBoard->Input("OE", false));
	for (i = 0; i < 8; i++)
	{
		pcPins->GetPin(RR_Data, 0, i)->Connect(apcData[i]);
		apcQ[i] = pcBoard->NewTrace();
		pcPins->GetPin(RR_Output, 0, i)->Connect(apcQ[i]);
	}
	return pcRegister;
}


//////////////////////////////////////////////////////////////////////////
//
// The outputs' bits, or -1 if one isn't high or low.
//
//////////////////////////////////////////////////////////////////////////
int64 TestPowerRead(CTestBoard* pcBoard, CTrace** apcQ)
{
	size		i;
	int64		iValue;
	ETraceValue	eValue;

	iValue = 0;
	for (i = 0; i < 8; i++)
	{
		eValue = pcBoard->Value(apcQ[i]);
		if (eValue == TV_High)
		{
			iValue |= (int64)1 << i;
		}
		else if (eValue != TV_Low)
		{
			return -1;
		}
	}
	return iValue;
}


//////////////////////////////////////////////////////////////////////////
//
// What the register holds as its power comes: zero; random from the
// seed, the same each time the simulation starts and different from
// another seed; or not known, its outputs at VCC/2 until it is clocked.
//
//////////////////////////////////////////////////////////////////////////
void TestPowerUpState(void)
{
	CTestBoard		cBoard;
	CRegister*		pcRegister;
	CConstant*		pcData;
	CConstant*		pcClock;
	CTrace*			apcQ[8];
	int64			iFirst;
	size			i;

	cBoard.Init();
	pcRegister = TestPowerRegister(&cBoard, &pcData, &pcClock, apcQ);
	AssertInt(PUS_Zero, cBoard.mpSimulation->GetPowerUpState());
	cBoard.Start();
	cBoard.Run();
	AssertLong(0, TestPowerRead(&cBoard, apcQ));

	cBoard.mpSimulation->SetPowerUpState(PUS_Random);
	cBoard.mpSimulation->SetPowerUpSeed(7);
	cBoard.Start();
	cBoard.Run();
	iFirst = TestPowerRead(&cBoard, apcQ);
	AssertLong((int64)pcRegister->GetValue(0), iFirst);
	cBoard.Start();
	cBoard.Run();
	AssertLong(iFirst, TestPowerRead(&cBoard, apcQ));
	cBoard.mpSimulation->SetPowerUpState(PUS_RandomInverted);
	cBoard.Start();
	cBoard.Run();
	AssertLong(iFirst ^ 0xFF, TestPowerRead(&cBoard, apcQ));
	cBoard.mpSimulation->SetPowerUpState(PUS_Random);
	cBoard.mpSimulation->SetPowerUpSeed(8);
	AssertInt(8, cBoard.mpSimulation->GetPowerUpSeed());
	cBoard.Start();
	cBoard.Run();
	AssertTrue(iFirst != TestPowerRead(&cBoard, apcQ));

	cBoard.mpSimulation->SetPowerUpState(PUS_HalfSupply);
	cBoard.Start();
	cBoard.Run();
	AssertLong(-1, TestPowerRead(&cBoard, apcQ));
	AssertFloat(1.65f, TestPowerVoltage(&cBoard, apcQ[0]), 2);
	AssertInt(TV_Unsettled, cBoard.Value(apcQ[0]));

	//Clocked, what it takes is known, though it is the zero it held.
	for (i = 0; i < 8; i++)
	{
		pcData->GetConstantPins()->GetOutput(i)->Write(cBoard.mpcTimeline, false);
	}
	cBoard.Run();
	AssertLong(-1, TestPowerRead(&cBoard, apcQ));
	AssertInt(0, pcRegister->GetValue(0));
	cBoard.Write(pcClock, true);
	cBoard.Run();
	AssertLong(0, TestPowerRead(&cBoard, apcQ));

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A supply holds its trace: outputs on GND and VCC that fight it are shorts,
// but move neither, so the chips on them keep their power.  Nor does an
// output that switches there clock a register whose clock is tied to VCC.
//
//////////////////////////////////////////////////////////////////////////
void TestPowerHoldsTrace(void)
{
	CTestBoard		cBoard;
	CRegister*		pcRegister;
	CConstant*		pcData;
	CConstant*		pcClock;
	CConstant*		pcFighting;
	CTrace*			apcQ[8];
	CTrace*			apcFighting[2];
	CTrace*			pcOut;
	int64			iTime;
	size			i;

	cBoard.Init();
	pcRegister = TestPowerRegister(&cBoard, &pcData, &pcClock, apcQ);
	pcFighting = cBoard.Input("Fighting", 1, 2, apcFighting);
	pcFighting->GetConstantPins()->GetOutput(0)->Disconnect(cBoard.mpcTimeline);
	pcFighting->GetConstantPins()->GetOutput(0)->Connect(cBoard.mpcGND);
	pcFighting->GetConstantPins()->GetOutput(1)->Disconnect(cBoard.mpcTimeline);
	pcFighting->GetConstantPins()->GetOutput(1)->Connect(cBoard.mpcVCC);
	pcRegister->GetGroupPins()->GetPin(RR_Clock, 0)->Disconnect(cBoard.mpcTimeline);
	pcRegister->GetGroupPins()->GetPin(RR_Clock, 0)->Connect(cBoard.mpcVCC);
	pcOut = cBoard.Not(cBoard.mpcGND);
	cBoard.Start();
	cBoard.Run();
	iTime = cBoard.mpcTimeline->GetTime();
	AssertFloat(0.0f, TestPowerVoltage(&cBoard, cBoard.mpcGND), 3);
	AssertFloat(3.3f, TestPowerVoltage(&cBoard, cBoard.mpcVCC), 3);
	AssertFloat(3.1f, cBoard.mpcGND->GetShortVoltage(iTime), 3);
	AssertFloat(3.1f, cBoard.mpcVCC->GetShortVoltage(iTime), 3);
	AssertFalse(cBoard.mpcGND->HasLogicDriver(iTime));
	AssertTrue(pcRegister->IsPowered(iTime));
	AssertInt(TV_High, cBoard.Value(pcOut));

	pcRegister->SetValue(0, 0);
	for (i = 0; i < 4; i++)
	{
		pcFighting->GetConstantPins()->GetOutput(0)->Write(cBoard.mpcTimeline, (i & 1) != 0);
		pcFighting->GetConstantPins()->GetOutput(1)->Write(cBoard.mpcTimeline, (i & 1) == 0);
		cBoard.Run();
		AssertInt(0, pcRegister->GetValue(0));
		AssertInt(TV_High, cBoard.Value(pcOut));
	}

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A DS1813 on a 5V rail rising 0.1V every 100ns, its reset time 1us:
// reset low from when it has power, while VCC is under 4.35V, and for
// the reset time after; then high through its pull-up.  A reset button
// held low and let go gives a reset the reset time long.  VCC dipping
// under the trip voltage resets at once.
//
//////////////////////////////////////////////////////////////////////////
void TestPowerSupervisor(void)
{
	CTestBoard			cBoard;
	CTrace*				pcRail;
	CTrace*				pcReset;
	CTrace*				pcButtonTrace;
	CPowerSource*		pcSupply;
	CResetSupervisor*	pcSupervisor;
	CConstant*			pcButton;
	CLogicPort*			pcButtonOutput;
	int64				iStep;
	int64				iResetTime;

	cBoard.Init();
	pcRail = cBoard.NewTrace();
	pcSupply = &OTMalloc<CPowerSource>(cBoard.mpcTop, "5V", 5.0f);
	pcSupply->SetRiseTime(NanosecondsToTime((int64)5000));
	pcSupply->GetPowerOutPort()->Connect(pcRail);
	pcSupervisor = &OTMalloc<CResetSupervisor>(cBoard.mpcTop, "IC3", OTMalloc<CResetSupervisorPins>());
	AssertFloat(4.35f, pcSupervisor->GetTripVoltage(), 3);
	AssertLong(NanosecondsToTime((int64)150000000), pcSupervisor->GetResetTime());
	iResetTime = NanosecondsToTime((int64)1000);
	pcSupervisor->SetResetTime(iResetTime);
	pcSupervisor->GetPins()->GetVoltageCommon()->Connect(pcRail);
	pcSupervisor->GetPins()->GetVoltageGround()->Connect(cBoard.mpcGND);
	pcReset = cBoard.NewTrace();
	pcSupervisor->GetResetSupervisorPins()->GetReset()->Connect(pcReset);
	pcButton = cBoard.Input("Button", 1, 1, &pcButtonTrace);
	pcButtonOutput = pcButton->GetConstantPins()->GetOutput(0);
	iStep = NanosecondsToTime((int64)100);
	cBoard.Start();
	AssertTrue(cBoard.mpSimulation->IsPoweringUp());

	cBoard.mpcTimeline->RunToTime(20 * iStep + NanosecondsToTime((int64)50));
	AssertTrue(pcSupervisor->IsAsserting());
	AssertInt(TV_Low, cBoard.Value(pcReset));
	cBoard.mpcTimeline->RunToTime(24 * iStep);
	AssertFloat(4.4f, pcRail->GetVoltage(cBoard.mpcTimeline->GetTime()), 3);
	AssertTrue(pcSupervisor->IsAsserting());
	AssertInt(TV_Low, cBoard.Value(pcReset));
	cBoard.mpcTimeline->RunToTime(iResetTime - NanosecondsToTime((int64)60));
	AssertInt(TV_Low, cBoard.Value(pcReset));
	AssertTrue(cBoard.mpSimulation->IsPoweringUp());
	cBoard.mpcTimeline->RunToTime(NanosecondsToTime((int64)20));
	AssertFalse(pcSupervisor->IsAsserting());
	AssertTrue(pcReset->GetVoltage(cBoard.mpcTimeline->GetTime()) < 5.0f);
	cBoard.mpcTimeline->RunToTime(NanosecondsToTime((int64)100));
	AssertFloat(5.0f, pcReset->GetVoltage(cBoard.mpcTimeline->GetTime()), 3);
	AssertFalse(cBoard.mpSimulation->IsPoweringUp());

	//The button pulls the line low; while it does reset stays low, and for the reset time after.
	pcButtonOutput->Disconnect(cBoard.mpcTimeline);
	AssertTrue(pcButtonOutput->ConnectLive(pcReset, cBoard.mpcTimeline));
	cBoard.Write(pcButton, false);
	cBoard.Run();
	AssertInt(TV_Low, cBoard.Value(pcReset));
	AssertFalse(pcSupervisor->IsAsserting());
	pcButtonOutput->WriteImpedance(cBoard.mpcTimeline);
	cBoard.mpcTimeline->RunToTime(NanosecondsToTime((int64)50));
	AssertTrue(pcSupervisor->IsAsserting());
	AssertInt(TV_Low, cBoard.Value(pcReset));
	AssertFalse(cBoard.mpSimulation->IsPoweringUp());
	cBoard.Run();
	AssertFalse(pcSupervisor->IsAsserting());
	AssertInt(TV_High, cBoard.Value(pcReset));

	//Its time shortened while it holds reset ends it that long from then.
	cBoard.Write(pcButton, false);
	cBoard.Run();
	pcButtonOutput->WriteImpedance(cBoard.mpcTimeline);
	cBoard.mpcTimeline->RunToTime(NanosecondsToTime((int64)50));
	AssertTrue(pcSupervisor->IsAsserting());
	pcSupervisor->SetResetTime(NanosecondsToTime((int64)200));
	cBoard.mpcTimeline->RunToTime(NanosecondsToTime((int64)190));
	AssertTrue(pcSupervisor->IsAsserting());
	cBoard.mpcTimeline->RunToTime(NanosecondsToTime((int64)20));
	AssertFalse(pcSupervisor->IsAsserting());
	cBoard.Run();

	//The supply switched off: at 4.3V reset goes low at once.
	pcSupply->Switch(cBoard.mpcTimeline, false);
	cBoard.mpcTimeline->RunToTime(6 * iStep + NanosecondsToTime((int64)50));
	AssertFloat(4.4f, pcRail->GetVoltage(cBoard.mpcTimeline->GetTime()), 3);
	AssertFalse(pcSupervisor->IsAsserting());
	cBoard.mpcTimeline->RunToTime(iStep);
	AssertTrue(pcSupervisor->IsAsserting());
	AssertInt(TV_Low, cBoard.Value(pcReset));

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A supply that has got to its voltage still says what it was at on its way
// there, and rises and falls from where it is once it's switched again.
//
//////////////////////////////////////////////////////////////////////////
void TestPowerReadBack(void)
{
	CTestBoard		cBoard;
	CPowerOutPort*	pcPort;
	int64			iStep;
	int64			iTime;

	cBoard.Init();
	pcPort = cBoard.mpcPower->GetPowerOutPort();
	cBoard.mpcPower->SetRiseTime(NanosecondsToTime((int64)3300));
	iStep = NanosecondsToTime((int64)100);
	cBoard.Start();
	cBoard.Run();
	iTime = pcPort->GetSwitchTime();
	AssertFloat(3.3f, pcPort->GetVoltageOut(iTime + 40 * iStep), 3);
	AssertFloat(1.0f, pcPort->GetVoltageOut(iTime + 10 * iStep), 3);
	AssertFloat(3.3f, pcPort->GetVoltageOut(iTime + 34 * iStep), 3);

	cBoard.mpcPower->Switch(cBoard.mpcTimeline, false);
	iTime = pcPort->GetSwitchTime();
	AssertFloat(2.3f, pcPort->GetVoltageOut(iTime + 10 * iStep), 3);
	AssertFloat(0.0f, pcPort->GetVoltageOut(iTime + 40 * iStep), 3);
	AssertFloat(2.3f, pcPort->GetVoltageOut(iTime + 10 * iStep), 3);

	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPower(void)
{
	BeginTests();

	TestPowerWiredWhileRunning();
	TestPowerBelowWorkingVoltage();
	TestPowerRamp();
	TestPowerSwitchedOff();
	TestPowerReadBack();
	TestPowerTiedInput();
	TestPowerRegulator();
	TestPowerRegulatorGround();
	TestPowerUpState();
	TestPowerHoldsTrace();
	TestPowerSupervisor();

	TestStatistics();
}
