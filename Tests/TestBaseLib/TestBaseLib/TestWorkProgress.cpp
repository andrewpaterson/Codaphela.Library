#include "BaseLib/WorkProgress.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWorkProgressStep(void)
{
	CWorkProgress	cProgress;
	uint16			uiDone;

	uiDone = 77;
	cProgress.Init(&uiDone);
	AssertInt(0, uiDone);
	cProgress.Step(1, 4);
	AssertInt(2500, uiDone);
	cProgress.Step(2, 3);
	AssertInt(6666, uiDone);
	cProgress.Step(3, 3);
	AssertInt(WORK_PROGRESS_WHOLE, uiDone);

	//More than 16 bits of them, and more done than there are, and none to do.
	cProgress.Step(1000000, 4000000);
	AssertInt(2500, uiDone);
	cProgress.Step(5, 4);
	AssertInt(WORK_PROGRESS_WHOLE, uiDone);
	cProgress.Step(0, 4);
	AssertInt(0, uiDone);
	cProgress.Step(0, 0);
	AssertInt(WORK_PROGRESS_WHOLE, uiDone);
}


//////////////////////////////////////////////////////////////////////////
//
// A part of the work, and a part of that.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkProgressParts(void)
{
	CWorkProgress	cWhole;
	CWorkProgress	cPart;
	CWorkProgress	cInner;
	uint16			uiDone;

	cWhole.Init(&uiDone);
	cPart.Init(&cWhole, 2000, 6000);
	AssertInt(2000, uiDone);
	cPart.Step(1, 2);
	AssertInt(4000, uiDone);
	cInner.Init(&cPart, 5000, 7500);
	AssertInt(4000, uiDone);
	cInner.Step(1, 2);
	AssertInt(4500, uiDone);
	cInner.Step(2, 2);
	AssertInt(5000, uiDone);
	cPart.Step(2, 2);
	AssertInt(6000, uiDone);
	cPart.Init(&cWhole, 6000, WORK_PROGRESS_WHOLE);
	AssertInt(6000, uiDone);
	cPart.Step(1, 1);
	AssertInt(WORK_PROGRESS_WHOLE, uiDone);
}


//////////////////////////////////////////////////////////////////////////
//
// With no one to tell, nothing is told.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkProgressNoOne(void)
{
	CWorkProgress	cWhole;
	CWorkProgress	cPart;

	cWhole.Init(NULL);
	cWhole.Step(1, 2);
	cPart.Init(&cWhole, 0, 5000);
	cPart.Step(1, 2);
	cPart.Init(NULL, 0, 5000);
	cPart.Step(1, 2);
	Pass();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWorkProgress(void)
{
	BeginTests();

	TestWorkProgressStep();
	TestWorkProgressParts();
	TestWorkProgressNoOne();

	TestStatistics();
}

