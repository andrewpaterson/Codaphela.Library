#include "BaseLib/Markup.h"
#include "BaseLib/XMLParser.h"
#include "BaseLib/XMLWriter.h"
#include "BaseLib/Logger.h"
#include "MicroprocessorLib/BusBuffer.h"
#include "MicroprocessorLib/GroupPins.h"
#include "MicroprocessorLib/LongTime.h"
#include "MicroprocessorLib/MemoryChip.h"
#include "MicroprocessorLib/Voltage.h"
#include "TestCircuitBoard.h"
#include "TestGroupBus.h"
#include "TestLib/Assert.h"


#define MEMORY_TEST_ADDRESS_BITS	8


//////////////////////////////////////////////////////////////////////////
//
// A 256 byte memory with a value on its address, its three enables on
// uiEnables (CE bit 0, OE bit 1 and WE bit 2, active low), and a three
// state driver onto its data that is on while WE is low.
//
//////////////////////////////////////////////////////////////////////////
struct SMemoryTest
{
	CTestBoard			cBoard;
	CMemoryChip*		pcMemory;
	CBusBuffer*			pcDriver;
	SGroupTestBus		sAddress;
	SGroupTestBus		sEnables;
	SGroupTestBus		sWritten;
	SGroupTestOutputs	sData;

	void Init(bool bFlash, SMemoryChipTimes* psTimes)
	{
		SGroupPinRole	asRoles[MCR_Count];
		size			uiRoles;
		size			i;

		cBoard.Init();
		uiRoles = CMemoryChip::GetRoles(asRoles, MEMORY_TEST_ADDRESS_BITS);
		pcMemory = &OTMalloc<CMemoryChip>(cBoard.mpcTop, "U1", OTMalloc<CGroupPins>(1, asRoles, uiRoles, cBoard.mpcFamily), bFlash, psTimes);
		cBoard.Power(pcMemory);
		sAddress.Init(&cBoard, "A", 0, MEMORY_TEST_ADDRESS_BITS);
		sAddress.Connect(pcMemory->GetGroupPins(), MCR_Address, 0);
		sEnables.Init(&cBoard, "E", 7, 3);
		pcMemory->GetGroupPins()->GetPin(MCR_ChipEnable, 0)->Connect(sEnables.apcTraces[0]);
		pcMemory->GetGroupPins()->GetPin(MCR_OutputEnable, 0)->Connect(sEnables.apcTraces[1]);
		pcMemory->GetGroupPins()->GetPin(MCR_WriteEnable, 0)->Connect(sEnables.apcTraces[2]);
		sData.Init(&cBoard, pcMemory->GetGroupPins(), MCR_Data, 0);

		uiRoles = CBusBuffer::GetRoles(asRoles, MEMORY_CHIP_DATA_BITS, 1);
		pcDriver = &OTMalloc<CBusBuffer>(cBoard.mpcTop, "U2", OTMalloc<CGroupPins>(1, asRoles, uiRoles, cBoard.mpcFamily), false);
		cBoard.Power(pcDriver);
		sWritten.Init(&cBoard, "W", 0, MEMORY_CHIP_DATA_BITS);
		sWritten.Connect(pcDriver->GetGroupPins(), 0, 0);
		pcDriver->GetGroupPins()->GetPin(2, 0)->Connect(sEnables.apcTraces[2]);
		for (i = 0; i < MEMORY_CHIP_DATA_BITS; i++)
		{
			pcDriver->GetGroupPins()->GetPin(1, 0, i)->Connect(sData.apcTraces[i]);
		}
	}

	void Run(float64 fNanoseconds)
	{
		cBoard.mpcTimeline->RunToTime(NanosecondsToTime(fNanoseconds));
	}

	void Enable(uint32 uiEnables)
	{
		sEnables.Write(&cBoard, uiEnables);
		Run(200);
	}

