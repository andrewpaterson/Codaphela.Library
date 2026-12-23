#include "BaseLib/XMLWriter.h"
#include "BaseLib/Logger.h"
#include "MicroprocessorLib/GroupPins.h"
#include "MicroprocessorLib/LongTime.h"
#include "MicroprocessorLib/UpDownCounter.h"
#include "MicroprocessorLib/RippleCounter.h"
#include "MicroprocessorLib/StorageRegister.h"
#include "MicroprocessorLib/Fifo.h"
#include "TestCircuitBoard.h"
#include "TestLib/Assert.h"


#define CLOCKED_TEST_MAX_ROLES	8
#define CLOCKED_TEST_MAX_BITS	12
#define CLOCKED_TEST_UNDRIVEN	-1
#define CLOCKED_TEST_UNKNOWN	-2


bool LoadTestChipState(const char* szState, CIntegratedCircuit* pcOther);


//////////////////////////////////////////////////////////////////////////
//
// A chip of one group with each bit of its inputs driven, and a trace on
// each bit of every role.
//
//////////////////////////////////////////////////////////////////////////
struct SClockedTest
{
	CTestBoard				cBoard;
	SGroupPinRole			asRoles[CLOCKED_TEST_MAX_ROLES];
	size					uiRoles;
	CIntegratedCircuit*		pcChip;
	CConstant*				aapcInputs[CLOCKED_TEST_MAX_ROLES][CLOCKED_TEST_MAX_BITS];
	CTrace*					aapcTraces[CLOCKED_TEST_MAX_ROLES][CLOCKED_TEST_MAX_BITS];

	void InitBoard(EPowerUpState eState)
	{
		cBoard.Init();
		cBoard.mpSimulation->SetPowerUpState(eState);
	}

	Ptr<CGroupPins> NewPins(void)
	{
		return OTMalloc<CGroupPins>(1, asRoles, uiRoles, cBoard.mpcFamily);
	}

	//The roles of uiHigh start high.
	void Start(CIntegratedCircuit* pcIntegratedCircuit, CGroupPins* pcPins, uint32 uiHigh)
	{
		size	i;
		size	j;

		pcChip = pcIntegratedCircuit;
		cBoard.Power(pcChip);
		for (i = 0; i < uiRoles; i++)
		{
			for (j = 0; j < asRoles[i].uiBits; j++)
			{
				if (asRoles[i].eType == PT_Input)
				{
					aapcInputs[i][j] = cBoard.Input(asRoles[i].szName, (uiHigh >> i) & 1, 1, &aapcTraces[i][j]);
				}
				else
				{
					aapcTraces[i][j] = cBoard.NewTrace();
				}
				pcPins->GetPin(i, 0, j)->Connect(aapcTraces[i][j]);
			}
		}
		cBoard.Start();
		Run(50);
	}

	void Run(float64 fNanoseconds)
	{
		cBoard.mpcTimeline->RunToTime(NanosecondsToTime(fNanoseconds));
	}

	void Set(size uiRole, uint32 uiValue)
	{
		size	i;

		for (i = 0; i < asRoles[uiRole].uiBits; i++)
		{
			cBoard.Write(aapcInputs[uiRole][i], ((uiValue >> i) & 1) != 0);
		}
	}

	void Drive(size uiRole, uint32 uiValue)
	{
		Set(uiRole, uiValue);
		Run(25);
	}

	//Low then high, or high then low.
	void Pulse(size uiRole, bool bHigh)
	{
		Drive(uiRole, bHigh ? 1 : 0);
		Drive(uiRole, bHigh ? 0 : 1);
	}

	int Read(size uiRole)
	{
		size			i;
		int				iValue;
		ETraceValue		eValue;

		iValue = 0;
		for (i = 0; i < asRoles[uiRole].uiBits; i++)
		{
			eValue = cBoard.Value(aapcTraces[uiRole][i]);
			if (eValue == TV_Undriven)
			{
				return CLOCKED_TEST_UNDRIVEN;
			}
			if ((eValue != TV_High) && (eValue != TV_Low))
			{
				return CLOCKED_TEST_UNKNOWN;
			}
			iValue |= (eValue == TV_High) ? (1 << i) : 0;
		}
		return iValue;
	}

	void Save(CXMLWriter* pcWriter)
	{
		pcWriter->Init();
		pcWriter->Begin(pcChip->GetStateXMLName());
		pcChip->SaveXML(pcWriter);
		pcWriter->End();
	}

