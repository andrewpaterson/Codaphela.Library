#include "BaseLib/Logger.h"
#include "BaseLib/TextFile.h"
#include "MicroprocessorLib/JedecFile.h"
#include "MicroprocessorLib/ProgrammableLogic.h"
#include "TestGroupChip.h"


typedef SGroupChipTest<CProgrammableLogic>	SProgrammableLogicTest;


#define PROGRAMMABLE_LOGIC_TEST_ROW		32
#define PROGRAMMABLE_LOGIC_TEST_XOR		2048
#define PROGRAMMABLE_LOGIC_TEST_AC1		2120
#define PROGRAMMABLE_LOGIC_TEST_PTD		2128
#define PROGRAMMABLE_LOGIC_TEST_SYN		2192
#define PROGRAMMABLE_LOGIC_TEST_AC0		2193


//////////////////////////////////////////////////////////////////////////
//
//
// A 16V8's program made a fuse at a time: none of its products used, and
// then those that are.
//
//
//////////////////////////////////////////////////////////////////////////
struct SProgrammableLogicTestFuses
{
	char	szFuses[PROGRAMMABLE_LOGIC_FUSES + 1];

	void Init(bool bSYN, bool bAC0)
	{
		memset(szFuses, '0', PROGRAMMABLE_LOGIC_FUSES);
		szFuses[PROGRAMMABLE_LOGIC_FUSES] = 0;
		szFuses[PROGRAMMABLE_LOGIC_TEST_SYN] = bSYN ? '1' : '0';
		szFuses[PROGRAMMABLE_LOGIC_TEST_AC0] = bAC0 ? '1' : '0';
	}

	//Its literals are the columns whose fuses are left: an input's is even and its inverse's the next.  Cell 0 is pin 19.
	void Term(size uiCell, size uiTerm, int iLiteral0, int iLiteral1 = -1)
	{
		size	uiRow;

		uiRow = uiCell * PROGRAMMABLE_LOGIC_TERMS + uiTerm;
		memset(&szFuses[uiRow * PROGRAMMABLE_LOGIC_TEST_ROW], '1', PROGRAMMABLE_LOGIC_TEST_ROW);
		szFuses[PROGRAMMABLE_LOGIC_TEST_PTD + uiRow] = '1';
		if (iLiteral0 != -1)
		{
			szFuses[uiRow * PROGRAMMABLE_LOGIC_TEST_ROW + iLiteral0] = '0';
		}
		if (iLiteral1 != -1)
		{
			szFuses[uiRow * PROGRAMMABLE_LOGIC_TEST_ROW + iLiteral1] = '0';
		}
	}

	void Cell(size uiCell, bool bHigh, bool bAC1)
	{
		szFuses[PROGRAMMABLE_LOGIC_TEST_XOR + uiCell] = bHigh ? '1' : '0';
		szFuses[PROGRAMMABLE_LOGIC_TEST_AC1 + uiCell] = bAC1 ? '1' : '0';
	}

