#include "BaseLib/StackMemory.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStackMemoryCompilation(void)
{
	CStackMemory<>	cTemp;
	void*			pv;

	pv = cTemp.Init(8);
	AssertPointer(&cTemp, pv);
	cTemp.Kill();

	pv = cTemp.Init(12 KB);
	AssertNotPointer(&cTemp, pv);
	cTemp.Kill();
}
