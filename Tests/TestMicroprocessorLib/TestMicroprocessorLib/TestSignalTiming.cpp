#include <math.h>
#include <string.h>
#include "BaseLib/Chars.h"
#include "BaseLib/NumberControl.h"
#include "MicroprocessorLib/Counter.h"
#include "MicroprocessorLib/DTypeFlipFlop.h"
#include "MicroprocessorLib/Fifo.h"
#include "MicroprocessorLib/FlipFlopArray.h"
#include "MicroprocessorLib/LTC6903.h"
#include "MicroprocessorLib/LatchedTransceiver.h"
#include "MicroprocessorLib/MemoryChip.h"
#include "MicroprocessorLib/PartTimes.h"
#include "MicroprocessorLib/RippleCounter.h"
#include "MicroprocessorLib/StorageRegister.h"
#include "MicroprocessorLib/UpDownCounter.h"
#include "MicroprocessorLib/Voltage.h"
#include "MicroprocessorLib/W65C816Chip.h"
#include "TestWatchBoard.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestSignalTimingParts(void)
{
	const SPartTimes*	psTimes;

	psTimes = FindPartTimes("74LVC574", 3.3f);
	AssertFloat(2.0f, psTimes->fSetup, 1);
	AssertFloat(1.5f, psTimes->fHold, 1);
	AssertFloat(3.3f, psTimes->fClockHigh, 1);
	AssertFloat(PART_NO_TIME, psTimes->fRecovery, 1);
	AssertNull(FindPartTimes("74LVC574", 5.0f));
	AssertNull(FindPartTimes("74LVC574", NoVoltage()));
	AssertNull(FindPartTimes("74LVC57", 3.3f));
	AssertNull(FindPartTimes("", 3.3f));

	//Two ranges of supplies.
	AssertFloat(1.3f, FindPartTimes("74LVC1G79", 3.3f)->fSetup, 1);
	AssertFloat(1.2f, FindPartTimes("74LVC1G79", 5.0f)->fSetup, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// What the chip says it needs, "D0>CP+ 2.0 1.5" for a setup and a hold to CP rising
// ("D0+" if only as it rises, "=D0" if it must be steady), "CP- 3.3" for a pulse
// that CP falling ends, and "[RD1]" for what must be high as well.
//
//////////////////////////////////////////////////////////////////////////
static void AppendTake(CChars* psz, SChipInputTake* psTake)
{
	size	i;

	psz->AppendList(psTake->pcClock->GetName(), psTake->bRising ? "+" : "-", NULL);
	for (i = 0; i < psTake->uiConditions; i++)
	{
		psz->AppendList("[", psTake->apcConditions[i]->GetName(), psTake->abHigh[i] ? "1]" : "0]", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AppendChipTime(CChars* psz, int64 iTime)
{
	psz->Append(' ');
	if (iTime < 0)
	{
		psz->Append('-');
		return;
	}
	psz->Append(TimeToNanoseconds(iTime), 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a bit after a bus's first, "D1" or "Data 1".
//
//////////////////////////////////////////////////////////////////////////
static bool IsLaterBit(const char* szName)
{
	const char*	szNumber;

	szNumber = (strncmp(szName, "Data ", 5) == 0) ? &szName[5] : &szName[1];
	return (strchr("ABD", szName[0]) != NULL) && (szNumber[0] >= '1') && (szNumber[0] <= '9');
}


//////////////////////////////////////////////////////////////////////////
//
// Of a bus only its first bit.  The chip is freed.
//
//////////////////////////////////////////////////////////////////////////
static void AssertChipTimes(const char* szExpected, CIntegratedCircuit* pcChip, const char* szPart, float32 fSupply)
{
	CChipInputs		cInputs;
	SChipInputTime*	psTime;
	SChipPulse*		psPulse;
	const char*		szName;
	CChars			sz;
	size			i;

	sz.Init();
	cInputs.Init();
	pcChip->GetChipTimes(&cInputs, FindPartTimes(szPart, fSupply));
	for (i = 0; i < cInputs.NumTimes(); i++)
	{
		psTime = cInputs.GetTime(i);
		szName = psTime->pcPort->GetName();
		if (IsLaterBit(szName))
		{
			continue;
		}
		sz.AppendList(psTime->bSteady ? "=" : "", szName, (psTime->eTo == TV_High) ? "+" : ((psTime->eTo == TV_Low) ? "-" : ""), ">", NULL);
		AppendTake(&sz, &psTime->sTake);
		AppendChipTime(&sz, psTime->iSetup);
		AppendChipTime(&sz, psTime->iHold);
		sz.Append("\n");
	}
	for (i = 0; i < cInputs.NumPulses(); i++)
	{
		psPulse = cInputs.GetPulse(i);
		AppendTake(&sz, &psPulse->sEnd);
		AppendChipTime(&sz, psPulse->iLeast);
		sz.AppendList((psPulse->pcWhileLow != NULL) ? " while " : "", (psPulse->pcWhileLow != NULL) ? psPulse->pcWhileLow->GetName() : "", "\n", NULL);
	}
	AssertString(szExpected, sz.Text());
	cInputs.Kill();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestSignalTimingChips(void)
{
	CTestBoard				cBoard;
	SGroupPinRole			asRoles[8];
	CLogicPort*				pcPort;
	SMemoryChipTimes		sTimes;
	SMemoryWriteTimes		sWrite;
	CMemoryChip*			pcMemory;
	CW65C816Chip*			pcProcessor;
	CPowerSource*			pcPower;
	CTrace*					pcSupply;
	size					uiRoles;

	cBoard.Init();
	uiRoles = CRegister::GetRoles(asRoles, 2, false, true);
	AssertChipTimes("", &OTMalloc<CRegister>(cBoard.mpcTop, "U", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, cBoard.mpcFamily), false, true), "74LVC273", 5.0f);
	AssertChipTimes(
		"MR+>CP+ 2.0 -\n"
		"D0>CP+[MR1] 1.0 1.0\n"
		"CP- 4.0\n"
		"CP+ 4.0\n"
		"MR+ 4.0\n",
		 &OTMalloc<CRegister>(cBoard.mpcTop, "U", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, cBoard.mpcFamily), false, true), "74LVC273", 3.3f);
	uiRoles = CRegister::GetRoles(asRoles, 2, true, false);
	AssertChipTimes(
		"D0>LE- 1.7 1.4\n"
		"LE- 3.2\n",
		 &OTMalloc<CRegister>(cBoard.mpcTop, "U", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, cBoard.mpcFamily), true, false), "74LVC573", 3.3f);
	AssertChipTimes(
		"SD+>CP+ 1.2 -\n"
		"RD+>CP+ 1.2 -\n"
		"D>CP+[SD1][RD1] 1.3 1.0\n"
		"CP- 2.7\n"
		"CP+ 2.7\n"
		"SD+ 2.7\n"
		"RD+ 2.7\n",
		 &OTMalloc<CDTypeFlipFlop>(cBoard.mpcTop, "U", OTMalloc<CDTypeFlipFlopPins>(cBoard.mpcFamily)), "74LVC2G74", 3.3f);
	uiRoles = CFlipFlopArray::GetRoles(asRoles);
	AssertChipTimes(
		"1SD+>1CP+ 1.0 -\n"
		"1RD+>1CP+ 1.0 -\n"
		"1D>1CP+[1SD1][1RD1] 2.0 1.0\n"
		"2SD+>2CP+ 1.0 -\n"
		"2RD+>2CP+ 1.0 -\n"
		"2D>2CP+[2SD1][2RD1] 2.0 1.0\n"
		"1CP- 3.3\n"
		"1CP+ 3.3\n"
		"1SD+ 3.3\n"
		"1RD+ 3.3\n"
		"2CP- 3.3\n"
		"2CP+ 3.3\n"
		"2SD+ 3.3\n"
		"2RD+ 3.3\n",
		 &OTMalloc<CFlipFlopArray>(cBoard.mpcTop, "U", OTMalloc<CGroupPins>((size)2, asRoles, uiRoles, cBoard.mpcFamily)), "74LVC74", 3.3f);
	uiRoles = CFlipFlopArray::GetRoles(asRoles, true);
	AssertChipTimes(
		"D>CP+ 1.2 0.5\n"
		"CP- 2.0\n"
		"CP+ 2.0\n",
		 &OTMalloc<CFlipFlopArray>(cBoard.mpcTop, "U", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, cBoard.mpcFamily)), "74LVC1G79", 5.0f);
	AssertChipTimes(
		"Reset+>Clock+ 0.5 -\n"
		"Load>Clock+[Reset1] 3.0 0.5\n"
		"Data 0>Clock+[Reset1][Load0] 2.5 0.5\n"
		"Enable>Clock+[Reset1][Load1] 5.0 0.5\n"
		"Enable Terminal>Clock+[Reset1][Load1] 5.0 0.5\n"
		"Clock- 4.0\n"
		"Clock+ 4.0\n"
		"Reset+ 3.0\n",
		 &OTMalloc<CCounter>(cBoard.mpcTop, "U", OTMalloc<CCounterPins>(cBoard.mpcFamily, (size)4), (size)4, 15, true, false), "74LVC161", 3.3f);
	AssertChipTimes(
		"Reset>Clock+ 3.0 0.5\n"
		"Load>Clock+[Reset1] 3.0 0.5\n"
		"Data 0>Clock+[Reset1][Load0] 2.5 0.5\n"
		"Enable>Clock+[Reset1][Load1] 5.0 0.5\n"
		"Enable Terminal>Clock+[Reset1][Load1] 5.0 0.5\n"
		"Clock- 4.0\n"
		"Clock+ 4.0\n",
		 &OTMalloc<CCounter>(cBoard.mpcTop, "U", OTMalloc<CCounterPins>(cBoard.mpcFamily, (size)4), (size)4, 15, true, true), "74LVC163", 3.3f);
	uiRoles = CUpDownCounter::GetRoles(asRoles, 4);
	AssertChipTimes(
		"MR->CPU+ 13.0 -\n"
		"PL+>CPU+ 13.0 -\n"
		"MR->CPD+ 13.0 -\n"
		"PL+>CPD+ 13.0 -\n"
		"D0>PL+[MR0] 20.0 0.0\n"
		"CPU- 31.0\n"
		"CPU+ 31.0\n"
		"CPD- 31.0\n"
		"CPD+ 31.0\n"
		"MR- 25.0\n"
		"PL+ 25.0\n",
		 &OTMalloc<CUpDownCounter>(cBoard.mpcTop, "U", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, cBoard.mpcFamily)), "74HCT193", 5.0f);
	uiRoles = CRippleCounter::GetRoles(asRoles, 12);
	AssertChipTimes(
		"MR->CP- 13.0 -\n"
		"CP- 20.0\n"
		"CP+ 20.0\n"
		"MR- 20.0\n",
		 &OTMalloc<CRippleCounter>(cBoard.mpcTop, "U", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, cBoard.mpcFamily)), "74HCT4040", 5.0f);
	uiRoles = CStorageRegister::GetRoles(asRoles, 8, true);
	AssertChipTimes(
		"SHCP+>STCP+ 4.0 -\n"
		"MR+>SHCP+ 2.0 -\n"
		"DS>SHCP+[MR1] 2.0 1.0\n"
		"SHCP- 4.0\n"
		"SHCP+ 4.0\n"
		"STCP- 4.0\n"
		"STCP+ 4.0\n"
		"MR+ 2.5\n",
		 &OTMalloc<CStorageRegister>(cBoard.mpcTop, "U", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, cBoard.mpcFamily), true), "74LVC595", 3.3f);
	uiRoles = CStorageRegister::GetRoles(asRoles, 8, false);
	AssertChipTimes(
		"CPC+>CPR+ 25.0 -\n"
		"MRC+>CPC+ 19.0 -\n"
		"CE>CPC+[MRC1] 25.0 0.0\n"
		"CPC- 25.0\n"
		"CPC+ 25.0\n"
		"CPR- 25.0\n"
		"CPR+ 25.0\n"
		"MRC+ 19.0\n",
		 &OTMalloc<CStorageRegister>(cBoard.mpcTop, "U", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, cBoard.mpcFamily), false), "74HC590", 5.0f);
	uiRoles = CLatchedTransceiver::GetRoles(asRoles, 8);
	AssertChipTimes(
		"A0>LEAB+[CEAB0] 1.6 2.1\n"
		"A0>CEAB+[LEAB0] 1.6 2.1\n"
		"B0>LEBA+[CEBA0] 1.6 2.1\n"
		"B0>CEBA+[LEBA0] 1.6 2.1\n"
		"LEAB+[CEAB0] 3.3\n"
		"CEAB+[LEAB0] 3.3\n"
		"LEBA+[CEBA0] 3.3\n"
		"CEBA+[LEBA0] 3.3\n",
		 &OTMalloc<CLatchedTransceiver>(cBoard.mpcTop, "U", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, cBoard.mpcFamily)), "74LVC543", 3.3f);
	uiRoles = CFifo::GetRoles(asRoles, 4);
	AssertChipTimes(
		"MR->SI+ 19.0 -\n"
		"D0>SI+[MR0] 0.0 31.0\n"
		"SI- 20.0\n"
		"SI+ 20.0\n"
		"SO- 20.0\n"
		"SO+ 20.0\n"
		"MR- 30.0\n",
		 &OTMalloc<CFifo>(cBoard.mpcTop, "U", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, cBoard.mpcFamily)), "74HCT40105", 5.0f);
	uiRoles = CLTC6903::GetRoles(asRoles);
	AssertChipTimes(
		"SEN->SCK+ 20.0 -\n"
		"SDI>SCK+[SEN0] 10.0 10.0\n"
		"SCK- 25.0\n"
		"SCK+ 25.0\n"
		"SEN- 400.0\n",
		 &OTMalloc<CLTC6903>(cBoard.mpcTop, "U", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, cBoard.mpcFamily)), "", 3.3f);

	//A memory's are its own, and a flash takes its address as the write begins.
	sTimes.Init(10, 10, 6, 5, 5, 4);
	uiRoles = CMemoryChip::GetRoles(asRoles, 2);
	pcMemory = &OTMalloc<CMemoryChip>(cBoard.mpcTop, "U", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, cBoard.mpcFamily), false, &sTimes);
	AssertChipTimes("", pcMemory, "", 3.3f);
	sWrite.Init(8, PART_NO_TIME, 6, 8, 10);
	pcMemory->SetWriteTimes(&sWrite);
	AssertChipTimes(
		"D0>WE+[CE0] 6.0 -\n"
		"=A0>WE+[CE0] 8.0 -\n"
		"D0>CE+[WE0] 6.0 -\n"
		"=A0>CE+[WE0] 8.0 -\n"
		"WE+[CE0] 8.0\n"
		"WE+[CE0] 10.0 while OE\n"
		"CE+[WE0] 8.0\n"
		"CE+[WE0] 10.0 while OE\n",
		 pcMemory, "", 3.3f);
	pcMemory = &OTMalloc<CMemoryChip>(cBoard.mpcTop, "U", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, cBoard.mpcFamily), true, &sTimes);
	sWrite.Init(0, 30, 40, 40, PART_NO_TIME);
	pcMemory->SetWriteTimes(&sWrite);
	AssertChipTimes(
		"D0>WE+[CE0] 40.0 -\n"
		"A0>WE-[CE0] 0.0 30.0\n"
		"D0>CE+[WE0] 40.0 -\n"
		"A0>CE-[WE0] 0.0 30.0\n"
		"WE+[CE0] 40.0\n"
		"CE+[WE0] 40.0\n",
		 pcMemory, "", 3.3f);

	//The processor's are only known at 5V, where they were measured.
	pcProcessor = &OTMalloc<CW65C816Chip>(cBoard.mpcTop, "MPU", OTMalloc<CW65C816ChipPins>(cBoard.mpcFamily));
	cBoard.Power(pcProcessor);
	AssertChipTimes("", pcProcessor, "", 3.3f);
	pcProcessor = &OTMalloc<CW65C816Chip>(cBoard.mpcTop, "MPU", OTMalloc<CW65C816ChipPins>(cBoard.mpcFamily));
	pcPort = pcProcessor->GetChipPins()->GetPHI2();
	pcSupply = cBoard.NewTrace();
	pcPower = &OTMalloc<CPowerSource>(cBoard.mpcTop, "5V", 5.0f);
	pcPower->GetPowerOutPort()->Connect(pcSupply);
	pcProcessor->GetPins()->GetVoltageCommon()->Connect(pcSupply);
	pcProcessor->GetPins()->GetVoltageGround()->Connect(cBoard.mpcGND);
	AssertPointer(pcProcessor, pcPort->GetPins()->GetIntegratedCircuit());
	AssertChipTimes(
		"Data 0>PHI2-[RWB1][RDY1][VPA1] - 1.0\n"
		"Data 0>PHI2-[RWB1][RDY1][VDA1] - 1.0\n",
		 pcProcessor, "", 5.0f);
	cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SSignalTiming* AssertTiming(SWatchTest* psTest, size uiTiming, ESignalTiming eTiming, CLogicPort* pcPort, CLogicPort* pcClock, float64 fNeeded, float64 fHad)
{
	SSignalTiming*	psTiming;

	psTiming = psTest->cWatch.GetTiming(uiTiming);
	AssertInt(eTiming, psTiming->eTiming);
	AssertPointer(pcPort, psTiming->pcPort);
	AssertPointer(pcClock, psTiming->pcClock);
	AssertDouble(fNeeded, TimeToNanoseconds(psTiming->iNeeded), 1);
	AssertTrue(fabs(fHad - TimeToNanoseconds(psTiming->iHad)) < 0.3);
	return psTiming;
}


