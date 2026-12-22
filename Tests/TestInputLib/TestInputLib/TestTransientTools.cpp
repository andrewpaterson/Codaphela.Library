#include "BaseLib/Chars.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "InputLib/Input.h"
#include "InputLib/InputDataFormat.h"
#include "InputLib/InputDataFormats.h"
#include "InputLib/InputDevices.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertTransient.h"


//////////////////////////////////////////////////////////////////////////
//
// Each class objects.md lists here ("The tools that are transient") is
// transient (its Class() calls Transient()), and an OP allocation of one
// is the logged error: InputLib's input devices and their data formats.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientTools(void)
{
	CChars	szWrong;

	BeginTests();
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();

	szWrong.Init();
	CheckTransientClass<CInput>("CInput", &szWrong);
	CheckTransientClass<CInputDevices>("CInputDevices", &szWrong);
	CheckTransientClass<CInputDataFormat>("CInputDataFormat", &szWrong);
	CheckTransientClass<CInputDataFormats>("CInputDataFormats", &szWrong);
	AssertString("", szWrong.Text());
	szWrong.Kill();

	ObjectsKill();
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	TestStatistics();
}
