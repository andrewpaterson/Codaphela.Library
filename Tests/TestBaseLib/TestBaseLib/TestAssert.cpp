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
//
//////////////////////////////////////////////////////////////////////////
void TestAssert(void)
{
	BeginTests();

	TestAssertStringApproximate();

	TestStatistics();
}
