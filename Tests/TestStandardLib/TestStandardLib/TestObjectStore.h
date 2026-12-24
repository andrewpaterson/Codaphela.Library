#ifndef __TEST_OBJECT_STORE_H__
#define __TEST_OBJECT_STORE_H__
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"


//A Codabase in a directory with the objects over it.  A test opens and closes it as a program's runs would.
struct STestObjectStore
{
	CCodabase*	pcDatabase;
	CSequence*	pcSequence;

	void Init(const char* szDirectory, EIndexWriteThrough eWriteThrough = IWT_No)
	{
		pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
		pcDatabase = CCodabaseFactory::Create(szDirectory, eWriteThrough, DS_No);
		AssertTrue(pcDatabase->Open());
		ObjectsInit(pcDatabase, pcSequence);
	}

	void Kill(void)
	{
		Close(true);
	}

	//bCommitted: whether Close is to say that all is well.  What it logs when it doesn't is asked for by the caller.
	void Close(bool bCommitted)
	{
		ObjectsKill(false);
		AssertBool(bCommitted, pcDatabase->Close());
		KillStore();
	}

	//The process dying: nothing more is flushed or committed.
	void Crash(void)
	{
		ObjectsKill(false);
		KillStore();
	}

private:
	void KillStore(void)
	{
		SafeKill(pcDatabase);
		SafeKill(pcSequence);
	}
};


#endif // __TEST_OBJECT_STORE_H__

