#include <string.h>
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "MicroprocessorLib/Breakpoints.h"
#include "MicroprocessorLib/FastW65C816.h"
#include "Assembler65Lib/Asm65Memory.h"
#include "CppCompiler65Lib/CPP65Builder.h"
#include "CppCompilerLib/CPPTarget.h"
#include "CppCompilerLib/CPPUnit.h"
#include "TestLib/Assert.h"
#include "TestCPP65Context.h"


//Basic concepts, conversions, lexical conventions and expressions on each processor, as the compiler's
//reference states them (basic.md, conversions.md, lexical.md, expressions.md): rules no other test showed.


#define TEST_BASIC_STEPS		2000000
#define TEST_BASIC_NOT_RUN		(-1000000)	//What TestBasicRun returns for a program that didn't build or stop.
#define TEST_BASIC_RESULTS		0x100000	//Where a program writes the longs a test reads back.
#define TEST_BASIC_DEVICE		0x0E0000	//A page of device registers in memory, every byte of it watched.
#define TEST_BASIC_DEVICE_SIZE	0x40
#define TEST_BASIC_WRITE		0x80		//Added to an access's offset in STestBasicDevice::auiAccessed for a write.
#define TEST_BASIC_DIRECTORY	"Output" _FS_ "BasicAndConversions"


//A memory mapped device, as a program polling hardware sees it, made of watches: the processor stops after each
//instruction that reads or writes the page, and the access is counted.  An instruction that touches several of its
//bytes is one access, at the first.  Register 0 reads 0 until its uiReadyOn'th read, which reads $80 (ready);
//register 1 reads 1, 2, 3 ... (a counter that moves on each read).  The values written are kept in order.
struct STestBasicDevice
{
	uint32	auiReads[TEST_BASIC_DEVICE_SIZE];
	uint32	auiWrites[TEST_BASIC_DEVICE_SIZE];
	uint8	auiWritten[16];
	uint32	uiNumWritten;
	uint8	auiAccessed[32];	//Each access's offset in the page, in order, with TEST_BASIC_WRITE for a write.
	uint32	uiNumAccessed;
	uint32	uiReadyOn;
};