	//Its state loaded into the other is saved as it was.
	void AssertStateLoads(SClockedTest* psOther)
	{
		CXMLWriter	cWriter;
		CXMLWriter	cOther;

		Save(&cWriter);
		AssertTrue(LoadTestChipState(cWriter.GetText(), psOther->pcChip));
		psOther->Save(&cOther);
		AssertString(cWriter.GetText(), cOther.GetText());
		cOther.Kill();
		cWriter.Kill();
	}

	void AssertStateFails(const char* szState)
	{
		SLogConfig	sLogConfig;

		gcLogger.GetConfig(&sLogConfig);
		gcLogger.SetSilent();
		AssertFalse(LoadTestChipState(szState, pcChip));
		gcLogger.SetConfig(&sLogConfig);
	}

	void Kill(void)
	{
		cBoard.Kill();
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Its clocks idle high.
//
//////////////////////////////////////////////////////////////////////////
static CUpDownCounter* InitUpDownTest(SClockedTest* psTest, EPowerUpState eState)
{
	CUpDownCounter*		pcCounter;

	psTest->InitBoard(eState);
	psTest->uiRoles = CUpDownCounter::GetRoles(psTest->asRoles, 4);
	pcCounter = &OTMalloc<CUpDownCounter>(psTest->cBoard.mpcTop, "U1", psTest->NewPins());
	psTest->Start(pcCounter, pcCounter->GetGroupPins(), (1 << UDR_UpClock) | (1 << UDR_DownClock) | (1 << UDR_Load));
	return pcCounter;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CRippleCounter* InitRippleTest(SClockedTest* psTest, EPowerUpState eState)
{
	CRippleCounter*		pcCounter;

	psTest->InitBoard(eState);
	psTest->uiRoles = CRippleCounter::GetRoles(psTest->asRoles, 12);
	pcCounter = &OTMalloc<CRippleCounter>(psTest->cBoard.mpcTop, "U1", psTest->NewPins());
	psTest->Start(pcCounter, pcCounter->GetGroupPins(), 0);
	return pcCounter;
}


//////////////////////////////////////////////////////////////////////////
//
// Not being cleared, its outputs driving.
//
//////////////////////////////////////////////////////////////////////////
static CStorageRegister* InitStorageTest(SClockedTest* psTest, bool bShift, EPowerUpState eState)
{
	CStorageRegister*	pcRegister;

	psTest->InitBoard(eState);
	psTest->uiRoles = CStorageRegister::GetRoles(psTest->asRoles, 8, bShift);
	pcRegister = &OTMalloc<CStorageRegister>(psTest->cBoard.mpcTop, "U1", psTest->NewPins(), bShift);
	psTest->Start(pcRegister, pcRegister->GetGroupPins(), 1 << SGR_Reset);
	return pcRegister;
}


//////////////////////////////////////////////////////////////////////////
//
// SO idles high, its outputs driving.
//
//////////////////////////////////////////////////////////////////////////
static CFifo* InitFifoTest(SClockedTest* psTest, EPowerUpState eState)
{
	CFifo*	pcFifo;

	psTest->InitBoard(eState);
	psTest->uiRoles = CFifo::GetRoles(psTest->asRoles, 4);
	pcFifo = &OTMalloc<CFifo>(psTest->cBoard.mpcTop, "U1", psTest->NewPins());
	psTest->Start(pcFifo, pcFifo->GetGroupPins(), 1 << FFR_ShiftOut);
	return pcFifo;
}


//////////////////////////////////////////////////////////////////////////
//
// The 74HCT193's datasheet's sequence: cleared, set to 13, counted up to 2
// and back down to 13, with TCU low in 15's low clock and TCD in 0's.
//
//////////////////////////////////////////////////////////////////////////
void TestUpDownCounterSequence(void)
{
	SClockedTest	sTest;
	int				aiUp[] = { 14, 15, 0, 1, 2 };
	int				aiDown[] = { 1, 0, 15, 14, 13 };
	size			i;

	InitUpDownTest(&sTest, PUS_Zero);
	AssertInt(0, sTest.Read(UDR_Output));  //Clocks that start high have not risen.
	sTest.Drive(UDR_Data, 13);
	AssertInt(0, sTest.Read(UDR_Output));
	sTest.Pulse(UDR_Load, false);
	AssertInt(13, sTest.Read(UDR_Output));

	for (i = 0; i < 5; i++)
	{
		sTest.Drive(UDR_UpClock, 0);
		AssertInt((i == 2) ? 0 : 1, sTest.Read(UDR_Carry));
		AssertInt(1, sTest.Read(UDR_Borrow));
		sTest.Drive(UDR_UpClock, 1);
		AssertInt(1, sTest.Read(UDR_Carry));
		AssertInt(aiUp[i], sTest.Read(UDR_Output));
	}
	for (i = 0; i < 5; i++)
	{
		sTest.Drive(UDR_DownClock, 0);
		AssertInt((i == 2) ? 0 : 1, sTest.Read(UDR_Borrow));
		AssertInt(1, sTest.Read(UDR_Carry));
		sTest.Drive(UDR_DownClock, 1);
		AssertInt(aiDown[i], sTest.Read(UDR_Output));
	}
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// MR over PL over the clocks, data followed while PL is low, and a clock
// that rises while the other is low ignored.
//
//////////////////////////////////////////////////////////////////////////
void TestUpDownCounterControls(void)
{
	SClockedTest	sTest;

	InitUpDownTest(&sTest, PUS_Zero);
	sTest.Drive(UDR_Load, 0);
	sTest.Drive(UDR_Data, 9);
	AssertInt(9, sTest.Read(UDR_Output));
	sTest.Drive(UDR_Data, 6);
	AssertInt(6, sTest.Read(UDR_Output));
	sTest.Pulse(UDR_UpClock, false);
	AssertInt(6, sTest.Read(UDR_Output));
	sTest.Drive(UDR_Reset, 1);
	AssertInt(0, sTest.Read(UDR_Output));
	sTest.Drive(UDR_Reset, 0);
	AssertInt(6, sTest.Read(UDR_Output));
	sTest.Drive(UDR_Load, 1);

	sTest.Drive(UDR_DownClock, 0);
	sTest.Pulse(UDR_UpClock, false);
	AssertInt(6, sTest.Read(UDR_Output));
	sTest.Drive(UDR_Reset, 1);
	AssertInt(0, sTest.Read(UDR_Borrow));  //Cleared with CPD low.
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Not known, it isn't however it's clocked, until it's cleared or loaded.
//
//////////////////////////////////////////////////////////////////////////
void TestUpDownCounterUnknown(void)
{
	SClockedTest	sTest;
	SClockedTest	sOther;

	InitUpDownTest(&sTest, PUS_HalfSupply);
	AssertInt(CLOCKED_TEST_UNKNOWN, sTest.Read(UDR_Output));
	AssertInt(1, sTest.Read(UDR_Carry));
	sTest.Drive(UDR_UpClock, 0);
	AssertInt(CLOCKED_TEST_UNKNOWN, sTest.Read(UDR_Carry));
	sTest.Drive(UDR_UpClock, 1);
	AssertInt(CLOCKED_TEST_UNKNOWN, sTest.Read(UDR_Output));
	InitUpDownTest(&sOther, PUS_Zero);
	sTest.AssertStateLoads(&sOther);

	sTest.Pulse(UDR_Reset, true);
	AssertInt(0, sTest.Read(UDR_Output));
	sTest.Pulse(UDR_DownClock, false);
	AssertInt(15, sTest.Read(UDR_Output));
	sTest.Drive(UDR_UpClock, 0);
	sTest.AssertStateLoads(&sOther);
	AssertInt(15, (int)((CUpDownCounter*)sOther.pcChip)->GetCount());
	sTest.AssertStateFails("<UpDownCounterState count=\"16\" terminal=\"3\" up=\"2\" down=\"2\"/>");
	sTest.AssertStateFails("<UpDownCounterState count=\"1\" terminal=\"3\" up=\"3\" down=\"2\"/>");
	sOther.Kill();
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// It counts falling clocks, and MR clears and holds it.
//
//////////////////////////////////////////////////////////////////////////
void TestRippleCounterCounts(void)
{
	SClockedTest	sTest;
	int				i;

	InitRippleTest(&sTest, PUS_Zero);
	AssertInt(0, sTest.Read(RCR_Output));
	for (i = 1; i <= 300; i++)
	{
		sTest.Drive(RCR_Clock, 1);
		sTest.Drive(RCR_Clock, 0);
		sTest.Run(75);
		AssertInt(i, sTest.Read(RCR_Output));
	}
	sTest.Drive(RCR_Reset, 1);
	AssertInt(0, sTest.Read(RCR_Output));
	sTest.Pulse(RCR_Clock, true);
	AssertInt(0, sTest.Read(RCR_Output));
	sTest.Drive(RCR_Reset, 0);
	sTest.Pulse(RCR_Clock, true);
	AssertInt(1, sTest.Read(RCR_Output));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// From 7 to 8 it goes through 6, 4 and 0, RIPPLE_COUNTER_STAGE_TIME apart.
// MR in the middle stops it.
//
//////////////////////////////////////////////////////////////////////////
void TestRippleCounterRipple(void)
{
	SClockedTest		sTest;
	SClockedTest		sOther;
	CRippleCounter*		pcCounter;
	int					i;
	uint32				uiCount;
	uint32				uiLast;
	int					iTime;
	int					aiCounts[4];
	int					aiTimes[4];
	int					iChanges;

	pcCounter = InitRippleTest(&sTest, PUS_Zero);
	for (i = 0; i < 7; i++)
	{
		sTest.Pulse(RCR_Clock, true);
		sTest.Run(50);
	}
	sTest.Drive(RCR_Clock, 1);
	sTest.Set(RCR_Clock, 0);
	uiLast = 7;
	iChanges = 0;
	for (iTime = 0; (iTime < 400) && (iChanges < 4); iTime++)
	{
		sTest.Run(0.1);
		uiCount = pcCounter->GetCount();
		if (uiCount != uiLast)
		{
			aiCounts[iChanges] = (int)uiCount;
			aiTimes[iChanges] = iTime;
			iChanges++;
			uiLast = uiCount;
		}
	}
	AssertInt(4, iChanges);
	AssertInt(6, aiCounts[0]);
	AssertInt(4, aiCounts[1]);
	AssertInt(0, aiCounts[2]);
	AssertInt(8, aiCounts[3]);
	for (i = 1; i < 4; i++)
	{
		AssertTrue((aiTimes[i] - aiTimes[i - 1] >= 79) && (aiTimes[i] - aiTimes[i - 1] <= 81));
	}

	sTest.Pulse(RCR_Reset, true);
	for (i = 0; i < 7; i++)
	{
		sTest.Pulse(RCR_Clock, true);
		sTest.Run(50);
	}
	sTest.Drive(RCR_Clock, 1);
	sTest.Set(RCR_Clock, 0);
	sTest.Run(12);
	InitRippleTest(&sOther, PUS_Zero);
	sTest.AssertStateLoads(&sOther);
	sTest.Drive(RCR_Reset, 1);
	sTest.Run(50);
	AssertInt(0, sTest.Read(RCR_Output));
	sTest.AssertStateFails("<RippleCounterState count=\"0\" clock=\"1\"><Change bit=\"24\" time=\"5\"/></RippleCounterState>");
	sOther.Kill();
	sTest.Kill();

	InitRippleTest(&sTest, PUS_HalfSupply);
	sTest.Pulse(RCR_Clock, true);
	AssertInt(CLOCKED_TEST_UNKNOWN, sTest.Read(RCR_Output));
	sTest.Pulse(RCR_Reset, true);
	AssertInt(0, sTest.Read(RCR_Output));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The value's bits, highest first, into a shift register.
//
//////////////////////////////////////////////////////////////////////////
static void ShiftBits(SClockedTest* psTest, uint32 uiValue, size uiBits)
{
	size	i;

	for (i = 0; i < uiBits; i++)
	{
		psTest->Drive(SGR_Input, (uiValue >> (uiBits - 1 - i)) & 1);
		psTest->Pulse(SGR_InputClock, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its outputs only change as STCP rises, and MR leaves what's stored.
//
//////////////////////////////////////////////////////////////////////////
void TestShiftRegisterStorage(void)
{
	SClockedTest		sTest;
	CStorageRegister*	pcRegister;

	pcRegister = InitStorageTest(&sTest, true, PUS_Zero);
	ShiftBits(&sTest, 0xA5, 8);
	AssertInt(0xA5, (int)pcRegister->GetBits());
	AssertInt(0, sTest.Read(SGR_Output));
	AssertInt(1, sTest.Read(SGR_Last));
	sTest.Pulse(SGR_StorageClock, true);
	AssertInt(0xA5, sTest.Read(SGR_Output));
	ShiftBits(&sTest, 0, 1);
	AssertInt(0, sTest.Read(SGR_Last));
	AssertInt(0xA5, sTest.Read(SGR_Output));

	ShiftBits(&sTest, 0xFF, 8);
	AssertInt(1, sTest.Read(SGR_Last));
	sTest.Drive(SGR_Reset, 0);
	AssertInt(0, sTest.Read(SGR_Last));
	ShiftBits(&sTest, 1, 1);
	AssertInt(0, (int)pcRegister->GetBits());
	AssertInt(0xA5, sTest.Read(SGR_Output));
	sTest.Drive(SGR_OutputEnable, 1);
	AssertInt(CLOCKED_TEST_UNDRIVEN, sTest.Read(SGR_Output));
	sTest.Pulse(SGR_StorageClock, true);
	AssertInt(CLOCKED_TEST_UNDRIVEN, sTest.Read(SGR_Output));
	AssertInt(0, (int)pcRegister->GetStored());
	sTest.Drive(SGR_OutputEnable, 0);
	AssertInt(0, sTest.Read(SGR_Output));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With its clocks rising together what's stored is one behind, for either.
//
//////////////////////////////////////////////////////////////////////////
void TestStorageRegisterTiedClocks(void)
{
	SClockedTest		sTest;
	CStorageRegister*	pcRegister;
	int					i;
	int					iKind;

	for (iKind = 0; iKind < 2; iKind++)
	{
		pcRegister = InitStorageTest(&sTest, iKind == 0, PUS_Zero);
		sTest.Drive(SGR_Input, (iKind == 0) ? 1 : 0);
		for (i = 1; i <= 5; i++)
		{
			sTest.Set(SGR_InputClock, 1);
			sTest.Set(SGR_StorageClock, 1);
			sTest.Run(25);
			sTest.Set(SGR_InputClock, 0);
			sTest.Set(SGR_StorageClock, 0);
			sTest.Run(25);
			AssertInt((iKind == 0) ? (1 << i) - 1 : i, (int)pcRegister->GetBits());
			AssertInt((iKind == 0) ? (1 << (i - 1)) - 1 : i - 1, sTest.Read(SGR_Output));
		}
		sTest.Pulse(SGR_StorageClock, true);
		AssertInt((int)pcRegister->GetBits(), sTest.Read(SGR_Output));
		sTest.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A counter counts while CE is low, and RCO is low at 255.
//
//////////////////////////////////////////////////////////////////////////
void TestRegisteredCounter(void)
{
	SClockedTest		sTest;
	CStorageRegister*	pcRegister;
	int					i;

	pcRegister = InitStorageTest(&sTest, false, PUS_Zero);
	AssertString("Registered Counter", pcRegister->GetType());
	for (i = 1; i <= 257; i++)
	{
		sTest.Pulse(SGR_InputClock, true);
		AssertInt(i & 0xff, (int)pcRegister->GetBits());
		AssertInt((i == 255) ? 0 : 1, sTest.Read(SGR_Last));
	}
	AssertInt(0, sTest.Read(SGR_Output));
	sTest.Pulse(SGR_StorageClock, true);
	AssertInt(1, sTest.Read(SGR_Output));
	sTest.Drive(SGR_Input, 1);
	sTest.Pulse(SGR_InputClock, true);
	AssertInt(1, (int)pcRegister->GetBits());
	sTest.Drive(SGR_Input, 0);
	sTest.Pulse(SGR_InputClock, true);
	AssertInt(2, (int)pcRegister->GetBits());
	sTest.Drive(SGR_Reset, 0);
	AssertInt(0, (int)pcRegister->GetBits());
	AssertInt(1, sTest.Read(SGR_Output));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Bits not known since power up are shifted along with those that are.  An
// unknown count stays so until it's cleared.
//
//////////////////////////////////////////////////////////////////////////
void TestStorageRegisterUnknown(void)
{
	SClockedTest		sTest;
	SClockedTest		sOther;
	size				i;

	InitStorageTest(&sTest, true, PUS_HalfSupply);
	AssertInt(CLOCKED_TEST_UNKNOWN, sTest.Read(SGR_Output));
	ShiftBits(&sTest, 5, 3);
	sTest.Pulse(SGR_StorageClock, true);
	AssertInt(TV_High, sTest.cBoard.Value(sTest.aapcTraces[SGR_Output][0]));
	AssertInt(TV_Low, sTest.cBoard.Value(sTest.aapcTraces[SGR_Output][1]));
	AssertInt(TV_High, sTest.cBoard.Value(sTest.aapcTraces[SGR_Output][2]));
	for (i = 3; i < 8; i++)
	{
		AssertInt(TV_Unsettled, sTest.cBoard.Value(sTest.aapcTraces[SGR_Output][i]));
	}
	AssertInt(CLOCKED_TEST_UNKNOWN, sTest.Read(SGR_Last));
	InitStorageTest(&sOther, true, PUS_Zero);
	sTest.AssertStateLoads(&sOther);
	ShiftBits(&sTest, 9, 5);
	AssertInt(1, sTest.Read(SGR_Last));
	sTest.AssertStateFails("<StorageRegisterState bits=\"256\" before=\"0\" clocked=\"0\" stored=\"0\" inputClock=\"1\" storageClock=\"1\"/>");
	sOther.Kill();
	sTest.Kill();

	InitStorageTest(&sTest, false, PUS_HalfSupply);
	sTest.Pulse(SGR_InputClock, true);
	AssertInt(CLOCKED_TEST_UNKNOWN, sTest.Read(SGR_Last));
	sTest.Pulse(SGR_Reset, false);
	AssertInt(1, sTest.Read(SGR_Last));
	sTest.Pulse(SGR_StorageClock, true);
	AssertInt(0, sTest.Read(SGR_Output));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// DIR goes low for each word until it has moved on.
//
//////////////////////////////////////////////////////////////////////////
static void PushWord(SClockedTest* psTest, uint32 uiWord)
{
	psTest->Drive(FFR_Data, uiWord);
	psTest->Drive(FFR_ShiftIn, 1);
	psTest->Drive(FFR_ShiftIn, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A word is at the outputs of an empty FIFO after fifteen moves, and each
// goes on to them in its turn.
//
//////////////////////////////////////////////////////////////////////////
void TestFifoOrder(void)
{
	SClockedTest	sTest;
	CFifo*			pcFifo;
	size			i;

	pcFifo = InitFifoTest(&sTest, PUS_Zero);
	AssertInt(1, sTest.Read(FFR_InputReady));
	AssertInt(0, sTest.Read(FFR_OutputReady));
	sTest.Drive(FFR_Data, 11);
	sTest.Set(FFR_ShiftIn, 1);
	sTest.Run(15);
	AssertInt(0, sTest.Read(FFR_InputReady));
	sTest.Run(24);
	AssertInt(1, sTest.Read(FFR_InputReady));
	sTest.Drive(FFR_ShiftIn, 0);
	sTest.Run(285);
	AssertInt(0, sTest.Read(FFR_OutputReady));
	sTest.Run(25);
	AssertInt(1, sTest.Read(FFR_OutputReady));
	AssertInt(11, sTest.Read(FFR_Output));

	PushWord(&sTest, 6);
	PushWord(&sTest, 13);
	sTest.Run(400);
	AssertSize(3, pcFifo->NumWords());
	AssertInt(11, sTest.Read(FFR_Output));
	sTest.Set(FFR_ShiftOut, 0);
	sTest.Run(15);
	AssertInt(0, sTest.Read(FFR_OutputReady));
	AssertInt(11, sTest.Read(FFR_Output));
	sTest.Run(24);
	AssertInt(1, sTest.Read(FFR_OutputReady));
	AssertInt(6, sTest.Read(FFR_Output));
	sTest.Drive(FFR_ShiftOut, 1);
	sTest.Pulse(FFR_ShiftOut, false);
	AssertInt(13, sTest.Read(FFR_Output));

	//Emptied, it keeps the last word, and asking for another does nothing.
	for (i = 0; i < 3; i++)
	{
		sTest.Pulse(FFR_ShiftOut, false);
	}
	AssertInt(0, sTest.Read(FFR_OutputReady));
	AssertInt(13, sTest.Read(FFR_Output));
	AssertSize(0, pcFifo->NumWords());
	sTest.Drive(FFR_OutputEnable, 1);
	AssertInt(CLOCKED_TEST_UNDRIVEN, sTest.Read(FFR_Output));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Full with sixteen, a pulse of SI is ignored, but one held waits for the
// first place to be empty again.
//
//////////////////////////////////////////////////////////////////////////
void TestFifoFull(void)
{
	SClockedTest	sTest;
	SClockedTest	sOther;
	CFifo*			pcFifo;
	uint32			i;

	pcFifo = InitFifoTest(&sTest, PUS_Zero);
	for (i = 0; i < 16; i++)
	{
		PushWord(&sTest, i ^ 5);
	}
	sTest.Run(400);
	AssertSize(16, pcFifo->NumWords());
	AssertInt(0, sTest.Read(FFR_InputReady));
	PushWord(&sTest, 9);
	sTest.Drive(FFR_Data, 10);
	sTest.Drive(FFR_ShiftIn, 1);
	InitFifoTest(&sOther, PUS_Zero);
	sTest.AssertStateLoads(&sOther);
	AssertSize(16, ((CFifo*)sOther.pcChip)->NumWords());
	sOther.AssertStateFails("<FifoState unknown=\"false\" waiting=\"false\" shiftIn=\"1\" shiftOut=\"2\"><Place word=\"0\" full=\"true\" since=\"0\"/></FifoState>");
	sOther.Kill();

	for (i = 0; i < 16; i++)
	{
		AssertInt((int)(i ^ 5), sTest.Read(FFR_Output));
		sTest.Pulse(FFR_ShiftOut, false);
	}
	sTest.Run(400);
	AssertInt(10, sTest.Read(FFR_Output));
	AssertSize(1, pcFifo->NumWords());
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// MR empties it but leaves the outputs, and with SI high takes a word as it
// falls.  Not known at power up, it does nothing before.
//
//////////////////////////////////////////////////////////////////////////
void TestFifoReset(void)
{
	SClockedTest	sTest;
	CFifo*			pcFifo;

	pcFifo = InitFifoTest(&sTest, PUS_HalfSupply);
	AssertInt(CLOCKED_TEST_UNKNOWN, sTest.Read(FFR_InputReady));
	AssertInt(CLOCKED_TEST_UNKNOWN, sTest.Read(FFR_OutputReady));
	PushWord(&sTest, 3);
	AssertSize(0, pcFifo->NumWords());
	sTest.Pulse(FFR_Reset, true);
	AssertInt(1, sTest.Read(FFR_InputReady));
	AssertInt(0, sTest.Read(FFR_OutputReady));
	AssertInt(CLOCKED_TEST_UNKNOWN, sTest.Read(FFR_Output));
	PushWord(&sTest, 3);
	PushWord(&sTest, 7);
	sTest.Run(400);
	AssertInt(3, sTest.Read(FFR_Output));

	sTest.Drive(FFR_Reset, 1);
	AssertInt(0, sTest.Read(FFR_OutputReady));
	AssertInt(3, sTest.Read(FFR_Output));
	AssertSize(0, pcFifo->NumWords());
	sTest.Drive(FFR_Data, 12);
	sTest.Drive(FFR_ShiftIn, 1);
	AssertSize(0, pcFifo->NumWords());
	sTest.Drive(FFR_Reset, 0);
	AssertSize(1, pcFifo->NumWords());
	sTest.Run(400);
	AssertInt(12, sTest.Read(FFR_Output));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two in a row, the first's DOR the second's SI and the second's DIR the
// first's SO, hold thirty two words.
//
//////////////////////////////////////////////////////////////////////////
void TestFifoCascade(void)
{
	SClockedTest	sTest;
	CFifo*			apcFifos[2];
	CTrace*			apcReady[2];
	CConstant*		pcShiftOut;
	CTrace*			pcShiftOutTrace;
	CTrace*			pcLow;
	CTrace*			apcWord[4];
	CTrace*			apcOutput[4];
	CConstant*		pcShiftIn;
	CConstant*		apcData[4];
	CTrace*			pcTrace;
	size			i;
	size			j;
	uint32			uiWord;

	sTest.InitBoard(PUS_Zero);
	sTest.uiRoles = CFifo::GetRoles(sTest.asRoles, 4);
	pcLow = sTest.cBoard.Input("Low", false);
	apcReady[0] = sTest.cBoard.NewTrace();
	apcReady[1] = sTest.cBoard.NewTrace();
	for (i = 0; i < 2; i++)
	{
		apcFifos[i] = &OTMalloc<CFifo>(sTest.cBoard.mpcTop, "U", sTest.NewPins());
		sTest.cBoard.Power(apcFifos[i]);
		apcFifos[i]->GetGroupPins()->GetPin(FFR_Reset, 0)->Connect(pcLow);
		apcFifos[i]->GetGroupPins()->GetPin(FFR_OutputEnable, 0)->Connect(pcLow);
	}
	for (i = 0; i < 4; i++)
	{
		apcData[i] = sTest.cBoard.Input("D", 0, 1, &pcTrace);
		apcFifos[0]->GetGroupPins()->GetPin(FFR_Data, 0, i)->Connect(pcTrace);
		apcWord[i] = sTest.cBoard.NewTrace();
		apcFifos[0]->GetGroupPins()->GetPin(FFR_Output, 0, i)->Connect(apcWord[i]);
		apcFifos[1]->GetGroupPins()->GetPin(FFR_Data, 0, i)->Connect(apcWord[i]);
		apcOutput[i] = sTest.cBoard.NewTrace();
		apcFifos[1]->GetGroupPins()->GetPin(FFR_Output, 0, i)->Connect(apcOutput[i]);
	}
	pcShiftIn = sTest.cBoard.Input("SI", 0, 1, &pcTrace);
	apcFifos[0]->GetGroupPins()->GetPin(FFR_ShiftIn, 0)->Connect(pcTrace);
	pcShiftOut = sTest.cBoard.Input("SO", 1, 1, &pcShiftOutTrace);
	apcFifos[1]->GetGroupPins()->GetPin(FFR_ShiftOut, 0)->Connect(pcShiftOutTrace);
	apcFifos[0]->GetGroupPins()->GetPin(FFR_OutputReady, 0)->Connect(apcReady[0]);
	apcFifos[1]->GetGroupPins()->GetPin(FFR_ShiftIn, 0)->Connect(apcReady[0]);
	apcFifos[1]->GetGroupPins()->GetPin(FFR_InputReady, 0)->Connect(apcReady[1]);
	apcFifos[0]->GetGroupPins()->GetPin(FFR_ShiftOut, 0)->Connect(apcReady[1]);
	sTest.cBoard.Start();
	sTest.Run(50);

	for (i = 0; i < 32; i++)
	{
		for (j = 0; j < 4; j++)
		{
			sTest.cBoard.Write(apcData[j], (((i * 7) >> j) & 1) != 0);
		}
		sTest.Run(25);
		sTest.cBoard.Write(pcShiftIn, true);
		sTest.Run(50);
		sTest.cBoard.Write(pcShiftIn, false);
		sTest.Run(50);
	}
	sTest.Run(1500);
	AssertSize(16, apcFifos[1]->NumWords());
	AssertSize(16, apcFifos[0]->NumWords());
	for (i = 0; i < 32; i++)
	{
		uiWord = 0;
		for (j = 0; j < 4; j++)
		{
			uiWord |= (sTest.cBoard.Value(apcOutput[j]) == TV_High) ? (1 << j) : 0;
		}
		AssertInt((int)((i * 7) & 15), (int)uiWord);
		sTest.cBoard.Write(pcShiftOut, false);
		sTest.Run(50);
		sTest.cBoard.Write(pcShiftOut, true);
		sTest.Run(50);
	}
	AssertSize(0, apcFifos[0]->NumWords() + apcFifos[1]->NumWords());
	sTest.cBoard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The propagation times of the real parts are their own.
//
//////////////////////////////////////////////////////////////////////////
void TestClockedPartTimes(void)
{
	CFamilyVoltageConfigurationStore	cStore;
	CFamilyVoltageConfiguration*		pcFamily;
	size								i;
	const char*							aszParts[][2] = { { "HCT", "193" }, { "HCT", "4040" }, { "HCT", "40105" }, { "HC", "590" }, { "LVC", "595" } };
	float64								afDelays[] = { 23.0, 16.0, 18.0, 17.0, 3.3 };
	float32								afVccs[] = { 5.0f, 5.0f, 5.0f, 5.0f, 3.3f };

	cStore.Init();
	AssertTrue(cStore.Load("Input/PropagationTimes.csv"));
	for (i = 0; i < 5; i++)
	{
		pcFamily = cStore.GetPart(aszParts[i][0], aszParts[i][1]);
		AssertNotNull(pcFamily);
		AssertTrue(pcFamily != cStore.Get(aszParts[i][0]));
		AssertNotNull(pcFamily->Get(afVccs[i]));
		AssertDouble(afDelays[i], TimeToNanoseconds(pcFamily->Get(afVccs[i])->GetLowToHighHoldTime() + pcFamily->Get(afVccs[i])->GetLowToHighSlewTime() / 2), 1);
	}
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestClockedChips(void)
{
	BeginTests();

	TestUpDownCounterSequence();
	TestUpDownCounterControls();
	TestUpDownCounterUnknown();
	TestRippleCounterCounts();
	TestRippleCounterRipple();
	TestShiftRegisterStorage();
	TestStorageRegisterTiedClocks();
	TestRegisteredCounter();
	TestStorageRegisterUnknown();
	TestFifoOrder();
	TestFifoFull();
	TestFifoReset();
	TestFifoCascade();
	TestClockedPartTimes();

	TestStatistics();
}

