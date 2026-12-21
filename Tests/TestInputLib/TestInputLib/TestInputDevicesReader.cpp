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

	pInput = OPMalloc<CInput>((CNativeInput*)NULL);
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
// Laid out as the 'WinRAW Mouse' format in WinInputLib's WindowsFormats.xml.
//
//////////////////////////////////////////////////////////////////////////
struct STestReaderRawMouse
{
	uint16		usFlags;
	uint16		usPadding;
	uint16		usButtons;
	int16		sWheel;
	uint32		uiRawButtons;
	int32		iLastX;
	int32		iLastY;
	uint32		uiExtraInformation;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertRawMousePacket(CInputDevice* pcDevice, uint16 usButtons, int16 sWheel, int32 iLastX, int32 iLastY, const char* szExpected)
{
	STestReaderRawMouse		sMouse;
	CInputDeviceValue*		pcValue;
	CChars					sz;

	memset(&sMouse, 0, sizeof(STestReaderRawMouse));
	sMouse.usButtons = usButtons;
	sMouse.sWheel = sWheel;
	sMouse.iLastX = iLastX;
	sMouse.iLastY = iLastY;

	pcDevice->ClearEvents();
	pcDevice->Process(&sMouse, 0);
	pcDevice->SortEvents();

	sz.Init();
	pcValue = pcDevice->GetInputValues()->StartIteration();
	while (pcValue)
	{
		if (!sz.Empty())
		{
			sz.Append(", ");
		}
		sz.Append(pcValue->pcSource->GetFriendlyName());
		sz.Append(' ');
		sz.Append((int)pcValue->fValue);
		pcValue = pcDevice->GetInputValues()->Iterate(pcValue);
	}
	AssertString(szExpected, sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The WinRAW mouse's packets decode to the same events with every channel
// read straight from the packet (CInputSouceChannel::IsDirect): its
// channels are whole bytes in order.  A packet can carry a press, a
// movement and the wheel at once.
//
//////////////////////////////////////////////////////////////////////////
void TestInputDevicesReaderRawMouse(void)
{
	Ptr<CInput>				pInput;
	CInputDevice*			pcDevice;
	CInputSourceDesc*		pcSource;
	CInputSourceValue*		pcValue;
	CInputSouceChannel*		pcChannel;
	SSetIterator			sSourceIter;
	SSetIterator			sValueIter;
	SSetIterator			sChannelIter;
	bool					bSource;
	bool					bValue;
	bool					bChannel;
	size					uiChannels;
	size					uiDirect;

	pInput = OPMalloc<CInput>((CNativeInput*)NULL);
	ORoot()->Add(pInput);
	AssertTrue(pInput->Read((char*)"../../../Libraries/WinInputLib/xml"));
	pcDevice = pInput->GetDevices()->CreateDevice(pInput->GetDevices()->GetDescription("WinRAW Mouse: Standard 5 Button Mouse"));
	AssertNotNull(pcDevice);
	pcDevice->GenerateRestState();

	uiChannels = 0;
	uiDirect = 0;
	bSource = pcDevice->GetDesc()->StartInputsIteration(&sSourceIter, &pcSource);
	while (bSource)
	{
		bValue = pcSource->StartValuesIteration(&sValueIter, &pcValue);
		while (bValue)
		{
			bChannel = pcValue->StartChannelsIteration(&sChannelIter, &pcChannel);
			while (bChannel)
			{
				uiChannels++;
				if (pcChannel->IsDirect())
				{
					uiDirect++;
				}
				bChannel = pcValue->IterateChannels(&sChannelIter, &pcChannel);
			}
			bValue = pcSource->IterateValues(&sValueIter, &pcValue);
		}
		bSource = pcDevice->GetDesc()->IterateInputs(&sSourceIter, &pcSource);
	}
	AssertSize(40, uiChannels);
	AssertSize(uiChannels, uiDirect);

	AssertRawMousePacket(pcDevice, 0, 0, 3, 0, "Right 3");
	AssertRawMousePacket(pcDevice, 0, 0, -2, 5, "Left 2, Down 5");
	AssertRawMousePacket(pcDevice, 0x0001, 0, 4, -1, "Button 1 1, Right 4, Up 1");
	AssertRawMousePacket(pcDevice, 0x0002, 0, 0, 0, "Button 1 0, Left 0, Right 0, Up 0, Down 0");
	AssertRawMousePacket(pcDevice, 0x0400, 120, 0, 0, "Wheel Forward 1");
	AssertRawMousePacket(pcDevice, 0x0400, -120, 0, 0, "Wheel Backward 1");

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
	TestInputDevicesReaderRawMouse();

	TestStatistics();

	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
}
