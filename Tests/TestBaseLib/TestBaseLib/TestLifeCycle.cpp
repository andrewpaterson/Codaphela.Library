#include "BaseLib/LifeCycle.h"
#include "TestLib/Assert.h"


//Counts its kills.
class CTestLifeObject : public CKillable
{
public:
	int		miKills;

	void	Init(void) { miKills = 0; }
	void	Kill(void) override { miKills++; }
};


//////////////////////////////////////////////////////////////////////////
//
// A life is killed when it has been, whether it was to kill its object or
// not, or had none.
//
//////////////////////////////////////////////////////////////////////////
void TestLifeCycleIsKilled(void)
{
	CTestLifeObject				cObject;
	CTestLifeObject*			pcObject;
	CLife<CTestLifeObject>		cLife;
	CLifeInit<CTestLifeObject>	cInit;

	cLife._Init();
	AssertFalse(cLife.IsInitialised());
	cLife.Kill();
	AssertFalse(cLife.IsKilled());

	cObject.Init();
	cInit = LifeLocal<CTestLifeObject>(&cObject);
	cInit.ConfigureLife(&cLife, &pcObject);
	AssertTrue(cLife.IsInitialised());
	AssertTrue(cLife.HasLifeCycleObject());
	AssertFalse(cLife.IsKilled());
	cLife.Kill();
	AssertTrue(cLife.IsKilled());
	AssertFalse(cLife.IsInitialised());
	AssertFalse(cLife.HasLifeCycleObject());
	AssertNull(pcObject);
	AssertInt(0, cObject.miKills);

	cInit.Init(&cObject, false, true);
	cInit.ConfigureLife(&cLife, &pcObject);
	AssertFalse(cLife.IsKilled());
	cLife.Kill();
	AssertTrue(cLife.IsKilled());
	AssertInt(1, cObject.miKills);
	//noinspection KillPaths: Killed twice to see that it may be.
	cLife.Kill();
	AssertTrue(cLife.IsKilled());
	AssertInt(1, cObject.miKills);

	cInit = LifeNull<CTestLifeObject>();
	cInit.ConfigureLife(&cLife, &pcObject);
	AssertFalse(cLife.HasLifeCycleObject());
	cLife.Kill();
	AssertTrue(cLife.IsKilled());

	cInit = LifeAlloc<CTestLifeObject, CTestLifeObject>();
	cInit.ConfigureLife(&cLife, &pcObject);
	cLife.Kill();
	AssertTrue(cLife.IsKilled());
	AssertNull(pcObject);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLifeCycle(void)
{
	BeginTests();

	TestLifeCycleIsKilled();

	TestStatistics();
}