	void WriteByte(uint32 uiAddress, uint32 uiValue)
	{
		sAddress.Write(&cBoard, uiAddress);
		sWritten.Write(&cBoard, uiValue);
		Run(200);
		Enable(2);
		Enable(6);
	}

	uint64 ReadByte(uint32 uiAddress)
	{
		sAddress.Write(&cBoard, uiAddress);
		Run(200);
		return sData.Read(&cBoard);
	}

	//How long after the trace crosses halfway to its new level the data's first bit does, in nanoseconds; -1 if it
	//doesn't within 200.  Undriven data is at no voltage, which is a change.
	float64 TimeData(CTrace* pcTrace)
	{
		int64	iChanged;
		int64	iTime;
		bool	bTraceHigh;
		bool	bDataHigh;
		bool	bDataDriven;
		size	i;
		float32	fData;

		iChanged = -1;
		bTraceHigh = pcTrace->GetVoltage(cBoard.mpcTimeline->GetTime()) > 1.65f;
		fData = sData.apcTraces[0]->GetVoltage(cBoard.mpcTimeline->GetTime());
		bDataDriven = IsVoltage(fData);
		bDataHigh = fData > 1.65f;
		for (i = 0; i < 2000; i++)
		{
			Run(0.1);
			iTime = cBoard.mpcTimeline->GetTime();
			if ((iChanged == -1) && ((pcTrace->GetVoltage(iTime) > 1.65f) != bTraceHigh))
			{
				iChanged = iTime;
			}
			fData = sData.apcTraces[0]->GetVoltage(iTime);
			if ((IsVoltage(fData) != bDataDriven) || ((fData > 1.65f) != bDataHigh))
			{
				return (iChanged == -1) ? 0 : TimeToNanoseconds(iTime - iChanged);
			}
		}
		return -1;
	}

	//How long until the data's first bit changes, in nanoseconds; -1 if it doesn't within 200.  pcPort, if there is one,
	//has an input transition fEventAfter from now, as a slew since replaced would still give it.
	float64 TimeDataWithEvent(CLogicPort* pcPort, float64 fEventAfter)
	{
		int64	iStart;
		int64	iTime;
		bool	bDataHigh;
		bool	bDataDriven;
		size	i;
		float32	fData;

		iStart = cBoard.mpcTimeline->GetTime();
		fData = sData.apcTraces[0]->GetVoltage(iStart);
		bDataDriven = IsVoltage(fData);
		bDataHigh = fData > 1.65f;
		for (i = 0; i < 2000; i++)
		{
			Run(0.1);
			iTime = cBoard.mpcTimeline->GetTime();
			if ((pcPort != NULL) && (iTime - iStart >= NanosecondsToTime(fEventAfter)))
			{
				pcMemory->InputTransition(cBoard.mpcTimeline, pcPort);
				pcPort = NULL;
			}
			fData = sData.apcTraces[0]->GetVoltage(iTime);
			if ((IsVoltage(fData) != bDataDriven) || ((fData > 1.65f) != bDataHigh))
			{
				return TimeToNanoseconds(iTime - iStart);
			}
		}
		return -1;
	}

	void Kill(void)
	{
		cBoard.Kill();
	}
};


//////////////////////////////////////////////////////////////////////////
//
// An SST39VF010-70's times and an IS61WV5128-10's.
//
//////////////////////////////////////////////////////////////////////////
static void GetFlashTestTimes(SMemoryChipTimes* psTimes)
{
	psTimes->Init(70, 70, 35, 25, 25, 25);
}


