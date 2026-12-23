#include "BaseLib/IntVec2.h"
#include "BaseLib/Int16Vec2.h"
#include "BaseLib/UInt32Vec2.h"
#include "BaseLib/SizeVec2.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIntVec2Add(void)
{
	SIntVec2 sia;
	SIntVec2 sib;

	sia.Init(1, 2);
	sib.Init(4, 3);

	sia += sib;

	AssertInt(5, sia.x);
	AssertInt(5, sia.y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIntVec2Print(void)
{
	SIntVec2	si;
	CChars		sz;

	si.Init(345, 1);
	sz.Init();
	si.Print(&sz);
	AssertString("[  345,    1]", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIntVec2Magnitude(void)
{
	SIntVec2	si;

	si.Init(12000, 16000);
	AssertInt(20000, si.Magnitude());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIntVec2Divide(void)
{
	SIntVec2		sVec;
	SUInt32Vec2		sUInt32;
	SInt16Vec2		sInt16;

	sUInt32.Init(4000000000U, 60);
	sUInt32 /= 1000;
	AssertTrue(sUInt32 == SUInt32Vec2(4000000, 0));
	sInt16.Init(-90, 100);
	AssertTrue((sInt16 / 30) == SInt16Vec2(-3, 3));
	sVec.Init(60, -90);
	AssertTrue((sVec / 30) == SIntVec2(2, -3));
	sVec /= 30;
	AssertTrue(sVec == SIntVec2(2, -3));
}


//////////////////////////////////////////////////////////////////////////
//
// Part way to a smaller number is down, whatever the type.
//
//////////////////////////////////////////////////////////////////////////
void TestUnsignedVec2LerpDown(void)
{
	SUInt32Vec2		sOut;
	SUInt32Vec2		sFrom(10, 0);
	SUInt32Vec2		sTo(0, 10);
	SSizeVec2		sSizeOut;
	SSizeVec2		sSizeFrom(10, 0);
	SSizeVec2		sSizeTo(0, 10);

	UInt32Vec2Lerp(&sOut, &sFrom, &sTo, 0.5f);
	AssertInt(5, sOut.x);
	AssertInt(5, sOut.y);
	UInt32Vec2Lerp(&sOut, &sFrom, &sTo, 1.0f);
	AssertInt(0, sOut.x);
	AssertInt(10, sOut.y);
	SizeVec2Lerp(&sSizeOut, &sSizeFrom, &sSizeTo, 0.5f);
	AssertSize(5, sSizeOut.x);
	AssertSize(5, sSizeOut.y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIntVec2(void)
{
	BeginTests();
	NumberInit();

	TestIntVec2Add();
	TestIntVec2Print();
	TestIntVec2Magnitude();
	TestIntVec2Divide();
	TestUnsignedVec2LerpDown();

	NumberKill();
	TestStatistics();
}

