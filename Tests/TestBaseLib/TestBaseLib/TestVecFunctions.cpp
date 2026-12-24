#include "BaseLib/Float32Vec2.h"
#include "BaseLib/Float32Vec3.h"
#include "BaseLib/Float32Vec4.h"
#include "BaseLib/Float64Vec2.h"
#include "BaseLib/Float64Vec3.h"
#include "BaseLib/Float64Vec4.h"
#include "BaseLib/Int16Vec2.h"
#include "BaseLib/Int16Vec3.h"
#include "BaseLib/Int16Vec4.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec3.h"
#include "BaseLib/Int32Vec4.h"
#include "BaseLib/Int64Vec2.h"
#include "BaseLib/Int64Vec3.h"
#include "BaseLib/Int64Vec4.h"
#include "BaseLib/IntVec2.h"
#include "BaseLib/IntVec3.h"
#include "BaseLib/IntVec4.h"
#include "BaseLib/SizeVec2.h"
#include "BaseLib/UInt32Vec2.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// Whether a function of two vectors returns where it put its answer, the
// answer is sExpected, and it is too when it goes where the first was.
//
//////////////////////////////////////////////////////////////////////////
template<class V>
static bool IsVecAnswer(V* (*Function)(V*, const V*, const V*), V sLeft, V sRight, V sExpected)
{
	V		sOut;
	bool	bReturned;

	bReturned = Function(&sOut, &sLeft, &sRight) == &sOut;
	Function(&sLeft, &sLeft, &sRight);
	return bReturned && (sOut == sExpected) && (sLeft == sExpected);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a lerp is its start at 0, its end at 1 and sHalf at a half.
//
//////////////////////////////////////////////////////////////////////////
template<class V, class S>
static bool IsVecLerp(V* (*Lerp)(V*, const V*, const V*, S), V sFrom, V sTo, V sHalf)
{
	V		sStart;
	V		sEnd;
	V		sMiddle;

	Lerp(&sStart, &sFrom, &sTo, (S)0.0f);
	Lerp(&sEnd, &sFrom, &sTo, (S)1.0f);
	Lerp(&sMiddle, &sFrom, &sTo, (S)0.5f);
	return (sStart == sFrom) && (sEnd == sTo) && (sMiddle == sHalf);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the smallest and largest of three vectors, each with sBetween
// after it that the stride steps over, are sMin and sMax, and none at all
// leaves both as they were.
//
//////////////////////////////////////////////////////////////////////////
template<class V, class S, class N>
static bool IsVecMinMax(void (*MinMax)(V*, V*, V*, S, N), V sFirst, V sSecond, V sThird, V sBetween, V sMin, V sMax)
{
	V		asIn[6];
	V		sLeast;
	V		sMost;
	size	i;

	for (i = 1; i < 6; i += 2)
	{
		asIn[i] = sBetween;
	}
	asIn[0] = sFirst;
	asIn[2] = sSecond;
	asIn[4] = sThird;

	sLeast = sBetween;
	sMost = sBetween;
	MinMax(&sLeast, &sMost, asIn, (S)(2 * sizeof(V)), 0);
	if (!(sLeast == sBetween) || !(sMost == sBetween))
	{
		return false;
	}
	MinMax(&sLeast, &sMost, asIn, (S)(2 * sizeof(V)), 3);
	return (sLeast == sMin) && (sMost == sMax);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVecSubtract(void)
{
	AssertTrue(IsVecAnswer(Float32Vec2Subtract, SFloat32Vec2(5.0f, -7.0f), SFloat32Vec2(8.0f, -9.0f), SFloat32Vec2(-3.0f, 2.0f)));
	AssertTrue(IsVecAnswer(Float32Vec3Subtract, SFloat32Vec3(5.0f, -7.0f, 30.0f), SFloat32Vec3(8.0f, -9.0f, -20.0f), SFloat32Vec3(-3.0f, 2.0f, 50.0f)));
	AssertTrue(IsVecAnswer(Float32Vec4Subtract, SFloat32Vec4(5.0f, -7.0f, 30.0f, -4.0f), SFloat32Vec4(8.0f, -9.0f, -20.0f, 4.0f), SFloat32Vec4(-3.0f, 2.0f, 50.0f, -8.0f)));
	AssertTrue(IsVecAnswer(Float64Vec2Subtract, SFloat64Vec2(5.0, -7.0), SFloat64Vec2(8.0, -9.0), SFloat64Vec2(-3.0, 2.0)));
	AssertTrue(IsVecAnswer(Float64Vec3Subtract, SFloat64Vec3(5.0, -7.0, 30.0), SFloat64Vec3(8.0, -9.0, -20.0), SFloat64Vec3(-3.0, 2.0, 50.0)));
	AssertTrue(IsVecAnswer(Float64Vec4Subtract, SFloat64Vec4(5.0, -7.0, 30.0, -4.0), SFloat64Vec4(8.0, -9.0, -20.0, 4.0), SFloat64Vec4(-3.0, 2.0, 50.0, -8.0)));
	AssertTrue(IsVecAnswer(Int16Vec2Subtract, SInt16Vec2(5, -7), SInt16Vec2(8, -9), SInt16Vec2(-3, 2)));
	AssertTrue(IsVecAnswer(Int16Vec3Subtract, SInt16Vec3(5, -7, 30), SInt16Vec3(8, -9, -20), SInt16Vec3(-3, 2, 50)));
	AssertTrue(IsVecAnswer(Int16Vec4Subtract, SInt16Vec4(5, -7, 30, -4), SInt16Vec4(8, -9, -20, 4), SInt16Vec4(-3, 2, 50, -8)));
	AssertTrue(IsVecAnswer(Int32Vec2Subtract, SInt32Vec2(5, -7), SInt32Vec2(8, -9), SInt32Vec2(-3, 2)));
	AssertTrue(IsVecAnswer(Int32Vec3Subtract, SInt32Vec3(5, -7, 30), SInt32Vec3(8, -9, -20), SInt32Vec3(-3, 2, 50)));
	AssertTrue(IsVecAnswer(Int32Vec4Subtract, SInt32Vec4(5, -7, 30, -4), SInt32Vec4(8, -9, -20, 4), SInt32Vec4(-3, 2, 50, -8)));
	AssertTrue(IsVecAnswer(Int64Vec2Subtract, SInt64Vec2(5, -7), SInt64Vec2(8, -9), SInt64Vec2(-3, 2)));
	AssertTrue(IsVecAnswer(Int64Vec3Subtract, SInt64Vec3(5, -7, 30), SInt64Vec3(8, -9, -20), SInt64Vec3(-3, 2, 50)));
	AssertTrue(IsVecAnswer(Int64Vec4Subtract, SInt64Vec4(5, -7, 30, -4), SInt64Vec4(8, -9, -20, 4), SInt64Vec4(-3, 2, 50, -8)));
	AssertTrue(IsVecAnswer(IntVec2Subtract, SIntVec2(5, -7), SIntVec2(8, -9), SIntVec2(-3, 2)));
	AssertTrue(IsVecAnswer(Int32Vec3Subtract, SIntVec3(5, -7, 30), SIntVec3(8, -9, -20), SIntVec3(-3, 2, 50)));
	AssertTrue(IsVecAnswer(IntVec4Subtract, SIntVec4(5, -7, 30, -4), SIntVec4(8, -9, -20, 4), SIntVec4(-3, 2, 50, -8)));
	AssertTrue(IsVecAnswer(SizeVec2Subtract, SSizeVec2(50, 7), SSizeVec2(8, 6), SSizeVec2(42, 1)));
	AssertTrue(IsVecAnswer(UInt32Vec2Subtract, SUInt32Vec2(50, 7), SUInt32Vec2(8, 6), SUInt32Vec2(42, 1)));
}


//////////////////////////////////////////////////////////////////////////
//
// Each element is chosen by itself.
//
//////////////////////////////////////////////////////////////////////////
void TestVecMinimize(void)
{
	AssertTrue(IsVecAnswer(Float32Vec2Minimize, SFloat32Vec2(5.0f, -7.0f), SFloat32Vec2(8.0f, -9.0f), SFloat32Vec2(5.0f, -9.0f)));
	AssertTrue(IsVecAnswer(Float32Vec3Minimize, SFloat32Vec3(5.0f, -7.0f, 30.0f), SFloat32Vec3(8.0f, -9.0f, -20.0f), SFloat32Vec3(5.0f, -9.0f, -20.0f)));
	AssertTrue(IsVecAnswer(Float32Vec4Minimize, SFloat32Vec4(5.0f, -7.0f, 30.0f, -4.0f), SFloat32Vec4(8.0f, -9.0f, -20.0f, 4.0f), SFloat32Vec4(5.0f, -9.0f, -20.0f, -4.0f)));
	AssertTrue(IsVecAnswer(Float64Vec2Minimize, SFloat64Vec2(5.0, -7.0), SFloat64Vec2(8.0, -9.0), SFloat64Vec2(5.0, -9.0)));
	AssertTrue(IsVecAnswer(Float64Vec3Minimize, SFloat64Vec3(5.0, -7.0, 30.0), SFloat64Vec3(8.0, -9.0, -20.0), SFloat64Vec3(5.0, -9.0, -20.0)));
	AssertTrue(IsVecAnswer(Float64Vec4Minimize, SFloat64Vec4(5.0, -7.0, 30.0, -4.0), SFloat64Vec4(8.0, -9.0, -20.0, 4.0), SFloat64Vec4(5.0, -9.0, -20.0, -4.0)));
	AssertTrue(IsVecAnswer(Int16Vec2Minimize, SInt16Vec2(5, -7), SInt16Vec2(8, -9), SInt16Vec2(5, -9)));
	AssertTrue(IsVecAnswer(Int16Vec3Minimize, SInt16Vec3(5, -7, 30), SInt16Vec3(8, -9, -20), SInt16Vec3(5, -9, -20)));
	AssertTrue(IsVecAnswer(Int16Vec4Minimize, SInt16Vec4(5, -7, 30, -4), SInt16Vec4(8, -9, -20, 4), SInt16Vec4(5, -9, -20, -4)));
	AssertTrue(IsVecAnswer(Int32Vec2Minimize, SInt32Vec2(5, -7), SInt32Vec2(8, -9), SInt32Vec2(5, -9)));
	AssertTrue(IsVecAnswer(Int32Vec3Minimize, SInt32Vec3(5, -7, 30), SInt32Vec3(8, -9, -20), SInt32Vec3(5, -9, -20)));
	AssertTrue(IsVecAnswer(Int32Vec4Minimize, SInt32Vec4(5, -7, 30, -4), SInt32Vec4(8, -9, -20, 4), SInt32Vec4(5, -9, -20, -4)));
	AssertTrue(IsVecAnswer(Int64Vec2Minimize, SInt64Vec2(5, -7), SInt64Vec2(8, -9), SInt64Vec2(5, -9)));
	AssertTrue(IsVecAnswer(Int64Vec3Minimize, SInt64Vec3(5, -7, 30), SInt64Vec3(8, -9, -20), SInt64Vec3(5, -9, -20)));
	AssertTrue(IsVecAnswer(Int64Vec4Minimize, SInt64Vec4(5, -7, 30, -4), SInt64Vec4(8, -9, -20, 4), SInt64Vec4(5, -9, -20, -4)));
	AssertTrue(IsVecAnswer(IntVec2Minimize, SIntVec2(5, -7), SIntVec2(8, -9), SIntVec2(5, -9)));
	AssertTrue(IsVecAnswer(Int32Vec3Minimize, SIntVec3(5, -7, 30), SIntVec3(8, -9, -20), SIntVec3(5, -9, -20)));
	AssertTrue(IsVecAnswer(IntVec4Minimize, SIntVec4(5, -7, 30, -4), SIntVec4(8, -9, -20, 4), SIntVec4(5, -9, -20, -4)));
	AssertTrue(IsVecAnswer(SizeVec2Minimize, SSizeVec2(50, 7), SSizeVec2(8, 60), SSizeVec2(8, 7)));
	AssertTrue(IsVecAnswer(UInt32Vec2Minimize, SUInt32Vec2(50, 7), SUInt32Vec2(8, 60), SUInt32Vec2(8, 7)));
}


//////////////////////////////////////////////////////////////////////////
//
// Each element is chosen by itself.
//
//////////////////////////////////////////////////////////////////////////
void TestVecMaximize(void)
{
	AssertTrue(IsVecAnswer(Float32Vec2Maximize, SFloat32Vec2(5.0f, -7.0f), SFloat32Vec2(8.0f, -9.0f), SFloat32Vec2(8.0f, -7.0f)));
	AssertTrue(IsVecAnswer(Float32Vec3Maximize, SFloat32Vec3(5.0f, -7.0f, 30.0f), SFloat32Vec3(8.0f, -9.0f, -20.0f), SFloat32Vec3(8.0f, -7.0f, 30.0f)));
	AssertTrue(IsVecAnswer(Float32Vec4Maximize, SFloat32Vec4(5.0f, -7.0f, 30.0f, -4.0f), SFloat32Vec4(8.0f, -9.0f, -20.0f, 4.0f), SFloat32Vec4(8.0f, -7.0f, 30.0f, 4.0f)));
	AssertTrue(IsVecAnswer(Float64Vec2Maximize, SFloat64Vec2(5.0, -7.0), SFloat64Vec2(8.0, -9.0), SFloat64Vec2(8.0, -7.0)));
	AssertTrue(IsVecAnswer(Float64Vec3Maximize, SFloat64Vec3(5.0, -7.0, 30.0), SFloat64Vec3(8.0, -9.0, -20.0), SFloat64Vec3(8.0, -7.0, 30.0)));
	AssertTrue(IsVecAnswer(Float64Vec4Maximize, SFloat64Vec4(5.0, -7.0, 30.0, -4.0), SFloat64Vec4(8.0, -9.0, -20.0, 4.0), SFloat64Vec4(8.0, -7.0, 30.0, 4.0)));
	AssertTrue(IsVecAnswer(Int16Vec2Maximize, SInt16Vec2(5, -7), SInt16Vec2(8, -9), SInt16Vec2(8, -7)));
	AssertTrue(IsVecAnswer(Int16Vec3Maximize, SInt16Vec3(5, -7, 30), SInt16Vec3(8, -9, -20), SInt16Vec3(8, -7, 30)));
	AssertTrue(IsVecAnswer(Int16Vec4Maximize, SInt16Vec4(5, -7, 30, -4), SInt16Vec4(8, -9, -20, 4), SInt16Vec4(8, -7, 30, 4)));
	AssertTrue(IsVecAnswer(Int32Vec2Maximize, SInt32Vec2(5, -7), SInt32Vec2(8, -9), SInt32Vec2(8, -7)));
	AssertTrue(IsVecAnswer(Int32Vec3Maximize, SInt32Vec3(5, -7, 30), SInt32Vec3(8, -9, -20), SInt32Vec3(8, -7, 30)));
	AssertTrue(IsVecAnswer(Int32Vec4Maximize, SInt32Vec4(5, -7, 30, -4), SInt32Vec4(8, -9, -20, 4), SInt32Vec4(8, -7, 30, 4)));
	AssertTrue(IsVecAnswer(Int64Vec2Maximize, SInt64Vec2(5, -7), SInt64Vec2(8, -9), SInt64Vec2(8, -7)));
	AssertTrue(IsVecAnswer(Int64Vec3Maximize, SInt64Vec3(5, -7, 30), SInt64Vec3(8, -9, -20), SInt64Vec3(8, -7, 30)));
	AssertTrue(IsVecAnswer(Int64Vec4Maximize, SInt64Vec4(5, -7, 30, -4), SInt64Vec4(8, -9, -20, 4), SInt64Vec4(8, -7, 30, 4)));
	AssertTrue(IsVecAnswer(IntVec2Maximize, SIntVec2(5, -7), SIntVec2(8, -9), SIntVec2(8, -7)));
	AssertTrue(IsVecAnswer(Int32Vec3Maximize, SIntVec3(5, -7, 30), SIntVec3(8, -9, -20), SIntVec3(8, -7, 30)));
	AssertTrue(IsVecAnswer(IntVec4Maximize, SIntVec4(5, -7, 30, -4), SIntVec4(8, -9, -20, 4), SIntVec4(8, -7, 30, 4)));
	AssertTrue(IsVecAnswer(SizeVec2Maximize, SSizeVec2(50, 7), SSizeVec2(8, 60), SSizeVec2(50, 60)));
	AssertTrue(IsVecAnswer(UInt32Vec2Maximize, SUInt32Vec2(50, 7), SUInt32Vec2(8, 60), SUInt32Vec2(50, 60)));
}


//////////////////////////////////////////////////////////////////////////
//
// Found over vectors that lie among other numbers.
//
//////////////////////////////////////////////////////////////////////////
void TestVecMinMax(void)
{
	AssertTrue(IsVecMinMax(Float32Vec2MinMax, SFloat32Vec2(5.0f, -7.0f), SFloat32Vec2(8.0f, -9.0f), SFloat32Vec2(-6.0f, 2.0f), SFloat32Vec2(-100.0f, 100.0f), SFloat32Vec2(-6.0f, -9.0f), SFloat32Vec2(8.0f, 2.0f)));
	AssertTrue(IsVecMinMax(Float32Vec3MinMax, SFloat32Vec3(5.0f, -7.0f, 30.0f), SFloat32Vec3(8.0f, -9.0f, -20.0f), SFloat32Vec3(-6.0f, 2.0f, 10.0f), SFloat32Vec3(-100.0f, 100.0f, -100.0f), SFloat32Vec3(-6.0f, -9.0f, -20.0f), SFloat32Vec3(8.0f, 2.0f, 30.0f)));
	AssertTrue(IsVecMinMax(Float32Vec4MinMax, SFloat32Vec4(5.0f, -7.0f, 30.0f, -4.0f), SFloat32Vec4(8.0f, -9.0f, -20.0f, 4.0f), SFloat32Vec4(-6.0f, 2.0f, 10.0f, 9.0f), SFloat32Vec4(-100.0f, 100.0f, -100.0f, 100.0f), SFloat32Vec4(-6.0f, -9.0f, -20.0f, -4.0f), SFloat32Vec4(8.0f, 2.0f, 30.0f, 9.0f)));
	AssertTrue(IsVecMinMax(Float64Vec2MinMax, SFloat64Vec2(5.0, -7.0), SFloat64Vec2(8.0, -9.0), SFloat64Vec2(-6.0, 2.0), SFloat64Vec2(-100.0, 100.0), SFloat64Vec2(-6.0, -9.0), SFloat64Vec2(8.0, 2.0)));
	AssertTrue(IsVecMinMax(Float64Vec3MinMax, SFloat64Vec3(5.0, -7.0, 30.0), SFloat64Vec3(8.0, -9.0, -20.0), SFloat64Vec3(-6.0, 2.0, 10.0), SFloat64Vec3(-100.0, 100.0, -100.0), SFloat64Vec3(-6.0, -9.0, -20.0), SFloat64Vec3(8.0, 2.0, 30.0)));
	AssertTrue(IsVecMinMax(Float64Vec4MinMax, SFloat64Vec4(5.0, -7.0, 30.0, -4.0), SFloat64Vec4(8.0, -9.0, -20.0, 4.0), SFloat64Vec4(-6.0, 2.0, 10.0, 9.0), SFloat64Vec4(-100.0, 100.0, -100.0, 100.0), SFloat64Vec4(-6.0, -9.0, -20.0, -4.0), SFloat64Vec4(8.0, 2.0, 30.0, 9.0)));
	AssertTrue(IsVecMinMax(Int16Vec2MinMax, SInt16Vec2(5, -7), SInt16Vec2(8, -9), SInt16Vec2(-6, 2), SInt16Vec2(-100, 100), SInt16Vec2(-6, -9), SInt16Vec2(8, 2)));
	AssertTrue(IsVecMinMax(Int16Vec3MinMax, SInt16Vec3(5, -7, 30), SInt16Vec3(8, -9, -20), SInt16Vec3(-6, 2, 10), SInt16Vec3(-100, 100, -100), SInt16Vec3(-6, -9, -20), SInt16Vec3(8, 2, 30)));
	AssertTrue(IsVecMinMax(Int16Vec4MinMax, SInt16Vec4(5, -7, 30, -4), SInt16Vec4(8, -9, -20, 4), SInt16Vec4(-6, 2, 10, 9), SInt16Vec4(-100, 100, -100, 100), SInt16Vec4(-6, -9, -20, -4), SInt16Vec4(8, 2, 30, 9)));
	AssertTrue(IsVecMinMax(Int32Vec2MinMax, SInt32Vec2(5, -7), SInt32Vec2(8, -9), SInt32Vec2(-6, 2), SInt32Vec2(-100, 100), SInt32Vec2(-6, -9), SInt32Vec2(8, 2)));
	AssertTrue((IsVecMinMax<SInt32Vec3, int, size>(Int32Vec3MinMax, SInt32Vec3(5, -7, 30), SInt32Vec3(8, -9, -20), SInt32Vec3(-6, 2, 10), SInt32Vec3(-100, 100, -100), SInt32Vec3(-6, -9, -20), SInt32Vec3(8, 2, 30))));
	AssertTrue(IsVecMinMax(Int32Vec4MinMax, SInt32Vec4(5, -7, 30, -4), SInt32Vec4(8, -9, -20, 4), SInt32Vec4(-6, 2, 10, 9), SInt32Vec4(-100, 100, -100, 100), SInt32Vec4(-6, -9, -20, -4), SInt32Vec4(8, 2, 30, 9)));
	AssertTrue(IsVecMinMax(Int64Vec2MinMax, SInt64Vec2(5, -7), SInt64Vec2(8, -9), SInt64Vec2(-6, 2), SInt64Vec2(-100, 100), SInt64Vec2(-6, -9), SInt64Vec2(8, 2)));
	AssertTrue(IsVecMinMax(Int64Vec3MinMax, SInt64Vec3(5, -7, 30), SInt64Vec3(8, -9, -20), SInt64Vec3(-6, 2, 10), SInt64Vec3(-100, 100, -100), SInt64Vec3(-6, -9, -20), SInt64Vec3(8, 2, 30)));
	AssertTrue(IsVecMinMax(Int64Vec4MinMax, SInt64Vec4(5, -7, 30, -4), SInt64Vec4(8, -9, -20, 4), SInt64Vec4(-6, 2, 10, 9), SInt64Vec4(-100, 100, -100, 100), SInt64Vec4(-6, -9, -20, -4), SInt64Vec4(8, 2, 30, 9)));
	AssertTrue(IsVecMinMax(IntVec2MinMax, SIntVec2(5, -7), SIntVec2(8, -9), SIntVec2(-6, 2), SIntVec2(-100, 100), SIntVec2(-6, -9), SIntVec2(8, 2)));
	AssertTrue((IsVecMinMax<SIntVec3, int, size>(Int32Vec3MinMax, SIntVec3(5, -7, 30), SIntVec3(8, -9, -20), SIntVec3(-6, 2, 10), SIntVec3(-100, 100, -100), SIntVec3(-6, -9, -20), SIntVec3(8, 2, 30))));
	AssertTrue(IsVecMinMax(IntVec4MinMax, SIntVec4(5, -7, 30, -4), SIntVec4(8, -9, -20, 4), SIntVec4(-6, 2, 10, 9), SIntVec4(-100, 100, -100, 100), SIntVec4(-6, -9, -20, -4), SIntVec4(8, 2, 30, 9)));
	AssertTrue(IsVecMinMax(SizeVec2MinMax, SSizeVec2(5, 70), SSizeVec2(8, 9), SSizeVec2(6, 20), SSizeVec2(0, 100), SSizeVec2(5, 9), SSizeVec2(8, 70)));
	AssertTrue(IsVecMinMax(UInt32Vec2MinMax, SUInt32Vec2(5, 70), SUInt32Vec2(8, 9), SUInt32Vec2(6, 20), SUInt32Vec2(0, 100), SUInt32Vec2(5, 9), SUInt32Vec2(8, 70)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVecLerp(void)
{
	AssertTrue(IsVecLerp(Float32Vec2Lerp, SFloat32Vec2(2.0f, -8.0f), SFloat32Vec2(8.0f, -4.0f), SFloat32Vec2(5.0f, -6.0f)));
	AssertTrue(IsVecLerp(Float32Vec3Lerp, SFloat32Vec3(2.0f, -8.0f, 30.0f), SFloat32Vec3(8.0f, -4.0f, -20.0f), SFloat32Vec3(5.0f, -6.0f, 5.0f)));
	AssertTrue(IsVecLerp(Float32Vec4Lerp, SFloat32Vec4(2.0f, -8.0f, 30.0f, 0.0f), SFloat32Vec4(8.0f, -4.0f, -20.0f, -6.0f), SFloat32Vec4(5.0f, -6.0f, 5.0f, -3.0f)));
	AssertTrue(IsVecLerp(Float64Vec2Lerp, SFloat64Vec2(2.0, -8.0), SFloat64Vec2(8.0, -4.0), SFloat64Vec2(5.0, -6.0)));
	AssertTrue(IsVecLerp(Float64Vec3Lerp, SFloat64Vec3(2.0, -8.0, 30.0), SFloat64Vec3(8.0, -4.0, -20.0), SFloat64Vec3(5.0, -6.0, 5.0)));
	AssertTrue(IsVecLerp(Float64Vec4Lerp, SFloat64Vec4(2.0, -8.0, 30.0, 0.0), SFloat64Vec4(8.0, -4.0, -20.0, -6.0), SFloat64Vec4(5.0, -6.0, 5.0, -3.0)));
	AssertTrue(IsVecLerp(Int16Vec2Lerp, SInt16Vec2(2, -8), SInt16Vec2(8, -4), SInt16Vec2(5, -6)));
	AssertTrue(IsVecLerp(Int16Vec3Lerp, SInt16Vec3(2, -8, 30), SInt16Vec3(8, -4, -20), SInt16Vec3(5, -6, 5)));
	AssertTrue(IsVecLerp(Int16Vec4Lerp, SInt16Vec4(2, -8, 30, 0), SInt16Vec4(8, -4, -20, -6), SInt16Vec4(5, -6, 5, -3)));
	AssertTrue(IsVecLerp(Int32Vec2Lerp, SInt32Vec2(2, -8), SInt32Vec2(8, -4), SInt32Vec2(5, -6)));
	AssertTrue((IsVecLerp<SInt32Vec3, float32>(Int32Vec3Lerp, SInt32Vec3(2, -8, 30), SInt32Vec3(8, -4, -20), SInt32Vec3(5, -6, 5))));
	AssertTrue(IsVecLerp(Int32Vec4Lerp, SInt32Vec4(2, -8, 30, 0), SInt32Vec4(8, -4, -20, -6), SInt32Vec4(5, -6, 5, -3)));
	AssertTrue(IsVecLerp(Int64Vec2Lerp, SInt64Vec2(2, -8), SInt64Vec2(8, -4), SInt64Vec2(5, -6)));
	AssertTrue(IsVecLerp(Int64Vec3Lerp, SInt64Vec3(2, -8, 30), SInt64Vec3(8, -4, -20), SInt64Vec3(5, -6, 5)));
	AssertTrue(IsVecLerp(Int64Vec4Lerp, SInt64Vec4(2, -8, 30, 0), SInt64Vec4(8, -4, -20, -6), SInt64Vec4(5, -6, 5, -3)));
	AssertTrue(IsVecLerp(IntVec2Lerp, SIntVec2(2, -8), SIntVec2(8, -4), SIntVec2(5, -6)));
	AssertTrue((IsVecLerp<SIntVec3, float32>(Int32Vec3Lerp, SIntVec3(2, -8, 30), SIntVec3(8, -4, -20), SIntVec3(5, -6, 5))));
	AssertTrue(IsVecLerp(IntVec4Lerp, SIntVec4(2, -8, 30, 0), SIntVec4(8, -4, -20, -6), SIntVec4(5, -6, 5, -3)));
	AssertTrue(IsVecLerp(SizeVec2Lerp, SSizeVec2(20, 0), SSizeVec2(10, 8), SSizeVec2(15, 4)));
	AssertTrue(IsVecLerp(UInt32Vec2Lerp, SUInt32Vec2(20, 0), SUInt32Vec2(10, 8), SUInt32Vec2(15, 4)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVecDot(void)
{
	SFloat32Vec4	sFloat32Left(1.0f, 2.0f, 3.0f, 4.0f);
	SFloat32Vec4	sFloat32Right(5.0f, -6.0f, 7.0f, 0.5f);
	SFloat64Vec4	sFloat64Left(1.0, 2.0, 3.0, 4.0);
	SFloat64Vec4	sFloat64Right(5.0, -6.0, 7.0, 0.5);
	SInt64Vec2		sInt64Vec2Left(3000000000LL, 2);
	SInt64Vec2		sInt64Vec2Right(3, -5);
	SInt64Vec3		sInt64Vec3Left(3000000000LL, 2, 7);
	SInt64Vec3		sInt64Vec3Right(3, -5, 10);
	SInt64Vec4		sInt64Vec4Left(3000000000LL, 2, 7, -1);
	SInt64Vec4		sInt64Vec4Right(3, -5, 10, 4);

	AssertFloat(16.0f, Float32Vec4Dot(&sFloat32Left, &sFloat32Right), 3);
	AssertDouble(16.0, Float64Vec4Dot(&sFloat64Left, &sFloat64Right), 3);
	AssertLong(8999999990LL, Int64Vec2Dot(&sInt64Vec2Left, &sInt64Vec2Right));
	AssertLong(9000000060LL, Int64Vec3Dot(&sInt64Vec3Left, &sInt64Vec3Right));
	AssertLong(9000000056LL, Int64Vec4Dot(&sInt64Vec4Left, &sInt64Vec4Right));
}


//////////////////////////////////////////////////////////////////////////
//
// The x axis crossed with the y axis is the z axis, and the answer may go
// where one of the two is.
//
//////////////////////////////////////////////////////////////////////////
void TestVecCross(void)
{
	SFloat64Vec2	sLeft(2.0, 3.0);
	SFloat64Vec2	sRight(5.0, 11.0);

	AssertDouble(7.0, Float64Vec2Cross(&sLeft, &sRight), 3);
	AssertDouble(-7.0, Float64Vec2Cross(&sRight, &sLeft), 3);

	AssertTrue(IsVecAnswer(Int16Vec3Cross, SInt16Vec3(1, 0, 0), SInt16Vec3(0, 1, 0), SInt16Vec3(0, 0, 1)));
	AssertTrue(IsVecAnswer(Int16Vec3Cross, SInt16Vec3(1, 2, 3), SInt16Vec3(4, 5, 7), SInt16Vec3(-1, 5, -3)));
	AssertTrue(IsVecAnswer(Int32Vec3Cross, SInt32Vec3(1, 0, 0), SInt32Vec3(0, 1, 0), SInt32Vec3(0, 0, 1)));
	AssertTrue(IsVecAnswer(Int32Vec3Cross, SInt32Vec3(1, 2, 3), SInt32Vec3(4, 5, 7), SInt32Vec3(-1, 5, -3)));
	AssertTrue(IsVecAnswer(Int64Vec3Cross, SInt64Vec3(1, 0, 0), SInt64Vec3(0, 1, 0), SInt64Vec3(0, 0, 1)));
	AssertTrue(IsVecAnswer(Int64Vec3Cross, SInt64Vec3(1, 2, 3), SInt64Vec3(4, 5, 7), SInt64Vec3(-1, 5, -3)));
	AssertTrue(IsVecAnswer(Int32Vec3Cross, SIntVec3(1, 0, 0), SIntVec3(0, 1, 0), SIntVec3(0, 0, 1)));
	AssertTrue(IsVecAnswer(Int32Vec3Cross, SIntVec3(1, 2, 3), SIntVec3(4, 5, 7), SIntVec3(-1, 5, -3)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether half way between the x and y axes is a unit direction between
// them, and half way between two opposite directions is no direction.
//
//////////////////////////////////////////////////////////////////////////
template<class V, class S>
static bool IsVecInterpolateNormal(void (*InterpolateNormal)(V*, const V*, const V*, S), V sAcross, V sUp, V sBack, V sBetween)
{
	V		sOut;
	V		sNone;

	InterpolateNormal(&sOut, &sAcross, &sUp, (S)0.5f);
	if (!sOut.CloselyEqual(&sBetween))
	{
		return false;
	}
	sNone.Zero();
	InterpolateNormal(&sOut, &sAcross, &sBack, (S)0.5f);
	return sOut == sNone;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVecInterpolateNormal(void)
{
	AssertTrue(IsVecInterpolateNormal(Float32Vec2InterpolateNormal, SFloat32Vec2(1.0f, 0.0f), SFloat32Vec2(0.0f, 1.0f), SFloat32Vec2(-1.0f, 0.0f), SFloat32Vec2(0.70710678f, 0.70710678f)));
	AssertTrue(IsVecInterpolateNormal(Float32Vec3InterpolateNormal, SFloat32Vec3(1.0f, 0.0f, 0.0f), SFloat32Vec3(0.0f, 1.0f, 0.0f), SFloat32Vec3(-1.0f, 0.0f, 0.0f), SFloat32Vec3(0.70710678f, 0.70710678f, 0.0f)));
	AssertTrue(IsVecInterpolateNormal(Float32Vec4InterpolateNormal, SFloat32Vec4(1.0f, 0.0f, 0.0f, 0.0f), SFloat32Vec4(0.0f, 1.0f, 0.0f, 0.0f), SFloat32Vec4(-1.0f, 0.0f, 0.0f, 0.0f), SFloat32Vec4(0.70710678f, 0.70710678f, 0.0f, 0.0f)));
	AssertTrue(IsVecInterpolateNormal(Float64Vec2InterpolateNormal, SFloat64Vec2(1.0, 0.0), SFloat64Vec2(0.0, 1.0), SFloat64Vec2(-1.0, 0.0), SFloat64Vec2(0.70710678118654752, 0.70710678118654752)));
	AssertTrue(IsVecInterpolateNormal(Float64Vec3InterpolateNormal, SFloat64Vec3(1.0, 0.0, 0.0), SFloat64Vec3(0.0, 1.0, 0.0), SFloat64Vec3(-1.0, 0.0, 0.0), SFloat64Vec3(0.70710678118654752, 0.70710678118654752, 0.0)));
	AssertTrue(IsVecInterpolateNormal(Float64Vec4InterpolateNormal, SFloat64Vec4(1.0, 0.0, 0.0, 0.0), SFloat64Vec4(0.0, 1.0, 0.0, 0.0), SFloat64Vec4(-1.0, 0.0, 0.0, 0.0), SFloat64Vec4(0.70710678118654752, 0.70710678118654752, 0.0, 0.0)));
}


//////////////////////////////////////////////////////////////////////////
//
// Anticlockwise seen from the axis's positive end.  A half turn puts a
// point the same way past the axis, and a third of a turn about the
// diagonal takes x to y, y to z and z to x.
//
//////////////////////////////////////////////////////////////////////////
void TestVecRotateAboutNormalisedAxis(void)
{
	SFloat32Vec3	sFloat32;
	SFloat32Vec3	sFloat32Point(1.0f, 2.0f, 3.0f);
	SFloat32Vec3	sFloat32Expected;
	SFloat64Vec3	sFloat64;
	SFloat64Vec3	sFloat64Point(1.0, 2.0, 3.0);
	SFloat64Vec3	sFloat64Expected;

	Float32Vec2RotateAboutNormalisedAxis(&sFloat32, sFloat32Point, 1.57079633f, SFloat32Vec2(1.0f, 0.0f));
	sFloat32Expected.Init(1.0f, -3.0f, 2.0f);
	AssertTrue(sFloat32.CloselyEqual(&sFloat32Expected));
	Float32Vec2RotateAboutNormalisedAxis(&sFloat32, sFloat32Point, 1.57079633f, SFloat32Vec2(0.0f, 1.0f));
	sFloat32Expected.Init(3.0f, 2.0f, -1.0f);
	AssertTrue(sFloat32.CloselyEqual(&sFloat32Expected));
	Float32Vec2RotateAboutNormalisedAxis(&sFloat32, sFloat32Point, 3.14159265f, SFloat32Vec2(0.6f, 0.8f));
	sFloat32Expected.Init(1.64f, 1.52f, -3.0f);
	AssertTrue(sFloat32.CloselyEqual(&sFloat32Expected));
	Float64Vec2RotateAboutNormalisedAxis(&sFloat64, sFloat64Point, 1.5707963267948966, SFloat64Vec2(1.0, 0.0));
	sFloat64Expected.Init(1.0, -3.0, 2.0);
	AssertTrue(sFloat64.CloselyEqual(&sFloat64Expected));
	Float64Vec2RotateAboutNormalisedAxis(&sFloat64, sFloat64Point, 1.5707963267948966, SFloat64Vec2(0.0, 1.0));
	sFloat64Expected.Init(3.0, 2.0, -1.0);
	AssertTrue(sFloat64.CloselyEqual(&sFloat64Expected));
	Float64Vec2RotateAboutNormalisedAxis(&sFloat64, sFloat64Point, 3.1415926535897932, SFloat64Vec2(0.6, 0.8));
	sFloat64Expected.Init(1.64, 1.52, -3.0);
	AssertTrue(sFloat64.CloselyEqual(&sFloat64Expected));
	Float64Vec3RotateAboutNormalisedAxis(&sFloat64, sFloat64Point, 1.5707963267948966, SFloat64Vec3(0.0, 0.0, 1.0));
	sFloat64Expected.Init(-2.0, 1.0, 3.0);
	AssertTrue(sFloat64.CloselyEqual(&sFloat64Expected));
	Float64Vec3RotateAboutNormalisedAxis(&sFloat64, sFloat64Point, 3.1415926535897932, SFloat64Vec3(0.6, 0.0, 0.8));
	sFloat64Expected.Init(2.6, -2.0, 1.8);
	AssertTrue(sFloat64.CloselyEqual(&sFloat64Expected));
	Float64Vec3RotateAboutNormalisedAxis(&sFloat64, sFloat64Point, 2.0943951023931955, SFloat64Vec3(0.57735026918962576, 0.57735026918962576, 0.57735026918962576));
	sFloat64Expected.Init(3.0, 1.0, 2.0);
	AssertTrue(sFloat64.CloselyEqual(&sFloat64Expected));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVecFunctions(void)
{
	BeginTests();
	NumberInit();

	TestVecSubtract();
	TestVecMinimize();
	TestVecMaximize();
	TestVecMinMax();
	TestVecLerp();
	TestVecDot();
	TestVecCross();
	TestVecInterpolateNormal();
	TestVecRotateAboutNormalisedAxis();

	NumberKill();
	TestStatistics();
}
