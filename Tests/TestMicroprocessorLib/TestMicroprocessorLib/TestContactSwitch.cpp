#include "BaseLib/Logger.h"
#include "BaseLib/XMLWriter.h"
#include "MicroprocessorLib/ContactSwitch.h"
#include "MicroprocessorLib/LongTime.h"
#include "MicroprocessorLib/PowerSource.h"
#include "MicroprocessorLib/PowerSwitch.h"
#include "MicroprocessorLib/Pull.h"
#include "MicroprocessorLib/SegmentDisplay.h"
#include "MicroprocessorLib/SwitchDebouncer.h"
#include "MicroprocessorLib/Voltage.h"
#include "TestCircuitBoard.h"
#include "TestLib/Assert.h"


//A board with a switch of uiContacts, each of whose B pins is pulled up to 3.3V.
struct SContactSwitchTest
{
	CTestBoard			cBoard;
	CContactSwitch*		pcSwitch;
	CTrace*				apcB[CONTACT_SWITCH_MAX_CONTACTS];

	void Init(size uiContacts, uint32 uiClosed)
	{
		CPull*	pcPull;
		size	i;

		cBoard.Init();
		pcSwitch = &OTMalloc<CContactSwitch>(cBoard.mpcTop, "SW1", OTMalloc<CContactSwitchPins>(uiContacts), uiClosed);
		for (i = 0; i < uiContacts; i++)
		{
			apcB[i] = cBoard.NewTrace();
			pcSwitch->GetContactSwitchPins()->GetB(i)->Connect(apcB[i]);
			pcPull = &OTMalloc<CPull>(cBoard.mpcTop, "R1", 10000.0f);
			pcPull->GetSupplyPort()->Connect(cBoard.mpcVCC);
			pcPull->GetSignalPort()->Connect(apcB[i]);
		}
	}

