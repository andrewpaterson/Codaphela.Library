#include "InputLib/InputChordCriteria.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// An ordered criteria holding actions, a group and an ordered criteria:
// its size counts what they hold; removing its last action kills it (a
// nested criteria's array is freed: an ASan build sees it otherwise);
// Kill kills them all.
//
//////////////////////////////////////////////////////////////////////////
void TestInputChordCriteriaOrdered(void)
{
	COrderedInputChordCriteria	cOrdered;
	CGroupInputChordCriteria*	pcGroup;
	COrderedInputChordCriteria*	pcInner;

	cOrdered.Init();
	AssertInt(BAA_Ordered, cOrdered.eAction);
	AssertInt(BAA_Active, cOrdered.AddActiveAction(NULL)->eAction);
	AssertInt(BAA_Inactive, cOrdered.AddInactiveAction(NULL)->eAction);
	pcGroup = cOrdered.AddGroupAction();
	pcGroup->AddActiveAction(NULL);
	pcGroup->AddInactiveAction(NULL);
	pcInner = cOrdered.AddOrderedAction();
	pcInner->AddActiveAction(NULL);
	pcInner->AddGroupAction()->AddActiveAction(NULL);
	AssertSize(4, cOrdered.mausBasicActionCriteria.NumElements());
	AssertSize(6, cOrdered.Size());

	cOrdered.RemoveLastAction();
	AssertSize(3, cOrdered.mausBasicActionCriteria.NumElements());
	AssertSize(4, cOrdered.Size());
	cOrdered.RemoveLastAction();
	AssertSize(2, cOrdered.Size());

	cOrdered.AddOrderedAction()->AddActiveAction(NULL);
	AssertSize(3, cOrdered.Size());
	cOrdered.Kill();
	//noinspection KillPaths: what the Kill leaves is what is tested.
	AssertInt(BAA_Unknown, cOrdered.eAction);
	//noinspection KillPaths: as above.
	AssertSize(0, cOrdered.mausBasicActionCriteria.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestInputChordCriteria(void)
{
	BeginTests();

	TestInputChordCriteriaOrdered();

	TestStatistics();
}
