#include "AssertGeometric.h"


//////////////////////////////////////////////////////////////////////////
//
// A two part int vector's x and y, each asserted: what SIntVec2's and
// SInt32Vec2's asserts share.
//
//////////////////////////////////////////////////////////////////////////
static bool AssertIntVec2Parts(int32 iExpectedX, int32 iExpectedY, int32 iActualX, int32 iActualY, int iLine, char* szFile)
{
	if (!PrivateAssertInt(iExpectedX, iActualX, "SIntVec2.x", iLine, szFile))
	{
		return false;
	}
	return PrivateAssertInt(iExpectedY, iActualY, "SIntVec2.y", iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertIntVec2(int iExpectedX, int iExpectedY, SIntVec2* psActual, int iLine, char* szFile)
{
	return AssertIntVec2Parts(iExpectedX, iExpectedY, psActual->x, psActual->y, iLine, szFile);
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertInt32Vec2(int32 iExpectedX, int32 iExpectedY, SInt32Vec2* psActual, int iLine, char* szFile)
{
	return AssertIntVec2Parts(iExpectedX, iExpectedY, psActual->x, psActual->y, iLine, szFile);
}

