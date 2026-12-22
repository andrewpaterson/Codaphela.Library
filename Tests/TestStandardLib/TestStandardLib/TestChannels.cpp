#include <new>
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/ErrorHandler.h"
#include "BaseLib/MemoryFile.h"
#include "StandardLib/Unknowns.h"
#include "StandardLib/Channels.h"
#include "StandardLib/ChannelsCopier.h"
#include "StandardLib/ChannelsAccessorCreator.h"
#include "StandardLib/ExternalObjectSerialiser.h"
#include "StandardLib/MultiFileObjectWriter.h"
#include "StandardLib/ExternalObjectDeserialiser.h"
#include "StandardLib/FileObjectReader.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestObjectFreeOrdering.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChannelsStuff(void)
{
	ObjectsInit();

	CChannels					cChannels;
	CChannelsAccessor*			pcAccessor;
	CChannelsAccessor*			pcAccessor2;
	CChannelsAccessor*			pcAccessor3;
	char						c;

	cChannels.Init();

	cChannels.BeginChange();
	cChannels.SetSize(4);
	cChannels.AddChannel(0, PT_uint8);
	cChannels.EndChange();
	AssertSize(4*1, cChannels.GetByteSize());

	pcAccessor = CChannelsAccessorCreator::CreateSingleChannelAccessor(&cChannels, 0, PT_uint8);
	pcAccessor->Set(0, &(c = 'A'));
	pcAccessor->Set(1, &(c = 'a'));
	pcAccessor->Set(2, &(c = 'A'));
	pcAccessor->Set(3, &(c = 0));
	AssertString("AaA", (char*)cChannels.GetData());
	pcAccessor->Kill();

	cChannels.BeginChange();
	cChannels.AddChannel(1, 2, PT_uint8);
	cChannels.EndChange();
	AssertSize(4*3, cChannels.GetByteSize());

	pcAccessor = CChannelsAccessorCreator::CreateSingleChannelAccessor(&cChannels, 1, PT_uint8);
	pcAccessor->Set(0, &(c = 'B'));
	pcAccessor->Set(1, &(c = 'b'));
	pcAccessor->Set(2, &(c = 'B'));
	pcAccessor->Set(3, &(c = 'X'));
	pcAccessor->Kill();

	pcAccessor = CChannelsAccessorCreator::CreateSingleChannelAccessor(&cChannels, 2, PT_uint8);
	pcAccessor->Set(0, &(c = 'C'));
	pcAccessor->Set(1, &(c = 'c'));
	pcAccessor->Set(2, &(c = 'C'));
	pcAccessor->Set(3, &(c = 'Z'));
	pcAccessor->Kill();

	AssertString("ABCabcABC", (char*)cChannels.GetData());

	cChannels.BeginChange();
	cChannels.AddChannel(3, PT_uint8);
	cChannels.EndChange();
	AssertSize(4*4, cChannels.GetByteSize());

	pcAccessor = CChannelsAccessorCreator::CreateSingleChannelAccessor(&cChannels, 0, PT_uint8);

	pcAccessor->Set(3, &(c = 'V'));
	pcAccessor->Kill();

	pcAccessor = CChannelsAccessorCreator::CreateSingleChannelAccessor(&cChannels, 3, PT_uint8);
	pcAccessor->Set(0, &(c = 'D'));
	pcAccessor->Set(1, &(c = 'd'));
	pcAccessor->Set(2, &(c = 'D'));
	pcAccessor->Set(3, &(c = (char)0));
	pcAccessor->Kill();

	AssertString("ABCDabcdABCDVXZ", (char*)cChannels.GetData());

	cChannels.Kill();

	char*	pvUserData;

	pvUserData = (char*)malloc(4*3 + 1);
	pvUserData[0] = 'Q'; pvUserData[1] =  'A'; pvUserData[2] =  'Z';
	pvUserData[3] = 'W'; pvUserData[4] =  'S'; pvUserData[5] =  'X';
	pvUserData[6] = 'E'; pvUserData[7] =  'D'; pvUserData[8] =  'C';
	pvUserData[9] = 'R'; pvUserData[10] = 'F'; pvUserData[11] = 'V';
	pvUserData[12] = 0;

	cChannels.Init();
	cChannels.BeginChange();
	cChannels.AddChannel(100, 110, 120, PT_uint8);
	cChannels.SetSize(4);
	cChannels.SetData(pvUserData);
	cChannels.EndChange();

	pcAccessor = CChannelsAccessorCreator::CreateSingleChannelAccessor(&cChannels, 110, PT_uint8);
	pcAccessor2 = CChannelsAccessorCreator::CreateSingleChannelAccessor(&cChannels, 120, PT_uint8);
	pcAccessor3 = CChannelsAccessorCreator::CreateSingleChannelAccessor(&cChannels, 100, PT_uint8);
	AssertNotNull(pcAccessor);
	AssertNotNull(pcAccessor2);
	AssertSize(4, cChannels.GetSize());
	AssertSize(4*3, cChannels.GetByteSize());
	AssertChar('S', *((char*)pcAccessor->Get(1)));
	AssertChar('V', *((char*)pcAccessor2->Get(3)));
	AssertChar('R', *((char*)pcAccessor3->Get(3)));
	pcAccessor->Kill();
	pcAccessor2->Kill();
	pcAccessor3->Kill();

	cChannels.BeginChange();
	cChannels.SetData(NULL);
	cChannels.EndChange();

	cChannels.Kill();
	free(pvUserData);

	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChannelsRemoveBeforeSize(void)
{
	ObjectsInit();

	CChannels					cChannels;
	CChannelsAccessor*			pcAccessor;
	char						c;

	cChannels.Init();

	cChannels.BeginChange();
	cChannels.AddChannel(0, 1, 2, PT_uint8);
	cChannels.EndChange();
	AssertSize(3, cChannels.GetNumChannels());
	AssertSize(24, cChannels.GetBitStride());

	cChannels.BeginChange();
	AssertTrue(cChannels.RemoveChannel(1));
	cChannels.EndChange();
	AssertSize(2, cChannels.GetNumChannels());
	AssertTrue(cChannels.HasChannel(0));
	AssertFalse(cChannels.HasChannel(1));
	AssertTrue(cChannels.HasChannel(2));
	AssertSize(16, cChannels.GetBitStride());

	cChannels.BeginChange();
	cChannels.SetSize(3);
	cChannels.EndChange();
	AssertSize(3*2, cChannels.GetByteSize());

	pcAccessor = CChannelsAccessorCreator::CreateSingleChannelAccessor(&cChannels, 0, PT_uint8);
	pcAccessor->Set(0, &(c = 'A'));
	pcAccessor->Set(1, &(c = 'a'));
	pcAccessor->Set(2, &(c = 'A'));
	pcAccessor->Kill();

	pcAccessor = CChannelsAccessorCreator::CreateSingleChannelAccessor(&cChannels, 2, PT_uint8);
	pcAccessor->Set(0, &(c = 'C'));
	pcAccessor->Set(1, &(c = 'c'));
	pcAccessor->Set(2, &(c = 'C'));
	pcAccessor->Kill();

	AssertMemory("ACacAC", cChannels.GetData(), 6);

	cChannels.Kill();

	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint64 TestChannelsGet(CChannels* pcChannels, lsize iPos, size iChannel)
{
	uint64	ulliValue;

	ulliValue = 0;
	pcChannels->GetNative(iPos, pcChannels->GetChannel(iChannel), &ulliValue);
	return ulliValue;
}


//////////////////////////////////////////////////////////////////////////
//
// Removing or adding a channel that isn't on a byte boundary moves the
// other channels' data to their new places.
//
//////////////////////////////////////////////////////////////////////////
void TestChannelsChangeNotByteAligned(void)
{
	ObjectsInit();

	CChannels	cChannels;
	lsize		i;
	uint64		ulliValue;

	cChannels.Init();
	cChannels.BeginChange();
	cChannels.AddChannel(0, 1, 2, PT_nybble);
	cChannels.SetSize(5);
	cChannels.EndChange();
	AssertSize(12, cChannels.GetBitStride());

	for (i = 0; i < 5; i++)
	{
		cChannels.SetNative(i, cChannels.GetChannel(0), &(ulliValue = i + 1));
		cChannels.SetNative(i, cChannels.GetChannel(1), &(ulliValue = 0xf));
		cChannels.SetNative(i, cChannels.GetChannel(2), &(ulliValue = 15 - i));
	}

	cChannels.BeginChange();
	AssertTrue(cChannels.RemoveChannel(1));
	cChannels.EndChange();
	AssertSize(8, cChannels.GetBitStride());
	AssertSize(5, cChannels.GetByteSize());
	for (i = 0; i < 5; i++)
	{
		AssertLong(i + 1, TestChannelsGet(&cChannels, i, 0));
		AssertLong(15 - i, TestChannelsGet(&cChannels, i, 2));
	}

	cChannels.BeginChange();
	cChannels.AddChannel(3, PT_tribble);
	cChannels.AddChannel(4, PT_uint8);
	cChannels.SetSize(6);
	cChannels.EndChange();
	AssertSize(19, cChannels.GetBitStride());
	for (i = 0; i < 5; i++)
	{
		AssertLong(i + 1, TestChannelsGet(&cChannels, i, 0));
		AssertLong(15 - i, TestChannelsGet(&cChannels, i, 2));
		AssertLong(0LL, TestChannelsGet(&cChannels, i, 3));
		AssertLong(0LL, TestChannelsGet(&cChannels, i, 4));
	}
	AssertLong(0LL, TestChannelsGet(&cChannels, 5, 0));

	cChannels.BeginChange();
	AssertTrue(cChannels.RemoveChannel(0));
	cChannels.EndChange();
	AssertSize(15, cChannels.GetBitStride());
	for (i = 0; i < 5; i++)
	{
		AssertLong(15 - i, TestChannelsGet(&cChannels, i, 2));
	}

	cChannels.Kill();

	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Copy sets up channels that were never initialised: what was in their
// memory before (here 0xa5s) isn't taken for a change or debug names.
//
//////////////////////////////////////////////////////////////////////////
void TestChannelsCopyIntoUninitialised(void)
{
	ObjectsInit();

	CChannels	cSource;
	CChannels*	pcCopy;
	uint64		aullMemory[(sizeof(CChannels) + sizeof(uint64) - 1) / sizeof(uint64)];
	uint64		ulliValue;

	cSource.Init();
	cSource.BeginChange();
	cSource.AddChannel(0, PT_uint8, "R", "Red");
	cSource.AddChannel(1, PT_uint8);
	cSource.SetSize(2);
	cSource.EndChange();
	cSource.SetNative(1, cSource.GetChannel(1), &(ulliValue = 0x42));

	memset(aullMemory, 0xa5, sizeof(aullMemory));
	pcCopy = new (aullMemory) CChannels;  //Not CChannels(), which would zero the fields first.
	pcCopy->Copy(&cSource);

	AssertFalse(pcCopy->IsChanging());
	AssertSize(2, pcCopy->GetNumChannels());
	AssertSize(2, (size)pcCopy->GetSize());
	AssertString("Red", pcCopy->GetChannelLongName(0));
	AssertNull((void*)pcCopy->GetChannelLongName(1));
	AssertLong(0x42LL, TestChannelsGet(pcCopy, 1, 1));

	pcCopy->~CChannels();
	cSource.Kill();

	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChannelsAddDuplicate(void)
{
	ObjectsInit();

	CChannels	cChannels;
	SLogConfig	sLogConfig;

	cChannels.Init();
	cChannels.BeginChange();
	cChannels.SetSize(2);
	cChannels.AddChannel(0, PT_uint8);
	cChannels.EndChange();
	AssertSize(2, cChannels.GetByteSize());

	//A change that adds a channel which already exists adds none of its channels.
	cChannels.BeginChange();
	cChannels.AddChannel(1, PT_uint8);
	cChannels.AddChannel(0, PT_uint8);
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cChannels.EndChange());
	gcLogger.SetConfig(&sLogConfig);
	AssertSize(1, cChannels.GetNumChannels());
	AssertFalse(cChannels.HasChannel(1));
	AssertSize(8, cChannels.GetBitStride());
	AssertSize(2, cChannels.GetByteSize());

	//Nor does one that adds the same channel twice.
	cChannels.BeginChange();
	cChannels.AddChannel(2, PT_uint8);
	cChannels.AddChannel(2, PT_uint8);
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cChannels.EndChange());
	gcLogger.SetConfig(&sLogConfig);
	AssertSize(1, cChannels.GetNumChannels());
	AssertSize(2, cChannels.GetByteSize());

	//Removing a channel and adding it back in one change is allowed.  As another type it is a new channel: it starts as
	//zero, its old bytes aren't read as its new ones.
	((uint8*)cChannels.GetData())[0] = 0x11;
	((uint8*)cChannels.GetData())[1] = 0x22;
	cChannels.BeginChange();
	AssertTrue(cChannels.RemoveChannel(0));
	cChannels.AddChannel(0, PT_uint16);
	AssertTrue(cChannels.EndChange());
	AssertSize(1, cChannels.GetNumChannels());
	AssertSize(16, cChannels.GetBitStride());
	AssertMemory("\0\0\0\0", cChannels.GetData(), 4);

	//A channel kept keeps its data as another is added.
	((uint16*)cChannels.GetData())[0] = 0x1234;
	((uint16*)cChannels.GetData())[1] = 0x5678;
	cChannels.BeginChange();
	cChannels.AddChannel(1, PT_uint8);
	AssertTrue(cChannels.EndChange());
	AssertSize(2, cChannels.GetNumChannels());
	AssertSize(2 * 3, cChannels.GetByteSize());
	AssertInt((uint16)0x1234, *(uint16*)&((uint8*)cChannels.GetData())[0]);
	AssertInt((uint16)0x5678, *(uint16*)&((uint8*)cChannels.GetData())[3]);

	cChannels.Kill();

	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChannelsLoad(void)
{
	ObjectsInit();

	{
		Ptr<CChannels>				pcChannels;
		CChannelsAccessor*			pcAccessorR;
		CChannelsAccessor*			pcAccessorG;
		CChannelsAccessor*			pcAccessorB;
		int							r;
		int							g;
		int							b;
		int							iCount;
		int							x;
		int							y;
		CExternalObjectSerialiser	cSerialiser;
		CMultiFileObjectWriter		cWriter;
		CFileUtil					cFileUtil;

		pcChannels = OPNMalloc<CChannels>("File");
		pcChannels.GetIndex();


		pcChannels->BeginChange();
		pcChannels->SetSize(8 * 32);
		pcChannels->AddChannel(0, PT_uint8);
		pcChannels->AddChannel(1, PT_uint8);
		pcChannels->AddChannel(2, PT_uint8);
		pcChannels->EndChange();
		AssertSize(8 * 32 * 3, pcChannels->GetByteSize());

		pcAccessorR = CChannelsAccessorCreator::CreateSingleChannelAccessor(&pcChannels, 0);
		pcAccessorG = CChannelsAccessorCreator::CreateSingleChannelAccessor(&pcChannels, 1);
		pcAccessorB = CChannelsAccessorCreator::CreateSingleChannelAccessor(&pcChannels, 2);

		x = 0;
		y = 0;
		iCount = 0;
		for (r = 0; r < 8; r++)
		{
			for (g = 0; g < 8; g++)
			{
				for (b = 0; b < 4; b++)
				{
					pcAccessorR->Set(x + (lsize)y * 8, &r);
					pcAccessorG->Set(x + (lsize)y * 8, &g);
					pcAccessorB->Set(x + (lsize)y * 8, &b);

					x++;
					if (x >= 8)
					{
						x = 0;
						y++;
					}

					iCount++;
				}
			}
		}

		AssertInt(256, iCount);

		pcAccessorR->Kill();
		pcAccessorG->Kill();
		pcAccessorB->Kill();

		AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "Channels"));
		AssertTrue(cFileUtil.TouchDir("Output" _FS_ "Channels"));

		cWriter.Init("Output" _FS_ "Channels" _FS_, "");
		cSerialiser.Init(&cWriter);
		AssertTrue(cSerialiser.Write(&pcChannels));
		cSerialiser.Kill();
		cWriter.Kill();

		pcChannels = NULL;
	}

	ObjectsFlush();
	ObjectsKill();

	ObjectsInit();

	{
		Ptr<CChannels>				pcChannels;
		CChannelsAccessor*			pcAccessorR;
		CChannelsAccessor*			pcAccessorG;
		CChannelsAccessor*			pcAccessorB;
		int							r;
		int							g;
		int							b;
		int							iCount;
		int							x;
		int							y;
		CMultiFileObjectWriter		cWriter;
		CChannel*					pcChannel;

		gcObjects.AddConstructor<CChannels>();

		CFileObjectReader				cReader;
		CExternalObjectDeserialiser		cDeserialiser;
		CFileBasic						cFileBasic;
		CDiskFile*						pcDiskFile;
		uint8							ar;
		uint8							ag;
		uint8							ab;

		pcDiskFile = DiskFile("Output" _FS_ "Channels" _FS_ "File.DRG");
		cFileBasic.Init(pcDiskFile);

		cReader.Init(&cFileBasic);
		cDeserialiser.Init(&cReader, false, &gcObjects);
		pcChannels = cDeserialiser.Read("File");
		cDeserialiser.Kill();
		cReader.Kill();

		cFileBasic.Kill();


		AssertSize(8 * 32 * 3, pcChannels->GetByteSize());
		AssertSize(3, pcChannels->GetByteStride());
		AssertSize(3 * 8, pcChannels->GetBitStride());
		AssertSize(3, pcChannels->GetNumChannels());

		pcChannel = pcChannels->GetChannel(0);
		AssertSize(1, pcChannel->miByteSize);
		AssertSize(0, pcChannel->miByteOffset);
		AssertSize(8, pcChannel->miBitSize);
		AssertSize(0, pcChannel->miBitOffset);
		AssertSize(PT_uint8, pcChannel->eType);
		AssertSize(0, pcChannel->iChannel);
		AssertBool(false, pcChannel->bReverse);

		pcChannel = pcChannels->GetChannel(1);
		AssertSize(1, pcChannel->miByteSize);
		AssertSize(1, pcChannel->miByteOffset);
		AssertSize(8, pcChannel->miBitSize);
		AssertSize(8, pcChannel->miBitOffset);
		AssertSize(PT_uint8, pcChannel->eType);
		AssertSize(1, pcChannel->iChannel);
		AssertBool(false, pcChannel->bReverse);

		pcChannel = pcChannels->GetChannel(2);
		AssertSize(1, pcChannel->miByteSize);
		AssertSize(2, pcChannel->miByteOffset);
		AssertSize(8, pcChannel->miBitSize);
		AssertSize(16, pcChannel->miBitOffset);
		AssertSize(PT_uint8, pcChannel->eType);
		AssertSize(2, pcChannel->iChannel);
		AssertBool(false, pcChannel->bReverse);

		AssertBool(true, pcChannels->IsOnlyBasicTypes());

		pcAccessorR = CChannelsAccessorCreator::CreateSingleChannelAccessor(&pcChannels, 0);
		pcAccessorG = CChannelsAccessorCreator::CreateSingleChannelAccessor(&pcChannels, 1);
		pcAccessorB = CChannelsAccessorCreator::CreateSingleChannelAccessor(&pcChannels, 2);

		iCount = 0;

		x = 0;
		y = 0;
		iCount = 0;
		for (r = 0; r < 8; r++)
		{
			for (g = 0; g < 8; g++)
			{
				for (b = 0; b < 4; b++)
				{
					ar = *((uint8*)pcAccessorR->Get(x + (lsize)y * 8));
					ag = *((uint8*)pcAccessorG->Get(x + (lsize)y * 8));
					ab = *((uint8*)pcAccessorB->Get(x + (lsize)y * 8));

					if ((ar != (uint8)r) ||
						(ag != (uint8)g) ||
						(ab != (uint8)b))
					{
						AssertChar(r, (uint8)ar);
						AssertChar(g, (uint8)ag);
						AssertChar(b, (uint8)ab);
					}

					x++;
					if (x >= 8)
					{
						x = 0;
						y++;
					}

					iCount++;
				}
			}
		}
		AssertInt(256, iCount);

		pcAccessorR->Kill();
		pcAccessorG->Kill();
		pcAccessorB->Kill();

		pcChannels = NULL;
	}

	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChannelsCopier16bitTo8bit(void)
{
	ObjectsInit();

	Ptr<CChannels>		pcSource;
	CChannelsAccessor*	pcAccessor;
	uint16				ui16;
	uint16*				pui16;
	Ptr<CChannels>		pcDest;
	uint8*				pui8;

	pcSource = OPNMalloc<CChannels>("Source");

	pcSource->BeginChange();
	pcSource->SetSize(4);
	pcSource->AddChannel(0, PT_uint16);
	pcSource->EndChange();
	AssertSize(4 * 2, pcSource->GetByteSize());

	pcAccessor = CChannelsAccessorCreator::CreateSingleChannelAccessor(&pcSource, 0);
	ui16 = 0xfeff; pcAccessor->Set(0, &ui16);
	ui16 = 0xcab3; pcAccessor->Set(1, &ui16);
	ui16 = 0x0000; pcAccessor->Set(2, &ui16);
	ui16 = 0x2100; pcAccessor->Set(3, &ui16);
	pcAccessor->Kill();

	pui16 = (uint16*)pcSource->GetData();
	AssertShortHex((int16)0xfeff, pui16[0]);
	AssertShortHex((int16)0xcab3, pui16[1]);
	AssertShortHex((uint16)0x0000, pui16[2]);
	AssertShortHex((uint16)0x2100, pui16[3]);

	pcDest = OPNMalloc<CChannels>("Dest");

	pcDest->BeginChange();
	pcDest->SetSize(4);
	pcDest->AddChannel(0, PT_uint8);
	pcDest->EndChange();
	AssertSize(4 * 1, pcDest->GetByteSize());

	CChannelsCopier	cCopier;

	cCopier.Init(&pcSource, &pcDest);
	cCopier.Copy(0, 0, 4);

	//A start past either end copies nothing.
	cCopier.Copy(4, 0, 1);
	cCopier.Copy(0, 4, 1);
	cCopier.Copy(10, 10, 1);
	cCopier.Kill();

	pui8 = (uint8*)pcDest->GetData();
	AssertChar((int8)0xfe, pui8[0]);
	AssertChar((int8)0xca, pui8[1]);
	AssertChar(0x00, pui8[2]);
	AssertChar(0x21, pui8[3]);

	pcSource = NULL;
	pcDest = NULL;

	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChannelsCopier24bitTo8bit(void)
{
	ObjectsInit();

	Ptr<CChannels>		pcSource;
	CChannelsAccessor*	pcAccessor0;
	CChannelsAccessor*	pcAccessor1;
	CChannelsAccessor*	pcAccessor2;
	uint8				ui8;
	uint8*				pui8;
	Ptr<CChannels>		pcDest;

	pcSource = OPNMalloc<CChannels>("Source");

	pcSource->BeginChange();
	pcSource->SetSize(4);
	pcSource->AddChannel(0, PT_uint8);
	pcSource->AddChannel(1, PT_uint8);
	pcSource->AddChannel(2, PT_uint8);
	pcSource->EndChange();
	AssertSize(4 * 3, pcSource->GetByteSize());

	pcAccessor0 = CChannelsAccessorCreator::CreateSingleChannelAccessor(&pcSource, 0);
	ui8 = 0xfe; pcAccessor0->Set(0, &ui8);
	ui8 = 0xca; pcAccessor0->Set(1, &ui8);
	ui8 = 0x00; pcAccessor0->Set(2, &ui8);
	ui8 = 0x21; pcAccessor0->Set(3, &ui8);
	pcAccessor0->Kill();

	pcAccessor1 = CChannelsAccessorCreator::CreateSingleChannelAccessor(&pcSource, 1);
	ui8 = 0xff; pcAccessor1->Set(0, &ui8);
	ui8 = 0x80; pcAccessor1->Set(1, &ui8);
	ui8 = 0x7f; pcAccessor1->Set(2, &ui8);
	ui8 = 0x40; pcAccessor1->Set(3, &ui8);
	pcAccessor1->Kill();

	pcAccessor2 = CChannelsAccessorCreator::CreateSingleChannelAccessor(&pcSource, 2);
	ui8 = 0x03; pcAccessor2->Set(0, &ui8);
	ui8 = 0x02; pcAccessor2->Set(1, &ui8);
	ui8 = 0x01; pcAccessor2->Set(2, &ui8);
	ui8 = 0x20; pcAccessor2->Set(3, &ui8);
	pcAccessor2->Kill();

	pcDest = OPNMalloc<CChannels>("Dest");

	pcDest->BeginChange();
	pcDest->SetSize(4);
	pcDest->AddChannel(2, PT_crumb);
	pcDest->AddChannel(1, PT_tribble);
	pcDest->AddChannel(0, PT_tribble);
	pcDest->EndChange();
	AssertSize(4 * 1, pcDest->GetByteSize());

	CChannelsCopier	cCopier;

	cCopier.Init(&pcSource, &pcDest);
	cCopier.Copy(0, 0, 4);
	cCopier.Kill();

	pui8 = (uint8*)pcDest->GetData();
	AssertChar((int8)0xfc, pui8[0]);
	AssertChar((int8)0xac, pui8[1]);
	AssertChar(0x0c, pui8[2]);
	AssertChar(0x04, pui8[3]);

	pcSource = NULL;
	pcDest = NULL;

	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChannelsBeginChangeTwice(void)
{
	ObjectsInit();

	CChannels	cChannels;
	SLogConfig	sLogConfig;

	cChannels.Init();
	cChannels.BeginChange();
	cChannels.SetSize(2);
	cChannels.AddChannel(0, PT_uint8);

	//A second BeginChange is an error.  It must not replace (and leak) the change in progress.
	sLogConfig = gcLogger.SetSilent();
	cChannels.BeginChange();
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(cChannels.IsChanging());

	cChannels.AddChannel(1, PT_uint8);
	AssertTrue(cChannels.EndChange());
	AssertFalse(cChannels.IsChanging());
	AssertSize(2, cChannels.GetNumChannels());
	AssertTrue(cChannels.HasChannel(0));
	AssertTrue(cChannels.HasChannel(1));
	AssertSize(2 * 2, cChannels.GetByteSize());

	cChannels.Kill();

	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChannelsVariadicInit(void)
{
	ObjectsInit();

	CChannels	cChannels;
	char		acData[3 * 2];

	//The channels after the first are variadic: they must be passed as size.
	cChannels.Init(3, PT_uint8, 0, (size)1, ARRAY_ELEMENT_NOT_FOUND);
	AssertFalse(cChannels.IsChanging());
	AssertSize(2, cChannels.GetNumChannels());
	AssertTrue(cChannels.HasChannel(0, 1));
	AssertLSize(3, cChannels.GetSize());
	AssertSize(3 * 2, cChannels.GetByteSize());
	AssertFalse(cChannels.IsUserAllocated());
	cChannels.Kill();

	cChannels.Init(3, acData, PT_uint16, 2, ARRAY_ELEMENT_NOT_FOUND);
	AssertFalse(cChannels.IsChanging());
	AssertSize(1, cChannels.GetNumChannels());
	AssertTrue(cChannels.HasChannel(2));
	AssertFalse(cChannels.HasChannel(0));
	AssertSize(3 * 2, cChannels.GetByteSize());
	AssertTrue(cChannels.IsUserAllocated());
	AssertPointer(acData, cChannels.GetData());
	cChannels.Kill();

	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChannelsChangeRefused(void)
{
	ObjectsInit();

	CChannels		cChannels;
	CChannels		cSource;
	SLogConfig		sLogConfig;

	cSource.Init(2, PT_uint8, 5, ARRAY_ELEMENT_NOT_FOUND);
	cChannels.Init(2, PT_uint8, 0, ARRAY_ELEMENT_NOT_FOUND);

	//Changing the channels without BeginChange is the user's error, and changes nothing.
	sLogConfig = gcLogger.SetSilent();
	gcUserError.Init();
	cChannels.SetSize(4);
	AssertString("Call BeginChange() before setting size.", gcUserError.Get());

	gcUserError.Init();
	cChannels.AddChannel(1, PT_uint8);
	AssertString("Call BeginChange() before adding channels.", gcUserError.Get());

	gcUserError.Init();
	cChannels.AddChannel(1, 2, 3, PT_uint8);
	AssertString("Call BeginChange() before adding channels.", gcUserError.Get());

	gcUserError.Init();
	cChannels.AddChannels(&cSource);
	AssertString("Call BeginChange() before adding channels.", gcUserError.Get());

	gcUserError.Init();
	AssertFalse(cChannels.RemoveChannel(0));
	AssertString("Call BeginChange() before removing channels.", gcUserError.Get());
	gcUserError.Init();
	gcLogger.SetConfig(&sLogConfig);

	AssertSize(1, cChannels.GetNumChannels());
	AssertTrue(cChannels.HasChannel(0));
	AssertLSize(2, cChannels.GetSize());

	//While changing they are allowed.
	cChannels.BeginChange();
	cChannels.AddChannels(&cSource);
	cChannels.SetSize(4);
	AssertTrue(cChannels.EndChange());
	AssertNull(gcUserError.Get());
	AssertSize(2, cChannels.GetNumChannels());
	AssertTrue(cChannels.HasChannel(0, 5));
	AssertLSize(4, cChannels.GetSize());

	cChannels.Kill();
	cSource.Kill();

	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Channels given user data use it as it is: a caller that wants their
// values kept copies them into it first.
//
//////////////////////////////////////////////////////////////////////////
void TestChannelsCopyDataIntoUserData(void)
{
	ObjectsInit();

	CChannels	cChannels;
	char		acUser[4];
	SLogConfig	sLogConfig;

	cChannels.Init(4, PT_uint8, (size)0, ARRAY_ELEMENT_NOT_FOUND);
	memcpy(cChannels.GetData(), "abcd", 4);
	memset(acUser, 0, 4);

	AssertTrue(cChannels.CopyDataInto(acUser));
	cChannels.BeginChange();
	cChannels.SetData(acUser);
	AssertTrue(cChannels.EndChange());
	AssertTrue(cChannels.IsUserAllocated());
	AssertPointer(acUser, cChannels.GetData());
	AssertInt(0, memcmp(acUser, "abcd", 4));

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cChannels.CopyDataInto(NULL));
	gcLogger.SetConfig(&sLogConfig);
	cChannels.Kill();

	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Accessing a channel the channels don't have is skipped; accessing one
// too wide for an accessor's scratch is an error.
//
//////////////////////////////////////////////////////////////////////////
void TestChannelsAccessRefused(void)
{
	ObjectsInit();

	CChannels					cChannels;
	CChannelsAccessorCreator	cCreator;
	CChannelsAccessor*			pcAccessor;
	CMemoryFile					cLog;
	SLogConfig					sLogConfig;
	char						szLogged[1024];

	cChannels.Init(2, PT_uint8, (size)0, ARRAY_ELEMENT_NOT_FOUND);

	//A channel the channels don't have is skipped, and AddAccess says so.
	cCreator.Init(&cChannels);
	AssertFalse(cCreator.AddAccess((size)7, PT_uint8));
	AssertFalse(cCreator.AddAccess((size)0, (size)7, PT_uint8));
	AssertTrue(cCreator.AddAccess((size)0, PT_uint8));
	pcAccessor = cCreator.CreateAndKill();
	AssertSize(2, pcAccessor->GetAccessors()->NumElements());
	pcAccessor->Kill();

	cCreator.Init(&cChannels);
	cCreator.AddAccess((size)0, PT_M4x4float32);
	StartCapturingLog(&cLog, &sLogConfig);
	AssertNull(cCreator.CreateAndKill());
	StopCapturingLog(&cLog, &sLogConfig, szLogged, sizeof(szLogged));
	AssertNotNull(strstr(szLogged, "Channel [0] or its access is wider than [128] bits."));

	cChannels.Kill();

	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A channel's debug names are copied: the caller's strings needn't last.
//
//////////////////////////////////////////////////////////////////////////
void TestChannelsDebugNamesCopied(void)
{
	ObjectsInit();

	CChannels	cChannels;
	char		szShort[16];
	char		szLong[16];

	strcpy(szShort, "R");
	strcpy(szLong, "Red");
	cChannels.Init();
	cChannels.BeginChange();
	cChannels.SetSize(1);
	cChannels.AddChannel(0, PT_uint8, szShort, szLong);
	AssertTrue(cChannels.EndChange());
	strcpy(szShort, "X");
	strcpy(szLong, "Changed");

	AssertString("R", cChannels.GetChannelShortName(0));
	AssertString("Red", cChannels.GetChannelLongName(0));
	cChannels.Kill();

	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// CChannels::Save writes its channels as they are in memory, padding and
// all, so Init clears a channel's padding: a saved image once carried 3
// bytes of the heap a channel.
//
//////////////////////////////////////////////////////////////////////////
void TestChannelsInitClearsPadding(void)
{
	CChannel	cDirty;
	CChannel	cClean;

	memset(&cDirty, 0xFF, sizeof(CChannel));
	cDirty.Init(3, PT_uint8, false);
	memset(&cClean, 0, sizeof(CChannel));
	cClean.Init(3, PT_uint8, false);
	AssertTrue(memcmp(&cDirty, &cClean, sizeof(CChannel)) == 0);

	memset(&cDirty, 0xFF, sizeof(CChannel));
	cDirty.Init(5, PT_uint16, 2, 16, 4, 32, true);
	memset(&cClean, 0, sizeof(CChannel));
	cClean.Init(5, PT_uint16, 2, 16, 4, 32, true);
	AssertTrue(memcmp(&cDirty, &cClean, sizeof(CChannel)) == 0);
	AssertSize(5, cDirty.iChannel);
	AssertSize(2, cDirty.miByteSize);
	AssertSize(32, cDirty.miBitOffset);
	AssertTrue(cDirty.bReverse);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChannels(void)
{
	BeginTests();
	MemoryInit();
	TypesInit();
	TypeConverterInit();
	DataIOInit();

	TestChannelsStuff();
	TestChannelsInitClearsPadding();
	TestChannelsRemoveBeforeSize();
	TestChannelsChangeNotByteAligned();
	TestChannelsCopyIntoUninitialised();
	TestChannelsAddDuplicate();
	TestChannelsBeginChangeTwice();
	TestChannelsVariadicInit();
	TestChannelsChangeRefused();
	TestChannelsCopyDataIntoUserData();
	TestChannelsAccessRefused();
	TestChannelsDebugNamesCopied();
	TestChannelsLoad();
	TestChannelsCopier16bitTo8bit();
	TestChannelsCopier24bitTo8bit();

	DataIOKill();
	TypeConverterKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}

