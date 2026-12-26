#include "BaseLib/LogString.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void TestJavaParserPrintFloat32(void)
{
	AssertString("848394.5", FloatToString(848394.5));
	AssertString("8483945", FloatToString(8483945));
	AssertString("8476.5", FloatToString(8476.5));
	AssertString("127", FloatToString(127));
	AssertString("-1", FloatToString(-1));
}



//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void TestJavaParserPrintFloat(void)
{
	BeginTests();

	TestJavaParserPrintFloat32();

	TestStatistics();
}

