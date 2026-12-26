#include <stdio.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "MicroprocessorLib/W65C816InstructionFactory.h"
#include "MicroprocessorLib/W65C816InstructionCodes.h"
#include "MicroprocessorLib/W65C816Meta.h"
#include "MicroprocessorLib/FastW65C816.h"
#include "MicroprocessorLib/CPUFlags.h"
#include "MicroprocessorLib/SimulatorDifference.h"
#include "TestLib/Assert.h"
#include "TestSingleStep.h"


//////////////////////////////////////////////////////////////////////////
//
// CFastW65C816 against the SingleStepTests (every access with VDA, VPA or VPB, the cycle count and the
// final state) and against CW65C816 (random instructions and interrupts run in lockstep: registers, the
// cycles taken and memory after every step).
//
//////////////////////////////////////////////////////////////////////////


#define TEST_FAST_W65C816_FUZZ_SIZE		0x10000
#define TEST_FAST_W65C816_FUZZ_TRIALS	48
#define TEST_FAST_W65C816_FUZZ_STEPS	3
#define TEST_FAST_W65C816_MAX_FAILURES	8
#define TEST_FAST_W65C816_MAX_ACCESSES	SINGLE_STEP_MAX_CYCLES


struct STestFastW65C816Access
{
	uint32	uiAddress;
	uint8	uiValue;
	bool	bRead;
};


//The single step memory, and the accesses CFastW65C816 made.
class CTestFastW65C816StepContext : public CTestSingleStepContext
{
public:
	STestFastW65C816Access	masAccesses[TEST_FAST_W65C816_MAX_ACCESSES];
	size					muiAccesses;
};


//64KB repeated through the whole address space, so every address is memory.
struct STestFastW65C816FuzzMemory
{
	uint8	mauiBytes[TEST_FAST_W65C816_FUZZ_SIZE];
	size	muiCycles;
};


static size	gsTestFastW65C816Failures;


