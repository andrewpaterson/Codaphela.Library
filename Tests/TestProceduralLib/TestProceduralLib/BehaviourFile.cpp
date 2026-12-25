#include "BaseLib/FileUtil.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "BehaviourFile.h"


#define BEHAVIOUR_FILE_DIRECTORY	"Output" _FS_ "Behaviour"
#define BEHAVIOUR_FILE_PATH			"Output" _FS_ "Behaviour" _FS_ BEHAVIOUR_FILE_NAME


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void WriteBehaviourFile(CPointer pObject)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(BEHAVIOUR_FILE_DIRECTORY);
	AssertTrue(cFileUtil.TouchDir(BEHAVIOUR_FILE_DIRECTORY));
	AssertTrue(WriteNamedObjectFile(pObject.BaseObject(), BEHAVIOUR_FILE_PATH));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void RestartObjects(void)
{
	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	ObjectsInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Null if it can't be read.
//
//////////////////////////////////////////////////////////////////////////
CPointer ReadBehaviourFile(void)
{
	CFileUtil	cFileUtil;
	CPointer	pObject;
	bool		bRefused;

	bRefused = true;
	pObject = ReadNamedObjectFile(BEHAVIOUR_FILE_PATH, BEHAVIOUR_FILE_NAME, &bRefused);
	AssertFalse(bRefused);
	AssertTrue(pObject.IsNotNull());
	cFileUtil.RemoveDir(BEHAVIOUR_FILE_DIRECTORY);
	return pObject;
}

