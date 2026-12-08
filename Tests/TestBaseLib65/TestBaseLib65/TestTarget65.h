#ifndef __TEST_TARGET_65_H__
#define __TEST_TARGET_65_H__
#include "CppCompilerLib/CPPTarget.h"


//The processor a 65 test (TestBaseLib65, TestStandardLib65, TestSupportLib65, HCP65's TestLibc65) compiles for and
//runs on, as its command line names it.  The targets have no state: each test shares one of each.
CCPPTarget*	TestTarget65C64(void);
CCPPTarget*	TestTargetW65C816(void);
bool		TestTarget65Choose(int argc, char** argv, CCPPTarget** ppcDest);
const char*	TestTarget65Name(CCPPTarget* pcTarget);


#endif // __TEST_TARGET_65_H__
