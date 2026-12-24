#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// Two texts compared line by line, blank lines left out, are alike when
// both have no lines at all, as when both have the same lines.
//
//////////////////////////////////////////////////////////////////////////
void TestAssertStringApproximate(void)
{
	AssertTrue(PrivateAssertStringApproximate("", "", true, NULL, __LINE__, __FILE__));
	AssertTrue(PrivateAssertStringApproximate("\n  \n", "", true, NULL, __LINE__, __FILE__));
	AssertTrue(PrivateAssertStringApproximate("", "\t\n", true, NULL, __LINE__, __FILE__));
	AssertTrue(PrivateAssertStringApproximate("a\n\nb\n", "  a\nb", true, NULL, __LINE__, __FILE__));
}


//////////////////////////////////////////////////////////////////////////
//
// A NaN is only what was expected if a NaN was.
//
//////////////////////////////////////////////////////////////////////////
void TestAssertNaN(void)
{
	uint32	uiNaN;
	uint64	uiDoubleNaN;
	uint32	uiInfinity;
	float32	fNaN;
	float64	fDoubleNaN;
	float32	fInfinity;

	uiNaN = 0x7fc00000;
	uiDoubleNaN = 0x7ff8000000000000ULL;
	uiInfinity = 0x7f800000;
	memcpy(&fNaN, &uiNaN, sizeof(float32));
	memcpy(&fDoubleNaN, &uiDoubleNaN, sizeof(float64));
	memcpy(&fInfinity, &uiInfinity, sizeof(float32));

	AssertTrue(IsFloatExpected(1.25f, 1.2501f, 2));
	AssertFalse(IsFloatExpected(1.25f, 1.35f, 2));
	AssertFalse(IsFloatExpected(1.25f, fNaN, 2));
	AssertFalse(IsFloatExpected(fNaN, 1.25f, 2));
	AssertTrue(IsFloatExpected(fNaN, fNaN, 2));
	AssertFalse(IsFloatExpected(1.25f, fInfinity, 2));
	AssertTrue(IsFloatExpected(fInfinity, fInfinity, 2));

	AssertTrue(IsDoubleExpected(1.25, 1.2501, 2));
	AssertFalse(IsDoubleExpected(1.25, 1.35, 2));
	AssertFalse(IsDoubleExpected(1.25, fDoubleNaN, 2));
	AssertFalse(IsDoubleExpected(fDoubleNaN, 1.25, 2));
	AssertTrue(IsDoubleExpected(fDoubleNaN, fDoubleNaN, 2));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestAssert(void)
{
	BeginTests();

	TestAssertStringApproximate();
	TestAssertNaN();

	TestStatistics();
}
