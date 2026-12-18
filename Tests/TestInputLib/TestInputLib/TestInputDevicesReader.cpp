#include "BaseLib/Logger.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/XMLParser.h"
#include "BaseLib/Markup.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileBasic.h"
#include "StandardLib/Objects.h"
#include "InputLib/Input.h"
#include "InputLib/InputDevicesReader.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A Named variables tag whose ID names no device fails, and its error
// names the ID it was given (it was killed before the error was logged).
//
//////////////////////////////////////////////////////////////////////////
void TestInputDevicesReaderNamedNotFound(void)
{
	Ptr<CInput>				pInput;
	CInputDevicesReader		cReader;
	CInputDeviceDesc*		pcDesc;
	CMarkup					cMarkup;
	CXMLParser				cXMLParser;
	CMemoryFile				cMemory;
	CFileBasic				cBasicMemory;
	SLogConfig				sLogConfig;
	char					szLogged[1024];
	bool					bResult;
	char					szXML[] = "<?xml version=\"1.0\" encoding='UTF-8'?><Variables Type=\"Named\">No Such Device</Variables>";

	pInput = OMalloc<CInput>((CNativeInput*)NULL);
	ORoot()->Add(pInput);

	cMarkup.Init();
	cXMLParser.Init(szXML, "", &cMarkup, NULL);
	AssertTritrue(cXMLParser.Parse());
	cXMLParser.Kill();

	pcDesc = pInput->GetDevices()->CreateDescription("Test Device", "Test Device", NULL, true);
	AssertNotNull(pcDesc);
	cReader.Init(pInput->GetDevices(), "");
	sLogConfig = gcLogger.SetSilent();
	cMemory.Init();
	gcLogger.AddOutput(&cMemory);
	bResult = cReader.ReadVariables1(cMarkup.GetRootTag(), pcDesc);
	gcLogger.RemoveOutput(&cMemory);
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(bResult);

	memset(szLogged, 0, sizeof(szLogged));
	cMemory.Open(EFM_Read);
	cBasicMemory.Init(&cMemory);
	cBasicMemory.ReadStringChars(szLogged, (size)((cBasicMemory.Size() < (filePos)sizeof(szLogged) - 1) ? cBasicMemory.Size() : (filePos)sizeof(szLogged) - 1));
	cMemory.Close();
	cBasicMemory.Kill();
	cMemory.Kill();
	AssertNotNull(strstr(szLogged, "did not contain a valid device ID [No Such Device] while parsing [Test Device]"));

	cReader.Kill();
	cMarkup.Kill();
	ORoot()->Remove(pInput);
	pInput = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestInputDevicesReader(void)
{
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();

	BeginTests();

	TestInputDevicesReaderNamedNotFound();

	TestStatistics();

	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
}