//////////////////////////////////////////////////////////////////////////
//
// Puts the device's registers in the program's memory (puiRegisters, at
// TEST_BASIC_DEVICE) and watches every byte of the page.
//
//////////////////////////////////////////////////////////////////////////
static void TestBasicDeviceBegin(STestBasicDevice* psDevice, uint32 uiReadyOn, uint8* puiRegisters, CDataWatches* pcWatches)
{
	uint32	i;

	memset(psDevice, 0, sizeof(STestBasicDevice));
	psDevice->uiReadyOn = uiReadyOn;
	memset(puiRegisters, 0, TEST_BASIC_DEVICE_SIZE);
	puiRegisters[0] = (uiReadyOn <= 1) ? 0x80 : 0x00;
	puiRegisters[1] = 1;
	for (i = 0; i < TEST_BASIC_DEVICE_SIZE; i++)
	{
		pcWatches->GetReads()->Add(TEST_BASIC_DEVICE + i, true);
		pcWatches->GetWrites()->Add(TEST_BASIC_DEVICE + i, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An instruction read or wrote the page (it has been done): counts it,
// keeps what was written, and moves the registers on for the next read.
//
//////////////////////////////////////////////////////////////////////////
static void TestBasicDeviceAccess(STestBasicDevice* psDevice, const SDataWatchHit* psHit, uint8* puiRegisters)
{
	uint32	uiOffset;

	uiOffset = psHit->uiAddress - TEST_BASIC_DEVICE;
	if (psDevice->uiNumAccessed < sizeof(psDevice->auiAccessed))
	{
		psDevice->auiAccessed[psDevice->uiNumAccessed++] = (uint8)(uiOffset | (psHit->bWrite ? TEST_BASIC_WRITE : 0));
	}
	if (psHit->bWrite)
	{
		psDevice->auiWrites[uiOffset]++;
		if (psDevice->uiNumWritten < sizeof(psDevice->auiWritten))
		{
			psDevice->auiWritten[psDevice->uiNumWritten++] = puiRegisters[uiOffset];
		}
	}
	else
	{
		psDevice->auiReads[uiOffset]++;
		if ((uiOffset == 0) && (psDevice->auiReads[0] + 1 >= psDevice->uiReadyOn))
		{
			puiRegisters[0] = 0x80;
		}
		else if (uiOffset == 1)
		{
			puiRegisters[1]++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Builds szFirst (First.cpp) and szSecond (Second.cpp, if given) as a
// program for pcTarget, with the start up and Libc65's string routines, and
// its soft float if bSoftFloat.  *pszErrors gets the errors and the labels
// no unit defines.  True if it built with neither.
//
//////////////////////////////////////////////////////////////////////////
static bool TestBasicBuild(CCPP65Builder* pcBuilder, CCPPTarget* pcTarget, const char* szFirst, const char* szSecond, bool bSoftFloat, CChars* pszErrors)
{
	static const char*	aszString65C64[] = { "Libc65/string.asm", NULL };
	static const char*	aszStringW65C816[] = { "Libc65/stringW65C816.asm", "Libc65/stringW65C816_16.asm", NULL };
	static const char*	aszSoftFloat[] = { "Libc65/softfloat.cpp", "Libc65/softfloat.asm", "Libc65/softfloatW65C816.asm", NULL };
	CFileUtil			cFileUtil;
	CChars				szLibc65;
	bool				bBuilt;

	pcBuilder->Init();
	pcBuilder->SetTarget(pcTarget);
	TestCPP65AddIncludeDirectories(pcBuilder);
	bBuilt = pcBuilder->AddStartUp();
	if (pcTarget == TestCPPTargetW65C816())
	{
		TestCPP65LibrariesDirectory(&szLibc65, "Libc65");
		szLibc65.Append("Libc65");
		cFileUtil.FullPath(&szLibc65);
		pcBuilder->AddMathTables(szLibc65.Text());
		szLibc65.Kill();
	}
	bBuilt &= pcBuilder->AddSource("First.cpp", szFirst);
	if (szSecond)
	{
		bBuilt &= pcBuilder->AddSource("Second.cpp", szSecond);
	}
	TestCPP65AddUnits(pcBuilder, (pcTarget == TestCPPTargetW65C816()) ? aszStringW65C816 : aszString65C64, pcTarget != TestCPPTargetW65C816());
	if (bSoftFloat)
	{
		TestCPP65AddUnits(pcBuilder, aszSoftFloat, pcTarget != TestCPPTargetW65C816());
	}
	bBuilt &= pcBuilder->Link();
	pszErrors->Append(pcBuilder->GetErrors());
	pcBuilder->GetMissingNames(pszErrors);
	return bBuilt && pszErrors->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// Runs a built program from reset on the 65C64, with psDevice's registers
// if it is given, and returns main's int.  The first uiResults longs at
// TEST_BASIC_RESULTS are copied to puiResults.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestBasicRun65C64(CCPP65Builder* pcBuilder, uint32* puiResults, size uiResults, STestBasicDevice* psDevice, uint32 uiReadyOn)
{
	STestCPP65Run	sRun;
	CFast65C64*		pcMPU;
	uint8*			puiRegisters;
	size			uiSteps;
	size			uiRun;
	size			i;
	int32			iResult;

	TestCPP65BeginBuilt(&sRun, pcBuilder);
	pcMPU = TestCPP65MPU(&sRun);
	puiRegisters = sRun.pcContext->Byte(TEST_BASIC_DEVICE);
	if (psDevice)
	{
		TestBasicDeviceBegin(psDevice, uiReadyOn, puiRegisters, pcMPU->GetWatches());
		pcMPU->WatchesChanged();
	}

	uiSteps = 0;
	while (!pcMPU->IsStopped() && (uiSteps < TEST_BASIC_STEPS))
	{
		uiRun = pcMPU->Run(TEST_BASIC_STEPS - uiSteps);
		uiSteps += uiRun;
		if (psDevice && pcMPU->IsAtWatch())
		{
			TestBasicDeviceAccess(psDevice, pcMPU->GetWatchHit(), puiRegisters);
		}
		if (uiRun == 0)
		{
			break;
		}
	}

	iResult = TEST_BASIC_NOT_RUN;
	AssertTrue(pcMPU->IsStopped());
	if (pcMPU->IsStopped())
	{
		AssertIntHex(CPP65_STACK_TOP, pcMPU->GetS());
		iResult = (int32)pcMPU->GetA();
	}
	for (i = 0; i < uiResults; i++)
	{
		puiResults[i] = sRun.pcContext->GetLong(TEST_BASIC_RESULTS + 4 * (uint32)i);
	}
	TestCPP65End(&sRun);
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// TestBasicRun65C64 on the W65C816: main's int is 16 bits, sign extended.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestBasicRunW65C816(CCPP65Builder* pcBuilder, uint32* puiResults, size uiResults, STestBasicDevice* psDevice, uint32 uiReadyOn)
{
	CAsm65Memory	cMemory;
	CFastW65C816	cFast;
	uint8*			puiRegisters;
	size			uiSteps;
	size			uiRun;
	size			i;
	int32			iResult;

	cMemory.Init(ASM65_MEMORY_LOW_SIZE);
	cMemory.Load(pcBuilder->GetOutput());
	cMemory.InitFast65816(&cFast);
	cFast.Reset();
	puiRegisters = cMemory.Byte(TEST_BASIC_DEVICE);
	if (psDevice)
	{
		TestBasicDeviceBegin(psDevice, uiReadyOn, puiRegisters, cFast.GetWatches());
		cFast.WatchesChanged();
	}

	uiSteps = 0;
	while (!cFast.IsStopped() && (uiSteps < TEST_BASIC_STEPS))
	{
		uiRun = cFast.Run(TEST_BASIC_STEPS - uiSteps);
		uiSteps += uiRun;
		if (psDevice && cFast.IsAtWatch())
		{
			TestBasicDeviceAccess(psDevice, cFast.GetWatchHit(), puiRegisters);
		}
		if (uiRun == 0)
		{
			break;
		}
	}

	iResult = TEST_BASIC_NOT_RUN;
	AssertTrue(cFast.IsStopped());
	AssertInt(0, (int)cMemory.NumBadAccesses());
	if (cFast.IsStopped())
	{
		AssertIntHex(TestCPPTargetW65C816()->GetStackTop(), (uint32)cFast.GetS());
		iResult = (int16)cFast.GetC();
	}
	for (i = 0; i < uiResults; i++)
	{
		puiResults[i] = cMemory.GetLong(TEST_BASIC_RESULTS + 4 * (uint32)i);
	}
	cFast.Kill();
	cMemory.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Builds szFirst (and szSecond, a second unit, if given) for pcTarget, with
// soft float if it uses it, runs it and returns main's int, or
// TEST_BASIC_NOT_RUN.  The first uiResults longs the program wrote at
// TEST_BASIC_RESULTS are copied to puiResults.  With psDevice the program
// has the device's registers at TEST_BASIC_DEVICE.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestBasicRun(CCPPTarget* pcTarget, const char* szFirst, const char* szSecond = NULL, uint32* puiResults = NULL, size uiResults = 0, STestBasicDevice* psDevice = NULL, uint32 uiReadyOn = 1)
{
	CCPP65Builder	cBuilder;
	CChars			szErrors;
	bool			bBuilt;
	int32			iResult;

	szErrors.Init();
	bBuilt = TestBasicBuild(&cBuilder, pcTarget, szFirst, szSecond, false, &szErrors);
	if (!bBuilt && strstr(szErrors.Text(), "_Soft"))
	{
		cBuilder.Kill();
		szErrors.Clear();
		bBuilt = TestBasicBuild(&cBuilder, pcTarget, szFirst, szSecond, true, &szErrors);
	}
	AssertString("", szErrors.Text());
	AssertTrue(bBuilt);

	iResult = TEST_BASIC_NOT_RUN;
	if (bBuilt)
	{
		if (pcTarget == TestCPPTargetW65C816())
		{
			iResult = TestBasicRunW65C816(&cBuilder, puiResults, uiResults, psDevice, uiReadyOn);
		}
		else
		{
			iResult = TestBasicRun65C64(&cBuilder, puiResults, uiResults, psDevice, uiReadyOn);
		}
	}
	cBuilder.Kill();
	szErrors.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The program is refused, and szMessage is in its errors (compiled for the
// 65C64: the processors' preprocessor and tokeniser are the same).
//
//////////////////////////////////////////////////////////////////////////
static void TestBasicAssertRefused(const char* szSource, const char* szMessage)
{
	CChars	szAssembly;
	CChars	szErrors;

	szAssembly.Init();
	szErrors.Init();
	AssertFalse(TestCPP65Generate(&szAssembly, &szErrors, szSource, true, NULL));
	AssertTrue(strstr(szErrors.Text(), szMessage) != NULL);
	szErrors.Kill();
	szAssembly.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Compiles szSource for the 65C64 and appends its warnings to
// pszWarnings.
//
//////////////////////////////////////////////////////////////////////////
static void TestBasicWarnings(const char* szSource, CChars* pszWarnings)
{
	CCPP65Builder	cBuilder;

	cBuilder.Init();
	cBuilder.SetTarget(TestCPPTarget65C64());
	TestCPP65AddIncludeDirectories(&cBuilder);
	AssertTrue(cBuilder.AddSource("Warned.cpp", szSource));
	AssertString("", cBuilder.GetErrors());
	pszWarnings->Append(cBuilder.GetWarnings());
	cBuilder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The accesses a run of the device saw, in order, are auiExpected's.
//
//////////////////////////////////////////////////////////////////////////
static void TestBasicAssertAccesses(STestBasicDevice* psDevice, const uint8* auiExpected, uint32 uiExpected)
{
	uint32	i;

	AssertInt((int)uiExpected, (int)psDevice->uiNumAccessed);
	for (i = 0; (i < uiExpected) && (i < psDevice->uiNumAccessed); i++)
	{
		AssertIntHex((uint32)auiExpected[i], (uint32)psDevice->auiAccessed[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Polling a device register on the 65C64 until it says ready: each time
// round the loop reads the register again, through a local pointer, a
// pointer in a structure, and a volatile global pointer, as the W65C816
// does (TestCPP816VolatilePoll).
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65VolatilePoll(void)
{
	STestBasicDevice	sDevice;

	static const char* szLocal =
		"int main(void)\n"
		"{\n"
		"	volatile unsigned char* p = (volatile unsigned char*)0x0E0000;\n"
		"	unsigned int i;\n"
		"	for (i = 0; i < 60000; i++)\n"
		"	{\n"
		"		if (p[0] & 0x80) break;\n"
		"	}\n"
		"	return (int)i;\n"
		"}\n";

	AssertInt(9, TestBasicRun(TestCPPTarget65C64(), szLocal, NULL, NULL, 0, &sDevice, 10));
	AssertInt(10, (int)sDevice.auiReads[0]);

	static const char* szMember =
		"struct SDriver { volatile unsigned char* puiRegisters; };\n"
		"SDriver gsDriver;\n"
		"int Poll(SDriver* ps)\n"
		"{\n"
		"	unsigned int i;\n"
		"	for (i = 0; i < 60000; i++)\n"
		"	{\n"
		"		if (ps->puiRegisters[0] & 0x80) break;\n"
		"	}\n"
		"	return (int)i;\n"
		"}\n"
		"int main(void)\n"
		"{\n"
		"	gsDriver.puiRegisters = (volatile unsigned char*)0x0E0000;\n"
		"	return Poll(&gsDriver);\n"
		"}\n";

	AssertInt(4, TestBasicRun(TestCPPTarget65C64(), szMember, NULL, NULL, 0, &sDevice, 5));
	AssertInt(5, (int)sDevice.auiReads[0]);

	static const char* szGlobal =
		"volatile unsigned char* volatile gpuStatus = (volatile unsigned char*)0x0E0000;\n"
		"int main(void)\n"
		"{\n"
		"	int i = 0;\n"
		"	while (!(*gpuStatus & 0x80)) i++;\n"
		"	return i;\n"
		"}\n";

	AssertInt(6, TestBasicRun(TestCPPTarget65C64(), szGlobal, NULL, NULL, 0, &sDevice, 7));
	AssertInt(7, (int)sDevice.auiReads[0]);
}


//////////////////////////////////////////////////////////////////////////
//
// Each volatile read and write on the 65C64 is done, as many times as
// written and in order: two reads aren't merged, a read whose value is
// unused isn't removed, two writes aren't merged, a member of a volatile
// structure is volatile, and a compound assignment or ++ is one read and
// one write (TestCPP816VolatileAccesses and
// TestCPP816VolatileStructAndCompound on the W65C816).
//
//////////////////////////////////////////////////////////////////////////
void TestCPP65VolatileAccesses(void)
{
	STestBasicDevice	sDevice;

	static const char* szReads =
		"int main(void)\n"
		"{\n"
		"	volatile unsigned char* p = (volatile unsigned char*)0x0E0000;\n"
		"	int a = p[1];\n"
		"	int b = p[1];\n"
		"	return a * 16 + b;\n"
		"}\n";

	AssertInt(0x12, TestBasicRun(TestCPPTarget65C64(), szReads, NULL, NULL, 0, &sDevice));
	AssertInt(2, (int)sDevice.auiReads[1]);

	static const char* szUnused =
		"int main(void)\n"
		"{\n"
		"	volatile unsigned char* p = (volatile unsigned char*)0x0E0000;\n"
		"	(void)p[1];\n"
		"	p[1];\n"
		"	return 0;\n"
		"}\n";

	AssertInt(0, TestBasicRun(TestCPPTarget65C64(), szUnused, NULL, NULL, 0, &sDevice));
	AssertInt(2, (int)sDevice.auiReads[1]);

	static const char* szWrites =
		"int main(void)\n"
		"{\n"
		"	volatile unsigned char* p = (volatile unsigned char*)0x0E0000;\n"
		"	p[2] = 0x31;\n"
		"	p[2] = 0x33;\n"
		"	p[2] = 0x31;\n"
		"	return 0;\n"
		"}\n";

	AssertInt(0, TestBasicRun(TestCPPTarget65C64(), szWrites, NULL, NULL, 0, &sDevice));
	AssertInt(3, (int)sDevice.auiWrites[2]);
	AssertInt(3, (int)sDevice.uiNumWritten);
	AssertIntHex(0x31, sDevice.auiWritten[0]);
	AssertIntHex(0x33, sDevice.auiWritten[1]);
	AssertIntHex(0x31, sDevice.auiWritten[2]);

	static const char* szToggle =
		"int main(void)\n"
		"{\n"
		"	volatile unsigned char* p = (volatile unsigned char*)0x0E0000;\n"
		"	unsigned int i;\n"
		"	for (i = 0; i < 5; i++)\n"
		"	{\n"
		"		p[3] = 0x11;\n"
		"		p[3] = 0x10;\n"
		"	}\n"
		"	return 0;\n"
		"}\n";

	AssertInt(0, TestBasicRun(TestCPPTarget65C64(), szToggle, NULL, NULL, 0, &sDevice));
	AssertInt(10, (int)sDevice.auiWrites[3]);

	static const char* szStruct =
		"struct SRegisters { unsigned char uiStatus; unsigned char uiCounter; };\n"
		"int main(void)\n"
		"{\n"
		"	volatile SRegisters* ps = (volatile SRegisters*)0x0E0000;\n"
		"	unsigned int i;\n"
		"	for (i = 0; i < 60000; i++)\n"
		"	{\n"
		"		if (ps->uiStatus & 0x80) break;\n"
		"	}\n"
		"	return (int)i * 256 + ps->uiCounter + ps->uiCounter;\n"
		"}\n";

	AssertInt(3 * 256 + 3, TestBasicRun(TestCPPTarget65C64(), szStruct, NULL, NULL, 0, &sDevice, 4));
	AssertInt(4, (int)sDevice.auiReads[0]);
	AssertInt(2, (int)sDevice.auiReads[1]);

	static const char* szCompound =
		"int main(void)\n"
		"{\n"
		"	volatile unsigned char* p = (volatile unsigned char*)0x0E0000;\n"
		"	p[3] |= 0x01;\n"
		"	p[3] |= 0x02;\n"
		"	p[3]++;\n"
		"	return 0;\n"
		"}\n";

	AssertInt(0, TestBasicRun(TestCPPTarget65C64(), szCompound, NULL, NULL, 0, &sDevice));
	AssertInt(3, (int)sDevice.auiReads[3]);
	AssertInt(3, (int)sDevice.auiWrites[3]);
}


//////////////////////////////////////////////////////////////////////////
//
// How many instructions a volatile access of each width is: one on the
// 65C64 whatever its width; on the W65C816 one for 8 and 16 bits, and a
// 16 bit instruction for each word of 32 and 64 bits, the lowest word
// first.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPVolatileWidths(void)
{
	STestBasicDevice	sDevice;

	static const uint8	auiExpected65C64[] =
	{
		TEST_BASIC_WRITE | 0x10, TEST_BASIC_WRITE | 0x20, TEST_BASIC_WRITE | 0x30,
		0x10, 0x20, 0x30,
	};
	static const uint8	auiExpectedW65C816[] =
	{
		TEST_BASIC_WRITE | 0x10,
		TEST_BASIC_WRITE | 0x20, TEST_BASIC_WRITE | 0x22,
		TEST_BASIC_WRITE | 0x30, TEST_BASIC_WRITE | 0x32, TEST_BASIC_WRITE | 0x34, TEST_BASIC_WRITE | 0x36,
		0x10,
		0x20, 0x22,
		0x30, 0x32, 0x34, 0x36,
	};

	static const char* szWidths =
		"int main(void)\n"
		"{\n"
		"	volatile short* ps = (volatile short*)0x0E0010;\n"
		"	volatile long* pl = (volatile long*)0x0E0020;\n"
		"	volatile long long* pll = (volatile long long*)0x0E0030;\n"
		"	*ps = 0x1234;\n"
		"	*pl = 0x12345678L;\n"
		"	*pll = 0x123456789ABCDEF0LL;\n"
		"	short s = *ps;\n"
		"	long l = *pl;\n"
		"	long long ll = *pll;\n"
		"	return (s == 0x1234) + (l == 0x12345678L) * 2 + (ll == 0x123456789ABCDEF0LL) * 4;\n"
		"}\n";

	AssertInt(7, TestBasicRun(TestCPPTarget65C64(), szWidths, NULL, NULL, 0, &sDevice));
	TestBasicAssertAccesses(&sDevice, auiExpected65C64, sizeof(auiExpected65C64));

	AssertInt(7, TestBasicRun(TestCPPTargetW65C816(), szWidths, NULL, NULL, 0, &sDevice));
	TestBasicAssertAccesses(&sDevice, auiExpectedW65C816, sizeof(auiExpectedW65C816));
}


//////////////////////////////////////////////////////////////////////////
//
// A discarded volatile glvalue is read, on both processors: v; and (void)v;
// through a local reference and a global one, the left of a comma, and an
// element read through a pointer, each read once.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExprDiscardedVolatileReads(void)
{
	STestBasicDevice	sDevice;
	CCPPTarget*			apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };
	size				i;

	static const char* szDiscarded =
		"volatile int& gv = *(volatile int*)0x0E0010;\n"
		"int main(void)\n"
		"{\n"
		"	volatile unsigned char* p = (volatile unsigned char*)0x0E0000;\n"
		"	volatile int& v = *(volatile int*)0x0E0010;\n"
		"	v;\n"
		"	(void)v;\n"
		"	p[1];\n"
		"	(void)p[1];\n"
		"	gv;\n"
		"	(void)gv, 0;\n"
		"	return 0;\n"
		"}\n";

	for (i = 0; i < 2; i++)
	{
		AssertInt(0, TestBasicRun(apcTargets[i], szDiscarded, NULL, NULL, 0, &sDevice));
		AssertInt(4, (int)sDevice.auiReads[0x10]);
		AssertInt(2, (int)sDevice.auiReads[1]);
		AssertInt(6, (int)sDevice.uiNumAccessed);
		AssertInt(0, (int)sDevice.uiNumWritten);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Units that disagree on a type across units: a variable's label is its
// name, so extern long against int links (and reads four bytes where the
// W65C816 has two); a function's leaves out its result, so long F() against
// int F() links; its parameters are in it, so int F(long) against
// int F(int) is a name no unit defines.  Two definitions don't link.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPBasicLinkageAcrossUnits(void)
{
	CCPP65Builder	cBuilder;
	CChars			szErrors;
	CCPPTarget*		apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };
	size			i;

	static const char* szUsesLong =
		"extern long gx;\n"
		"long F();\n"
		"int main() { return (int)((gx + F()) & 0x7FFF); }\n";
	static const char* szDefinesInt =
		"int gx = 5;\n"
		"int F() { return 9; }\n";
	static const char* szCallsLong =
		"int F(long);\n"
		"int main() { return F(1); }\n";
	static const char* szDefinesTakingInt =
		"int F(int i) { return i; }\n";
	static const char* szDefinesFirst =
		"int gd = 1;\n"
		"int main() { return gd; }\n";
	static const char* szDefinesAgain =
		"int gd = 2;\n";

	for (i = 0; i < 2; i++)
	{
		AssertInt(14, TestBasicRun(apcTargets[i], szUsesLong, szDefinesInt));

		szErrors.Init();
		AssertFalse(TestBasicBuild(&cBuilder, apcTargets[i], szCallsLong, szDefinesTakingInt, false, &szErrors));
		AssertTrue(strstr(szErrors.Text(), "_F__Fl") != NULL);
		cBuilder.Kill();
		szErrors.Kill();

		szErrors.Init();
		AssertFalse(TestBasicBuild(&cBuilder, apcTargets[i], szDefinesFirst, szDefinesAgain, false, &szErrors));
		AssertTrue(strstr(szErrors.Text(), "Symbol is also defined in") != NULL);
		cBuilder.Kill();
		szErrors.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pointer hidden in an integer (XORed and XORed back) reaches its object:
// pointer safety is relaxed.  A pointer whose storage was deallocated keeps
// its bits, and is copied and compared as before.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPBasicInvalidPointerValues(void)
{
	static const char* szSource =
		"typedef decltype(sizeof(0)) size_t;\n"
		"char gacHeap[64];\n"
		"int giDeleted = 0;\n"
		"void* operator new(size_t n) { return gacHeap + 8; }\n"
		"void operator delete(void* p) noexcept { giDeleted++; }\n"
		"int main()\n"
		"{\n"
		"	int* p = new int(7);\n"
		"	unsigned long ulBits = (unsigned long)p;\n"
		"	unsigned long ulHidden = ulBits ^ 0x5A5A5A5AUL;\n"
		"	p = 0;\n"
		"	int* q = (int*)(ulHidden ^ 0x5A5A5A5AUL);\n"
		"	int r = *q;\n"
		"	int* pCopy = q;\n"
		"	delete q;\n"
		"	int s = 0;\n"
		"	if ((unsigned long)q == ulBits) s |= 1;\n"
		"	if (pCopy == q && !(pCopy != q)) s |= 2;\n"
		"	return r * 10 + s;\n"
		"}\n";

	AssertInt(73, TestBasicRun(TestCPPTarget65C64(), szSource));
	AssertInt(73, TestBasicRun(TestCPPTargetW65C816(), szSource));
}


//////////////////////////////////////////////////////////////////////////
//
// An integer converted to a narrower type keeps its low bits, so the
// W65C816's 16 bit int cuts what the 65C64's keeps: int i = 70000L is 4464
// there, unsigned int u = -1 is 65535, as constants and at run time.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPConvIntegralByProcessor(void)
{
	uint32	auiResults[5];
	size	i;

	static const uint32	auiExpected65C64[] = { 70000, 0xFFFFFFFF, 0x12345, 70000, 0xFFFFFFFF };
	static const uint32	auiExpectedW65C816[] = { 4464, 0xFFFF, 0x2345, 4464, 0xFFFF };

	static const char* szSource =
		"volatile long gl70000 = 70000L;\n"
		"volatile int giMinusOne = -1;\n"
		"int main()\n"
		"{\n"
		"	volatile unsigned long* pul = (volatile unsigned long*)0x100000;\n"
		"	int i = 70000L;\n"
		"	unsigned int u = -1;\n"
		"	int h = 0x12345L;\n"
		"	int j = gl70000;\n"
		"	unsigned int v = giMinusOne;\n"
		"	pul[0] = (unsigned long)(long)i;\n"
		"	pul[1] = (unsigned long)u;\n"
		"	pul[2] = (unsigned long)(long)h;\n"
		"	pul[3] = (unsigned long)(long)j;\n"
		"	pul[4] = (unsigned long)v;\n"
		"	return ((signed char)200 == -56) + ((short)0x12348765L == -30875) * 2;\n"
		"}\n";

	AssertInt(3, TestBasicRun(TestCPPTarget65C64(), szSource, NULL, auiResults, 5));
	for (i = 0; i < 5; i++)
	{
		AssertIntHex(auiExpected65C64[i], auiResults[i]);
	}
	AssertInt(3, TestBasicRun(TestCPPTargetW65C816(), szSource, NULL, auiResults, 5));
	for (i = 0; i < 5; i++)
	{
		AssertIntHex(auiExpectedW65C816[i], auiResults[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A double converts to the nearest float, ties to even: 16777217.0 is
// 16777216 and 16777219.0 is 16777220, as are the longs; one too large is
// an infinity of its sign, one too small 0, and a NaN stays a NaN.  The
// same on both processors.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPConvFloatRounding(void)
{
	static const char* szSource =
		"#include <math.h>\n"
		"volatile double gd1e300 = 1e300;\n"
		"volatile double gdMinus1e300 = -1e300;\n"
		"volatile double gd1eMinus300 = 1e-300;\n"
		"volatile double gd16777217 = 16777217.0;\n"
		"volatile double gd16777219 = 16777219.0;\n"
		"volatile long gl16777217 = 16777217L;\n"
		"volatile long gl16777219 = 16777219L;\n"
		"volatile double gdNan = NAN;\n"
		"int main()\n"
		"{\n"
		"	int r = 0;\n"
		"	float f = (float)gd1e300;\n"
		"	if (f > 3.4e38f && f - f != f - f) r |= 1;\n"
		"	float g = (float)gdMinus1e300;\n"
		"	if (g < -3.4e38f && g - g != g - g) r |= 2;\n"
		"	if ((float)gd1eMinus300 == 0.0f) r |= 4;\n"
		"	if ((float)gd16777217 == 16777216.0f) r |= 8;\n"
		"	if ((float)gd16777219 == 16777220.0f) r |= 16;\n"
		"	if ((float)gl16777217 == 16777216.0f) r |= 32;\n"
		"	if ((float)gl16777219 == 16777220.0f) r |= 64;\n"
		"	float n = (float)gdNan;\n"
		"	if (n != n) r |= 128;\n"
		"	return r;\n"
		"}\n";

	AssertInt(255, TestBasicRun(TestCPPTarget65C64(), szSource));
	AssertInt(255, TestBasicRun(TestCPPTargetW65C816(), szSource));
}


//////////////////////////////////////////////////////////////////////////
//
// A floating value out of an integer type's range: the soft float's 32 bit
// conversion gives 0x80000000 (and 64 bits 0x8000000000000000) for a value
// out of range, an infinity or a NaN; a negative to an unsigned type is out
// of range unless it is above -1; a type narrower than 32 bits takes the low
// bits of the 32 bit signed conversion, so the W65C816's int differs.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPConvFloatToIntOutOfRange(void)
{
	uint32	auiResults[19];
	size	i;

	static const uint32	auiExpected65C64[] =
	{
		0x80000000, 0xFFFF63C0, 0x80000000, 0x80000000, 70000,
		0x80000000, 0x80000000, 0x80000000, 0x80000000, 0x80000000, 0x80000000, 0,
		4464, 44, 65535,
		0, 0x80000000, 0, 0x80000000,
	};
	static const uint32	auiExpectedW65C816[] =
	{
		0, 25536, 0, 65535, 4464,
		0x80000000, 0x80000000, 0x80000000, 0x80000000, 0x80000000, 0x80000000, 0,
		4464, 44, 65535,
		0, 0x80000000, 0, 0x80000000,
	};

	static const char* szSource =
		"#include <math.h>\n"
		"volatile double gd1e30 = 1e30;\n"
		"volatile double gdMinus1e30 = -1e30;\n"
		"volatile double gdMinus40000 = -40000.0;\n"
		"volatile double gdMinus1 = -1.0;\n"
		"volatile double gd70000 = 70000.0;\n"
		"volatile double gd5e9 = 5e9;\n"
		"volatile double gdMinusHalf = -0.5;\n"
		"volatile double gd300 = 300.0;\n"
		"volatile double gd399 = 3.99;\n"
		"volatile float gf3e9 = 3e9f;\n"
		"volatile double gdNan = NAN;\n"
		"int main()\n"
		"{\n"
		"	volatile unsigned long* pul = (volatile unsigned long*)0x100000;\n"
		"	unsigned long long ull;\n"
		"	pul[0] = (unsigned long)(long)(int)gd1e30;\n"
		"	pul[1] = (unsigned long)(long)(int)gdMinus40000;\n"
		"	pul[2] = (unsigned long)(long)(int)gdNan;\n"
		"	pul[3] = (unsigned long)(unsigned int)gdMinus1;\n"
		"	pul[4] = (unsigned long)(unsigned int)gd70000;\n"
		"	pul[5] = (unsigned long)(long)gd1e30;\n"
		"	pul[6] = (unsigned long)(long)gdMinus1e30;\n"
		"	pul[7] = (unsigned long)(long)gf3e9;\n"
		"	pul[8] = (unsigned long)(long)gdNan;\n"
		"	pul[9] = (unsigned long)gdMinus1;\n"
		"	pul[10] = (unsigned long)gd5e9;\n"
		"	pul[11] = (unsigned long)gdMinusHalf;\n"
		"	pul[12] = (unsigned long)(long)(short)gd70000;\n"
		"	pul[13] = (unsigned long)(unsigned char)gd300;\n"
		"	pul[14] = (unsigned long)(unsigned short)gdMinus1;\n"
		"	ull = (unsigned long long)(long long)gd1e30;\n"
		"	pul[15] = (unsigned long)ull;\n"
		"	pul[16] = (unsigned long)(ull >> 32);\n"
		"	ull = (unsigned long long)gdMinus1;\n"
		"	pul[17] = (unsigned long)ull;\n"
		"	pul[18] = (unsigned long)(ull >> 32);\n"
		"	return (int)gd399 * 10 - (int)-gd399;\n"
		"}\n";

	AssertInt(33, TestBasicRun(TestCPPTarget65C64(), szSource, NULL, auiResults, 19));
	for (i = 0; i < 19; i++)
	{
		AssertIntHex(auiExpected65C64[i], auiResults[i]);
	}
	AssertInt(33, TestBasicRun(TestCPPTargetW65C816(), szSource, NULL, auiResults, 19));
	for (i = 0; i < 19; i++)
	{
		AssertIntHex(auiExpectedW65C816[i], auiResults[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The order the compiler works operands out in, which C++14 leaves
// unsequenced: a built-in binary operator's and a subscript's left first;
// an assignment's right first, built in or a class's; a call's function
// first, then its arguments the last first, default arguments before the
// given ones; a member call's object first; a non-member operator's right
// first.  x++'s side effect is done when it is worked out.  The same on
// both processors.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExprEvaluationOrder(void)
{
	uint32	auiResults[9];
	size	i;
	size	j;

	static const uint32	auiExpected[] = { 12, 1234, 12, 2143, 2143, 1432, 321, 13246578, 21 };
	static CCPPTarget* const	apcTargets[] = { TestCPPTarget65C64(), TestCPPTargetW65C816() };

	static const char* szSource =
		"long glOrder = 0;\n"
		"int Rec(int d) { glOrder = glOrder * 10 + d; return d; }\n"
		"int gai[4];\n"
		"int* Arr(int d) { Rec(d); return gai; }\n"
		"struct C\n"
		"{\n"
		"	int v;\n"
		"	C& operator=(const C& o) { v = o.v; return *this; }\n"
		"	C& operator+=(const C& o) { v += o.v; return *this; }\n"
		"	int F(int a, int b) { return v + a + b; }\n"
		"	int operator()(int a, int b) { return a + b; }\n"
		"	int operator[](int a) { return a; }\n"
		"};\n"
		"C gc;\n"
		"C& Obj(int d) { Rec(d); return gc; }\n"
		"C Val(int d) { Rec(d); C c; c.v = d; return c; }\n"
		"typedef int (*FThree)(int, int, int);\n"
		"int Three(int a, int b, int c) { return a + b + c; }\n"
		"FThree Fn(int d) { Rec(d); return Three; }\n"
		"int Defaults(int a, int b = Rec(2), int c = Rec(3)) { return a + b + c; }\n"
		"struct A { int v; };\n"
		"struct B { int v; };\n"
		"A MakeA(int d) { Rec(d); A a; a.v = d; return a; }\n"
		"B MakeB(int d) { Rec(d); B b; b.v = d; return b; }\n"
		"int operator+(A a, B b) { return a.v + b.v; }\n"
		"volatile unsigned long* gpulResults = (volatile unsigned long*)0x100000;\n"
		"int giResults = 0;\n"
		"void Take() { gpulResults[giResults++] = (unsigned long)glOrder; glOrder = 0; }\n"
		"int main()\n"
		"{\n"
		"	Rec(1) + Rec(2); Take();\n"
		"	(void)(Rec(1) < Rec(2)); (void)(Rec(3) << Rec(4)); Take();\n"
		"	(void)Arr(1)[Rec(2)]; Take();\n"
		"	*Arr(1) = Rec(2); *Arr(3) += Rec(4); Take();\n"
		"	Obj(1) = Val(2); Obj(3) += Val(4); Take();\n"
		"	Fn(1)(Rec(2), Rec(3), Rec(4)); Take();\n"
		"	Defaults(Rec(1)); Take();\n"
		"	Obj(1).F(Rec(2), Rec(3)); Obj(4)(Rec(5), Rec(6)); Obj(7)[Rec(8)]; Take();\n"
		"	MakeA(1) + MakeB(2); Take();\n"
		"	int i = 5;\n"
		"	int a = i++ + i;\n"
		"	int j = 5;\n"
		"	int b = j + j++;\n"
		"	int k = 5;\n"
		"	k = k++ + 1;\n"
		"	return a * 100 + b + k * 1000;\n"
		"}\n";

	for (j = 0; j < 2; j++)
	{
		AssertInt(6000 + 1100 + 10, TestBasicRun(apcTargets[j], szSource, NULL, auiResults, 9));
		for (i = 0; i < 9; i++)
		{
			AssertInt((int32)auiExpected[i], (int32)auiResults[i]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Signed arithmetic that overflows, which C++14 leaves undefined, wraps
// at run time on both processors: INT_MAX + 1 is INT_MIN, -INT_MIN and
// INT_MIN / -1 are INT_MIN, LONG_MAX + 1 and LLONG_MAX + 1 wrap too; and
// x + 1 > x is worked out, false for INT_MAX.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExprOverflowWraps(void)
{
	static const char* szSource =
		"#include <limits.h>\n"
		"volatile int giMax = INT_MAX;\n"
		"volatile int giMin = INT_MIN;\n"
		"volatile int giMinusOne = -1;\n"
		"volatile long glMax = LONG_MAX;\n"
		"volatile long long gllMax = LLONG_MAX;\n"
		"int Greater(int x) { return x + 1 > x; }\n"
		"int main()\n"
		"{\n"
		"	int m = giMax;\n"
		"	int n = giMin;\n"
		"	long l = glMax;\n"
		"	long long ll = gllMax;\n"
		"	int r = 0;\n"
		"	if (m + 1 == INT_MIN) r |= 1;\n"
		"	if (-n == INT_MIN) r |= 2;\n"
		"	if (n / giMinusOne == INT_MIN) r |= 4;\n"
		"	if (m * 2 == -2 && (m << 1) == -2) r |= 8;\n"
		"	if (l + 1 == LONG_MIN && ll + 1 == LLONG_MIN) r |= 16;\n"
		"	if (!Greater(INT_MAX) && Greater(5)) r |= 32;\n"
		"	return r;\n"
		"}\n";

	AssertInt(63, TestBasicRun(TestCPPTarget65C64(), szSource));
	AssertInt(63, TestBasicRun(TestCPPTargetW65C816(), szSource));
}


//////////////////////////////////////////////////////////////////////////
//
// float arithmetic is done in float, never with more precision or range:
// (1.0f + 1e-8f) - 1.0f is 0, and 3e38f * 10.0f / 10.0f is infinity, on
// both processors.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPExprFloatPrecision(void)
{
	static const char* szSource =
		"volatile float gfOne = 1.0f;\n"
		"volatile float gfBig = 3e38f;\n"
		"int main()\n"
		"{\n"
		"	float a = gfOne;\n"
		"	float b = gfBig * 10.0f / 10.0f;\n"
		"	int r = 0;\n"
		"	if ((a + 1e-8f) - a == 0.0f) r |= 1;\n"
		"	if (b > 3.4e38f && b - b != b - b) r |= 2;\n"
		"	if (b != gfBig) r |= 4;\n"
		"	return r;\n"
		"}\n";

	AssertInt(7, TestBasicRun(TestCPPTarget65C64(), szSource));
	AssertInt(7, TestBasicRun(TestCPPTargetW65C816(), szSource));
}


//////////////////////////////////////////////////////////////////////////
//
// A carriage return alone ends a line, and so does a line feed then a
// carriage return: each is one new-line, for __LINE__ too.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLexLineEndings(void)
{
	static const char* szCarriageReturns = "int main()\r{\r\tint r = 1;\r\t// comment\r\tr += 2;\r\treturn r + __LINE__;\r}\r";
	static const char* szLineFeedReturns = "int main()\n\r{\n\r\tint r = 1;\n\r\treturn r + __LINE__;\n\r}\n\r";
	static const char* szReturnLineFeeds = "int main()\r\n{\r\n\treturn __LINE__;\r\n}\r\n";

	AssertInt(9, TestBasicRun(TestCPPTarget65C64(), szCarriageReturns));
	AssertInt(9, TestBasicRun(TestCPPTargetW65C816(), szCarriageReturns));
	AssertInt(5, TestBasicRun(TestCPPTarget65C64(), szLineFeedReturns));
	AssertInt(5, TestBasicRun(TestCPPTargetW65C816(), szLineFeedReturns));
	AssertInt(3, TestBasicRun(TestCPPTarget65C64(), szReturnLineFeeds));
}


//////////////////////////////////////////////////////////////////////////
//
// A backslash followed by a space and then the new-line is no splice: the
// // comment it ends doesn't take the next line (g++ splices there).
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLexSpliceNeedsNewLine(void)
{
	static const char* szSource =
		"int main()\n"
		"{\n"
		"	int r = 1;\n"
		"	// a comment \\ \n"
		"	r += 2;\n"
		"	return r;\n"
		"}\n";

	AssertInt(3, TestBasicRun(TestCPPTarget65C64(), szSource));
	AssertInt(3, TestBasicRun(TestCPPTargetW65C816(), szSource));
}


//////////////////////////////////////////////////////////////////////////
//
// $, @ and ` start no token: each is a token of its own, refused if it is
// left in the code (so $ is no part of a name), and made a string by #.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLexStrayCharacters(void)
{
	static const char* szStringified =
		"#define S(x) #x\n"
		"int main() { return (S(@)[0] == 64 && sizeof(S(@)) == 2 && S(`)[0] == 96 && S($)[0] == 36) ? 5 : 1; }\n";

	TestBasicAssertRefused("int a$b = 3;\nint main() { return a$b; }\n", "[$]");
	TestBasicAssertRefused("int main() { return 1 @ 2; }\n", "[@]");
	AssertInt(5, TestBasicRun(TestCPPTarget65C64(), szStringified));
	AssertInt(5, TestBasicRun(TestCPPTargetW65C816(), szStringified));
}


//////////////////////////////////////////////////////////////////////////
//
// C++20's <=> is no token: it is <= and then >, which is where the
// expression a <=> b goes wrong.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLexSpaceshipIsTwoTokens(void)
{
	TestBasicAssertRefused("int main() { int a = 1, b = 2; return a <=> b; }\n", "(1, 43)");
	TestBasicAssertRefused("int main() { int a = 1, b = 2; return a <=> b; }\n", "[>]");
}


//////////////////////////////////////////////////////////////////////////
//
// A character literal of more than one character keeps its last four:
// 'abcde' is 'bcde', a long on both processors.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLexMulticharacterLiterals(void)
{
	static const char* szSource =
		"int main()\n"
		"{\n"
		"	int r = 0;\n"
		"	if ('abcde' == 'bcde' && 'bcde' == 0x62636465L) r |= 1;\n"
		"	if (sizeof('abcde') == sizeof(long)) r |= 2;\n"
		"	return r;\n"
		"}\n";

	AssertInt(3, TestBasicRun(TestCPPTarget65C64(), szSource));
	AssertInt(3, TestBasicRun(TestCPPTargetW65C816(), szSource));
}


//////////////////////////////////////////////////////////////////////////
//
// wchar_t is 16 bits, so a character past 0xFFFF in an L string is a
// surrogate pair: L"\U0001F600" is 0xD83D 0xDE00 and a zero, 6 bytes.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLexWideStringSurrogates(void)
{
	static const char* szSource =
		"int main()\n"
		"{\n"
		"	const wchar_t* s = L\"\\U0001F600\";\n"
		"	return sizeof(L\"\\U0001F600\") == 6 && s[0] == 0xD83D && s[1] == 0xDE00 && s[2] == 0;\n"
		"}\n";

	AssertInt(1, TestBasicRun(TestCPPTarget65C64(), szSource));
	AssertInt(1, TestBasicRun(TestCPPTargetW65C816(), szSource));
}


//////////////////////////////////////////////////////////////////////////
//
// A literal suffix without _, reserved to the library, isn't refused: with
// an operator"" q declared, 12q calls it.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLexReservedLiteralSuffix(void)
{
	static const char* szSource =
		"int operator\"\" q(unsigned long long v) { return (int)v + 1; }\n"
		"int main() { return 12q; }\n";

	AssertInt(13, TestBasicRun(TestCPPTarget65C64(), szSource));
	AssertInt(13, TestBasicRun(TestCPPTargetW65C816(), szSource));
	TestBasicAssertRefused("int main() { return 12q; }\n", "No literal operator");
}


//////////////////////////////////////////////////////////////////////////
//
// #warning is a warning with its tokens, and the unit goes on; in a group
// an #if skips it does nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLexHashWarning(void)
{
	CChars	szWarnings;

	static const char* szSource =
		"#warning check this\n"
		"#if 0\n"
		"#warning skipped\n"
		"#endif\n"
		"int main() { return 3; }\n";

	szWarnings.Init();
	TestBasicWarnings(szSource, &szWarnings);
	AssertTrue(strstr(szWarnings.Text(), "#warning check this") != NULL);
	AssertTrue(strstr(szWarnings.Text(), "skipped") == NULL);
	szWarnings.Kill();
	AssertInt(3, TestBasicRun(TestCPPTarget65C64(), szSource));
	AssertInt(3, TestBasicRun(TestCPPTargetW65C816(), szSource));
}


//////////////////////////////////////////////////////////////////////////
//
// #undef of a predefined macro is taken, and the macro is gone; #define of
// one differently is refused, as any macro defined again is.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLexRedefinePredefinedMacros(void)
{
	static const char* szUndefined =
		"#undef __LINE__\n"
		"#undef __cplusplus\n"
		"#ifdef __cplusplus\n"
		"int main() { return 1; }\n"
		"#else\n"
		"int main() { return 4; }\n"
		"#endif\n";

	AssertInt(4, TestBasicRun(TestCPPTarget65C64(), szUndefined));
	AssertInt(4, TestBasicRun(TestCPPTargetW65C816(), szUndefined));
	TestBasicAssertRefused("#define __LINE__ 5\nint main() { return 3; }\n", "defined again");
	TestBasicAssertRefused("#define __cplusplus 1\nint main() { return 3; }\n", "defined again");
}


//////////////////////////////////////////////////////////////////////////
//
// __TIMESTAMP__ is the time of compiling, the date __DATE__ has, in the
// form "Ddd Mmm dd hh:mm:ss yyyy".  __FILE__ is the unit's name as it was
// given, and in a header the header's path as it was opened.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLexFileAndTimestamp(void)
{
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	CChars		szDirectory;
	CChars		szHeader;
	CChars		szSource;
	size		i;

	static const char* szTimestamp =
		"int Match(const char* a, const char* b, int n) { for (int i = 0; i < n; i++) if (a[i] != b[i]) return 0; return 1; }\n"
		"int main()\n"
		"{\n"
		"	const char* t = __TIMESTAMP__;\n"
		"	const char* d = __DATE__;\n"
		"	int r = 0;\n"
		"	if (sizeof(__TIMESTAMP__) == 25) r |= 1;\n"
		"	if (Match(t + 4, d, 6) && Match(t + 20, d + 7, 4)) r |= 2;\n"
		"	if (t[3] == ' ' && t[7] == ' ' && t[10] == ' ' && t[13] == ':' && t[16] == ':' && t[19] == ' ') r |= 4;\n"
		"	return r;\n"
		"}\n";

	AssertInt(7, TestBasicRun(TestCPPTarget65C64(), szTimestamp));
	AssertInt(7, TestBasicRun(TestCPPTargetW65C816(), szTimestamp));

	cFileUtil.RemoveDir(TEST_BASIC_DIRECTORY);
	AssertTrue(cFileUtil.TouchDir(TEST_BASIC_DIRECTORY));
	szDirectory.Init(TEST_BASIC_DIRECTORY);
	cFileUtil.FullPath(&szDirectory);
	szHeader.Init(szDirectory);
	cFileUtil.AppendToPath(&szHeader, "File.h");
	cFile.Init("static const char gszHeaderFile[] = __FILE__;\n");
	AssertTrue(cFile.Write(szHeader.Text()));
	cFile.Kill();

	//The header's path, then the same as a string literal (its backslashes escaped).
	szSource.Init("#include \"");
	szSource.Append(szHeader);
	szSource.Append("\"\n");
	szSource.Append("int Same(const char* a, const char* b) { int i = 0; while (a[i] && a[i] == b[i]) i++; return a[i] == b[i]; }\n");
	szSource.Append("int main() { return Same(gszHeaderFile, \"");
	for (i = 0; i < szHeader.Length(); i++)
	{
		if ((szHeader.Text()[i] == '\\') || (szHeader.Text()[i] == '"'))
		{
			szSource.Append('\\');
		}
		szSource.Append(szHeader.Text()[i]);
	}
	szSource.Append("\") + 2 * Same(__FILE__, \"First.cpp\"); }\n");

	AssertInt(3, TestBasicRun(TestCPPTarget65C64(), szSource.Text()));
	AssertInt(3, TestBasicRun(TestCPPTargetW65C816(), szSource.Text()));

	szSource.Kill();
	szHeader.Kill();
	szDirectory.Kill();
	cFileUtil.RemoveDir(TEST_BASIC_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// C++20's __VA_OPT__ isn't there: it is a name like any other, here a
// function's.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLexVaOptIsAName(void)
{
	static const char* szSource =
		"int __VA_OPT__(int x) { return x + 1; }\n"
		"#define F(...) __VA_OPT__(5)\n"
		"int main() { return F() + F(1); }\n";

	AssertInt(12, TestBasicRun(TestCPPTarget65C64(), szSource));
	AssertInt(12, TestBasicRun(TestCPPTargetW65C816(), szSource));
}


//////////////////////////////////////////////////////////////////////////
//
// #pragma once in the unit's own file, which no #include reads, does
// nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLexPragmaOnceInUnit(void)
{
	static const char* szSource =
		"#pragma once\n"
		"int main() { return 6; }\n";

	AssertInt(6, TestBasicRun(TestCPPTarget65C64(), szSource));
	AssertInt(6, TestBasicRun(TestCPPTargetW65C816(), szSource));
}


//////////////////////////////////////////////////////////////////////////
//
// A pragma's tokens aren't macro replaced: #pragma PACK, PACK a macro of
// pack(1), is a pragma no compiler knows and packs nothing, where
// #pragma pack(1) packs.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLexPragmaNotExpanded(void)
{
	static const char* szSource =
		"#define PACK pack(1)\n"
		"#pragma PACK\n"
		"struct S { char c; long l; };\n"
		"#pragma pack(1)\n"
		"struct P { char c; long l; };\n"
		"int main() { return (sizeof(S) != 5 ? 1 : 0) + (sizeof(P) == 5 ? 2 : 0); }\n";

	AssertInt(3, TestBasicRun(TestCPPTarget65C64(), szSource));
	AssertInt(3, TestBasicRun(TestCPPTargetW65C816(), szSource));
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the headers H1.h to HuiDeepest.h in szDirectory, each including
// the next, the last defining kDeep, and returns a unit including H1.h by
// its path.
//
//////////////////////////////////////////////////////////////////////////
static void TestCPPLexIncludeChain(CChars* pszSource, CChars* pszDirectory, size uiDeepest)
{
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	CChars		szPath;
	CChars		szText;
	size		i;

	for (i = 1; i <= uiDeepest; i++)
	{
		szText.Init();
		if (i < uiDeepest)
		{
			szText.Append("#include \"H");
			szText.Append((int)(i + 1));
			szText.Append(".h\"\n");
		}
		else
		{
			szText.Append("const int kDeep = ");
			szText.Append((int)i);
			szText.Append(";\n");
		}
		szPath.Init(*pszDirectory);
		cFileUtil.AppendToPath(&szPath, "H");
		szPath.Append((int)i);
		szPath.Append(".h");
		cFile.Init(szText.Text());
		AssertTrue(cFile.Write(szPath.Text()));
		cFile.Kill();
		szPath.Kill();
		szText.Kill();
	}

	szPath.Init(*pszDirectory);
	cFileUtil.AppendToPath(&szPath, "H1.h");
	pszSource->Init("#include \"");
	pszSource->Append(szPath);
	pszSource->Append("\"\nint main() { return kDeep; }\n");
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// #include nests 200 files deep, the unit's own the first: a unit can
// include 199 headers each in the last, and the 200th is refused.
//
//////////////////////////////////////////////////////////////////////////
void TestCPPLexIncludeDepth(void)
{
	CFileUtil	cFileUtil;
	CChars		szDirectory;
	CChars		szSource;

	cFileUtil.RemoveDir(TEST_BASIC_DIRECTORY);
	AssertTrue(cFileUtil.TouchDir(TEST_BASIC_DIRECTORY));
	szDirectory.Init(TEST_BASIC_DIRECTORY);
	cFileUtil.FullPath(&szDirectory);

	TestCPPLexIncludeChain(&szSource, &szDirectory, 199);
	AssertInt(199, TestBasicRun(TestCPPTarget65C64(), szSource.Text()));
	AssertInt(199, TestBasicRun(TestCPPTargetW65C816(), szSource.Text()));
	szSource.Kill();

	TestCPPLexIncludeChain(&szSource, &szDirectory, 200);
	TestBasicAssertRefused(szSource.Text(), "#include nested too deeply including H200.h");
	szSource.Kill();

	szDirectory.Kill();
	cFileUtil.RemoveDir(TEST_BASIC_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCPPBasicAndConversions(void)
{
	BeginTests();

	TestCPP65VolatilePoll();
	TestCPP65VolatileAccesses();
	TestCPPVolatileWidths();
	TestCPPBasicLinkageAcrossUnits();
	TestCPPBasicInvalidPointerValues();
	TestCPPConvIntegralByProcessor();
	TestCPPConvFloatRounding();
	TestCPPConvFloatToIntOutOfRange();
	TestCPPExprDiscardedVolatileReads();
	TestCPPExprEvaluationOrder();
	TestCPPExprOverflowWraps();
	TestCPPExprFloatPrecision();
	TestCPPLexLineEndings();
	TestCPPLexSpliceNeedsNewLine();
	TestCPPLexStrayCharacters();
	TestCPPLexSpaceshipIsTwoTokens();
	TestCPPLexMulticharacterLiterals();
	TestCPPLexWideStringSurrogates();
	TestCPPLexReservedLiteralSuffix();
	TestCPPLexHashWarning();
	TestCPPLexRedefinePredefinedMacros();
	TestCPPLexFileAndTimestamp();
	TestCPPLexVaOptIsAName();
	TestCPPLexPragmaOnceInUnit();
	TestCPPLexPragmaNotExpanded();
	TestCPPLexIncludeDepth();

	TestStatistics();
}
