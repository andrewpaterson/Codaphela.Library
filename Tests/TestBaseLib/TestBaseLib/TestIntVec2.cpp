#include "BaseLib/IntVec2.h"
#include "BaseLib/Int64Vec2.h"
#include "BaseLib/Int64Vec3.h"
#include "BaseLib/Int32Vec4.h"
#include "BaseLib/Int32Vec3.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int16Vec4.h"
#include "BaseLib/Int16Vec3.h"
#include "BaseLib/IntVec4.h"
#include "BaseLib/IntVec3.h"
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
	AssertFloat(20000.0f, si.Magnitude(), 1);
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
// A length is a float32, which holds one the elements' type can't, and an
// unsigned vector has one too.
//
//////////////////////////////////////////////////////////////////////////
void TestWholeNumberVecLengths(void)
{
	SInt16Vec2		sInt16Vec2(30000, 30000);
	SInt16Vec4		sInt16Vec4(-32768, -32768, -32768, -32768);
	SInt32Vec3		sInt32Vec3(2000000000, -2000000000, 2000000000);
	SUInt32Vec2		sUInt32Vec2(4000000000U, 3000000000U);
	SSizeVec2		sSizeVec2(3000, 4000);

	AssertFloat(42426.4069f, sInt16Vec2.Magnitude(), 1);
	AssertFloat(65536.0f, sInt16Vec4.Magnitude(), 1);
	AssertFloat(3464101615.0f, sInt32Vec3.Magnitude(), 0);
	AssertFloat(5000000000.0f, sUInt32Vec2.Magnitude(), 0);
	AssertFloat(5000.0f, sSizeVec2.Magnitude(), 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A dot product is wider than the elements.
//
//////////////////////////////////////////////////////////////////////////
void TestWholeNumberVecDots(void)
{
	SInt16Vec2		sInt16Vec2(300, 300);
	SInt16Vec3		sInt16Vec3(300, -300, 20000);
	SInt16Vec4		sInt16Vec4(20000, 20000, 20000, 20000);
	SInt32Vec2		sInt32Vec2(2000000000, 1);
	SInt32Vec3		sInt32Vec3(100000, 100000, 100000);
	SInt32Vec4		sInt32Vec4(100000, 100000, 100000, -100000);
	SIntVec2		sIntVec2(30000, 1000);
	SIntVec3		sIntVec3(1000, 1000, 1000);
	SIntVec4		sIntVec4(1000, 1000, 1000, 1000);

	AssertInt(180000L, Int16Vec2Dot(&sInt16Vec2, &sInt16Vec2));
	AssertInt(400180000L, Int16Vec3Dot(&sInt16Vec3, &sInt16Vec3));
	AssertInt(1600000000L, Int16Vec4Dot(&sInt16Vec4, &sInt16Vec4));
	AssertLong(4000000000000000001LL, Int32Vec2Dot(&sInt32Vec2, &sInt32Vec2));
	AssertLong(30000000000LL, Int32Vec3Dot(&sInt32Vec3, &sInt32Vec3));
	AssertLong(40000000000LL, Int32Vec4Dot(&sInt32Vec4, &sInt32Vec4));
	AssertLong(901000000LL, IntVec2Dot(&sIntVec2, &sIntVec2));
	AssertLong(3000000LL, Int32Vec3Dot(&sIntVec3, &sIntVec3));
	AssertLong(4000000LL, IntVec4Dot(&sIntVec4, &sIntVec4));
}


//////////////////////////////////////////////////////////////////////////
//
// The cross product of two vectors of two is wider than the elements, and
// the furthest apart they can be still fits.
//
//////////////////////////////////////////////////////////////////////////
void TestWholeNumberVecCrosses(void)
{
	SInt16Vec2		sInt16Right(300, 0);
	SInt16Vec2		sInt16Up(0, 300);
	SInt16Vec2		sInt16Least(-32768, 32767);
	SInt16Vec2		sInt16Most(-32768, -32768);
	SInt32Vec2		sInt32Right(100000, 0);
	SInt32Vec2		sInt32Up(0, 100000);
	SInt64Vec2		sInt64Right(100000, 0);
	SInt64Vec2		sInt64Up(0, 100000);
	SIntVec2		sIntRight(30000, 0);
	SIntVec2		sIntUp(0, 30000);

	AssertInt(90000L, Int16Vec2Cross(&sInt16Right, &sInt16Up));
	AssertInt(-90000L, Int16Vec2Cross(&sInt16Up, &sInt16Right));
	AssertInt(2147450880L, Int16Vec2Cross(&sInt16Least, &sInt16Most));
	AssertLong(10000000000LL, Int32Vec2Cross(&sInt32Right, &sInt32Up));
	AssertLong(-10000000000LL, Int32Vec2Cross(&sInt32Up, &sInt32Right));
	AssertLong(10000000000LL, Int64Vec2Cross(&sInt64Right, &sInt64Up));
	AssertLong(900000000LL, IntVec2Cross(&sIntRight, &sIntUp));
	AssertLong(-900000000LL, IntVec2Cross(&sIntUp, &sIntRight));
}


//////////////////////////////////////////////////////////////////////////
//
// Part of the way is measured from the start, so the start and the end are
// exact however big they are, and part way from a point to itself is there.
//
//////////////////////////////////////////////////////////////////////////
void TestWholeNumberVecLerps(void)
{
	SInt32Vec2	sInt32Vec2;
	SInt32Vec3	sInt32Vec3;
	SInt32Vec4	sInt32Vec4;
	SInt64Vec3	sInt64Vec3;
	SInt16Vec2	sInt16Vec2;
	SIntVec3	sIntVec3;
	SUInt32Vec2	sUInt32Vec2;

	SInt32Vec3	sBig(16777217, -16777217, 2000000000);
	SInt32Vec3	sFar(16777217, 16777217, -2000000000);
	Int32Vec3Lerp(&sInt32Vec3, &sBig, &sFar, 0.0f);
	AssertTrue(sInt32Vec3 == sBig);
	Int32Vec3Lerp(&sInt32Vec3, &sBig, &sFar, 1.0f);
	AssertTrue(sInt32Vec3 == sFar);
	Int32Vec3Lerp(&sInt32Vec3, &sBig, &sFar, 0.5f);
	AssertTrue(sInt32Vec3 == SInt32Vec3(16777217, 0, 0));

	SInt32Vec4	sFour(16777217, 3, -3, 0);
	Int32Vec4Lerp(&sInt32Vec4, &sFour, &sFour, 0.5f);
	AssertTrue(sInt32Vec4 == sFour);
	Int32Vec4InterpolatePosition(&sInt32Vec4, &sFour, &sFour, 0.5f);
	AssertTrue(sInt32Vec4 == sFour);

	SInt32Vec2	sTwo(3, -3);
	SInt32Vec2	sTwoFar(16777220, 7);
	Int32Vec2InterpolatePosition(&sInt32Vec2, &sTwo, &sTwo, 0.5f);
	AssertTrue(sInt32Vec2 == sTwo);
	Int32Vec2Lerp(&sInt32Vec2, &sTwo, &sTwoFar, 1.0f);
	AssertTrue(sInt32Vec2 == sTwoFar);
	Int32Vec2Lerp(&sInt32Vec2, &sTwo, &sTwoFar, 0.7f);
	AssertInt(4L, sInt32Vec2.y);

	SInt64Vec3	sHuge(1152921504606846977LL, 5, -7);
	Int64Vec3Lerp(&sInt64Vec3, &sHuge, &sHuge, 0.25f);
	AssertTrue(sInt64Vec3 == sHuge);
	Int64Vec3InterpolatePosition(&sInt64Vec3, &sHuge, &sHuge, 0.25f);
	AssertTrue(sInt64Vec3 == sHuge);

	SInt16Vec2	sLow(-30000, 3);
	SInt16Vec2	sHigh(30000, 3);
	Int16Vec2Lerp(&sInt16Vec2, &sLow, &sHigh, 1.0f);
	AssertTrue(sInt16Vec2 == sHigh);
	Int16Vec2InterpolatePosition(&sInt16Vec2, &sLow, &sHigh, 0.5f);
	AssertTrue(sInt16Vec2 == SInt16Vec2(0, 3));

	SIntVec3	sInts(3, -3, 101);
	Int32Vec3InterpolatePosition(&sIntVec3, &sInts, &sInts, 0.3f);
	AssertTrue(sIntVec3 == sInts);

	SUInt32Vec2	sUnsigned(0, 4000000001U);
	SUInt32Vec2	sUnsignedFar(16777217, 1);
	UInt32Vec2Lerp(&sUInt32Vec2, &sUnsigned, &sUnsignedFar, 1.0f);
	AssertTrue(sUInt32Vec2 == sUnsignedFar);
	UInt32Vec2InterpolatePosition(&sUInt32Vec2, &sUnsigned, &sUnsigned, 0.5f);
	AssertTrue(sUInt32Vec2 == sUnsigned);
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
	TestWholeNumberVecLengths();
	TestWholeNumberVecDots();
	TestWholeNumberVecCrosses();
	TestWholeNumberVecLerps();
	TestStatistics();
}

