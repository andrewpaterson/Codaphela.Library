#include "BaseLib/Markup.h"
#include "BaseLib/XMLParser.h"
#include "BaseLib/XMLWriter.h"
#include "BaseLib/Logger.h"
#include "MicroprocessorLib/BusSwitch.h"
#include "MicroprocessorLib/GroupPins.h"
#include "MicroprocessorLib/LongTime.h"
#include "MicroprocessorLib/PowerSource.h"
#include "MicroprocessorLib/Pull.h"
#include "MicroprocessorLib/Voltage.h"
#include "TestCircuitBoard.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A board with a 5V rail and bus switches on it.
//
//////////////////////////////////////////////////////////////////////////
struct SSwitchTest
{
	CTestBoard		cBoard;
	CTrace*			pc5V;
	CPowerSource*	pcPower5V;

	void Init(void)
	{
		cBoard.Init();
		pc5V = cBoard.NewTrace();
		pcPower5V = &OTMalloc<CPowerSource>(cBoard.mpcTop, "5V", 5.0f);
		pcPower5V->GetPowerOutPort()->Connect(pc5V);
	}

	void Kill(void)
	{
		cBoard.Kill();
	}

	//One group of two switches of a family, its enable on pcEnable.
	CBusSwitch* Switch(const char* szFamily, CTrace* pcVcc, CTrace* pcEnable, bool bTranslator = false)
	{
		SGroupPinRole	asRoles[4];
		size			uiRoles;
		CBusSwitch*		pcSwitch;

		uiRoles = CBusSwitch::GetRoles(asRoles, 2, 0, true);
		AssertSize(3, uiRoles);
		pcSwitch = &OTMalloc<CBusSwitch>(cBoard.mpcTop, "U1", OTMalloc<CGroupPins>(1, asRoles, uiRoles, cBoard.mcStore.Get(szFamily)), false, bTranslator, bTranslator);
		Power(pcSwitch, pcVcc);
		Pin(pcSwitch, BSR_Enable)->Connect(pcEnable);
		return pcSwitch;
	}

	//Four groups that each choose one of two, a 74CBT3257.
	CBusSwitch* Multiplexer(CTrace* pcSelect, CTrace* pcEnable)
	{
		SGroupPinRole	asRoles[4];
		size			uiRoles;
		CBusSwitch*		pcSwitch;

		uiRoles = CBusSwitch::GetRoles(asRoles, 1, 1, false);
		AssertSize(4, uiRoles);
		pcSwitch = &OTMalloc<CBusSwitch>(cBoard.mpcTop, "U1", OTMalloc<CGroupPins>(4, asRoles, uiRoles, cBoard.mcStore.GetPart("CBT", "3257")), true);
		Power(pcSwitch, pc5V);
		Pin(pcSwitch, BSR_Enable)->Connect(pcEnable);
		Pin(pcSwitch, BSR_Select)->Connect(pcSelect);
		return pcSwitch;
	}

	void Power(CBusSwitch* pcSwitch, CTrace* pcVcc)
	{
		pcSwitch->GetPins()->GetVoltageCommon()->Connect(pcVcc);
		pcSwitch->GetPins()->GetVoltageGround()->Connect(cBoard.mpcGND);
	}

	CLogicPort* Pin(CBusSwitch* pcSwitch, size uiRole, size uiBit = 0, size uiGroup = 0)
	{
		return pcSwitch->GetGroupPins()->GetPin(uiRole, uiGroup, uiBit);
	}

	//A new trace on a pin of the switch.
	CTrace* Wire(CBusSwitch* pcSwitch, size uiRole, size uiBit = 0, size uiGroup = 0)
	{
		CTrace*	pcTrace;

		pcTrace = cBoard.NewTrace();
		Pin(pcSwitch, uiRole, uiBit, uiGroup)->Connect(pcTrace);
		return pcTrace;
	}