	void Program(CProgrammableLogic* pcChip)
	{
		CJedecFile	cFile;
		CChars		sz;

		sz.Init("\x02 Test*\nQF2194*F0*\nL0000 ");
		sz.Append(szFuses);
		sz.Append("*\n\x03");
		cFile.Init();
		AssertTrue(cFile.Read(sz.Text(), sz.Length()));
		AssertTrue(pcChip->SetProgram(&cFile));
		cFile.Kill();
		sz.Kill();
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool ReadTestJedecFile(CJedecFile* pcFile, const char* szText)
{
	pcFile->Init();
	return pcFile->Read(szText, StrLen(szText));
}


//////////////////////////////////////////////////////////////////////////
//
//
// Its fuses, the default for those it doesn't list, and the notes, tests and
// other fields it leaves out.  A checksum that's wrong, a fuse past the end
// or no fuse count is an error.
//
//
//////////////////////////////////////////////////////////////////////////
void TestJedecFileRead(void)
{
	CJedecFile	cFile;
	SLogConfig	sLogConfig;

	AssertTrue(ReadTestJedecFile(&cFile, "\x02 A device*\nN Notes L0 111*\nQF20*QP20*F1*\nL0004 0100 0*\nL0016 01*\nV0001 01XXN*\n\x03"));
	AssertSize(20, cFile.NumFuses());
	AssertTrue(cFile.GetFuse(0));
	AssertFalse(cFile.GetFuse(4));
	AssertTrue(cFile.GetFuse(5));
	AssertFalse(cFile.GetFuse(8));
	AssertTrue(cFile.GetFuse(9));
	AssertFalse(cFile.GetFuse(16));
	AssertTrue(cFile.GetFuse(19));
	cFile.Kill();

	//Fuses 0 and 9: the first bytes' lowest bit and its second bit.
	AssertTrue(ReadTestJedecFile(&cFile, "\x02*QF16*F0*L0 1*L9 1*C0003*\x03"));
	cFile.Kill();

	gcLogger.GetConfig(&sLogConfig);
	gcLogger.SetSilent();
	AssertFalse(ReadTestJedecFile(&cFile, "\x02*QF16*F0*L0 1*L9 1*C0004*\x03"));
	cFile.Kill();
	AssertFalse(ReadTestJedecFile(&cFile, "\x02*QF16*F0*L10 1111111*\x03"));
	cFile.Kill();
	AssertFalse(ReadTestJedecFile(&cFile, "\x02*F0*L0 1*\x03"));
	cFile.Kill();
	AssertFalse(ReadTestJedecFile(&cFile, ""));
	cFile.Kill();
	gcLogger.SetConfig(&sLogConfig);
}


//////////////////////////////////////////////////////////////////////////
//
//
// The LED displays' program: IN1 to IN4 are a digit, and IO0 to IO6 its
// segments A to G, high for those lit.
//
//
//////////////////////////////////////////////////////////////////////////
void TestProgrammableLogicDigits(void)
{
	static const uint8		auiSegments[16] = { 0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x67, 0x77, 0x7c, 0x39, 0x5e, 0x79, 0x71 };
	SProgrammableLogicTest	sTest;
	CJedecFile				cFile;
	CTextFile				cText;
	uint32					auiValues[PLR_Count] = { 0, 0 };
	float64					fTime;
	size					i;
	size					j;

	cText.Init();
	AssertTrue(cText.Read("Input/HEX7SEG.jed"));
	cFile.Init();
	AssertTrue(cFile.Read(cText.Text(), (size)cText.Length()));
	AssertSize(PROGRAMMABLE_LOGIC_FUSES, cFile.NumFuses());
	cText.Kill();

	sTest.Init(auiValues);
	AssertString("16V8", sTest.pcChip->GetType());
	AssertFalse(sTest.pcChip->IsProgrammed());
	AssertTrue(sTest.pcChip->SetProgram(&cFile));
	cFile.Kill();
	AssertInt(PLM_Simple, sTest.pcChip->GetMode());
	sTest.Start();
	for (i = 0; i < 16; i++)
	{
		sTest.Drive(PLR_Input, (uint32)i << 1);
		sTest.Run(50);
		for (j = 0; j < 7; j++)
		{
			AssertInt((((auiSegments[i] >> j) & 1) != 0) ? TV_High : TV_Low, sTest.Level(PLR_Cell, j));
		}
	}

	sTest.Drive(PLR_Input, 1 << 1);
	sTest.Run(50);
	sTest.Drive(PLR_Input, 0);
	fTime = sTest.TimeTo(PLR_Cell, TV_High, 100, 3);
	AssertTrue((fTime > 14) && (fTime < 22));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// With no program it drives nothing, and one of another device's number of
// fuses isn't taken.
//
//
//////////////////////////////////////////////////////////////////////////
void TestProgrammableLogicUnprogrammed(void)
{
	SProgrammableLogicTest	sTest;
	CJedecFile				cFile;
	SLogConfig				sLogConfig;
	uint32					auiValues[PLR_Count] = { 0, 0 };

	sTest.Init(auiValues);
	AssertTrue(ReadTestJedecFile(&cFile, "\x02*QF16*F0*\x03"));
	gcLogger.GetConfig(&sLogConfig);
	gcLogger.SetSilent();
	AssertFalse(sTest.pcChip->SetProgram(&cFile));
	gcLogger.SetConfig(&sLogConfig);
	cFile.Kill();
	sTest.Start();
	sTest.Run(50);
	AssertInt(TV_Undriven, sTest.Level(PLR_Cell, 0));
	AssertInt(TV_Undriven, sTest.Level(PLR_Cell, 7));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// Outputs with an enable product each, and one that is an input to another.
// Pin 19 (IO7) is IN1 and IN2 while IN3 is high, and pin 18 (IO6) not pin
// 17 (IO5), always.
//
//
//////////////////////////////////////////////////////////////////////////
void TestProgrammableLogicComplex(void)
{
	SProgrammableLogicTest			sTest;
	SProgrammableLogicTestFuses		sFuses;
	uint32							auiValues[PLR_Count] = { 0, 0 };

	sFuses.Init(true, true);
	sFuses.Term(0, 0, 8);
	sFuses.Term(0, 1, 0, 4);
	sFuses.Cell(0, true, true);
	sFuses.Term(1, 0, -1);
	sFuses.Term(1, 1, 10);
	sFuses.Cell(1, false, true);
	sTest.Init(auiValues);
	sFuses.Program(sTest.pcChip);
	AssertInt(PLM_Complex, sTest.pcChip->GetMode());
	sTest.Start();
	sTest.Run(50);
	AssertInt(TV_Undriven, sTest.Level(PLR_Cell, 7));
	AssertInt(TV_Undriven, sTest.Level(PLR_Cell, 5));

	sTest.Drive(PLR_Input, 0x8);
	sTest.DriveBit(PLR_Cell, 5, false);
	sTest.Run(50);
	AssertInt(TV_Low, sTest.Level(PLR_Cell, 7));
	AssertInt(TV_High, sTest.Level(PLR_Cell, 6));
	sTest.Drive(PLR_Input, 0xE);
	sTest.DriveBit(PLR_Cell, 5, true);
	sTest.Run(50);
	AssertInt(TV_High, sTest.Level(PLR_Cell, 7));
	AssertInt(TV_Low, sTest.Level(PLR_Cell, 6));
	sTest.Drive(PLR_Input, 0x6);
	sTest.Run(50);
	AssertInt(TV_Undriven, sTest.Level(PLR_Cell, 7));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// Two registers on IN0's rises, a counter: pin 19 (IO7) turns over each time
// and pin 18 (IO6) when pin 19 is low.  Active low IN9 lets them out, and the
// count comes back from a saved simulation.
//
//
//////////////////////////////////////////////////////////////////////////
void TestProgrammableLogicRegistered(void)
{
	SProgrammableLogicTest			sTest;
	SProgrammableLogicTestFuses		sFuses;
	uint32							auiValues[PLR_Count] = { 0, 0 };
	CXMLWriter						cWriter;
	size							i;

	sFuses.Init(false, true);
	sFuses.Term(0, 0, 2);
	sFuses.Cell(0, false, false);
	sFuses.Term(1, 0, 3, 6);
	sFuses.Term(1, 1, 2, 7);
	sFuses.Cell(1, false, false);
	sTest.Init(auiValues);
	sFuses.Program(sTest.pcChip);
	AssertInt(PLM_Registered, sTest.pcChip->GetMode());
	sTest.Start();
	sTest.Run(50);
	AssertInt(TV_High, sTest.Level(PLR_Cell, 7));
	AssertInt(TV_High, sTest.Level(PLR_Cell, 6));

	for (i = 1; i < 6; i++)
	{
		sTest.Drive(PLR_Input, 1);
		sTest.Run(50);
		AssertInt((i & 1) ? TV_Low : TV_High, sTest.Level(PLR_Cell, 7));
		sTest.Drive(PLR_Input, 0);
		sTest.Run(50);
	}
	sTest.Save(&cWriter);
	i = (size)sTest.Level(PLR_Cell, 6);
	sTest.Drive(PLR_Input, 0x200);
	sTest.Run(50);
	AssertInt(TV_Undriven, sTest.Level(PLR_Cell, 7));
	sTest.Kill();

	sTest.Init(auiValues);
	sFuses.Program(sTest.pcChip);
	sTest.Start();
	AssertTrue(LoadTestChipState(cWriter.GetText(), sTest.pcChip));
	cWriter.Kill();
	sTest.Drive(PLR_Input, 0x200);
	sTest.Run(50);
	sTest.Drive(PLR_Input, 0);
	sTest.Run(50);
	AssertInt(TV_Low, sTest.Level(PLR_Cell, 7));
	AssertInt((int)i, sTest.Level(PLR_Cell, 6));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestProgrammableLogic(void)
{
	BeginTests();

	TestJedecFileRead();
	TestProgrammableLogicDigits();
	TestProgrammableLogicUnprogrammed();
	TestProgrammableLogicComplex();
	TestProgrammableLogicRegistered();

	TestStatistics();
}

