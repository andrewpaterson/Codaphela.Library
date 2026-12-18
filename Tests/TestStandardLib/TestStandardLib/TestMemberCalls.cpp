#include "StandardLib/TimerAlarm.h"
#include "StandardLib/Action.h"
#include "BaseLib/Timer.h"
#include "BaseLib/Chars.h"
#include "StandardLib/MemberCalls.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A call added to pcCalls; none if it can't be added (the test's counts
// then fail).
//
//////////////////////////////////////////////////////////////////////////
template<class O, class F>
static void AddCall(CMemberCalls* pcCalls, O* pcObject, F fFunction)
{
	SMemberCall*	psCall;

	psCall = pcCalls->Add();
	if (psCall)
	{
		psCall->Init(pcObject, fFunction);
	}
}


class CTestMemberCallsTarget
{
public:
	CChars			mszCalled;
	CMemberCalls*	mpcCalls;
	bool			mbAnswer;
	int				miValue;

	void Init(CMemberCalls* pcCalls)
	{
		mszCalled.Init();
		mpcCalls = pcCalls;
		mbAnswer = false;
		miValue = 0;
		mpvOther = NULL;
	}

	void Kill(void)
	{
		mszCalled.Kill();
	}

	void Plain(void)
	{
		mszCalled.Append("Plain ");
	}

	void With(CChars* psz)
	{
		mszCalled.Append("With ");
		mszCalled.Append(psz->Text());
		mszCalled.Append(" ");
	}

	void WithValue(CChars* psz, int iValue)
	{
		mszCalled.Append("WithValue ");
		mszCalled.Append(psz->Text());
		mszCalled.Append(" ");
		miValue = iValue;
	}

	void RemovesItself(void)
	{
		mszCalled.Append("RemovesItself ");
		mpcCalls->Remove(this);
	}

	void AddsPlain(void)
	{
		mszCalled.Append("AddsPlain ");
		AddCall(mpcCalls, this, &CTestMemberCallsTarget::Plain);
	}

	void CallsAgain(void)
	{
		mszCalled.Append("CallsAgain ");
		if (miValue == 0)
		{
			miValue = 1;
			mpcCalls->Call(NULL, NULL);
		}
	}

	void RemovesOther(void)
	{
		mszCalled.Append("RemovesOther ");
		if (mpvOther != NULL)
		{
			mpcCalls->Remove(mpvOther);
			mpvOther = NULL;
		}
	}

	void*	mpvOther;

	bool Answer(void)
	{
		return mbAnswer;
	}
};


//Puts the target's base second, so a pointer to it isn't the same as a pointer to the object.
class CTestMemberCallsOther
{
public:
	int		miOther;
};