//////////////////////////////////////////////////////////////////////////
//
// A register's data that changes too soon before its clock, or after it, and a
// clock too short.  The one that falls shortest is kept, and changes long apart
// are none.
//
//////////////////////////////////////////////////////////////////////////
static void TestSignalTimingRegister(void)
{
	static const float64	afBefore[] = { 1.5, 0.5, 1.0 };
	static const float64	afHad[] = { 1.5, 0.5, 0.5 };
	SWatchTest	sTest;
	CRegister*	pcRegister;
	CTrace*		pcData;
	CTrace*		pcClock;
	CLogicPort*	pcDataOut;
	CLogicPort*	pcClockOut;
	CLogicPort*	pcD;
	CLogicPort*	pcCP;
	size		i;

	sTest.Init();
	pcData = sTest.cBoard.NewTrace();
	pcClock = sTest.cBoard.NewTrace();
	pcDataOut = sTest.Output(pcData, false);
	pcClockOut = sTest.Output(pcClock, false);
	pcRegister = sTest.Register(false, pcData, pcClock, sTest.cBoard.Input("OE", false), "74LVC574");
	pcD = pcRegister->GetGroupPins()->GetPin(RR_Data, 0);
	pcCP = pcRegister->GetGroupPins()->GetPin(RR_Clock, 0);
	sTest.Start();
	AssertSize(0, sTest.cWatch.NumUntimed());

	sTest.Run(10);
	sTest.Write(pcDataOut, true);
	sTest.Run(10);
	sTest.Write(pcClockOut, true);
	sTest.Run(10);
	sTest.Write(pcDataOut, false);
	sTest.Write(pcClockOut, false);
	sTest.Run(10);
	AssertSize(0, sTest.cWatch.NumTimings());

	//1.5ns before it, then 0.5, then 1, the data rising each time as an output falls later than it rises.
	for (i = 0; i < 3; i++)
	{
		sTest.Write(pcDataOut, true);
		sTest.Run(afBefore[i]);
		sTest.Write(pcClockOut, true);
		sTest.Run(10);
		sTest.Write(pcClockOut, false);
		sTest.Write(pcDataOut, false);
		sTest.Run(10);
		AssertSize(1, sTest.cWatch.NumTimings());
		AssertTrue(AssertTiming(&sTest, 0, STG_Setup, pcD, pcCP, 2.0, afHad[i])->bRising);
	}

	//1ns after it, and the clock high for less than 2ns.
	sTest.Write(pcClockOut, true);
	sTest.Run(1);
	sTest.Write(pcDataOut, true);
	sTest.Run(1);
	sTest.Write(pcClockOut, false);
	sTest.Run(10);
	AssertSize(3, sTest.cWatch.NumTimings());
	AssertTiming(&sTest, 1, STG_Hold, pcD, pcCP, 1.5, 1.0);
	AssertFalse(AssertTiming(&sTest, 2, STG_Pulse, pcCP, NULL, 3.3, 1.6)->bRising);
	AssertFalse(sTest.cWatch.GetTiming(2)->bSkewed);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What an untimed circuit settled to was so for long enough, and what is only too
// close because several inputs were driven together is kept apart, until it's
// found otherwise.
//
//////////////////////////////////////////////////////////////////////////
static void TestSignalTimingDriven(void)
{
	SWatchTest	sTest;
	CTrace*		pcData;
	CTrace*		pcClock;
	CLogicPort*	pcDataOut;
	CLogicPort*	pcClockOut;
	size		i;

	sTest.Init();
	pcData = sTest.cBoard.NewTrace();
	pcClock = sTest.cBoard.NewTrace();
	pcDataOut = sTest.Output(pcData, false);
	pcClockOut = sTest.Output(pcClock, false);
	sTest.Register(false, pcData, pcClock, sTest.cBoard.Input("OE", false), "74LVC574");
	sTest.Start();
	sTest.Write(pcDataOut, true);
	sTest.Run(1);
	sTest.cWatch.Settled();
	sTest.Write(pcClockOut, true);
	sTest.Run(1);
	sTest.cWatch.Settled();
	sTest.Write(pcDataOut, false);
	sTest.Write(pcClockOut, false);
	sTest.Run(10);
	AssertSize(0, sTest.cWatch.NumTimings());

	for (i = 0; i < 2; i++)
	{
		sTest.cWatch.Driven(i == 0);
		sTest.Write(pcDataOut, i == 0);
		sTest.Run(1);
		sTest.Write(pcClockOut, true);
		sTest.Run(10);
		sTest.Write(pcClockOut, false);
		sTest.Run(10);
		AssertSize(1, sTest.cWatch.NumTimings());
		AssertBool(i == 0, sTest.cWatch.GetTiming(0)->bSkewed);
	}
	sTest.cWatch.Driven(true);
	sTest.Write(pcDataOut, true);
	sTest.Run(0.2);
	sTest.Write(pcClockOut, true);
	sTest.Run(10);
	AssertFalse(sTest.cWatch.GetTiming(0)->bSkewed);
	AssertTrue(TimeToNanoseconds(sTest.cWatch.GetTiming(0)->iHad) > 0.4);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Data let go of keeps its level for as long as its trace does, and is there only
// once it's driven again, though that's to the same level.
//
//////////////////////////////////////////////////////////////////////////
static void TestSignalTimingLetGo(void)
{
	SWatchTest	sTest;
	CTrace*		pcData;
	CTrace*		pcClock;
	CLogicPort*	pcDataOut;
	CLogicPort*	pcClockOut;
	size		i;

	sTest.Init();
	pcData = sTest.cBoard.NewTrace();
	pcClock = sTest.cBoard.NewTrace();
	pcDataOut = sTest.Output(pcData, true);
	pcClockOut = sTest.Output(pcClock, false);
	sTest.Register(false, pcData, pcClock, sTest.cBoard.Input("OE", false), "74LVC574");
	sTest.Start();
	sTest.Run(10);
	for (i = 0; i < 2; i++)
	{
		sTest.LetGo(pcDataOut);
		sTest.Run((i == 0) ? 5 : 30);
		sTest.Write(pcDataOut, true);
		sTest.Run(0.1);
		sTest.Write(pcClockOut, true);
		sTest.Run(10);
		sTest.Write(pcClockOut, false);
		sTest.Run(10);
		AssertSize(i, sTest.cWatch.NumTimings());
	}
	AssertInt(STG_Setup, sTest.cWatch.GetTiming(0)->eTiming);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An SRAM's address mustn't change during a write, which is while both its
// enables are low.
//
//////////////////////////////////////////////////////////////////////////
static void TestSignalTimingMemory(void)
{
	SWatchTest			sTest;
	SGroupPinRole		asRoles[MCR_Count];
	SMemoryChipTimes	sTimes;
	SMemoryWriteTimes	sWrite;
	CMemoryChip*		pcMemory;
	CGroupPins*			pcPins;
	CLogicPort*			apcOut[4];
	CTrace*				pcTrace;
	size				uiRoles;
	size				i;

	sTest.Init();
	uiRoles = CMemoryChip::GetRoles(asRoles, 1);
	sTimes.Init(10, 10, 6, 5, 5, 4);
	sWrite.Init(8, PART_NO_TIME, 6, 8, 10);
	pcMemory = &OTMalloc<CMemoryChip>(sTest.cBoard.mpcTop, "U1", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, sTest.cBoard.mpcFamily), false, &sTimes);
	sTest.cBoard.Power(pcMemory);
	pcMemory->SetWriteTimes(&sWrite);
	pcPins = pcMemory->GetGroupPins();
	for (i = 0; i < 4; i++)
	{
		pcTrace = sTest.cBoard.NewTrace();
		apcOut[i] = sTest.Output(pcTrace, i > 0);
		pcPins->GetPin(i, 0)->Connect(pcTrace);
	}
	sTest.Start();
	sTest.Run(20);

	//CE is low for all of it, and WE for 9ns: enough with OE high.
	sTest.Write(apcOut[MCR_ChipEnable], false);
	sTest.Run(2);
	sTest.Write(apcOut[MCR_WriteEnable], false);
	sTest.Run(9);
	sTest.Write(apcOut[MCR_WriteEnable], true);
	sTest.Run(1);
	sTest.Write(apcOut[MCR_Address], true);
	sTest.Run(20);
	AssertSize(0, sTest.cWatch.NumTimings());

	//With OE low it isn't.
	sTest.Write(apcOut[MCR_OutputEnable], false);
	sTest.Run(20);
	sTest.Write(apcOut[MCR_WriteEnable], false);
	sTest.Run(9);
	sTest.Write(apcOut[MCR_WriteEnable], true);
	sTest.Run(20);
	AssertSize(1, sTest.cWatch.NumTimings());
	AssertTiming(&sTest, 0, STG_Pulse, pcPins->GetPin(MCR_WriteEnable, 0), NULL, 10.0, 8.5);

	//CE makes the write shorter than WE does, and ends it: 5ns, whose address came 2ns before.
	sTest.Write(apcOut[MCR_OutputEnable], true);
	sTest.Write(apcOut[MCR_ChipEnable], true);
	sTest.Run(20);
	sTest.Write(apcOut[MCR_WriteEnable], false);
	sTest.Run(20);
	sTest.Write(apcOut[MCR_Address], false);
	sTest.Run(2);
	sTest.Write(apcOut[MCR_ChipEnable], false);
	sTest.Run(5);
	sTest.Write(apcOut[MCR_ChipEnable], true);
	sTest.Run(20);
	sTest.Write(apcOut[MCR_WriteEnable], true);
	sTest.Run(20);
	AssertSize(3, sTest.cWatch.NumTimings());
	AssertTiming(&sTest, 1, STG_Setup, pcPins->GetPin(MCR_Address, 0), pcPins->GetPin(MCR_ChipEnable, 0), 8.0, 6.5);
	AssertTiming(&sTest, 2, STG_Pulse, pcPins->GetPin(MCR_ChipEnable, 0), NULL, 8.0, 4.5);

	//The address changes 5ns into a write of 20.
	sTest.Write(apcOut[MCR_ChipEnable], false);
	sTest.Run(20);
	sTest.Write(apcOut[MCR_WriteEnable], false);
	sTest.Run(5);
	sTest.Write(apcOut[MCR_Address], true);
	sTest.Run(15);
	sTest.Write(apcOut[MCR_WriteEnable], true);
	sTest.Run(20);
	AssertSize(4, sTest.cWatch.NumTimings());
	AssertTiming(&sTest, 3, STG_Steady, pcPins->GetPin(MCR_Address, 0), pcPins->GetPin(MCR_WriteEnable, 0), 19.5, 15.0);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A chip whose times aren't known is told of, one without power isn't.
//
//////////////////////////////////////////////////////////////////////////
static void TestSignalTimingUntimed(void)
{
	SWatchTest		sTest;
	CTrace*			pcData;
	CRegister*		pcRegister;
	CRegister*		pcUnpowered;

	sTest.Init();
	pcData = sTest.cBoard.Input("D", false);
	pcRegister = sTest.Register(false, pcData, sTest.cBoard.Input("CP", false), sTest.cBoard.Input("OE", false), "74LVC575");
	pcUnpowered = sTest.Register(false, pcData, sTest.cBoard.Input("CP", false), sTest.cBoard.Input("OE", false), "74LVC575");
	pcUnpowered->GetPins()->GetVoltageCommon()->Disconnect(sTest.cBoard.mpcTimeline);
	sTest.Start();
	AssertSize(1, sTest.cWatch.NumUntimed());
	AssertPointer(pcRegister, sTest.cWatch.GetUntimed(0));
	AssertString("74LVC575", pcRegister->GetPartNumber());
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSignalTiming(void)
{
	BeginTests();
	NumberInit();

	TestSignalTimingParts();
	TestSignalTimingChips();
	TestSignalTimingRegister();
	TestSignalTimingDriven();
	TestSignalTimingLetGo();
	TestSignalTimingMemory();
	TestSignalTimingUntimed();

	NumberKill();
	TestStatistics();
}