	void Pull(CTrace* pcSupply, CTrace* pcSignal, float32 fResistance)
	{
		CPull*	pcPull;

		pcPull = &OTMalloc<CPull>(cBoard.mpcTop, "R1", fResistance);
		pcPull->GetSupplyPort()->Connect(pcSupply);
		pcPull->GetSignalPort()->Connect(pcSignal);
	}

	float32 Voltage(CTrace* pcTrace)
	{
		return pcTrace->GetVoltage(cBoard.mpcTimeline->GetTime());
	}

	void RunFor(float64 fNanoseconds)
	{
		cBoard.mpcTimeline->RunToTime(NanosecondsToTime(fNanoseconds));
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Each side is driven by the other's driver, and chips reading either see
// it change; off, the side with no driver is undriven.
//
//////////////////////////////////////////////////////////////////////////
void TestBusSwitchBothWays(void)
{
	SSwitchTest		sTest;
	CBusSwitch*		pcSwitch;
	CConstant*		pcA;
	CConstant*		pcB;
	CConstant*		pcEnable;
	CTrace*			pcA0;
	CTrace*			pcB0;
	CTrace*			pcA1;
	CTrace*			pcB1;
	CTrace*			pcOE;
	CTrace*			pcNotB0;
	CTrace*			pcNotA1;

	sTest.Init();
	pcEnable = sTest.cBoard.Input("OE", 0, 1, &pcOE);
	pcSwitch = sTest.Switch("CBT", sTest.pc5V, pcOE);
	AssertString("A1", sTest.Pin(pcSwitch, BSR_A, 1)->GetName());
	AssertString("B1", sTest.Pin(pcSwitch, BSR_B, 1)->GetName());
	AssertString("OE", sTest.Pin(pcSwitch, BSR_Enable)->GetName());
	pcA = sTest.cBoard.Input("A", 1, 1, &pcA0);
	sTest.Pin(pcSwitch, BSR_A, 0)->Connect(pcA0);
	pcB0 = sTest.Wire(pcSwitch, BSR_B, 0);
	pcB = sTest.cBoard.Input("B", 0, 1, &pcB1);
	sTest.Pin(pcSwitch, BSR_B, 1)->Connect(pcB1);
	pcA1 = sTest.Wire(pcSwitch, BSR_A, 1);
	pcNotB0 = sTest.cBoard.Not(pcB0);
	pcNotA1 = sTest.cBoard.Not(pcA1);

	sTest.cBoard.Start();
	sTest.cBoard.Run();
	AssertInt(0, pcSwitch->GetOn(0));
	AssertFloat(4.0f, pcSwitch->GetPassVoltage(), 3);
	AssertFloat(3.1f, sTest.Voltage(pcB0), 3);
	AssertFloat(0.2f, sTest.Voltage(pcA1), 3);
	AssertInt(TV_Low, sTest.cBoard.Value(pcNotB0));
	AssertInt(TV_High, sTest.cBoard.Value(pcNotA1));
	AssertTrue(pcB0->HasStrongDriver(sTest.cBoard.mpcTimeline->GetTime()));
	AssertTrue(pcB0->HasLogicDriver(sTest.cBoard.mpcTimeline->GetTime()));

	sTest.cBoard.Write(pcA, false);
	sTest.cBoard.Write(pcB, true);
	sTest.cBoard.Run();
	AssertFloat(0.2f, sTest.Voltage(pcB0), 3);
	AssertFloat(3.1f, sTest.Voltage(pcA1), 3);
	AssertInt(TV_High, sTest.cBoard.Value(pcNotB0));
	AssertInt(TV_Low, sTest.cBoard.Value(pcNotA1));

	sTest.cBoard.Write(pcEnable, true);
	sTest.cBoard.Run();
	AssertInt(BUS_SWITCH_OFF, pcSwitch->GetOn(0));
	AssertFalse(IsVoltage(sTest.Voltage(pcB0)));
	AssertFalse(IsVoltage(sTest.Voltage(pcA1)));
	AssertFloat(0.2f, sTest.Voltage(pcA0), 3);
	AssertFalse(IsVoltage(sTest.Voltage(pcNotB0)));

	sTest.cBoard.Write(pcA, true);
	sTest.cBoard.Run();
	AssertFalse(IsVoltage(sTest.Voltage(pcB0)));
	sTest.cBoard.Write(pcEnable, false);
	sTest.cBoard.Run();
	AssertFloat(3.1f, sTest.Voltage(pcB0), 3);
	AssertInt(TV_Low, sTest.cBoard.Value(pcNotB0));

	//The driver lets go: neither side keeps the other driven.
	pcA->GetConstantPins()->GetOutput(0)->WriteImpedance(sTest.cBoard.mpcTimeline);
	sTest.cBoard.Run();
	AssertFalse(IsVoltage(sTest.Voltage(pcA0)));
	AssertFalse(IsVoltage(sTest.Voltage(pcB0)));
	AssertFalse(IsVoltage(sTest.Voltage(pcNotB0)));

	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// 5V comes through a CBT part as 4V, whatever pulls it down, and a pull up
// to 5V on the far side still takes it there; an output holding the far
// side low fights it.  A 3.3V PI3B switch passes 3.3V.
//
//////////////////////////////////////////////////////////////////////////
void TestBusSwitchPassVoltage(void)
{
	SSwitchTest		sTest;
	CBusSwitch*		pcSwitch;
	CBusSwitch*		pcOther;
	CBusSwitch*		pcLow;
	CTrace*			pcOE;
	CTrace*			pcPlain;
	CTrace*			pcPulledUp;
	CTrace*			pcPulledDown;
	CTrace*			pcFought;
	CTrace*			pc3V;
	int64			iTime;

	sTest.Init();
	pcOE = sTest.cBoard.Input("OE", false);
	pcSwitch = sTest.Switch("CBT", sTest.pc5V, pcOE);
	sTest.Pin(pcSwitch, BSR_A, 0)->Connect(sTest.pc5V);
	sTest.Pin(pcSwitch, BSR_A, 1)->Connect(sTest.pc5V);
	pcPlain = sTest.Wire(pcSwitch, BSR_B, 0);
	pcPulledUp = sTest.Wire(pcSwitch, BSR_B, 1);
	sTest.Pull(sTest.pc5V, pcPulledUp, 10000.0f);
	pcOther = sTest.Switch("CBT", sTest.pc5V, pcOE);
	sTest.Pin(pcOther, BSR_B, 0)->Connect(sTest.pc5V);
	sTest.Pin(pcOther, BSR_B, 1)->Connect(sTest.pc5V);
	pcPulledDown = sTest.Wire(pcOther, BSR_A, 0);
	sTest.Pull(sTest.cBoard.mpcGND, pcPulledDown, 10000.0f);
	pcFought = sTest.cBoard.Input("Low", false);
	sTest.Pin(pcOther, BSR_A, 1)->Connect(pcFought);
	pcLow = sTest.Switch("PI3B", sTest.cBoard.mpcVCC, pcOE);
	sTest.Pin(pcLow, BSR_A, 0)->Connect(sTest.pc5V);
	pc3V = sTest.Wire(pcLow, BSR_B, 0);

	sTest.cBoard.Start();
	sTest.cBoard.Run();
	sTest.RunFor(1000.0);
	iTime = sTest.cBoard.mpcTimeline->GetTime();
	AssertFloat(4.0f, sTest.Voltage(pcPlain), 3);
	AssertTrue(pcPlain->HasStrongDriver(iTime));
	AssertFalse(pcPlain->HasLogicDriver(iTime));
	AssertFloat(5.0f, sTest.Voltage(pcPulledUp), 3);
	AssertFalse(pcPulledUp->HasStrongDriver(iTime));
	AssertFloat(4.0f, sTest.Voltage(pcPulledDown), 3);
	AssertFloat(2.1f, sTest.Voltage(pcFought), 3);
	AssertFloat(3.8f, pcFought->GetShortVoltage(iTime), 3);
	AssertFloat(3.3f, sTest.Voltage(pc3V), 3);
	AssertFloat(5.0f, sTest.Voltage(sTest.pc5V), 3);

	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pull on one side holds both; on both, they share.  An output on the
// other side wins, and let go the two curve back together, twice as slow as
// one trace alone.
//
//////////////////////////////////////////////////////////////////////////
void TestBusSwitchPulls(void)
{
	SSwitchTest		sTest;
	CBusSwitch*		pcSwitch;
	CConstant*		pcDriver;
	CTrace*			pcOE;
	CTrace*			pcA0;
	CTrace*			pcB0;
	CTrace*			pcA1;
	CTrace*			pcB1;
	CTrace*			pcNotB0;

	sTest.Init();
	pcOE = sTest.cBoard.Input("OE", false);
	pcSwitch = sTest.Switch("CBT", sTest.pc5V, pcOE);
	pcDriver = sTest.cBoard.Input("A", 0, 1, &pcA0);
	sTest.Pin(pcSwitch, BSR_A, 0)->Connect(pcA0);
	pcB0 = sTest.Wire(pcSwitch, BSR_B, 0);
	sTest.Pull(sTest.cBoard.mpcVCC, pcB0, 10000.0f);
	pcNotB0 = sTest.cBoard.Not(pcB0);
	pcA1 = sTest.Wire(pcSwitch, BSR_A, 1);
	pcB1 = sTest.Wire(pcSwitch, BSR_B, 1);
	sTest.Pull(sTest.cBoard.mpcVCC, pcA1, 10000.0f);
	sTest.Pull(sTest.cBoard.mpcGND, pcB1, 10000.0f);

	sTest.cBoard.Start();
	sTest.cBoard.Run();
	sTest.RunFor(1000.0);
	AssertFloat(0.2f, sTest.Voltage(pcB0), 3);
	AssertInt(TV_High, sTest.cBoard.Value(pcNotB0));
	AssertFloat(1.65f, sTest.Voltage(pcA1), 3);
	AssertFloat(1.65f, sTest.Voltage(pcB1), 3);

	pcDriver->GetConstantPins()->GetOutput(0)->WriteImpedance(sTest.cBoard.mpcTimeline);
	sTest.RunFor(60.0);
	AssertTrue((sTest.Voltage(pcA0) > 2.0f) && (sTest.Voltage(pcA0) < 2.3f));
	AssertFloat(sTest.Voltage(pcA0), sTest.Voltage(pcB0), 3);
	sTest.RunFor(1000.0);
	AssertFloat(3.3f, sTest.Voltage(pcA0), 3);
	AssertFloat(3.3f, sTest.Voltage(pcB0), 3);
	AssertInt(TV_Low, sTest.cBoard.Value(pcNotB0));

	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The switch turns on its family's 5.6ns after its enable falls, and off
// 6ns after it rises; an enable back before then changes nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestBusSwitchTimes(void)
{
	SSwitchTest		sTest;
	CBusSwitch*		pcSwitch;
	CConstant*		pcEnable;
	CTrace*			pcOE;
	CTrace*			pcB0;
	CTimeline*		pcTimeline;
	CLogicPort*		pcOut;

	sTest.Init();
	pcEnable = sTest.cBoard.Input("OE", 1, 1, &pcOE);
	pcSwitch = sTest.Switch("CBT", sTest.pc5V, pcOE);
	sTest.Pin(pcSwitch, BSR_A, 0)->Connect(sTest.cBoard.Input("A", true));
	pcB0 = sTest.Wire(pcSwitch, BSR_B, 0);
	pcTimeline = sTest.cBoard.mpcTimeline;
	pcOut = pcEnable->GetConstantPins()->GetOutput(0);

	sTest.cBoard.Start();
	sTest.cBoard.Run();
	AssertFalse(IsVoltage(sTest.Voltage(pcB0)));

	//The output takes half its 2.9ns before it slews and crosses the 0.8V threshold most of the way down.
	pcOut->Write(pcTimeline, false);
	sTest.RunFor(8.5);
	AssertInt(TV_Low, sTest.Pin(pcSwitch, BSR_Enable)->Read(pcTimeline).eValue);
	AssertInt(BUS_SWITCH_OFF, pcSwitch->GetOn(0));
	sTest.RunFor(1.5);
	AssertInt(0, pcSwitch->GetOn(0));
	AssertFloat(3.1f, sTest.Voltage(pcB0), 3);

	pcOut->Write(pcTimeline, true);
	sTest.RunFor(8.0);
	AssertInt(0, pcSwitch->GetOn(0));
	sTest.RunFor(2.0);
	AssertInt(BUS_SWITCH_OFF, pcSwitch->GetOn(0));

	pcOut->Write(pcTimeline, false);
	sTest.RunFor(5.0);
	pcOut->Write(pcTimeline, true);
	sTest.cBoard.Run();
	AssertInt(BUS_SWITCH_OFF, pcSwitch->GetOn(0));
	AssertFalse(IsVoltage(sTest.Voltage(pcB0)));

	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A multiplexer joins its output to the input it selects and to no other,
// either way, and to none while it's off.
//
//////////////////////////////////////////////////////////////////////////
void TestBusSwitchMultiplexer(void)
{
	SSwitchTest		sTest;
	CBusSwitch*		pcSwitch;
	CConstant*		pcSelect;
	CConstant*		pcEnable;
	CTrace*			pcS;
	CTrace*			pcOE;
	CTrace*			pcY;
	CTrace*			pcBack0;
	CTrace*			pcBack1;

	sTest.Init();
	pcSelect = sTest.cBoard.Input("S", 0, 1, &pcS);
	pcEnable = sTest.cBoard.Input("OE", 0, 1, &pcOE);
	pcSwitch = sTest.Multiplexer(pcS, pcOE);
	AssertString("2I1", sTest.Pin(pcSwitch, BSR_A, 1, 1)->GetName());
	AssertString("4Y", sTest.Pin(pcSwitch, BSR_B, 0, 3)->GetName());
	AssertString("S", sTest.Pin(pcSwitch, BSR_Select)->GetName());
	AssertString("E", sTest.Pin(pcSwitch, BSR_Enable)->GetName());
	sTest.Pin(pcSwitch, BSR_A, 0, 0)->Connect(sTest.cBoard.Input("I0", true));
	sTest.Pin(pcSwitch, BSR_A, 1, 0)->Connect(sTest.cBoard.Input("I1", false));
	pcY = sTest.Wire(pcSwitch, BSR_B, 0, 0);
	sTest.Pin(pcSwitch, BSR_B, 0, 1)->Connect(sTest.cBoard.Input("Y", true));
	pcBack0 = sTest.Wire(pcSwitch, BSR_A, 0, 1);
	pcBack1 = sTest.Wire(pcSwitch, BSR_A, 1, 1);

	sTest.cBoard.Start();
	sTest.cBoard.Run();
	AssertInt(0, pcSwitch->GetOn(0));
	AssertFloat(3.1f, sTest.Voltage(pcY), 3);
	AssertFloat(3.1f, sTest.Voltage(pcBack0), 3);
	AssertFalse(IsVoltage(sTest.Voltage(pcBack1)));

	sTest.cBoard.Write(pcSelect, true);
	sTest.cBoard.Run();
	AssertInt(1, pcSwitch->GetOn(3));
	AssertFloat(0.2f, sTest.Voltage(pcY), 3);
	AssertFalse(IsVoltage(sTest.Voltage(pcBack0)));
	AssertFloat(3.1f, sTest.Voltage(pcBack1), 3);

	sTest.cBoard.Write(pcEnable, true);
	sTest.cBoard.Run();
	AssertFalse(IsVoltage(sTest.Voltage(pcY)));
	AssertFalse(IsVoltage(sTest.Voltage(pcBack1)));

	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Traces joined in a ring by three switches, and a fourth in a chain from
// it: driven anywhere they are all driven, and let go they all are.  The
// chain passes the least that any switch on it does.
//
//////////////////////////////////////////////////////////////////////////
void TestBusSwitchRing(void)
{
	SSwitchTest		sTest;
	CBusSwitch*		apcSwitches[4];
	CConstant*		pcDriver;
	CTrace*			apcTraces[4];
	CTrace*			pcOE;
	CTrace*			pcNot;
	CArrayTraceReach	asReached;
	size			i;

	sTest.Init();
	pcOE = sTest.cBoard.Input("OE", false);
	pcDriver = sTest.cBoard.Input("A", 1, 1, &apcTraces[0]);
	for (i = 1; i < 4; i++)
	{
		apcTraces[i] = sTest.cBoard.NewTrace();
	}
	for (i = 0; i < 4; i++)
	{
		apcSwitches[i] = (i < 3) ? sTest.Switch("CBT", sTest.pc5V, pcOE) : sTest.Switch("PI3B", sTest.cBoard.mpcVCC, pcOE);
		sTest.Pin(apcSwitches[i], BSR_A, 0)->Connect(apcTraces[(i < 3) ? i : 1]);
		sTest.Pin(apcSwitches[i], BSR_B, 0)->Connect(apcTraces[(i < 3) ? (i + 1) % 3 : 3]);
	}
	pcNot = sTest.cBoard.Not(apcTraces[3]);

	sTest.cBoard.Start();
	sTest.cBoard.Run();
	asReached.Init();
	apcTraces[0]->GetReached(&asReached);
	AssertSize(3, asReached.NumElements());
	for (i = 0; i < 3; i++)
	{
		AssertFloat((asReached.Get(i)->pcTrace == apcTraces[3]) ? 3.3f : 4.0f, asReached.Get(i)->fPass, 3);
		AssertFloat(3.1f, sTest.Voltage(apcTraces[i + 1]), 3);
	}
	asReached.Kill();
	AssertInt(TV_Low, sTest.cBoard.Value(pcNot));

	sTest.cBoard.Write(pcDriver, false);
	sTest.cBoard.Run();
	AssertInt(TV_High, sTest.cBoard.Value(pcNot));
	pcDriver->GetConstantPins()->GetOutput(0)->WriteImpedance(sTest.cBoard.mpcTimeline);
	sTest.cBoard.Run();
	for (i = 0; i < 4; i++)
	{
		AssertFalse(IsVoltage(sTest.Voltage(apcTraces[i])));
	}
	AssertFalse(IsVoltage(sTest.Voltage(pcNot)));

	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An LSF0204 between 3.3V and 5V, each side with its 1k pull-up: driven high
// at 3.1V the low side leaves the high side to go to 5V, and driven low
// either way both are low.  5V on the high side is 3.3V on the low side.
//
//////////////////////////////////////////////////////////////////////////
void TestBusSwitchTranslator(void)
{
	SSwitchTest		sTest;
	CBusSwitch*		pcSwitch;
	CConstant*		pcA;
	CConstant*		pcB;
	CTrace*			pcA0;
	CTrace*			pcB0;
	CTrace*			pcA1;
	CTrace*			pcB1;
	CTrace*			pcNotA1;

	sTest.Init();
	pcSwitch = sTest.Switch("LSF", sTest.cBoard.mpcVCC, sTest.cBoard.mpcVCC, true);
	pcA = sTest.cBoard.Input("A", 0, 1, &pcA0);
	sTest.Pin(pcSwitch, BSR_A, 0)->Connect(pcA0);
	pcB0 = sTest.Wire(pcSwitch, BSR_B, 0);
	pcB = sTest.cBoard.Input("B", 0, 1, &pcB1);
	sTest.Pin(pcSwitch, BSR_B, 1)->Connect(pcB1);
	pcA1 = sTest.Wire(pcSwitch, BSR_A, 1);
	sTest.Pull(sTest.pc5V, pcB0, 1000.0f);
	sTest.Pull(sTest.cBoard.mpcVCC, pcA0, 1000.0f);
	sTest.Pull(sTest.pc5V, pcB1, 1000.0f);
	sTest.Pull(sTest.cBoard.mpcVCC, pcA1, 1000.0f);
	pcNotA1 = sTest.cBoard.Not(pcA1);

	sTest.cBoard.Start();
	sTest.cBoard.Run();
	sTest.RunFor(100.0);
	AssertInt(0, pcSwitch->GetOn(0));
	AssertFloat(0.2f, sTest.Voltage(pcB0), 3);
	AssertFloat(0.2f, sTest.Voltage(pcA1), 3);
	AssertInt(TV_High, sTest.cBoard.Value(pcNotA1));

	sTest.cBoard.Write(pcA, true);
	pcB->GetConstantPins()->GetOutput(0)->WriteImpedance(sTest.cBoard.mpcTimeline);
	sTest.cBoard.Run();
	sTest.RunFor(100.0);
	AssertFloat(3.1f, sTest.Voltage(pcA0), 3);
	AssertFloat(5.0f, sTest.Voltage(pcB0), 3);
	AssertFloat(5.0f, sTest.Voltage(pcB1), 3);
	AssertFloat(3.3f, sTest.Voltage(pcA1), 3);
	AssertInt(TV_Low, sTest.cBoard.Value(pcNotA1));

	sTest.cBoard.Write(pcA, false);
	sTest.cBoard.Write(pcB, false);
	sTest.cBoard.Run();
	AssertFloat(0.2f, sTest.Voltage(pcB0), 3);
	AssertFloat(0.2f, sTest.Voltage(pcA1), 3);
	AssertInt(TV_High, sTest.cBoard.Value(pcNotA1));

	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Its power gone, the switch is off; back, it is on again.  A port wired to
// one side while it's on drives the other, and cut leaves it undriven.
//
//////////////////////////////////////////////////////////////////////////
void TestBusSwitchPower(void)
{
	SSwitchTest		sTest;
	CBusSwitch*		pcSwitch;
	CTrace*			pcOE;
	CTrace*			pcB0;
	CTrace*			pcA1;
	CTrace*			pcNotB0;
	CTrace*			pcNotA1;
	CTrace*			pcOther;
	CLogicPort*		pcOut;

	sTest.Init();
	pcOE = sTest.cBoard.Input("OE", false);
	pcSwitch = sTest.Switch("CBT", sTest.pc5V, pcOE);
	sTest.Pin(pcSwitch, BSR_A, 0)->Connect(sTest.cBoard.Input("A", true));
	pcB0 = sTest.Wire(pcSwitch, BSR_B, 0);
	pcNotB0 = sTest.cBoard.Not(pcB0);
	pcA1 = sTest.Wire(pcSwitch, BSR_A, 1);
	pcNotA1 = sTest.cBoard.Not(pcA1);
	pcOut = sTest.cBoard.Input("B", 0, 1, &pcOther)->GetConstantPins()->GetOutput(0);

	sTest.cBoard.Start();
	sTest.cBoard.Run();
	AssertInt(TV_Low, sTest.cBoard.Value(pcNotB0));

	sTest.pcPower5V->Switch(sTest.cBoard.mpcTimeline, false);
	sTest.cBoard.Run();
	AssertInt(BUS_SWITCH_OFF, pcSwitch->GetOn(0));
	AssertFalse(IsVoltage(sTest.Voltage(pcB0)));
	AssertFalse(IsVoltage(sTest.Voltage(pcNotB0)));
	AssertFalse(pcB0->HasJoins());

	sTest.pcPower5V->Switch(sTest.cBoard.mpcTimeline, true);
	sTest.cBoard.Run();
	AssertInt(0, pcSwitch->GetOn(0));
	AssertFloat(3.1f, sTest.Voltage(pcB0), 3);
	AssertInt(TV_Low, sTest.cBoard.Value(pcNotB0));

	AssertTrue(sTest.Pin(pcSwitch, BSR_B, 1)->ConnectLive(pcOther, sTest.cBoard.mpcTimeline));
	sTest.cBoard.Run();
	AssertFloat(0.2f, sTest.Voltage(pcA1), 3);
	AssertInt(TV_High, sTest.cBoard.Value(pcNotA1));
	pcOut->Disconnect(sTest.cBoard.mpcTimeline);
	sTest.cBoard.Run();
	AssertFalse(IsVoltage(sTest.Voltage(pcA1)));
	AssertFalse(IsVoltage(sTest.Voltage(pcNotA1)));
	AssertTrue(pcOut->ConnectLive(pcOther, sTest.cBoard.mpcTimeline));
	sTest.cBoard.Run();
	pcOut->Write(sTest.cBoard.mpcTimeline, false);
	sTest.cBoard.Run();
	AssertInt(TV_High, sTest.cBoard.Value(pcNotA1));
	sTest.Pin(pcSwitch, BSR_B, 1)->Disconnect(sTest.cBoard.mpcTimeline);
	sTest.cBoard.Run();
	AssertFalse(IsVoltage(sTest.Voltage(pcA1)));
	AssertFalse(IsVoltage(sTest.Voltage(pcNotA1)));

	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool TestBusSwitchLoad(const char* szState, CBusSwitch* pcSwitch)
{
	CMarkup		cMarkup;
	CXMLParser	cParser;
	bool		bLoaded;

	cMarkup.Init();
	cParser.Init(szState, "State.xml", &cMarkup, &gcLogger);
	bLoaded = (cParser.Parse() == TRITRUE) && pcSwitch->LoadXML(cMarkup.GetRootTag());
	cParser.Kill();
	cMarkup.Kill();
	return bLoaded;
}


//////////////////////////////////////////////////////////////////////////
//
// Saved on and loaded into another, its traces are joined at once; a state
// with too few groups, or a select it hasn't, isn't loaded.
//
//////////////////////////////////////////////////////////////////////////
void TestBusSwitchState(void)
{
	SSwitchTest		sTest;
	SSwitchTest		sOther;
	CBusSwitch*		pcSwitch;
	CBusSwitch*		pcOther;
	CTrace*			pcB0;
	CXMLWriter		cWriter;
	CXMLWriter		cAgain;
	SLogConfig		sLogConfig;

	sTest.Init();
	pcSwitch = sTest.Switch("CBT", sTest.pc5V, sTest.cBoard.Input("OE", false));
	sTest.cBoard.Start();
	sTest.cBoard.Run();
	cWriter.Init();
	cWriter.Begin("BusSwitchState");
	pcSwitch->SaveXML(&cWriter);
	cWriter.End();
	sTest.Kill();

	sOther.Init();
	pcOther = sOther.Switch("CBT", sOther.pc5V, sOther.cBoard.Input("OE", false));
	sOther.Pin(pcOther, BSR_A, 0)->Connect(sOther.pc5V);
	pcB0 = sOther.Wire(pcOther, BSR_B, 0);
	AssertTrue(TestBusSwitchLoad(cWriter.GetText(), pcOther));
	AssertInt(0, pcOther->GetOn(0));
	AssertFloat(4.0f, sOther.Voltage(pcB0), 3);
	cAgain.Init();
	cAgain.Begin("BusSwitchState");
	pcOther->SaveXML(&cAgain);
	cAgain.End();
	AssertString(cWriter.GetText(), cAgain.GetText());
	cAgain.Kill();
	cWriter.Kill();

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(TestBusSwitchLoad("<BusSwitchState passVoltage=\"4\" holdVoltage=\"4\"/>", pcOther));
	AssertFalse(TestBusSwitchLoad("<BusSwitchState passVoltage=\"4\"/>", pcOther));
	AssertFalse(TestBusSwitchLoad("<BusSwitchState passVoltage=\"4\" holdVoltage=\"4\"><Group on=\"1\" next=\"0\" nextTime=\"0\"/></BusSwitchState>", pcOther));
	gcLogger.SetConfig(&sLogConfig);
	sOther.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBusSwitch(void)
{
	BeginTests();

	TestBusSwitchBothWays();
	TestBusSwitchPassVoltage();
	TestBusSwitchPulls();
	TestBusSwitchTimes();
	TestBusSwitchMultiplexer();
	TestBusSwitchRing();
	TestBusSwitchTranslator();
	TestBusSwitchPower();
	TestBusSwitchState();

	TestStatistics();
}