	void Kill(void)
	{
		cBoard.Kill();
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
// A button to ground holds its line down while it is pressed, and what is on one
// side of a closed contact is on the other, a supply too, at any voltage.
//
//////////////////////////////////////////////////////////////////////////
void TestContactSwitchCloses(void)
{
	SContactSwitchTest	sTest;
	CPowerSource*		pc18V;
	CTrace*				pcSupply;
	CTrace*				pcSwitched;
	CTrace*				pcNotB;

	sTest.Init(2, 0);
	AssertString("1A", sTest.pcSwitch->GetContactSwitchPins()->GetA(0)->GetName());
	AssertString("2B", sTest.pcSwitch->GetContactSwitchPins()->GetB(1)->GetName());
	sTest.pcSwitch->GetContactSwitchPins()->GetA(0)->Connect(sTest.cBoard.mpcGND);
	pcNotB = sTest.cBoard.Not(sTest.apcB[0]);
	sTest.cBoard.Start();
	sTest.cBoard.Run();
	sTest.RunFor(1000.0);
	AssertInt(TV_Low, sTest.cBoard.Value(pcNotB));

	sTest.pcSwitch->SetClosed(sTest.cBoard.mpcTimeline, 1);
	sTest.cBoard.Run();
	AssertFloat(0.0f, sTest.Voltage(sTest.apcB[0]), 3);
	AssertInt(TV_High, sTest.cBoard.Value(pcNotB));
	sTest.pcSwitch->SetClosed(sTest.cBoard.mpcTimeline, 0);
	sTest.RunFor(1000.0);
	AssertFloat(3.3f, sTest.Voltage(sTest.apcB[0]), 3);
	AssertInt(TV_Low, sTest.cBoard.Value(pcNotB));
	sTest.Kill();

	sTest.Init(1, 0);
	AssertString("A", sTest.pcSwitch->GetContactSwitchPins()->GetA(0)->GetName());
	AssertFalse(sTest.pcSwitch->NeedsPower());
	AssertTrue(sTest.pcSwitch->IsSwitch());
	pcSupply = sTest.cBoard.NewTrace();
	pc18V = &OTMalloc<CPowerSource>(sTest.cBoard.mpcTop, "18V", 18.0f);
	pc18V->GetPowerOutPort()->Connect(pcSupply);
	pcSwitched = sTest.apcB[0];
	sTest.pcSwitch->GetContactSwitchPins()->GetA(0)->Connect(pcSupply);
	sTest.cBoard.Start();
	sTest.cBoard.Run();
	sTest.pcSwitch->SetClosed(sTest.cBoard.mpcTimeline, 1);
	AssertFloat(18.0f, sTest.Voltage(pcSwitched), 3);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each of its contacts is on its own.  It is reset to what is drawn, and a saved
// one is as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestContactSwitchState(void)
{
	SContactSwitchTest	sTest;
	CXMLWriter			cWriter;
	SLogConfig			sLogConfig;
	size				i;

	sTest.Init(3, 0x5);
	for (i = 0; i < 3; i++)
	{
		sTest.pcSwitch->GetContactSwitchPins()->GetA(i)->Connect(sTest.cBoard.mpcGND);
	}
	sTest.cBoard.Start();
	sTest.cBoard.Run();
	sTest.RunFor(1000.0);
	AssertFloat(0.0f, sTest.Voltage(sTest.apcB[0]), 3);
	AssertFloat(3.3f, sTest.Voltage(sTest.apcB[1]), 3);
	AssertFloat(0.0f, sTest.Voltage(sTest.apcB[2]), 3);

	sTest.pcSwitch->SetClosed(sTest.cBoard.mpcTimeline, 0x6);
	sTest.RunFor(1000.0);
	AssertFloat(3.3f, sTest.Voltage(sTest.apcB[0]), 3);
	AssertFloat(0.0f, sTest.Voltage(sTest.apcB[1]), 3);
	AssertFloat(0.0f, sTest.Voltage(sTest.apcB[2]), 3);
	cWriter.Init();
	cWriter.Begin("SwitchState");
	sTest.pcSwitch->SaveXML(&cWriter);
	cWriter.End();

	sTest.pcSwitch->ResetState();
	AssertInt(0x5, sTest.pcSwitch->GetClosed());
	AssertInt(0x5, sTest.pcSwitch->GetDrawn());
	AssertTrue(sTest.pcSwitch->GetContactSwitchPins()->GetB(0)->IsJoined());
	AssertFalse(sTest.pcSwitch->GetContactSwitchPins()->GetB(1)->IsJoined());
	AssertTrue(LoadTestChipState(cWriter.GetText(), sTest.pcSwitch));
	AssertInt(0x6, sTest.pcSwitch->GetClosed());
	AssertFalse(sTest.pcSwitch->GetContactSwitchPins()->GetB(0)->IsJoined());
	AssertTrue(sTest.pcSwitch->GetContactSwitchPins()->GetB(1)->IsJoined());
	cWriter.Kill();

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(LoadTestChipState("<SwitchState closed=\"8\"/>", sTest.pcSwitch));
	AssertFalse(LoadTestChipState("<SwitchState/>", sTest.pcSwitch));
	gcLogger.SetConfig(&sLogConfig);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A debouncer's output changes once its switch has been still for the debounce
// time, and a bounce starts the time again.  It comes up as its switch is.
//
//////////////////////////////////////////////////////////////////////////
void TestSwitchDebouncer(void)
{
	SContactSwitchTest	sTest;
	CSwitchDebouncer*	pcDebouncer;
	CTrace*				pcOut;
	size				i;
	size				j;

	for (j = 0; j < 2; j++)
	{
		sTest.Init(1, (uint32)j);
		sTest.pcSwitch->GetContactSwitchPins()->GetA(0)->Connect(sTest.cBoard.mpcGND);
		pcDebouncer = &OTMalloc<CSwitchDebouncer>(sTest.cBoard.mpcTop, "IC1", OTMalloc<CSwitchDebouncerPins>(sTest.cBoard.mcStore.Get("LVC")));
		AssertDouble(50000000.0, TimeToNanoseconds(pcDebouncer->GetDebounceTime()), 1);
		pcDebouncer->SetDebounceTime(NanosecondsToTime((int64)10000));
		pcDebouncer->GetPins()->GetVoltageCommon()->Connect(sTest.cBoard.mpcVCC);
		pcDebouncer->GetPins()->GetVoltageGround()->Connect(sTest.cBoard.mpcGND);
		pcDebouncer->GetSwitchDebouncerPins()->GetIn()->Connect(sTest.apcB[0]);
		pcOut = sTest.cBoard.NewTrace();
		pcDebouncer->GetSwitchDebouncerPins()->GetOut()->Connect(pcOut);
		sTest.cBoard.Start();
		sTest.RunFor(1000.0);
		AssertInt((j == 0) ? TV_High : TV_Low, sTest.cBoard.Value(pcOut));
		if (j == 0)
		{
			for (i = 0; i < 5; i++)
			{
				sTest.pcSwitch->SetClosed(sTest.cBoard.mpcTimeline, 1);
				sTest.RunFor(4000.0);
				sTest.pcSwitch->SetClosed(sTest.cBoard.mpcTimeline, 0);
				sTest.RunFor(4000.0);
				AssertInt(TV_High, sTest.cBoard.Value(pcOut));
			}
			sTest.pcSwitch->SetClosed(sTest.cBoard.mpcTimeline, 1);
			sTest.RunFor(9900.0);
			AssertInt(TV_High, sTest.cBoard.Value(pcOut));
			sTest.RunFor(200.0);
			AssertInt(TV_Low, sTest.cBoard.Value(pcOut));
		}
		sTest.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A display's segments light as they are driven while a power switch holds its
// common cathode low, which it does its switching time after its input is high.
// The same display with a common anode is the wrong way round and shows nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestPowerSwitchDisplay(void)
{
	CTestBoard				cBoard;
	CPowerSwitch*			pcSwitch;
	CSegmentDisplay*		apcDisplays[2];
	CSegmentDisplayPins*	pcPins;
	CConstant*				pcEnable;
	CTrace*					apcSegments[SEGMENT_DISPLAY_SEVEN];
	CTrace*					pcIn;
	CTrace*					pcCommon;
	size					i;
	size					j;

	cBoard.Init();
	pcEnable = cBoard.Input("EN", 0, 1, &pcIn);
	pcCommon = cBoard.NewTrace();
	pcSwitch = &OTMalloc<CPowerSwitch>(cBoard.mpcTop, "IC1", OTMalloc<CPowerSwitchPins>());
	pcSwitch->GetPowerSwitchPins()->GetIn()->Connect(pcIn);
	pcSwitch->GetPowerSwitchPins()->GetSource()->Connect(cBoard.mpcGND);
	pcSwitch->GetPowerSwitchPins()->GetDrain()->Connect(pcCommon);
	for (i = 0; i < SEGMENT_DISPLAY_SEVEN; i++)
	{
		apcSegments[i] = cBoard.Input("S", ((0x4F >> i) & 1) != 0);
	}
	for (i = 0; i < 2; i++)
	{
		apcDisplays[i] = &OTMalloc<CSegmentDisplay>(cBoard.mpcTop, "DS1", OTMalloc<CSegmentDisplayPins>((size)2, (size)SEGMENT_DISPLAY_SEVEN), i == 1);
		pcPins = apcDisplays[i]->GetSegmentDisplayPins();
		for (j = 0; j < SEGMENT_DISPLAY_SEVEN; j++)
		{
			pcPins->GetSegment(0, j)->Connect(apcSegments[j]);
		}
		pcPins->GetSegment(1, 7)->Connect(cBoard.mpcVCC);
		pcPins->GetCommon(0)->Connect(pcCommon);
		pcPins->GetCommon(1)->Connect(pcCommon);
	}
	AssertString("1A", pcPins->GetSegment(0, 0)->GetName());
	AssertString("2DP", pcPins->GetSegment(1, 7)->GetName());
	AssertString("2COM", pcPins->GetCommon(1)->GetName());
	AssertString("P", CSegmentDisplayPins::GetSegmentName(SEGMENT_DISPLAY_FOURTEEN, 13));

	cBoard.Start();
	cBoard.mpcTimeline->RunToTime(NanosecondsToTime((int64)100000));
	AssertFalse(pcSwitch->IsOn());
	AssertLongLongIntHex(0, apcDisplays[0]->GetLit(cBoard.mpcTimeline->GetTime()));

	cBoard.Write(pcEnable, true);
	cBoard.mpcTimeline->RunToTime(NanosecondsToTime((int64)79000));
	AssertFalse(pcSwitch->IsOn());
	cBoard.mpcTimeline->RunToTime(NanosecondsToTime((int64)2000));
	AssertTrue(pcSwitch->IsOn());
	AssertFloat(0.0f, pcCommon->GetVoltage(cBoard.mpcTimeline->GetTime()), 3);
	AssertLongLongIntHex(0x4F80, apcDisplays[0]->GetLit(cBoard.mpcTimeline->GetTime()));
	AssertLongLongIntHex(0, apcDisplays[1]->GetLit(cBoard.mpcTimeline->GetTime()));

	//Off for less than its switching time it stays on, and nothing driving its input is a low.
	cBoard.Write(pcEnable, false);
	cBoard.mpcTimeline->RunToTime(NanosecondsToTime((int64)50000));
	cBoard.Write(pcEnable, true);
	cBoard.mpcTimeline->RunToTime(NanosecondsToTime((int64)100000));
	AssertTrue(pcSwitch->IsOn());
	pcEnable->GetConstantPins()->GetOutput(0)->WriteImpedance(cBoard.mpcTimeline);
	cBoard.mpcTimeline->RunToTime(NanosecondsToTime((int64)100000));
	AssertFalse(pcSwitch->IsOn());
	AssertFalse(IsVoltage(pcCommon->GetVoltage(cBoard.mpcTimeline->GetTime())));
	AssertTrue(LoadTestChipState("<PowerSwitchState on=\"true\"/>", pcSwitch));
	AssertTrue(pcSwitch->GetPowerSwitchPins()->GetDrain()->IsJoined());
	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestContactSwitch(void)
{
	BeginTests();

	TestContactSwitchCloses();
	TestContactSwitchState();
	TestSwitchDebouncer();
	TestPowerSwitchDisplay();

	TestStatistics();
}