static void GetSRAMTestTimes(SMemoryChipTimes* psTimes)
{
	psTimes->Init(10, 10, 6, 5, 5, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// A flash reads its contents, $FF past them, and nothing written to it
// changes it.  Not enabled it drives nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryChipFlash(void)
{
	SMemoryTest			sTest;
	SMemoryChipTimes	sTimes;
	uint8				auiContents[4] = {0x12, 0x34, 0xA5, 0x00};

	GetFlashTestTimes(&sTimes);
	sTest.Init(true, &sTimes);
	AssertString("A7", sTest.pcMemory->GetGroupPins()->GetPin(MCR_Address, 0, 7)->GetName());
	AssertString("CE", sTest.pcMemory->GetGroupPins()->GetPin(MCR_ChipEnable, 0)->GetName());
	AssertString("D7", sTest.pcMemory->GetGroupPins()->GetPin(MCR_Data, 0, 7)->GetName());
	AssertString("Flash", sTest.pcMemory->GetType());
	AssertSize(256, sTest.pcMemory->GetSize());
	sTest.pcMemory->SetContents(auiContents, 4);
	sTest.cBoard.Start();
	sTest.Run(200);
	AssertTrue(sTest.sData.IsUndriven(&sTest.cBoard));

	sTest.Enable(4);
	AssertLong(0x12, sTest.sData.Read(&sTest.cBoard));
	AssertLong(0x34, sTest.ReadByte(1));
	AssertLong(0xA5, sTest.ReadByte(2));
	AssertLong(0x00, sTest.ReadByte(3));
	AssertLong(0xFF, sTest.ReadByte(4));
	AssertLong(0xFF, sTest.ReadByte(255));
	AssertSize(0, sTest.pcMemory->GetIgnoredWrites());

	sTest.Enable(6);
	AssertTrue(sTest.sData.IsUndriven(&sTest.cBoard));
	sTest.WriteByte(1, 0x55);
	AssertSize(1, sTest.pcMemory->GetIgnoredWrites());
	sTest.Enable(4);
	AssertLong(0x34, sTest.ReadByte(1));

	//Its contents are still there when its power comes again.
	sTest.cBoard.Start();
	sTest.Run(200);
	sTest.Enable(4);
	AssertLong(0xA5, sTest.ReadByte(2));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The data comes the datasheet's time after the address, the chip enable
// or the output enable that changed last, and goes its time after either
// enable is let go.  An address that changes again on the way never gives
// its data.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryChipTimes(void)
{
	SMemoryTest			sTest;
	SMemoryChipTimes	sTimes;
	uint8				auiContents[4] = {0x00, 0xFF, 0x00, 0xFF};

	GetFlashTestTimes(&sTimes);
	sTest.Init(true, &sTimes);
	sTest.pcMemory->SetContents(auiContents, 4);
	sTest.cBoard.Start();
	sTest.Run(200);
	sTest.Enable(4);

	sTest.sAddress.Write(&sTest.cBoard, 1);
	AssertDouble(70, sTest.TimeData(sTest.sAddress.apcTraces[0]), 0);
	sTest.Run(200);
	sTest.sEnables.Write(&sTest.cBoard, 6);
	AssertDouble(25, sTest.TimeData(sTest.sEnables.apcTraces[1]), 0);
	sTest.Run(200);
	sTest.sEnables.Write(&sTest.cBoard, 4);
	AssertDouble(35, sTest.TimeData(sTest.sEnables.apcTraces[1]), 0);
	sTest.Run(200);
	sTest.sEnables.Write(&sTest.cBoard, 5);
	AssertDouble(25, sTest.TimeData(sTest.sEnables.apcTraces[0]), 0);
	sTest.Run(200);
	sTest.sEnables.Write(&sTest.cBoard, 4);
	AssertDouble(70, sTest.TimeData(sTest.sEnables.apcTraces[0]), 0);
	sTest.Run(200);

	//0 for 50ns on the way from 1 to 3: the data stays high.
	sTest.sAddress.Write(&sTest.cBoard, 0);
	sTest.Run(50);
	sTest.sAddress.Write(&sTest.cBoard, 3);
	AssertDouble(-1, sTest.TimeData(sTest.sAddress.apcTraces[1]), 0);
	AssertLong(0xFF, sTest.sData.Read(&sTest.cBoard));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A transition that leaves a pin at the level it had isn't a change: the
// data comes when it would have without it.  A slew that another replaced
// still gives its transition, so a bus let go and driven again has them.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryChipTransitionWithoutChange(void)
{
	SMemoryTest			sTest;
	SMemoryChipTimes	sTimes;
	uint8				auiContents[4] = {0x00, 0xFF, 0x00, 0xFF};
	float64				fPlain;
	size				i;
	size				auiRoles[3] = {MCR_Address, MCR_ChipEnable, MCR_WriteEnable};

	GetFlashTestTimes(&sTimes);
	sTest.Init(true, &sTimes);
	sTest.pcMemory->SetContents(auiContents, 4);
	sTest.cBoard.Start();
	sTest.Run(200);
	sTest.sAddress.Write(&sTest.cBoard, 1);
	sTest.Enable(6);

	sTest.sEnables.Write(&sTest.cBoard, 4);
	fPlain = sTest.TimeDataWithEvent(NULL, 0);
	AssertTrue(fPlain > 30);
	AssertTrue(fPlain < 40);
	sTest.Run(200);
	AssertLong(0xFF, sTest.sData.Read(&sTest.cBoard));

	for (i = 0; i < 3; i++)
	{
		sTest.Enable(6);
		sTest.sEnables.Write(&sTest.cBoard, 4);
		AssertDouble(fPlain, sTest.TimeDataWithEvent(sTest.pcMemory->GetGroupPins()->GetPin(auiRoles[i], 0), 20), 0);
		sTest.Run(200);
		AssertLong(0xFF, sTest.sData.Read(&sTest.cBoard));
	}
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An SRAM holds what's written to it until its power goes.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryChipSRAM(void)
{
	SMemoryTest			sTest;
	SMemoryChipTimes	sTimes;
	size				i;

	GetSRAMTestTimes(&sTimes);
	sTest.Init(false, &sTimes);
	AssertString("SRAM", sTest.pcMemory->GetType());
	sTest.cBoard.Start();
	sTest.Run(200);
	for (i = 0; i < 16; i++)
	{
		sTest.WriteByte((uint32)(i * 17), (uint32)(255 - i * 3));
	}
	sTest.Enable(4);
	for (i = 0; i < 16; i++)
	{
		AssertLong((int64)(255 - i * 3), sTest.ReadByte((uint32)(i * 17)));
	}
	AssertLong(0, sTest.ReadByte(1));

	//Written with its output enable low too it gives up the bus, and gives it back after.
	sTest.sWritten.Write(&sTest.cBoard, 0x3C);
	sTest.Run(200);
	sTest.Enable(0);
	AssertLong(0x3C, sTest.sData.Read(&sTest.cBoard));
	AssertInt(0x3C, sTest.pcMemory->GetByte(1));
	sTest.sWritten.Write(&sTest.cBoard, 0xC3);
	sTest.Run(200);
	AssertInt(0xC3, sTest.pcMemory->GetByte(1));
	sTest.Enable(4);
	AssertLong(0xC3, sTest.sData.Read(&sTest.cBoard));

	//Not enabled it takes nothing.
	sTest.Enable(3);
	AssertInt(0xC3, sTest.pcMemory->GetByte(1));
	sTest.sWritten.Write(&sTest.cBoard, 0x11);
	sTest.Run(200);
	AssertInt(0xC3, sTest.pcMemory->GetByte(1));

	sTest.cBoard.Start();
	sTest.Run(200);
	AssertInt(0, sTest.pcMemory->GetByte(1));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Its bytes as its power comes: zero; random, the same from the same
// seed; or not known, read as VCC/2 until they are written.  Contents it
// was given are there whichever it is.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryChipPowerUp(void)
{
	SMemoryTest			sTest;
	SMemoryChipTimes	sTimes;
	uint8				auiContents[1] = {0x5A};
	uint8				auiFirst[256];
	CTrace*				pcDriven;
	size				uiSame;
	size				i;

	GetSRAMTestTimes(&sTimes);
	sTest.Init(false, &sTimes);
	sTest.cBoard.mpSimulation->SetPowerUpState(PUS_Random);
	sTest.cBoard.mpSimulation->SetPowerUpSeed(7);
	sTest.pcMemory->SetContents(auiContents, 1);
	sTest.cBoard.Start();
	sTest.Run(200);
	AssertInt(0x5A, sTest.pcMemory->GetByte(0));
	for (i = 0; i < 256; i++)
	{
		auiFirst[i] = sTest.pcMemory->GetByte(i);
	}
	sTest.cBoard.Start();
	uiSame = 0;
	for (i = 0; i < 256; i++)
	{
		uiSame += (auiFirst[i] == sTest.pcMemory->GetByte(i)) ? 1 : 0;
	}
	AssertSize(256, uiSame);
	sTest.cBoard.mpSimulation->SetPowerUpSeed(8);
	sTest.cBoard.Start();
	uiSame = 0;
	for (i = 0; i < 256; i++)
	{
		uiSame += (auiFirst[i] == sTest.pcMemory->GetByte(i)) ? 1 : 0;
	}
	AssertTrue(uiSame < 20);

	sTest.cBoard.mpSimulation->SetPowerUpState(PUS_HalfSupply);
	sTest.cBoard.Start();
	sTest.Run(200);
	AssertTrue(sTest.pcMemory->IsKnown(0));
	AssertFalse(sTest.pcMemory->IsKnown(9));
	sTest.Enable(4);
	AssertLong(0x5A, sTest.ReadByte(0));
	sTest.ReadByte(9);
	AssertInt(TV_Unsettled, sTest.cBoard.Value(sTest.sData.apcTraces[0]));
	sTest.Enable(6);

	//A write with nothing on the bus leaves it not known.
	pcDriven = sTest.pcDriver->GetGroupPins()->GetPin(2, 0)->GetTrace();
	sTest.pcDriver->GetGroupPins()->GetPin(2, 0)->Disconnect(sTest.cBoard.mpcTimeline);
	sTest.Enable(2);
	sTest.Enable(6);
	AssertFalse(sTest.pcMemory->IsKnown(9));
	sTest.pcDriver->GetGroupPins()->GetPin(2, 0)->ConnectLive(pcDriven, sTest.cBoard.mpcTimeline);
	sTest.WriteByte(9, 0x00);
	AssertTrue(sTest.pcMemory->IsKnown(9));
	sTest.Enable(4);
	AssertLong(0x00, sTest.sData.Read(&sTest.cBoard));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The state a chip saves, loaded into pcOther.
//
//////////////////////////////////////////////////////////////////////////
bool LoadTestChipState(const char* szState, CIntegratedCircuit* pcOther)
{
	CMarkup		cMarkup;
	CXMLParser	cParser;
	bool		bLoaded;

	cMarkup.Init();
	cParser.Init(szState, "State.xml", &cMarkup, &gcLogger);
	bLoaded = (cParser.Parse() == TRITRUE) && pcOther->LoadXML(cMarkup.GetRootTag());
	cParser.Kill();
	cMarkup.Kill();
	return bLoaded;
}


//////////////////////////////////////////////////////////////////////////
//
// Only what was written is saved: 40 bytes together are two elements and
// one alone another.  Loaded, every byte is as it was, those never written
// from the seed.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryChipState(void)
{
	SMemoryTest			sTest;
	SMemoryTest			sOther;
	SMemoryChipTimes	sTimes;
	CXMLWriter			cWriter;
	CXMLWriter			cAgain;
	size				i;
	size				uiSame;

	GetSRAMTestTimes(&sTimes);
	sTest.Init(false, &sTimes);
	sTest.cBoard.mpSimulation->SetPowerUpState(PUS_Random);
	sTest.cBoard.mpSimulation->SetPowerUpSeed(7);
	sTest.cBoard.Start();
	sTest.Run(200);
	for (i = 0; i < 40; i++)
	{
		sTest.pcMemory->SetByte(0x20 + i, (uint8)(i + 0xF0));
	}
	sTest.pcMemory->SetByte(255, 0x0B);
	AssertString("SRAMState", sTest.pcMemory->GetStateXMLName());

	cWriter.Init();
	cWriter.Begin("SRAMState");
	sTest.pcMemory->SaveXML(&cWriter);
	cWriter.End();
	AssertNotNull(strstr(cWriter.GetText(), "<Written address=\"32\" bytes=\"F0F1F2F3F4F5F6F7F8F9FAFBFCFDFEFF000102030405060708090A0B0C0D0E0F\"/>"));
	AssertNotNull(strstr(cWriter.GetText(), "<Written address=\"64\" bytes=\"1011121314151617\"/>"));
	AssertNotNull(strstr(cWriter.GetText(), "<Written address=\"255\" bytes=\"0B\"/>"));

	{
		uint8	auiBytes[256];

		for (i = 0; i < 256; i++)
		{
			auiBytes[i] = sTest.pcMemory->GetByte(i);
		}
		sTest.Kill();

		sOther.Init(false, &sTimes);
		AssertTrue(LoadTestChipState(cWriter.GetText(), sOther.pcMemory));
		uiSame = 0;
		for (i = 0; i < 256; i++)
		{
			uiSame += (auiBytes[i] == sOther.pcMemory->GetByte(i)) ? 1 : 0;
		}
		AssertSize(256, uiSame);
	}
	cAgain.Init();
	cAgain.Begin("SRAMState");
	sOther.pcMemory->SaveXML(&cAgain);
	cAgain.End();
	AssertString(cWriter.GetText(), cAgain.GetText());
	cAgain.Kill();
	cWriter.Kill();
	sOther.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A state that isn't whole, or doesn't fit the memory, isn't loaded.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryChipStateErrors(void)
{
	SMemoryTest			sTest;
	SMemoryChipTimes	sTimes;
	SLogConfig			sLogConfig;
	CChars				szState;
	size				i;
	const char*			szTimes = "addressTime=\"0\" chipEnableTime=\"0\" outputEnableTime=\"0\" writeEnableTime=\"0\" driving=\"false\"";
	const char*			aszBad[] =
	{
		"unknown=\"false\"/>",
		"seed=\"0\"/>",
		"seed=\"0\" unknown=\"false\"><Written address=\"256\" bytes=\"00\"/></SRAMState>",
		"seed=\"0\" unknown=\"false\"><Written address=\"255\" bytes=\"0000\"/></SRAMState>",
		"seed=\"0\" unknown=\"false\"><Written address=\"0\" bytes=\"000\"/></SRAMState>",
		"seed=\"0\" unknown=\"false\"><Written address=\"0\" bytes=\"0G\"/></SRAMState>",
		"seed=\"0\" unknown=\"false\"><Written address=\"0\"/></SRAMState>",
	};

	GetSRAMTestTimes(&sTimes);
	sTest.Init(false, &sTimes);
	sLogConfig = gcLogger.SetSilent();
	for (i = 0; i < sizeof(aszBad) / sizeof(const char*); i++)
	{
		szState.Init("<SRAMState ");
		szState.Append(szTimes);
		szState.Append(" ");
		szState.Append(aszBad[i]);
		AssertFalse(LoadTestChipState(szState.Text(), sTest.pcMemory));
		szState.Kill();
	}
	AssertFalse(LoadTestChipState("<SRAMState seed=\"0\" unknown=\"false\"/>", sTest.pcMemory));
	gcLogger.SetConfig(&sLogConfig);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryChip(void)
{
	BeginTests();

	TestMemoryChipFlash();
	TestMemoryChipTimes();
	TestMemoryChipTransitionWithoutChange();
	TestMemoryChipSRAM();
	TestMemoryChipPowerUp();
	TestMemoryChipState();
	TestMemoryChipStateErrors();

	TestStatistics();
}