class CTestMemberCallsDerived : public CTestMemberCallsOther, public CTestMemberCallsTarget
{
public:
	void Derived(void)
	{
		mszCalled.Append("Derived ");
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemberCallShapes(void)
{
	CMemberCalls			cCalls;
	CTestMemberCallsTarget	cTarget;
	CChars					sz;
	int						iValue;

	cCalls.Init();
	cTarget.Init(&cCalls);
	sz.Init("Bob");
	iValue = 7;

	AddCall(&cCalls, &cTarget, &CTestMemberCallsTarget::Plain);
	AddCall(&cCalls, &cTarget, &CTestMemberCallsTarget::With);
	AddCall(&cCalls, &cTarget, &CTestMemberCallsTarget::WithValue);
	AssertSize(3, cCalls.NumCalls());

	cCalls.Call(&sz, &iValue);
	AssertString("Plain With Bob WithValue Bob ", cTarget.mszCalled.Text());
	AssertInt(7, cTarget.miValue);

	sz.Kill();
	cTarget.Kill();
	cCalls.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemberCallAsk(void)
{
	SMemberCall				sCall;
	CTestMemberCallsTarget	cTarget;

	cTarget.Init(NULL);
	sCall.Clear();
	AssertFalse(sCall.IsSet());

	sCall.Init(&cTarget, &CTestMemberCallsTarget::Answer);
	AssertTrue(sCall.IsSet());
	AssertFalse(sCall.Ask());
	cTarget.mbAnswer = true;
	AssertTrue(sCall.Ask());

	cTarget.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemberCallsRemove(void)
{
	CMemberCalls			cCalls;
	CTestMemberCallsTarget	cFirst;
	CTestMemberCallsTarget	cSecond;

	cCalls.Init();
	cFirst.Init(&cCalls);
	cSecond.Init(&cCalls);

	AddCall(&cCalls, &cFirst, &CTestMemberCallsTarget::Plain);
	AddCall(&cCalls, &cSecond, &CTestMemberCallsTarget::Plain);
	AddCall(&cCalls, &cFirst, &CTestMemberCallsTarget::Plain);

	AssertTrue(cCalls.Remove(&cFirst));
	AssertSize(1, cCalls.NumCalls());
	AssertFalse(cCalls.Remove(&cFirst));

	cCalls.Call(NULL, NULL);
	AssertString("", cFirst.mszCalled.Text());
	AssertString("Plain ", cSecond.mszCalled.Text());

	cSecond.Kill();
	cFirst.Kill();
	cCalls.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A call removed by an earlier one isn't called.  One added while they're
// called isn't called until the next time.
//
//////////////////////////////////////////////////////////////////////////
void TestMemberCallsChangedWhileCalled(void)
{
	CMemberCalls			cCalls;
	CTestMemberCallsTarget	cRemover;
	CTestMemberCallsTarget	cAfter;

	cCalls.Init();
	cRemover.Init(&cCalls);
	cAfter.Init(&cCalls);

	AddCall(&cCalls, &cRemover, &CTestMemberCallsTarget::RemovesItself);
	AddCall(&cCalls, &cRemover, &CTestMemberCallsTarget::Plain);
	AddCall(&cCalls, &cAfter, &CTestMemberCallsTarget::Plain);

	cCalls.Call(NULL, NULL);
	AssertString("RemovesItself ", cRemover.mszCalled.Text());
	AssertString("Plain ", cAfter.mszCalled.Text());
	AssertSize(1, cCalls.NumCalls());

	cAfter.Kill();
	cRemover.Kill();
	cCalls.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Calls added while they're running (even many, moving the array) are
// called the next time.  Calls removed while they're running, by a call
// made from inside a call too, aren't counted, aren't called, and are
// gone once the calls return.
//
//////////////////////////////////////////////////////////////////////////
void TestMemberCallsAddedAndRemovedWhileCalled(void)
{
	CMemberCalls			cCalls;
	CTestMemberCallsTarget	cAdder;
	CTestMemberCallsTarget	cAgain;
	CTestMemberCallsTarget	cRemover;
	CTestMemberCallsTarget	cRemoved;
	size					i;

	cCalls.Init();
	cAdder.Init(&cCalls);
	cAgain.Init(&cCalls);
	cRemover.Init(&cCalls);
	cRemoved.Init(&cCalls);

	for (i = 0; i < 20; i++)
	{
		AddCall(&cCalls, &cAdder, &CTestMemberCallsTarget::AddsPlain);
	}
	cCalls.Call(NULL, NULL);
	AssertSize(40, cCalls.NumCalls());
	AssertInt(20 * 10, (int)cAdder.mszCalled.Length());
	AssertTrue(cCalls.Remove(&cAdder));
	AssertSize(0, cCalls.NumCalls());
	cAdder.mszCalled.Clear();

	//Again calls the calls from inside, and the remover takes the removed out there: the outer call doesn't call it.
	cRemover.mpvOther = &cRemoved;
	AddCall(&cCalls, &cAgain, &CTestMemberCallsTarget::CallsAgain);
	AddCall(&cCalls, &cRemover, &CTestMemberCallsTarget::RemovesOther);
	AddCall(&cCalls, &cRemoved, &CTestMemberCallsTarget::Plain);
	AddCall(&cCalls, &cRemoved, &CTestMemberCallsTarget::Plain);
	cCalls.Call(NULL, NULL);
	AssertString("CallsAgain CallsAgain ", cAgain.mszCalled.Text());
	AssertString("RemovesOther RemovesOther ", cRemover.mszCalled.Text());
	AssertString("", cRemoved.mszCalled.Text());
	AssertSize(2, cCalls.NumCalls());
	AssertFalse(cCalls.Remove(&cRemoved));

	cCalls.Call(NULL, NULL);
	AssertString("CallsAgain CallsAgain CallsAgain ", cAgain.mszCalled.Text());
	AssertSize(2, cCalls.NumCalls());

	cRemoved.Kill();
	cRemover.Kill();
	cAgain.Kill();
	cAdder.Kill();
	cCalls.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The function is called on the right part of an object whose class
// derives from the function's after another base.  Its calls are removed
// with the object as it was given or as the function's class.
//
//////////////////////////////////////////////////////////////////////////
void TestMemberCallsDerived(void)
{
	CMemberCalls			cCalls;
	CTestMemberCallsDerived	cDerived;

	cCalls.Init();
	cDerived.Init(&cCalls);

	AddCall(&cCalls, &cDerived, &CTestMemberCallsTarget::Plain);
	AddCall(&cCalls, &cDerived, &CTestMemberCallsDerived::Derived);
	cCalls.Call(NULL, NULL);
	AssertString("Plain Derived ", cDerived.mszCalled.Text());

	AssertTrue(cCalls.Remove(&cDerived));
	AssertSize(0, cCalls.NumCalls());

	AddCall(&cCalls, &cDerived, &CTestMemberCallsTarget::Plain);
	AssertTrue(cCalls.Remove((CTestMemberCallsTarget*)&cDerived));
	AssertSize(0, cCalls.NumCalls());

	cDerived.Kill();
	cCalls.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A bool() member called without a place for its answer (Call, not Ask)
// is called, and the answer dropped.
//
//////////////////////////////////////////////////////////////////////////
void TestMemberCallAnswerDropped(void)
{
	SMemberCall				sCall;
	CTestMemberCallsTarget	cTarget;

	cTarget.Init(NULL);
	cTarget.mbAnswer = true;
	sCall.Init(&cTarget, &CTestMemberCallsTarget::Answer);
	sCall.Call(NULL);
	AssertTrue(sCall.Ask());
	cTarget.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
class CTestAlarmCounter
{
public:
	size	muiFired;

	void Fired(CAction* pcAction, void* pvContext) { muiFired++; }
};


//////////////////////////////////////////////////////////////////////////
//
// A repeating alarm that overran by more than its period fires once, and
// keeps in step with its period, rather than on every Update until it
// catches up.
//
//////////////////////////////////////////////////////////////////////////
void TestMemberCallsAlarmOverrun(void)
{
	CAction				cAction;
	CTimerAlarm			cAlarm;
	CTestAlarmCounter	cCounter;
	int64				iUpdateTime;

	iUpdateTime = gcTimer.miUpdateTime;
	cCounter.muiFired = 0;
	cAction.Init("Alarm");
	cAction.Add(&cCounter, &CTestAlarmCounter::Fired);
	cAlarm.Init(&cAction, "Every 10", 10, true);

	gcTimer.miUpdateTime = 5;
	cAlarm.Update();
	AssertSize(0, cCounter.muiFired);

	//25ms over: it fires, and is due again in 5ms.
	gcTimer.miUpdateTime = 35;
	cAlarm.Update();
	AssertSize(1, cCounter.muiFired);
	gcTimer.miUpdateTime = 0;
	cAlarm.Update();
	AssertSize(1, cCounter.muiFired);
	gcTimer.miUpdateTime = 5;
	cAlarm.Update();
	AssertSize(2, cCounter.muiFired);

	cAlarm.Kill();
	cAction.Kill();
	gcTimer.miUpdateTime = iUpdateTime;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemberCalls(void)
{
	BeginTests();

	TestMemberCallShapes();
	TestMemberCallAsk();
	TestMemberCallAnswerDropped();
	TestMemberCallsAlarmOverrun();
	TestMemberCallsRemove();
	TestMemberCallsChangedWhileCalled();
	TestMemberCallsAddedAndRemovedWhileCalled();
	TestMemberCallsDerived();

	TestStatistics();
}

