#ifndef __TEST_CPP_W65C816_H__
#define __TEST_CPP_W65C816_H__
#include "BaseLib/PrimitiveTypes.h"


class CCPPCompileOptions;
class CChars;


CCPPCompileOptions*	TestCPP816Options(void);
int32				TestCPP816Run(const char* szSource, bool bLockstep = false);
int32				TestCPP816RunListed(const char* szSource, const char** aszUnits, CChars* pszListing, uint32* puiResults, size uiResults, bool bReturns = true);
bool				TestCPP816Calls(const char* szListing, const char* szPrefix, const char* szSuffix);


#endif // __TEST_CPP_W65C816_H__