//////////////////////////////////////////////////////////////////////////
//
// The first few differences fail the test.
//
//////////////////////////////////////////////////////////////////////////
static bool TestFastW65C816Failed(CChars* psz)
{
	if (psz->Empty())
	{
		return false;
	}

	gsTestFastW65C816Failures++;
	if (gsTestFastW65C816Failures <= TEST_FAST_W65C816_MAX_FAILURES)
	{
		AssertString("", psz->Text());
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 TestFastW65C816StepRead(void* pvContext, uint32 uiAddress)
{
	CTestFastW65C816StepContext*	pcContext;
	STestFastW65C816Access*			psAccess;
	uint8							uiValue;

	pcContext = (CTestFastW65C816StepContext*)pvContext;
	uiValue = pcContext->GetByte(uiAddress);
	if (pcContext->muiAccesses < TEST_FAST_W65C816_MAX_ACCESSES)
	{
		psAccess = &pcContext->masAccesses[pcContext->muiAccesses];
		psAccess->uiAddress = uiAddress;
		psAccess->uiValue = uiValue;
		psAccess->bRead = true;
	}
	pcContext->muiAccesses++;
	return uiValue;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816StepWrite(void* pvContext, uint32 uiAddress, uint8 uiValue)
{
	CTestFastW65C816StepContext*	pcContext;
	STestFastW65C816Access*			psAccess;

	pcContext = (CTestFastW65C816StepContext*)pvContext;
	pcContext->SetByte(uiAddress, uiValue);
	if (pcContext->muiAccesses < TEST_FAST_W65C816_MAX_ACCESSES)
	{
		psAccess = &pcContext->masAccesses[pcContext->muiAccesses];
		psAccess->uiAddress = uiAddress;
		psAccess->uiValue = uiValue;
		psAccess->bRead = false;
	}
	pcContext->muiAccesses++;
}


//////////////////////////////////////////////////////////////////////////
//
// The expected cycles with VDA, VPA or VPB against the accesses made.
//
//////////////////////////////////////////////////////////////////////////
static bool TestFastW65C816StepCompareAccesses(CChars* pszError, SSingleStepCycle* pasExpected, size uiExpected, CTestFastW65C816StepContext* pcContext)
{
	size					i;
	size					uiAccess;
	SSingleStepCycle*		psExpected;
	STestFastW65C816Access*	psActual;
	bool					bRead;

	uiAccess = 0;
	for (i = 0; i < uiExpected; i++)
	{
		psExpected = &pasExpected[i];
		if (!(psExpected->uiValid & SINGLE_STEP_ADDRESS_VALID) || !(psExpected->uiSignals & (SINGLE_STEP_VDA | SINGLE_STEP_VPA | SINGLE_STEP_VPB)))
		{
			continue;
		}

		bRead = (psExpected->uiSignals & SINGLE_STEP_READ) != 0;
		if (uiAccess >= pcContext->muiAccesses)
		{
			pszError->Append("cycle ");
			pszError->Append((int)i + 1);
			pszError->Append(" missing access ");
			TestSingleStepAppendHex(pszError, psExpected->uiAddress, 6);
			pszError->Append(bRead ? " read" : " write");
			return false;
		}

		psActual = &pcContext->masAccesses[uiAccess];
		if ((psActual->uiAddress != psExpected->uiAddress) || (psActual->bRead != bRead) || ((psExpected->uiValid & SINGLE_STEP_VALUE_VALID) && (psActual->uiValue != psExpected->uiValue)))
		{
			pszError->Append("cycle ");
			pszError->Append((int)i + 1);
			pszError->Append(" expected ");
			TestSingleStepAppendHex(pszError, psExpected->uiAddress, 6);
			pszError->Append(bRead ? " read " : " write ");
			TestSingleStepAppendHex(pszError, psExpected->uiValue, 2);
			pszError->Append(" actual ");
			TestSingleStepAppendHex(pszError, psActual->uiAddress, 6);
			pszError->Append(psActual->bRead ? " read " : " write ");
			TestSingleStepAppendHex(pszError, psActual->uiValue, 2);
			return false;
		}
		uiAccess++;
	}

	if (uiAccess != pcContext->muiAccesses)
	{
		pszError->Append("extra access ");
		TestSingleStepAppendHex(pszError, pcContext->masAccesses[uiAccess].uiAddress, 6);
		pszError->Append(pcContext->masAccesses[uiAccess].bRead ? " read" : " write");
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestFastW65C816StepCompareState(CChars* pszError, SSingleStepState* psExpected, CFastW65C816* pcFast, CTestFastW65C816StepContext* pcContext)
{
	CSingleStepReader	cReader;
	uint16				i;
	uint32				uiAddress;
	uint8				uiValue;

	if (!TestSingleStepCompareRegister(pszError, "E", psExpected->uiE, pcFast->IsEmulation() ? 1 : 0, 1)) return false;
	if (!TestSingleStepCompareRegister(pszError, "P", psExpected->uiP, pcFast->GetP(), 2)) return false;
	if (!TestSingleStepCompareRegister(pszError, "PBR", psExpected->uiPBR, pcFast->GetProgramBank(), 2)) return false;
	if (!TestSingleStepCompareRegister(pszError, "PC", psExpected->uiPC, pcFast->GetProgramCounter(), 4)) return false;
	if (!TestSingleStepCompareRegister(pszError, "A", psExpected->uiA, pcFast->GetC(), 4)) return false;
	if (!TestSingleStepCompareRegister(pszError, "X", psExpected->uiX, pcFast->GetX(), 4)) return false;
	if (!TestSingleStepCompareRegister(pszError, "Y", psExpected->uiY, pcFast->GetY(), 4)) return false;
	if (!TestSingleStepCompareRegister(pszError, "S", psExpected->uiS, pcFast->GetS(), 4)) return false;
	if (!TestSingleStepCompareRegister(pszError, "D", psExpected->uiD, pcFast->GetD(), 4)) return false;
	if (!TestSingleStepCompareRegister(pszError, "DBR", psExpected->uiDBR, pcFast->GetDataBank(), 2)) return false;

	cReader.Init(psExpected->puiRam);
	for (i = 0; i < psExpected->uiRamCount; i++)
	{
		uiAddress = cReader.ReadAddress();
		uiValue = cReader.ReadByte();
		if (pcContext->GetByte(uiAddress) != uiValue)
		{
			pszError->Append("ram ");
			TestSingleStepAppendHex(pszError, uiAddress, 6);
			pszError->Append(" expected ");
			TestSingleStepAppendHex(pszError, uiValue, 2);
			pszError->Append(" actual ");
			TestSingleStepAppendHex(pszError, pcContext->GetByte(uiAddress), 2);
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestFastW65C816StepRunTest(CSingleStepReader* pcReader, CChars* pszError, uint8 uiOpcode, CTestFastW65C816StepContext* pcContext)
{
	SSingleStepState	sInitial;
	SSingleStepState	sFinal;
	SSingleStepCycle	asExpected[SINGLE_STEP_MAX_CYCLES];
	uint16				uiCycles;
	uint16				i;
	CFastW65C816			cFast;
	CSingleStepReader	cRam;
	uint32				uiAddress;
	uint64				uiFastCycles;
	bool				bPassed;
	bool				bWaitOrStop;

	bWaitOrStop = (uiOpcode == WAI_Implied) || (uiOpcode == STP_Implied);
	TestSingleStepReadState(pcReader, &sInitial);
	TestSingleStepReadState(pcReader, &sFinal);
	uiCycles = pcReader->ReadShort();
	for (i = 0; i < uiCycles; i++)
	{
		if (i < SINGLE_STEP_MAX_CYCLES)
		{
			asExpected[i].uiAddress = pcReader->ReadAddress();
			asExpected[i].uiValue = pcReader->ReadByte();
			asExpected[i].uiSignals = pcReader->ReadByte();
			asExpected[i].uiValid = pcReader->ReadByte();
		}
		else
		{
			pcReader->Skip(6);
		}
	}
	if (uiCycles > SINGLE_STEP_MAX_CYCLES)
	{
		pszError->Append("too many cycles");
		return false;
	}

	pcContext->Init();
	pcContext->muiAccesses = 0;
	cRam.Init(sInitial.puiRam);
	for (i = 0; i < sInitial.uiRamCount; i++)
	{
		uiAddress = cRam.ReadAddress();
		pcContext->SetByte(uiAddress, cRam.ReadByte());
	}

	cFast.Init(TestFastW65C816StepRead, TestFastW65C816StepWrite, pcContext, NULL, 0);
	cFast.TestSetP(sInitial.uiP, sInitial.uiE != 0);
	cFast.TestSetC(sInitial.uiA);
	cFast.TestSetX(sInitial.uiX);
	cFast.TestSetY(sInitial.uiY);
	cFast.TestSetS(sInitial.uiS);
	cFast.TestSetD(sInitial.uiD);
	cFast.TestSetDataBank(sInitial.uiDBR);
	cFast.TestSetProgramCounter(sInitial.uiPBR, sInitial.uiPC);

	//A block move is a Step for each byte, the tests run it until C reaches FFFF.
	uiFastCycles = cFast.NumCycles();
	do
	{
		cFast.Step();
	}
	while (((uiOpcode == MVN_BlockMove) || (uiOpcode == MVP_BlockMove)) && (cFast.GetProgramCounter() == sInitial.uiPC) && (cFast.NumCycles() - uiFastCycles < uiCycles));
	uiFastCycles = cFast.NumCycles() - uiFastCycles;

	bPassed = TestFastW65C816StepCompareAccesses(pszError, asExpected, uiCycles, pcContext);
	if (bPassed && !bWaitOrStop && (uiFastCycles != uiCycles))
	{
		pszError->Append("cycles expected ");
		pszError->Append((int)uiCycles);
		pszError->Append(" actual ");
		pszError->Append((int)uiFastCycles);
		bPassed = false;
	}
	if (bPassed)
	{
		bPassed = TestFastW65C816StepCompareState(pszError, &sFinal, &cFast, pcContext);
	}

	if (!bPassed)
	{
		pszError->Append("\n  initial E.");
		TestSingleStepAppendHex(pszError, sInitial.uiE, 1);
		pszError->Append(" P.");
		TestSingleStepAppendHex(pszError, sInitial.uiP, 2);
		pszError->Append(" PC.");
		TestSingleStepAppendHex(pszError, sInitial.uiPBR, 2);
		pszError->Append(":");
		TestSingleStepAppendHex(pszError, sInitial.uiPC, 4);
		pszError->Append(" S.");
		TestSingleStepAppendHex(pszError, sInitial.uiS, 4);
		pszError->Append(" D.");
		TestSingleStepAppendHex(pszError, sInitial.uiD, 4);
		pszError->Append(" X.");
		TestSingleStepAppendHex(pszError, sInitial.uiX, 4);
		pszError->Append(" Y.");
		TestSingleStepAppendHex(pszError, sInitial.uiY, 4);
	}

	cFast.Kill();
	pcContext->Kill();
	return bPassed;
}


//////////////////////////////////////////////////////////////////////////
//
// One assert per file: "xx.n: 200/200" or the first failure.
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816StepFile(char* szName, uint8 uiOpcode, CTestFastW65C816StepContext* pcContext)
{
	CChars				szFilename;
	CChars				szExpected;
	CChars				szActual;
	CChars				szError;
	CChars				szTestError;
	CFileUtil			cFileUtil;
	CDiskFile			cDisk;
	CFileBasic			cFile;
	uint8*				puiData;
	size				uiSize;
	CSingleStepReader	cReader;
	uint16				uiTests;
	uint16				i;
	uint16				uiPassed;
	uint16				uiFirstFailure;

	szFilename.Init();
	cFileUtil.CurrentDirectory(&szFilename);
	cFileUtil.AppendToPath(&szFilename, "Input");
	cFileUtil.AppendToPath(&szFilename, "SingleStep");
	cFileUtil.AppendToPath(&szFilename, szName);
	szFilename.Append(".bin");

	cDisk.Init(szFilename);
	cFile.Init(&cDisk);
	if (!cFile.Open(EFM_Read))
	{
		cFile.Kill();
		cDisk.Kill();
		szActual.Init(szName);
		szActual.Append(": missing ");
		szActual.Append(szFilename);
		AssertString(szName, szActual.Text());
		szActual.Kill();
		szFilename.Kill();
		return;
	}

	uiSize = (size)cDisk.Size();
	puiData = (uint8*)malloc(uiSize);
	cFile.Read(puiData, uiSize, 1);
	cFile.Close();
	cFile.Kill();
	cDisk.Kill();

	cReader.Init(puiData);
	cReader.Skip(4);
	cReader.ReadShort();
	uiTests = cReader.ReadShort();

	uiPassed = 0;
	uiFirstFailure = 0;
	szError.Init();
	szTestError.Init();
	for (i = 0; i < uiTests; i++)
	{
		szTestError.Clear();
		if (TestFastW65C816StepRunTest(&cReader, &szTestError, uiOpcode, pcContext))
		{
			uiPassed++;
		}
		else if (uiFirstFailure == 0)
		{
			uiFirstFailure = i + 1;
			szError.Append(szTestError);
		}
	}
	szTestError.Kill();
	free(puiData);

	szExpected.Init(szName);
	szExpected.Append(": ");
	szExpected.Append((int)uiTests);
	szExpected.Append('/');
	szExpected.Append((int)uiTests);

	szActual.Init(szName);
	szActual.Append(": ");
	szActual.Append((int)uiPassed);
	szActual.Append('/');
	szActual.Append((int)uiTests);
	if (uiPassed != uiTests)
	{
		szActual.Append(" first failure test ");
		szActual.Append((int)uiFirstFailure);
		szActual.Append(": ");
		szActual.Append(szError);
	}
	AssertString(szExpected.Text(), szActual.Text());

	szError.Kill();
	szActual.Kill();
	szExpected.Kill();
	szFilename.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFastW65C816SingleStep(void)
{
	int								iOpcode;
	char							szName[8];
	CTestFastW65C816StepContext*	pcContext;

	pcContext = (CTestFastW65C816StepContext*)malloc(sizeof(CTestFastW65C816StepContext));
	for (iOpcode = 0; iOpcode < 256; iOpcode++)
	{
		snprintf(szName, sizeof(szName), "%02x.n", iOpcode);
		TestFastW65C816StepFile(szName, (uint8)iOpcode, pcContext);
		snprintf(szName, sizeof(szName), "%02x.e", iOpcode);
		TestFastW65C816StepFile(szName, (uint8)iOpcode, pcContext);
	}
	free(pcContext);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint64 TestFastW65C816Random(uint64* puiSeed)
{
	//xorshift64*.
	*puiSeed ^= *puiSeed >> 12;
	*puiSeed ^= *puiSeed << 25;
	*puiSeed ^= *puiSeed >> 27;
	return *puiSeed * 0x2545F4914F6CDD1DULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Any value, small values or edge values.
//
//////////////////////////////////////////////////////////////////////////
static uint16 TestFastW65C816RandomRegister(uint64* puiSeed)
{
	static uint16	auiEdges[8] = { 0, 0xFFFF, 0x8000, 0x7FFF, 0x80, 0xFF, 0x7F, 0x100 };
	uint64			uiRandom;

	uiRandom = TestFastW65C816Random(puiSeed);
	switch (uiRandom & 3)
	{
	case 0:
	case 1:
		return (uint16)(uiRandom >> 16);
	case 2:
		return (uint16)((uiRandom >> 16) & 0x1F);
	default:
		return auiEdges[(uiRandom >> 16) & 7];
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The simulator's memory.  Every cycle is counted, memory only answers VDA, VPA or VPB.
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816FuzzTickHigh(CW65C816Meta* pcMPU, void* pvMemory)
{
	STestFastW65C816FuzzMemory*	psMemory;
	uint32						uiAddress;

	psMemory = (STestFastW65C816FuzzMemory*)pvMemory;
	psMemory->muiCycles++;
	if (!pcMPU->GetVPA()->IsHigh() && !pcMPU->GetVDA()->IsHigh() && !pcMPU->GetVPB()->IsLow())
	{
		return;
	}

	uiAddress = pcMPU->GetAddress()->Get() & (TEST_FAST_W65C816_FUZZ_SIZE - 1);
	if (pcMPU->GetRWB()->IsHigh())
	{
		pcMPU->GetData()->Set(psMemory->mauiBytes[uiAddress]);
	}
	else
	{
		psMemory->mauiBytes[uiAddress] = (uint8)pcMPU->GetData()->Get();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816FuzzTickLow(CW65C816Meta* pcMPU, void* pvMemory)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 TestFastW65C816FuzzRead(void* pvMemory, uint32 uiAddress)
{
	return ((STestFastW65C816FuzzMemory*)pvMemory)->mauiBytes[uiAddress & (TEST_FAST_W65C816_FUZZ_SIZE - 1)];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816FuzzWrite(void* pvMemory, uint32 uiAddress, uint8 uiValue)
{
	((STestFastW65C816FuzzMemory*)pvMemory)->mauiBytes[uiAddress & (TEST_FAST_W65C816_FUZZ_SIZE - 1)] = uiValue;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816AppendState(CChars* psz, CW65C816* pcSim)
{
	uint64	uiValue;

	psz->Append(" C 0x");
	uiValue = pcSim->GetC();
	psz->AppendHexHiLo(&uiValue, 2);
	psz->Append(" X 0x");
	uiValue = pcSim->GetX();
	psz->AppendHexHiLo(&uiValue, 2);
	psz->Append(" Y 0x");
	uiValue = pcSim->GetY();
	psz->AppendHexHiLo(&uiValue, 2);
	psz->Append(" S 0x");
	uiValue = pcSim->GetStackPointer16Bit();
	psz->AppendHexHiLo(&uiValue, 2);
	psz->Append(" D 0x");
	uiValue = pcSim->GetDirectPage();
	psz->AppendHexHiLo(&uiValue, 2);
	psz->Append(" DBR 0x");
	uiValue = pcSim->GetDataBank();
	psz->AppendHexHiLo(&uiValue, 1);
	psz->Append(" PC 0x");
	uiValue = pcSim->GetProgramCounter()->GetBank();
	psz->AppendHexHiLo(&uiValue, 1);
	psz->Append(":");
	uiValue = pcSim->GetProgramCounter()->GetOffset();
	psz->AppendHexHiLo(&uiValue, 2);
	psz->Append(" P 0x");
	uiValue = pcSim->GetProcessorRegisterValue();
	psz->AppendHexHiLo(&uiValue, 1);
	psz->Append(pcSim->IsEmulation() ? " E" : " N");
}


//////////////////////////////////////////////////////////////////////////
//
// Both start an instruction at the same random state.
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816SetState(CW65C816Meta* pcMeta, CFastW65C816* pcFast, uint64* puiSeed, bool bEmulation, uint8 uiProgramBank, uint16 uiCode)
{
	CW65C816*	pcSim;
	uint8		uiP;
	uint16		uiC;
	uint16		uiX;
	uint16		uiY;
	uint16		uiS;
	uint16		uiD;
	uint8		uiDataBank;
	uint64		uiRandom;

	pcSim = pcMeta->GetMPU();
	uiRandom = TestFastW65C816Random(puiSeed);
	uiP = (uint8)uiRandom;
	uiDataBank = (uint8)(uiRandom >> 8);
	uiC = TestFastW65C816RandomRegister(puiSeed);
	uiX = TestFastW65C816RandomRegister(puiSeed);
	uiY = TestFastW65C816RandomRegister(puiSeed);
	uiS = TestFastW65C816RandomRegister(puiSeed);
	uiD = TestFastW65C816RandomRegister(puiSeed);
	if ((uiRandom >> 16) & 1)
	{
		uiD &= 0xFF00;
	}
	if (bEmulation)
	{
		uiS = (uint16)(0x100 | (uiS & 0xFF));
		uiP |= STATUS_ACCUMULATOR_WIDTH | STATUS_INDEX_WIDTH;
	}
	if (uiP & STATUS_INDEX_WIDTH)
	{
		uiX &= 0xFF;
		uiY &= 0xFF;
	}

	pcSim->TestSetProcessorStatus(uiP, bEmulation);
	pcSim->TestSetC(uiC);
	pcSim->TestSetX(uiX);
	pcSim->TestSetY(uiY);
	pcSim->TestSetStackPointer(uiS);
	pcSim->TestSetDirectPage(uiD);
	pcSim->TestSetDataBank(uiDataBank);
	pcSim->TestSetProgramCounter(uiProgramBank, uiCode);
	pcSim->TestStartInstruction();
	pcMeta->TestTickCycle();

	pcFast->TestSetP(uiP, bEmulation);
	pcFast->TestSetC(uiC);
	pcFast->TestSetX(uiX);
	pcFast->TestSetY(uiY);
	pcFast->TestSetS(uiS);
	pcFast->TestSetD(uiD);
	pcFast->TestSetDataBank(uiDataBank);
	pcFast->TestSetProgramCounter(uiProgramBank, uiCode);
}


//////////////////////////////////////////////////////////////////////////
//
// Every opcode in native and emulation mode from random states, for a few steps (the instructions after
// it are random too).  With bFlat CFastW65C816 reads and writes bank 0 directly, otherwise it goes through
// the callbacks for everything.
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816Fuzz(bool bFlat, uint64 uiSeed)
{
	STestFastW65C816FuzzMemory*	psSimMemory;
	STestFastW65C816FuzzMemory*	psFastMemory;
	CW65C816Meta				cMeta;
	CFastW65C816					cFast;
	CW65C816*					pcSim;
	uint32						uiOpcode;
	uint32						uiTrial;
	uint16						uiCode;
	uint8						uiProgramBank;
	size						i;
	size						uiStep;
	bool						bEmulation;
	bool						bSim;
	bool						bFast;
	CChars						sz;
	CChars						szWhere;
	CChars						szBefore;
	uint8						uiExecuted;
	uint64						uiFastCycles;
	size						uiSteps;

	psSimMemory = (STestFastW65C816FuzzMemory*)malloc(sizeof(STestFastW65C816FuzzMemory));
	psFastMemory = (STestFastW65C816FuzzMemory*)malloc(sizeof(STestFastW65C816FuzzMemory));

	uiSteps = 0;
	for (uiOpcode = 0; uiOpcode < 0x200; uiOpcode++)
	{
		bEmulation = (uiOpcode & 0x100) != 0;
		for (uiTrial = 0; uiTrial < TEST_FAST_W65C816_FUZZ_TRIALS; uiTrial++)
		{
			for (i = 0; i < TEST_FAST_W65C816_FUZZ_SIZE; i += 8)
			{
				*((uint64*)&psSimMemory->mauiBytes[i]) = TestFastW65C816Random(&uiSeed);
			}
			uiCode = (uint16)TestFastW65C816Random(&uiSeed);
			uiProgramBank = (uiTrial & 1) ? (uint8)TestFastW65C816Random(&uiSeed) : 0;
			psSimMemory->mauiBytes[uiCode] = (uint8)uiOpcode;
			memcpy(psFastMemory->mauiBytes, psSimMemory->mauiBytes, TEST_FAST_W65C816_FUZZ_SIZE);

			//New processors for each trial, the simulator starts between instructions.
			if (bFlat)
			{
				cFast.Init(TestFastW65C816FuzzRead, TestFastW65C816FuzzWrite, psFastMemory, psFastMemory->mauiBytes, TEST_FAST_W65C816_FUZZ_SIZE);
			}
			else
			{
				cFast.Init(TestFastW65C816FuzzRead, TestFastW65C816FuzzWrite, psFastMemory, NULL, 0);
			}
			cMeta.Init(TestFastW65C816FuzzTickHigh, TestFastW65C816FuzzTickLow, psSimMemory);
			cMeta.GetRESB()->Set(true);
			pcSim = cMeta.GetMPU();
			TestFastW65C816SetState(&cMeta, &cFast, &uiSeed, bEmulation, uiProgramBank, uiCode);

			for (uiStep = 0; uiStep < TEST_FAST_W65C816_FUZZ_STEPS; uiStep++)
			{
				psSimMemory->muiCycles = 0;
				uiExecuted = psSimMemory->mauiBytes[pcSim->GetProgramCounter()->GetOffset()];
				szBefore.Init(" before:");
				TestFastW65C816AppendState(&szBefore, pcSim);
				uiFastCycles = cFast.NumCycles();
				bSim = cMeta.TickInstruction();
				bFast = cFast.Step();
				uiFastCycles = cFast.NumCycles() - uiFastCycles;
				uiSteps++;

				sz.Init();
				cFast.AppendDifferences(pcSim, &sz);
				AppendSimulatorDifference(&sz, "Running", bSim, bFast);
				AppendSimulatorDifference(&sz, "Cycles", psSimMemory->muiCycles, uiFastCycles);
				if (memcmp(psSimMemory->mauiBytes, psFastMemory->mauiBytes, TEST_FAST_W65C816_FUZZ_SIZE) != 0)
				{
					sz.Append(" Memory differs");
				}
				if (!sz.Empty())
				{
					szWhere.Init("Opcode 0x");
					szWhere.AppendHexHiLo(&uiOpcode, 2);
					szWhere.Append(" trial ");
					szWhere.Append((int)uiTrial);
					szWhere.Append(" step ");
					szWhere.Append((int)uiStep);
					szWhere.Append(" ran 0x");
					szWhere.AppendHexHiLo(&uiExecuted, 1);
					sz.Insert(0, &szWhere);
					sz.Append(szBefore);
					szWhere.Kill();
				}
				if (TestFastW65C816Failed(&sz))
				{
					uiStep = TEST_FAST_W65C816_FUZZ_STEPS;
				}
				sz.Kill();
				szBefore.Kill();

				if (!bSim || !bFast || cFast.IsWaiting())
				{
					break;
				}
			}
			cMeta.Kill();
			cFast.Kill();
		}
	}
	AssertSize(0, gsTestFastW65C816Failures);
	AssertTrue(uiSteps > 0x200 * TEST_FAST_W65C816_FUZZ_TRIALS);

	free(psFastMemory);
	free(psSimMemory);
}


//////////////////////////////////////////////////////////////////////////
//
// One step on both, with IRQB and NMIB as given before it.  Returns false if they differ.
//
//////////////////////////////////////////////////////////////////////////
static bool TestFastW65C816InterruptStep(CW65C816Meta* pcMeta, CFastW65C816* pcFast, STestFastW65C816FuzzMemory* psSimMemory, STestFastW65C816FuzzMemory* psFastMemory, bool bIrqLow, bool bNmiLow, size uiStep)
{
	bool	bSim;
	bool	bFast;
	uint64	uiFastCycles;
	CChars	sz;
	CChars	szWhere;
	bool	bFailed;

	pcMeta->GetIRQB()->Set(!bIrqLow);
	pcMeta->GetNMIB()->Set(!bNmiLow);
	pcFast->SetIRQ(bIrqLow);
	pcFast->SetNMI(bNmiLow);

	psSimMemory->muiCycles = 0;
	uiFastCycles = pcFast->NumCycles();
	bSim = pcMeta->TickInstruction();
	bFast = pcFast->Step();
	uiFastCycles = pcFast->NumCycles() - uiFastCycles;

	sz.Init();
	pcFast->AppendDifferences(pcMeta->GetMPU(), &sz);
	AppendSimulatorDifference(&sz, "Running", bSim, bFast);
	AppendSimulatorDifference(&sz, "Cycles", psSimMemory->muiCycles, uiFastCycles);
	if (memcmp(psSimMemory->mauiBytes, psFastMemory->mauiBytes, TEST_FAST_W65C816_FUZZ_SIZE) != 0)
	{
		sz.Append(" Memory differs");
	}
	if (!sz.Empty())
	{
		szWhere.Init("Interrupt step ");
		szWhere.Append((int)uiStep);
		sz.Insert(0, &szWhere);
		szWhere.Kill();
	}
	bFailed = TestFastW65C816Failed(&sz);
	sz.Kill();
	return !bFailed;
}


//////////////////////////////////////////////////////////////////////////
//
// IRQ, NMI, BRK, COP, RTI and WAI in native and emulation mode, with the inputs changed between steps.
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816Interrupts(bool bEmulation)
{
	STestFastW65C816FuzzMemory*	psSimMemory;
	STestFastW65C816FuzzMemory*	psFastMemory;
	CW65C816Meta				cMeta;
	CFastW65C816					cFast;
	uint8*						puiCode;
	uint8*						puiHandler;
	size						uiStep;
	size						i;
	bool						bIrq;
	bool						bNmi;
	static uint8				auiProgram[] = {
		0x58,				//CLI
		0xEA,				//NOP
		0xEA,				//NOP
		0xEA,				//NOP
		0x00, 0x11,			//BRK
		0x02, 0x22,			//COP
		0xCB,				//WAI
		0xEA,				//NOP
		0x78,				//SEI
		0xCB,				//WAI
		0xEA,				//NOP
		0x58,				//CLI
		0xEA,				//NOP
		0xEA,				//NOP
		0xEA,				//NOP
		0x80, 0xED };		//BRA to the first NOP
	static uint8				auiHandler[] = {
		0xE8,				//INX
		0x48,				//PHA
		0x68,				//PLA
		0x40 };				//RTI

	psSimMemory = (STestFastW65C816FuzzMemory*)malloc(sizeof(STestFastW65C816FuzzMemory));
	psFastMemory = (STestFastW65C816FuzzMemory*)malloc(sizeof(STestFastW65C816FuzzMemory));
	memset(psSimMemory->mauiBytes, 0xEA, TEST_FAST_W65C816_FUZZ_SIZE);
	puiCode = &psSimMemory->mauiBytes[0x1000];
	puiHandler = &psSimMemory->mauiBytes[0x2000];
	memcpy(puiCode, auiProgram, sizeof(auiProgram));
	memcpy(puiHandler, auiHandler, sizeof(auiHandler));
	for (i = 0xFFE0; i < 0x10000; i += 2)
	{
		psSimMemory->mauiBytes[i] = 0x00;
		psSimMemory->mauiBytes[i + 1] = 0x20;
	}
	memcpy(psFastMemory->mauiBytes, psSimMemory->mauiBytes, TEST_FAST_W65C816_FUZZ_SIZE);

	cMeta.Init(TestFastW65C816FuzzTickHigh, TestFastW65C816FuzzTickLow, psSimMemory);
	cMeta.GetRESB()->Set(true);
	cFast.Init(TestFastW65C816FuzzRead, TestFastW65C816FuzzWrite, psFastMemory, psFastMemory->mauiBytes, TEST_FAST_W65C816_FUZZ_SIZE);

	cMeta.GetMPU()->TestSetProcessorStatus(STATUS_INTERRUPT_DISABLE | STATUS_ACCUMULATOR_WIDTH | STATUS_INDEX_WIDTH, bEmulation);
	cMeta.GetMPU()->TestSetStackPointer(0x1F0);
	cMeta.GetMPU()->TestSetProgramCounter(0, 0x1000);
	cMeta.GetMPU()->TestStartInstruction();
	cMeta.TestTickCycle();
	cFast.TestSetP(STATUS_INTERRUPT_DISABLE | STATUS_ACCUMULATOR_WIDTH | STATUS_INDEX_WIDTH, bEmulation);
	cFast.TestSetS(0x1F0);
	cFast.TestSetProgramCounter(0, 0x1000);

	//IRQ held low over the NOPs, released by the handler's PLA; NMI pulsed; WAI woken by IRQ with I clear
	//and with I set.  NMI held low is taken once (steps 50 to 61), wakes WAI (80) and then leaves the next WAI
	//waiting until it falls again (110).
	for (uiStep = 0; uiStep < 128; uiStep++)
	{
		bIrq = ((uiStep >= 2) && (uiStep < 4)) || ((uiStep >= 14) && (uiStep < 16)) || ((uiStep >= 24) && (uiStep < 26)) || ((uiStep >= 40) && (uiStep < 41));
		bNmi = (uiStep == 8) || (uiStep == 30) || ((uiStep >= 50) && (uiStep < 62)) || ((uiStep >= 80) && (uiStep < 100)) || ((uiStep >= 110) && (uiStep < 113));
		if (!TestFastW65C816InterruptStep(&cMeta, &cFast, psSimMemory, psFastMemory, bIrq, bNmi, uiStep))
		{
			break;
		}
	}

	cFast.Kill();
	cMeta.Kill();
	free(psFastMemory);
	free(psSimMemory);
}


//Run's memory: the flat block, with a write to TEST_FAST_W65C816_RUN_IRQ (a hole) setting IRQB from inside an
//instruction (low for a non-zero byte).
#define TEST_FAST_W65C816_RUN_IRQ	0x3000
struct STestFastW65C816RunContext
{
	uint8*			puiMemory;
	CFastW65C816*	pcFast;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 TestFastW65C816RunRead(void* pvContext, uint32 uiAddress)
{
	STestFastW65C816RunContext*	psContext;

	psContext = (STestFastW65C816RunContext*)pvContext;
	if (uiAddress < TEST_FAST_W65C816_FUZZ_SIZE)
	{
		return psContext->puiMemory[uiAddress];
	}
	return 0xFF;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816RunWrite(void* pvContext, uint32 uiAddress, uint8 uiValue)
{
	STestFastW65C816RunContext*	psContext;

	psContext = (STestFastW65C816RunContext*)pvContext;
	if (uiAddress == TEST_FAST_W65C816_RUN_IRQ)
	{
		psContext->pcFast->SetIRQ(uiValue != 0);
	}
	else if (uiAddress < TEST_FAST_W65C816_FUZZ_SIZE)
	{
		psContext->puiMemory[uiAddress] = uiValue;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcRun (after a Run) and pcStep (after as many Steps) are the same.
//
//////////////////////////////////////////////////////////////////////////
static bool TestFastW65C816RunSame(CFastW65C816* pcStep, CFastW65C816* pcRun, uint8* puiStepMemory, uint8* puiRunMemory, size uiStepped, size uiRun, size uiChunk)
{
	CChars	sz;
	CChars	szWhere;
	bool	bFailed;

	sz.Init();
	AppendSimulatorDifference(&sz, "Steps", uiStepped, uiRun);
	AppendSimulatorDifference(&sz, "C", pcStep->GetC(), pcRun->GetC());
	AppendSimulatorDifference(&sz, "X", pcStep->GetX(), pcRun->GetX());
	AppendSimulatorDifference(&sz, "Y", pcStep->GetY(), pcRun->GetY());
	AppendSimulatorDifference(&sz, "S", pcStep->GetS(), pcRun->GetS());
	AppendSimulatorDifference(&sz, "D", pcStep->GetD(), pcRun->GetD());
	AppendSimulatorDifference(&sz, "DBR", pcStep->GetDataBank(), pcRun->GetDataBank());
	AppendSimulatorDifference(&sz, "PC", pcStep->GetProgramAddress(), pcRun->GetProgramAddress());
	AppendSimulatorDifference(&sz, "P", pcStep->GetP(), pcRun->GetP());
	AppendSimulatorDifference(&sz, "E", pcStep->IsEmulation(), pcRun->IsEmulation());
	AppendSimulatorDifference(&sz, "Stopped", pcStep->IsStopped(), pcRun->IsStopped());
	AppendSimulatorDifference(&sz, "Waiting", pcStep->IsWaiting(), pcRun->IsWaiting());
	AppendSimulatorDifference(&sz, "Cycles", pcStep->NumCycles(), pcRun->NumCycles());
	AppendSimulatorDifference(&sz, "AtBreakpoint", pcStep->IsAtBreakpoint(), pcRun->IsAtBreakpoint());
	if (memcmp(puiStepMemory, puiRunMemory, TEST_FAST_W65C816_FUZZ_SIZE) != 0)
	{
		sz.Append(" Memory differs");
	}
	if (!sz.Empty())
	{
		szWhere.Init("Run chunk ");
		szWhere.Append((int)uiChunk);
		szWhere.Append(" (\"simulator\" is Step)");
		sz.Insert(0, &szWhere);
		szWhere.Kill();
	}
	bFailed = TestFastW65C816Failed(&sz);
	sz.Kill();
	return !bFailed;
}


//////////////////////////////////////////////////////////////////////////
//
// Run does what as many Steps do: interrupts taken (IRQB set by an instruction's own write and between Runs,
// NMIB pulsed), IRQB low while I is set, BRK, COP, WAI and STP.  Runs of different lengths start and end
// anywhere in that.  With bBreakpoints, Run and Step both return at breakpoints in the program and the
// interrupt handler (a disabled one is passed).
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816Run(bool bEmulation, bool bStop, bool bBreakpoints)
{
	uint8*						puiStepMemory;
	uint8*						puiRunMemory;
	STestFastW65C816RunContext	sStepContext;
	STestFastW65C816RunContext	sRunContext;
	CFastW65C816					cStep;
	CFastW65C816					cRun;
	size						uiChunk;
	size						uiLength;
	size						uiStepped;
	size						uiRun;
	size						uiBreaks;
	size						i;
	static size					auiLengths[] = { 1, 2, 3, 5, 8, 13, 1, 4, 7, 21, 2, 6 };
	static uint8				auiProgram[] = {
		0x58,				//CLI
		0xA9, 0x01,			//LDA #1
		0x8D, 0x00, 0x30,	//STA $3000: IRQB low from the write
		0xEA,				//NOP
		0xEA,				//NOP
		0x00, 0x11,			//BRK
		0x02, 0x22,			//COP
		0xCB,				//WAI
		0xEA,				//NOP
		0x78,				//SEI
		0xA9, 0x01,			//LDA #1
		0x8D, 0x00, 0x30,	//STA $3000: IRQB low with I set
		0xEA,				//NOP
		0xA9, 0x00,			//LDA #0
		0x8D, 0x00, 0x30,	//STA $3000: IRQB high
		0x58,				//CLI
		0xEA,				//NOP
		0x80, 0xE8 };		//BRA to the first NOP
	static uint8				auiHandler[] = {
		0xE8,				//INX
		0xA9, 0x00,			//LDA #0
		0x8D, 0x00, 0x30,	//STA $3000: IRQB high
		0x40 };				//RTI
	static uint8				auiStop[] = {
		0xEA,				//NOP
		0xE8,				//INX
		0xDB };				//STP

	puiStepMemory = (uint8*)malloc(TEST_FAST_W65C816_FUZZ_SIZE);
	puiRunMemory = (uint8*)malloc(TEST_FAST_W65C816_FUZZ_SIZE);
	memset(puiStepMemory, 0xEA, TEST_FAST_W65C816_FUZZ_SIZE);
	if (bStop)
	{
		memcpy(&puiStepMemory[0x1000], auiStop, sizeof(auiStop));
	}
	else
	{
		memcpy(&puiStepMemory[0x1000], auiProgram, sizeof(auiProgram));
	}
	memcpy(&puiStepMemory[0x2000], auiHandler, sizeof(auiHandler));
	for (i = 0xFFE0; i < 0x10000; i += 2)
	{
		puiStepMemory[i] = 0x00;
		puiStepMemory[i + 1] = 0x20;
	}
	memcpy(puiRunMemory, puiStepMemory, TEST_FAST_W65C816_FUZZ_SIZE);

	sStepContext.puiMemory = puiStepMemory;
	sStepContext.pcFast = &cStep;
	sRunContext.puiMemory = puiRunMemory;
	sRunContext.pcFast = &cRun;
	cStep.Init(TestFastW65C816RunRead, TestFastW65C816RunWrite, &sStepContext, puiStepMemory, TEST_FAST_W65C816_FUZZ_SIZE);
	cRun.Init(TestFastW65C816RunRead, TestFastW65C816RunWrite, &sRunContext, puiRunMemory, TEST_FAST_W65C816_FUZZ_SIZE);
	cStep.SetHole(TEST_FAST_W65C816_RUN_IRQ, TEST_FAST_W65C816_RUN_IRQ + 1);
	cRun.SetHole(TEST_FAST_W65C816_RUN_IRQ, TEST_FAST_W65C816_RUN_IRQ + 1);
	cStep.TestSetP(STATUS_INTERRUPT_DISABLE | STATUS_ACCUMULATOR_WIDTH | STATUS_INDEX_WIDTH, bEmulation);
	cRun.TestSetP(STATUS_INTERRUPT_DISABLE | STATUS_ACCUMULATOR_WIDTH | STATUS_INDEX_WIDTH, bEmulation);
	cStep.TestSetS(0x1F0);
	cRun.TestSetS(0x1F0);
	cStep.TestSetProgramCounter(0, 0x1000);
	cRun.TestSetProgramCounter(0, 0x1000);
	if (bBreakpoints)
	{
		cStep.GetBreakpoints()->Add(0x1006, true);		//The first NOP, where BRA goes.
		cStep.GetBreakpoints()->Add(0x1007, false);
		cStep.GetBreakpoints()->Add(0x2000, true);		//The handler.
		cRun.GetBreakpoints()->Add(0x1006, true);
		cRun.GetBreakpoints()->Add(0x1007, false);
		cRun.GetBreakpoints()->Add(0x2000, true);
	}
	uiBreaks = 0;

	for (uiChunk = 0; uiChunk < 400; uiChunk++)
	{
		//Between Runs: IRQB low now and then (it wakes WAI with I set too), NMIB pulsed.
		if ((uiChunk % 7) == 3)
		{
			cStep.SetIRQ(true);
			cRun.SetIRQ(true);
		}
		cStep.SetNMI((uiChunk % 11) == 5);
		cRun.SetNMI((uiChunk % 11) == 5);

		uiLength = auiLengths[uiChunk % (sizeof(auiLengths) / sizeof(size))];
		for (uiStepped = 0; uiStepped < uiLength; )
		{
			uiStepped++;
			if (!cStep.Step())
			{
				if (cStep.IsAtBreakpoint())
				{
					uiStepped--;
				}
				break;
			}
		}
		uiRun = cRun.Run(uiLength);
		if (cRun.IsAtBreakpoint())
		{
			uiBreaks++;
		}

		if (!TestFastW65C816RunSame(&cStep, &cRun, puiStepMemory, puiRunMemory, uiStepped, uiRun, uiChunk))
		{
			break;
		}
	}
	if (bStop)
	{
		AssertTrue(cRun.IsStopped());
		AssertSize(1, cRun.Run(10));
	}
	else
	{
		AssertFalse(cRun.IsStopped());
		AssertTrue(cRun.GetX() > 10);
	}
	if (bBreakpoints && !bStop)
	{
		AssertTrue(uiBreaks > 10);
	}
	else
	{
		AssertSize(0, uiBreaks);
	}

	cRun.Kill();
	cStep.Kill();
	free(puiRunMemory);
	free(puiStepMemory);
}


//////////////////////////////////////////////////////////////////////////
//
// CBreakpoints on its own: enabled and disabled breakpoints, 32 bit
// addresses, and the counts.
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816Breakpoints(void)
{
	CBreakpoints	cBreakpoints;

	cBreakpoints.Init();
	AssertFalse(cBreakpoints.AnyEnabled());
	AssertFalse(cBreakpoints.Contains(0x1000));
	AssertFalse(cBreakpoints.IsEnabled(0x1000));
	AssertFalse(cBreakpoints.Remove(0x1000));
	AssertFalse(cBreakpoints.Enable(0x1000, true));
	cBreakpoints.EnableAll(true);
	AssertSize(0, cBreakpoints.NumBreakpoints());

	AssertTrue(cBreakpoints.Add(0x1000, true));
	AssertFalse(cBreakpoints.Add(0x1000, false));
	AssertTrue(cBreakpoints.IsEnabled(0x1000));
	AssertTrue(cBreakpoints.AnyEnabled());
	AssertTrue(cBreakpoints.IsEnabledNext(0x1000));
	AssertFalse(cBreakpoints.IsEnabledNext(0x1001));
	AssertFalse(cBreakpoints.Contains(0x011000));
	AssertFalse(cBreakpoints.Contains(0x01001000));

	AssertTrue(cBreakpoints.Add(0x12345678, false));
	AssertTrue(cBreakpoints.Contains(0x12345678));
	AssertFalse(cBreakpoints.IsEnabled(0x12345678));
	AssertFalse(cBreakpoints.Contains(0x12345679));
	AssertSize(2, cBreakpoints.NumBreakpoints());
	AssertSize(1, cBreakpoints.NumEnabled());

	AssertTrue(cBreakpoints.Enable(0x12345678, true));
	AssertTrue(cBreakpoints.Enable(0x12345678, true));
	AssertSize(2, cBreakpoints.NumEnabled());
	AssertTrue(cBreakpoints.IsEnabledNext(0x12345678));

	cBreakpoints.EnableAll(false);
	AssertFalse(cBreakpoints.AnyEnabled());
	AssertSize(0, cBreakpoints.NumEnabled());
	AssertSize(2, cBreakpoints.NumBreakpoints());
	AssertTrue(cBreakpoints.Contains(0x1000));
	AssertTrue(cBreakpoints.Contains(0x12345678));
	AssertFalse(cBreakpoints.IsEnabled(0x1000));

	cBreakpoints.EnableAll(true);
	AssertSize(2, cBreakpoints.NumEnabled());
	AssertTrue(cBreakpoints.IsEnabled(0x1000));
	AssertTrue(cBreakpoints.IsEnabled(0x12345678));

	AssertTrue(cBreakpoints.Enable(0x1000, false));
	AssertSize(1, cBreakpoints.NumEnabled());
	AssertTrue(cBreakpoints.Remove(0x1000));
	AssertFalse(cBreakpoints.Remove(0x1000));
	AssertSize(1, cBreakpoints.NumBreakpoints());
	AssertSize(1, cBreakpoints.NumEnabled());
	AssertTrue(cBreakpoints.Remove(0x12345678));
	AssertSize(0, cBreakpoints.NumBreakpoints());
	AssertSize(0, cBreakpoints.NumEnabled());
	AssertFalse(cBreakpoints.AnyEnabled());

	AssertTrue(cBreakpoints.Add(0xFFFFFFFF, true));
	AssertTrue(cBreakpoints.IsEnabledNext(0xFFFFFFFF));
	cBreakpoints.Clear();
	AssertSize(0, cBreakpoints.NumBreakpoints());
	AssertFalse(cBreakpoints.Contains(0xFFFFFFFF));
	AssertTrue(cBreakpoints.Add(0x2000, true));

	cBreakpoints.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Run and Step return before the instruction at a breakpoint and execute it
// next time.  Disabled breakpoints are kept and passed; the bank counts.
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816BreakpointRun(void)
{
	uint8*						puiMemory;
	STestFastW65C816RunContext	sContext;
	CFastW65C816					cFast;
	CBreakpoints*				pcBreakpoints;
	uint64						uiCycles;
	size						i;
	static uint8				auiLoop[] = {
		0xE8,				//INX
		0xE8,				//INX
		0xE8,				//INX
		0xC8,				//INY: the breakpoint
		0x80, 0xFA };		//BRA to the first INX

	puiMemory = (uint8*)malloc(TEST_FAST_W65C816_FUZZ_SIZE);
	memset(puiMemory, 0xEA, TEST_FAST_W65C816_FUZZ_SIZE);
	memcpy(&puiMemory[0x1000], auiLoop, sizeof(auiLoop));
	sContext.puiMemory = puiMemory;
	sContext.pcFast = &cFast;
	cFast.Init(TestFastW65C816RunRead, TestFastW65C816RunWrite, &sContext, puiMemory, TEST_FAST_W65C816_FUZZ_SIZE);
	cFast.TestSetP(STATUS_INTERRUPT_DISABLE | STATUS_ACCUMULATOR_WIDTH | STATUS_INDEX_WIDTH, true);
	cFast.TestSetS(0x1F0);
	cFast.TestSetX(0);
	cFast.TestSetY(0);
	cFast.TestSetProgramCounter(0, 0x1000);
	pcBreakpoints = cFast.GetBreakpoints();
	AssertTrue(pcBreakpoints->Add(0x1003, true));

	//Run stops before INY.
	AssertSize(3, cFast.Run(100));
	AssertTrue(cFast.IsAtBreakpoint());
	AssertInt(0x1003, cFast.GetProgramAddress());
	AssertInt(3, cFast.GetX());
	AssertInt(0, cFast.GetY());

	//And runs it next time, round the loop to it again.
	AssertSize(5, cFast.Run(100));
	AssertTrue(cFast.IsAtBreakpoint());
	AssertInt(0x1003, cFast.GetProgramAddress());
	AssertInt(6, cFast.GetX());
	AssertInt(1, cFast.GetY());

	//Step does the same.  Returning at the breakpoint takes no cycles.
	AssertTrue(cFast.Step());
	AssertFalse(cFast.IsAtBreakpoint());
	AssertInt(2, cFast.GetY());
	for (i = 0; i < 4; i++)
	{
		AssertTrue(cFast.Step());
	}
	uiCycles = cFast.NumCycles();
	AssertFalse(cFast.Step());
	AssertTrue(cFast.IsAtBreakpoint());
	AssertLong(uiCycles, cFast.NumCycles());
	AssertInt(0x1003, cFast.GetProgramAddress());
	AssertInt(9, cFast.GetX());
	AssertInt(2, cFast.GetY());

	//Disabled, it's kept and passed.  100 instructions is 20 times round, back to INY.
	AssertTrue(pcBreakpoints->Enable(0x1003, false));
	AssertSize(100, cFast.Run(100));
	AssertFalse(cFast.IsAtBreakpoint());
	AssertInt(0x1003, cFast.GetProgramAddress());
	AssertInt(22, cFast.GetY());
	AssertTrue(pcBreakpoints->Contains(0x1003));

	//Enabled again, with INY next.
	AssertTrue(pcBreakpoints->Enable(0x1003, true));
	AssertSize(0, cFast.Run(100));
	AssertTrue(cFast.IsAtBreakpoint());
	AssertInt(22, cFast.GetY());

	//The same address in another bank doesn't stop it.
	AssertTrue(pcBreakpoints->Remove(0x1003));
	AssertTrue(pcBreakpoints->Add(0x011003, true));
	AssertSize(100, cFast.Run(100));
	AssertFalse(cFast.IsAtBreakpoint());

	//Nor does a breakpoint at an operand.
	pcBreakpoints->Clear();
	AssertTrue(pcBreakpoints->Add(0x1005, true));
	AssertSize(100, cFast.Run(100));
	AssertFalse(cFast.IsAtBreakpoint());

	cFast.Kill();
	free(puiMemory);
}


//////////////////////////////////////////////////////////////////////////
//
// A breakpoint at MVN stops before the move, not before each byte.
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816BreakpointBlockMove(void)
{
	uint8*						puiMemory;
	STestFastW65C816RunContext	sContext;
	CFastW65C816					cFast;
	size						i;
	static uint8				auiMove[] = {
		0x54, 0x00, 0x00,	//MVN 00,00: the breakpoint
		0xDB };				//STP

	puiMemory = (uint8*)malloc(TEST_FAST_W65C816_FUZZ_SIZE);
	sContext.puiMemory = puiMemory;
	sContext.pcFast = &cFast;
	cFast.Init(TestFastW65C816RunRead, TestFastW65C816RunWrite, &sContext, puiMemory, TEST_FAST_W65C816_FUZZ_SIZE);
	AssertTrue(cFast.GetBreakpoints()->Add(0x1000, true));

	//Run, then Step.
	for (i = 0; i < 2; i++)
	{
		memset(puiMemory, 0xEA, TEST_FAST_W65C816_FUZZ_SIZE);
		memcpy(&puiMemory[0x1000], auiMove, sizeof(auiMove));
		puiMemory[0x40] = 0x11;
		puiMemory[0x41] = 0x22;
		puiMemory[0x42] = 0x33;
		cFast.Reset();
		cFast.TestSetP(STATUS_INTERRUPT_DISABLE | STATUS_ACCUMULATOR_WIDTH | STATUS_INDEX_WIDTH, true);
		cFast.TestSetS(0x1F0);
		cFast.TestSetC(2);
		cFast.TestSetX(0x40);
		cFast.TestSetY(0x80);
		cFast.TestSetProgramCounter(0, 0x1000);

		if (i == 0)
		{
			AssertSize(0, cFast.Run(100));
			AssertTrue(cFast.IsAtBreakpoint());
			AssertSize(4, cFast.Run(100));
		}
		else
		{
			AssertFalse(cFast.Step());
			AssertTrue(cFast.IsAtBreakpoint());
			AssertTrue(cFast.Step());
			AssertTrue(cFast.Step());
			AssertTrue(cFast.Step());
			AssertInt(0x1003, cFast.GetProgramAddress());
			AssertFalse(cFast.Step());
		}
		AssertFalse(cFast.IsAtBreakpoint());
		AssertTrue(cFast.IsStopped());
		AssertInt(0x11, puiMemory[0x80]);
		AssertInt(0x22, puiMemory[0x81]);
		AssertInt(0x33, puiMemory[0x82]);
	}

	cFast.Kill();
	free(puiMemory);
}


//////////////////////////////////////////////////////////////////////////
//
// A write to TEST_FAST_W65C816_SWITCH (a hole in the flat memory, so it
// reaches the callback) makes the processor use psContext's
// breakpoints (non-zero) or its own (zero), as a machine changing mode does.
//
//////////////////////////////////////////////////////////////////////////
#define TEST_FAST_W65C816_SWITCH		0xFFF0

struct STestFastW65C816SwitchContext
{
	uint8*			puiMemory;
	CFastW65C816*	pcFast;
	CBreakpoints*	pcOther;
};


static uint8 TestFastW65C816SwitchRead(void* pvContext, uint32 uiAddress)
{
	STestFastW65C816SwitchContext*	psContext;

	psContext = (STestFastW65C816SwitchContext*)pvContext;
	return (uiAddress < TEST_FAST_W65C816_FUZZ_SIZE) ? psContext->puiMemory[uiAddress] : 0xFF;
}


static void TestFastW65C816SwitchWrite(void* pvContext, uint32 uiAddress, uint8 uiValue)
{
	STestFastW65C816SwitchContext*	psContext;

	psContext = (STestFastW65C816SwitchContext*)pvContext;
	if (uiAddress == TEST_FAST_W65C816_SWITCH)
	{
		psContext->pcFast->UseBreakpoints((uiValue != 0) ? psContext->pcOther : NULL);
	}
	else if (uiAddress < TEST_FAST_W65C816_FUZZ_SIZE)
	{
		psContext->puiMemory[uiAddress] = uiValue;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Breakpoints chosen by UseBreakpoints from a callback, during a Run,
// count from the next instruction: from none (the loop that doesn't look
// addresses up) to a set with one just after the switch, which stops it
// there; and from a set with one to a set with none (no bank table), which
// doesn't stop it at the first set's.  With a second set (more) it stops
// at that set's too.
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816BreakpointSwitch(void)
{
	uint8*							puiMemory;
	STestFastW65C816SwitchContext	sContext;
	CFastW65C816						cFast;
	CBreakpoints					cOther;
	static uint8					auiSwitch[] = {
		0xA9, 0x01,			//$1000 LDA #1
		0x8D, 0xF0, 0xFF,	//$1002 STA $FFF0: the other breakpoints from here
		0xEA,				//$1005 NOP
		0xEA,				//$1006 NOP
		0xDB };				//$1007 STP

	puiMemory = (uint8*)malloc(TEST_FAST_W65C816_FUZZ_SIZE);
	sContext.puiMemory = puiMemory;
	sContext.pcFast = &cFast;
	sContext.pcOther = &cOther;
	cFast.Init(TestFastW65C816SwitchRead, TestFastW65C816SwitchWrite, &sContext, puiMemory, TEST_FAST_W65C816_FUZZ_SIZE);
	cFast.SetHole(TEST_FAST_W65C816_SWITCH, TEST_FAST_W65C816_SWITCH + 1);
	cOther.Init();

	//From its own (none) to the other's, which has one at the instruction after the switch.
	AssertTrue(cOther.Add(0x1005, true));
	memset(puiMemory, 0xEA, TEST_FAST_W65C816_FUZZ_SIZE);
	memcpy(&puiMemory[0x1000], auiSwitch, sizeof(auiSwitch));
	cFast.Reset();
	cFast.TestSetP(STATUS_INTERRUPT_DISABLE | STATUS_ACCUMULATOR_WIDTH | STATUS_INDEX_WIDTH, true);
	cFast.TestSetS(0x1F0);
	cFast.TestSetProgramCounter(0, 0x1000);
	AssertSize(2, cFast.Run(100));
	AssertTrue(cFast.IsAtBreakpoint());
	AssertInt(0x1005, cFast.GetProgramAddress());
	AssertTrue(cFast.GetUsedBreakpoints() == &cOther);
	AssertTrue(cFast.GetBreakpoints() != &cOther);
	AssertSize(3, cFast.Run(100));
	AssertTrue(cFast.IsStopped());

	//From its own (one after the switch) to the other's, now empty: it runs on to the stop.
	cOther.Clear();
	cFast.UseBreakpoints(NULL);
	AssertTrue(cFast.GetUsedBreakpoints() == cFast.GetBreakpoints());
	AssertTrue(cFast.GetBreakpoints()->Add(0x1006, true));
	cFast.Reset();
	cFast.TestSetP(STATUS_INTERRUPT_DISABLE | STATUS_ACCUMULATOR_WIDTH | STATUS_INDEX_WIDTH, true);
	cFast.TestSetS(0x1F0);
	cFast.TestSetProgramCounter(0, 0x1000);
	AssertSize(5, cFast.Run(100));
	AssertFalse(cFast.IsAtBreakpoint());
	AssertTrue(cFast.IsStopped());
	AssertTrue(cFast.GetUsedBreakpoints() == &cOther);

	//Two sets looked at (a mode's and a process's): its own, empty, and more, with one at the instruction after the
	//switch's store.
	cOther.Clear();
	AssertTrue(cOther.Add(0x1005, true));
	cFast.GetBreakpoints()->Clear();
	cFast.UseBreakpoints(NULL, &cOther);
	AssertTrue(cFast.GetMoreUsedBreakpoints() == &cOther);
	puiMemory[0x1003] = 0x00;	//STA $FF00: not the switch.
	cFast.Reset();
	cFast.TestSetP(STATUS_INTERRUPT_DISABLE | STATUS_ACCUMULATOR_WIDTH | STATUS_INDEX_WIDTH, true);
	cFast.TestSetS(0x1F0);
	cFast.TestSetProgramCounter(0, 0x1000);
	AssertSize(2, cFast.Run(100));
	AssertTrue(cFast.IsAtBreakpoint());
	AssertInt(0x1005, cFast.GetProgramAddress());
	cFast.UseBreakpoints(NULL);
	AssertTrue(cFast.GetMoreUsedBreakpoints() == NULL);

	cOther.Kill();
	cFast.Kill();
	free(puiMemory);
}


//////////////////////////////////////////////////////////////////////////
//
// The WDMs a signal callback saw: the signature byte before PC and the
// cycles counted when each was signalled.
//
//////////////////////////////////////////////////////////////////////////
#define TEST_FAST_W65C816_MAX_WDMS	4

struct STestFastW65C816WDMContext
{
	CFastW65C816*	pcFast;
	uint8*			puiMemory;
	size			uiNumWDMs;
	uint8			auiSignatures[TEST_FAST_W65C816_MAX_WDMS];
	uint64			auiCycles[TEST_FAST_W65C816_MAX_WDMS];
};


static uint8 TestFastW65C816WDMRead(void* pvContext, uint32 uiAddress)
{
	return 0xFF;
}


static void TestFastW65C816WDMWrite(void* pvContext, uint32 uiAddress, uint8 uiValue)
{
}


static void TestFastW65C816WDMSignal(void* pvContext, uint8 uiSignal)
{
	STestFastW65C816WDMContext*	psContext;

	psContext = (STestFastW65C816WDMContext*)pvContext;
	if ((uiSignal == FAST_W65C816_SIGNAL_WDM) && (psContext->uiNumWDMs < TEST_FAST_W65C816_MAX_WDMS))
	{
		psContext->auiSignatures[psContext->uiNumWDMs] = psContext->puiMemory[psContext->pcFast->GetProgramCounter() - 1];
		psContext->auiCycles[psContext->uiNumWDMs] = psContext->pcFast->NumCycles();
		psContext->uiNumWDMs++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Runs the WDM program from $1000 to its STP, Stepping or Running, with or
// without the signal callback.  The cycles it took.
//
//////////////////////////////////////////////////////////////////////////
static uint64 TestFastW65C816WDMRun(CFastW65C816* pcFast, bool bStep, bool bSignal)
{
	uint64	uiStart;
	int		i;

	pcFast->SetSignal(bSignal ? TestFastW65C816WDMSignal : NULL);
	pcFast->Reset();
	pcFast->TestSetP(STATUS_INTERRUPT_DISABLE | STATUS_ACCUMULATOR_WIDTH | STATUS_INDEX_WIDTH, true);
	pcFast->TestSetS(0x1F0);
	pcFast->TestSetProgramCounter(0, 0x1000);
	uiStart = pcFast->NumCycles();
	if (bStep)
	{
		for (i = 0; (i < 100) && !pcFast->IsStopped(); i++)
		{
			pcFast->Step();
		}
	}
	else
	{
		pcFast->Run(100);
	}
	AssertTrue(pcFast->IsStopped());
	return pcFast->NumCycles() - uiStart;
}


//////////////////////////////////////////////////////////////////////////
//
// WDM is a two byte no-op that signals FAST_W65C816_SIGNAL_WDM once it has
// run, with PC just past its signature byte, Stepped or Run.  It takes
// the same cycles with and without anyone listening.
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816WDM(void)
{
	uint8*						puiMemory;
	STestFastW65C816WDMContext	sContext;
	CFastW65C816					cFast;
	uint64						uiQuietCycles;
	int							iStep;
	static uint8				auiWDM[] = {
		0x42, 0xD6,			//$1000 WDM #$D6
		0xEA,				//$1002 NOP
		0x42, 0x00,			//$1003 WDM #$00
		0xDB };				//$1005 STP

	puiMemory = (uint8*)malloc(TEST_FAST_W65C816_FUZZ_SIZE);
	memset(puiMemory, 0xEA, TEST_FAST_W65C816_FUZZ_SIZE);
	memcpy(&puiMemory[0x1000], auiWDM, sizeof(auiWDM));
	sContext.pcFast = &cFast;
	sContext.puiMemory = puiMemory;
	cFast.Init(TestFastW65C816WDMRead, TestFastW65C816WDMWrite, &sContext, puiMemory, TEST_FAST_W65C816_FUZZ_SIZE);

	for (iStep = 0; iStep < 2; iStep++)
	{
		uiQuietCycles = TestFastW65C816WDMRun(&cFast, iStep == 1, false);
		sContext.uiNumWDMs = 0;
		AssertLong(uiQuietCycles, TestFastW65C816WDMRun(&cFast, iStep == 1, true));
		AssertSize(2, sContext.uiNumWDMs);
		AssertInt(0xD6, sContext.auiSignatures[0]);
		AssertInt(0x00, sContext.auiSignatures[1]);
		AssertTrue(sContext.auiCycles[1] > sContext.auiCycles[0]);
	}

	cFast.Kill();
	free(puiMemory);
}


#define TEST_FAST_W65C816_WATCH_SIZE	0x20000


//////////////////////////////////////////////////////////////////////////
//
// A native mode W65C816 with 8 bit A, X and Y over two banks of memory,
// starting the program at 00:1000.
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816WatchBegin(CFastW65C816* pcFast, uint8* puiMemory, uint8* auiProgram, size uiLength)
{
	memset(puiMemory, 0, TEST_FAST_W65C816_WATCH_SIZE);
	memcpy(&puiMemory[0x1000], auiProgram, uiLength);
	pcFast->Init(TestFastW65C816WDMRead, TestFastW65C816WDMWrite, NULL, puiMemory, TEST_FAST_W65C816_WATCH_SIZE);
	pcFast->TestSetP(STATUS_INTERRUPT_DISABLE | STATUS_ACCUMULATOR_WIDTH | STATUS_INDEX_WIDTH, false);
	pcFast->TestSetS(0x1FF);
	pcFast->TestSetProgramCounter(0, 0x1000);
}


//////////////////////////////////////////////////////////////////////////
//
// Watches one address for reads or writes (bWrite).
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816Watch(CFastW65C816* pcFast, uint32 uiAddress, bool bWrite, bool bEnabled = true)
{
	CDataWatches*	pcWatches;

	pcWatches = pcFast->GetWatches();
	(bWrite ? pcWatches->GetWrites() : pcWatches->GetReads())->Add(uiAddress, bEnabled);
	pcFast->WatchesChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// Data watches: Run and Step return after the instruction that read or
// wrote a watched address, having done it, and go on from there.  A 16 bit
// write hits a watch on its second byte, a read-modify-write hits a read
// watch with its read and a write watch with its write, a watch in another
// bank, a write beside a watch, a disabled watch and a fetch from a watched
// address don't hit.
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816Watches(void)
{
	CFastW65C816	cFast;
	uint8*			puiMemory;
	CDataWatches	cOther;
	static uint8	auiProgram[] = {
		0xA9, 0x11,			//1000 LDA #$11
		0x8D, 0x00, 0x20,	//1002 STA $2000
		0xEA,				//1005 NOP
		0xAD, 0x01, 0x20,	//1006 LDA $2001
		0xEE, 0x02, 0x20,	//1009 INC $2002
		0x8F, 0x00, 0x30, 0x01,	//100C STA $01:3000
		0xDB };				//1010 STP
	static uint8	auiWide[] = {
		0xC2, 0x20,			//1000 REP #$20
		0xA9, 0x34, 0x12,	//1002 LDA #$1234
		0x8D, 0x00, 0x20,	//1005 STA $2000
		0xDB };				//1008 STP

	puiMemory = (uint8*)malloc(TEST_FAST_W65C816_WATCH_SIZE);

	//A write watch: Run returns after the STA, which wrote; the next Run goes on to STP.
	TestFastW65C816WatchBegin(&cFast, puiMemory, auiProgram, sizeof(auiProgram));
	TestFastW65C816Watch(&cFast, 0x2000, true);
	AssertSize(2, cFast.Run(100));
	AssertTrue(cFast.IsAtWatch());
	AssertFalse(cFast.IsAtBreakpoint());
	AssertIntHex(0x2000, cFast.GetWatchHit()->uiAddress);
	AssertTrue(cFast.GetWatchHit()->bWrite);
	AssertIntHex(0x11, puiMemory[0x2000]);
	AssertIntHex(0x1005, cFast.GetProgramAddress());
	AssertSize(5, cFast.Run(100));
	AssertFalse(cFast.IsAtWatch());
	AssertTrue(cFast.IsStopped());
	cFast.Kill();

	//The same by Step: false for the STA, true again for the NOP.
	TestFastW65C816WatchBegin(&cFast, puiMemory, auiProgram, sizeof(auiProgram));
	TestFastW65C816Watch(&cFast, 0x2000, true);
	AssertTrue(cFast.Step());
	AssertFalse(cFast.Step());
	AssertTrue(cFast.IsAtWatch());
	AssertFalse(cFast.IsStopped());
	AssertTrue(cFast.Step());
	AssertFalse(cFast.IsAtWatch());
	cFast.Kill();

	//A read watch hit by LDA, then by INC's read; INC's write hits a write watch.
	TestFastW65C816WatchBegin(&cFast, puiMemory, auiProgram, sizeof(auiProgram));
	TestFastW65C816Watch(&cFast, 0x2001, false);
	TestFastW65C816Watch(&cFast, 0x2002, false);
	AssertSize(4, cFast.Run(100));
	AssertIntHex(0x2001, cFast.GetWatchHit()->uiAddress);
	AssertFalse(cFast.GetWatchHit()->bWrite);
	AssertSize(1, cFast.Run(100));
	AssertIntHex(0x2002, cFast.GetWatchHit()->uiAddress);
	AssertFalse(cFast.GetWatchHit()->bWrite);
	AssertIntHex(0x01, puiMemory[0x2002]);
	cFast.Kill();

	TestFastW65C816WatchBegin(&cFast, puiMemory, auiProgram, sizeof(auiProgram));
	TestFastW65C816Watch(&cFast, 0x2002, true);
	AssertSize(5, cFast.Run(100));
	AssertTrue(cFast.GetWatchHit()->bWrite);
	AssertIntHex(0x100C, cFast.GetProgramAddress());
	cFast.Kill();

	//A watch in bank 1, written (with LDA $2001's 0) by a long STA.
	TestFastW65C816WatchBegin(&cFast, puiMemory, auiProgram, sizeof(auiProgram));
	puiMemory[0x13000] = 0xFF;
	TestFastW65C816Watch(&cFast, 0x13000, true);
	AssertSize(6, cFast.Run(100));
	AssertIntHex(0x13000, cFast.GetWatchHit()->uiAddress);
	AssertIntHex(0x00, puiMemory[0x13000]);
	cFast.Kill();

	//Beside, disabled, and the program's own bytes (fetched, never read as data): no hit.
	TestFastW65C816WatchBegin(&cFast, puiMemory, auiProgram, sizeof(auiProgram));
	TestFastW65C816Watch(&cFast, 0x2003, true);
	TestFastW65C816Watch(&cFast, 0x2000, true, false);
	TestFastW65C816Watch(&cFast, 0x1003, false);
	TestFastW65C816Watch(&cFast, 0x1003, true);
	AssertSize(7, cFast.Run(100));
	AssertFalse(cFast.IsAtWatch());
	AssertTrue(cFast.IsStopped());
	cFast.Kill();

	//Watches of the caller's (UseWatches): looked at from then on, and the processor's own again for NULL.
	TestFastW65C816WatchBegin(&cFast, puiMemory, auiProgram, sizeof(auiProgram));
	TestFastW65C816Watch(&cFast, 0x2000, true);
	cOther.Init();
	cOther.GetReads()->Add(0x2001, true);
	cFast.UseWatches(&cOther);
	AssertSize(4, cFast.Run(100));
	AssertIntHex(0x2001, cFast.GetWatchHit()->uiAddress);
	cFast.UseWatches(NULL);
	cFast.TestSetProgramCounter(0, 0x1000);
	AssertSize(2, cFast.Run(100));
	AssertIntHex(0x2000, cFast.GetWatchHit()->uiAddress);
	cFast.Kill();
	cOther.Kill();

	//A 16 bit STA hits a watch on its second byte.
	TestFastW65C816WatchBegin(&cFast, puiMemory, auiWide, sizeof(auiWide));
	TestFastW65C816Watch(&cFast, 0x2001, true);
	AssertSize(3, cFast.Run(100));
	AssertIntHex(0x2001, cFast.GetWatchHit()->uiAddress);
	AssertIntHex(0x12, puiMemory[0x2001]);
	cFast.Kill();

	free(puiMemory);
}


//////////////////////////////////////////////////////////////////////////
//
// What CFastW65C816 says each of the 256 opcodes does for a profiler agrees
// with the simulator's instructions (CW65C816InstructionFactory): a call
// is jsr, jsl, jmp or jml, or rtl (an indirect call's); a return is rts,
// rtl or rti; tcd sets the frame; a direct page operand is a direct page
// addressing mode's, or pei's.  The opcodes that differ are listed.
//
//////////////////////////////////////////////////////////////////////////
static void TestFastW65C816StepDescriptions(void)
{
	CW65Instruction*	pcInstruction;
	const char*			szName;
	EAddressingMode		eMode;
	bool				bCall;
	bool				bReturn;
	bool				bSetsFrame;
	bool				bDirectPage;
	CChars				szDifferent;
	uint32				ui;
	uint8				uiOpcode;

	szDifferent.Init();
	for (ui = 0; ui < 256; ui++)
	{
		uiOpcode = (uint8)ui;
		pcInstruction = CW65C816InstructionFactory::GetInstance()->GetInstruction(uiOpcode);
		szName = pcInstruction->GetName();
		eMode = pcInstruction->GetCycles()->GetAddressingMode();

		bReturn = (StringCompare(szName, "RTS") == 0) || (StringCompare(szName, "RTL") == 0) || (StringCompare(szName, "RTI") == 0);
		bCall = (StringCompare(szName, "JSR") == 0) || (StringCompare(szName, "JSL") == 0) || (StringCompare(szName, "JMP") == 0) || (StringCompare(szName, "JML") == 0) || (StringCompare(szName, "RTL") == 0);
		bSetsFrame = StringCompare(szName, "TCD") == 0;
		bDirectPage = (eMode == AM_Direct) || (eMode == AM_DirectIndexedWithX) || (eMode == AM_DirectIndexedWithY) ||
					  (eMode == AM_DirectIndirect) || (eMode == AM_DirectIndirectLong) || (eMode == AM_DirectIndexedIndirectWithX) ||
					  (eMode == AM_DirectIndirectIndexedWithY) || (eMode == AM_DirectIndirectLongIndexedWithY) || (eMode == AM_StackDirectIndirect);

		if ((bCall != CFastW65C816::IsCall(uiOpcode)) || (bReturn != CFastW65C816::IsReturn(uiOpcode)) ||
			(bSetsFrame != CFastW65C816::SetsFrame(uiOpcode)) || (bDirectPage != CFastW65C816::HasDirectPageOperand(uiOpcode)))
		{
			szDifferent.Append(szName);
			szDifferent.Append(" $");
			szDifferent.AppendHexHiLo(&uiOpcode, 1);
			szDifferent.Append('\n');
		}
	}
	AssertString("", szDifferent.Text());
	szDifferent.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A 1MB flat block mirrored every 1MB (a coprocessor's memory) with a one
// byte hole at $0F:FFFF: banks $10 up are banks $00 up again, through the
// bank tables or, for the hole's bank, the flat block; the hole's mirrors
// go to the callbacks with their whole address.
//
//////////////////////////////////////////////////////////////////////////
struct STestFastW65C816MirrorContext
{
	uint32	uiReadAddress;
	uint32	uiWriteAddress;
	uint8	uiWritten;
	int		iReads;
	int		iWrites;
};


static uint8 TestFastW65C816MirrorRead(void* pvContext, uint32 uiAddress)
{
	STestFastW65C816MirrorContext*	psContext;

	psContext = (STestFastW65C816MirrorContext*)pvContext;
	psContext->uiReadAddress = uiAddress;
	psContext->iReads++;
	return 0x77;
}


static void TestFastW65C816MirrorWrite(void* pvContext, uint32 uiAddress, uint8 uiValue)
{
	STestFastW65C816MirrorContext*	psContext;

	psContext = (STestFastW65C816MirrorContext*)pvContext;
	psContext->uiWriteAddress = uiAddress;
	psContext->uiWritten = uiValue;
	psContext->iWrites++;
}


static void TestFastW65C816Mirror(void)
{
	CFastW65C816					cFast;
	STestFastW65C816MirrorContext	sContext;
	uint8*							puiMemory;
	static const uint8				auiProgram[] =
	{
		0xA9, 0x5A,					//LDA #$5A
		0x8F, 0x45, 0x23, 0x1F,		//STA $1F2345: the hole's bank, not the hole.
		0x8F, 0x10, 0x00, 0xFB,		//STA $FB0010: bank $0B.
		0xA9, 0x00,					//LDA #$00
		0xAF, 0x10, 0x00, 0x0B,		//LDA $0B0010
		0x8F, 0x00, 0x02, 0x00,		//STA $000200
		0x8F, 0xFF, 0xFF, 0x7F,		//STA $7FFFFF: the hole's mirror.
		0xAF, 0xFF, 0xFF, 0x3F,		//LDA $3FFFFF
		0x8F, 0x01, 0x02, 0x00,		//STA $000201
		0xDB,						//STP
	};

	puiMemory = (uint8*)malloc(0x100000);
	memset(puiMemory, 0, 0x100000);
	memset(&sContext, 0, sizeof(sContext));
	memcpy(&puiMemory[0x1000], auiProgram, sizeof(auiProgram));
	puiMemory[0xFFFFF] = 0x11;

	cFast.Init(TestFastW65C816MirrorRead, TestFastW65C816MirrorWrite, &sContext, puiMemory, 0x100000);
	cFast.SetHole(0xFFFFF, 0x100000);
	cFast.SetMirror(0x100000);
	cFast.Reset();
	cFast.TestSetP(STATUS_INTERRUPT_DISABLE | STATUS_ACCUMULATOR_WIDTH | STATUS_INDEX_WIDTH, true);
	cFast.TestSetS(0x1F0);
	cFast.TestSetProgramCounter(0x20, 0x1000);		//Fetched from bank $20: bank $00's mirror.
	cFast.Run(100);
	AssertTrue(cFast.IsStopped());

	AssertInt(0x5A, puiMemory[0xF2345]);
	AssertInt(0x5A, puiMemory[0xB0010]);
	AssertInt(0x5A, puiMemory[0x200]);
	AssertInt(0x77, puiMemory[0x201]);
	AssertInt(0x11, puiMemory[0xFFFFF]);
	AssertInt(1, sContext.iWrites);
	AssertInt(0x7FFFFF, sContext.uiWriteAddress);
	AssertInt(0x5A, sContext.uiWritten);
	AssertInt(1, sContext.iReads);
	AssertInt(0x3FFFFF, sContext.uiReadAddress);

	cFast.Kill();
	free(puiMemory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFastW65C816(void)
{
	TypeConverterInit();
	NumberInit();
	BeginTests();

	CW65C816InstructionFactory::GetInstance()->Init();
	gsTestFastW65C816Failures = 0;

	TestFastW65C816SingleStep();
	TestFastW65C816Fuzz(true, 0x65C816ULL);
	TestFastW65C816Fuzz(false, 0x816816ULL);
	TestFastW65C816Interrupts(false);
	TestFastW65C816Interrupts(true);
	TestFastW65C816Run(false, false, false);
	TestFastW65C816Run(true, false, false);
	TestFastW65C816Run(false, true, false);
	TestFastW65C816Run(true, true, false);
	TestFastW65C816Run(false, false, true);
	TestFastW65C816Run(true, false, true);
	TestFastW65C816Run(false, true, true);
	TestFastW65C816Breakpoints();
	TestFastW65C816BreakpointRun();
	TestFastW65C816BreakpointBlockMove();
	TestFastW65C816BreakpointSwitch();
	TestFastW65C816WDM();
	TestFastW65C816Watches();
	TestFastW65C816StepDescriptions();
	TestFastW65C816Mirror();

	CW65C816InstructionFactory::GetInstance()->Kill();

	TestStatistics();
	NumberKill();
	TypeConverterKill();
}

