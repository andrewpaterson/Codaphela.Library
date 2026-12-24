#include "BaseLib/Logger.h"
#include "MicroprocessorLib/LongTime.h"
#include "MicroprocessorLib/SDCard.h"
#include "MicroprocessorLib/SignalWatch.h"
#include "TestGroupChip.h"


#define SD_CARD_TEST_LONGEST	64  //Clocks to wait for a start bit.
#define SD_CARD_TEST_RCA		0x12340000

//A status with nothing wrong, in the state the card was in.
#define SD_CARD_TEST_STATUS(eState)	((uint32)(((eState) << 9) | 0x100))


//////////////////////////////////////////////////////////////////////////
//
//
// A card on a 25MHz clock the test cycles.  A command's last byte, its CRC and
// its one, is worked out elsewhere.
//
//
//////////////////////////////////////////////////////////////////////////
struct SSDCardTest : public SGroupChipTest<CSDCard>
{
	uint8	auiSector[SD_CARD_SECTOR_SIZE];
	uint32	uiResponse;  //The last one's 32 bits.
	int		iResponseCRC;  //Its last byte.

	//A card of a sector of zeros and one that counts, or an empty socket.
	void Init(bool bCard)
	{
		uint32	auiValues[SDCR_Count] = { 0, 1, 0xF };
		uint8	auiContents[SD_CARD_SECTOR_SIZE * 2];
		size	i;

		SGroupChipTest<CSDCard>::Init(auiValues);
		memset(auiContents, 0, sizeof(auiContents));
		for (i = 0; i < SD_CARD_SECTOR_SIZE; i++)
		{
			auiContents[SD_CARD_SECTOR_SIZE + i] = CountingByte(i);
		}
		if (bCard)
		{
			pcChip->SetContents(auiContents, sizeof(auiContents));
		}
	}

	static uint8 CountingByte(size uiIndex) { return (uint8)(uiIndex + (uiIndex >> 8) * 3); }

	//A cycle from its clock's fall: what's on the lines just before it rises, CMD in bit 4.  One nothing drives is high.
	uint32 Clock(void)
	{
		uint32	uiLines;
		size	i;

		Run(20);
		uiLines = (Level(SDCR_Command) == TV_Low) ? 0 : 0x10;
		for (i = 0; i < SD_CARD_LINES; i++)
		{
			uiLines |= (Level(SDCR_Data, i) == TV_Low) ? 0 : (1 << i);
		}
		Drive(SDCR_Clock, 1);
		Run(20);
		Drive(SDCR_Clock, 0);
		return uiLines;
	}

	void SendByte(uint8 uiByte)
	{
		size	i;

		for (i = 0; i < 8; i++)
		{
			Drive(SDCR_Command, (uiByte >> (7 - i)) & 1);
			Clock();
		}
	}

	void Send(uint8 uiIndex, uint32 uiArgument, uint8 uiCRC)
	{
		size	i;

		SendByte((uint8)(0x40 | uiIndex));
		for (i = 0; i < 4; i++)
		{
			SendByte((uint8)(uiArgument >> (24 - i * 8)));
		}
		SendByte(uiCRC);
		LetGo(SDCR_Command);
	}

	//How many clocks from the command until its first bit, -1 if there's none.
	int WaitForResponse(void)
	{
		int		i;

		for (i = 0; i < SD_CARD_TEST_LONGEST; i++)
		{
			if ((Clock() & 0x10) == 0)
			{
				return i;
			}
		}
		return -1;
	}

	uint32 ReadCommandBits(size uiCount)
	{
		uint32	uiBits;
		size	i;

		uiBits = 0;
		for (i = 0; i < uiCount; i++)
		{
			uiBits = (uiBits << 1) | ((Clock() >> 4) & 1);
		}
		return uiBits;
	}

	//The index the response has, or -1 for none.
	int Command(uint8 uiIndex, uint32 uiArgument, uint8 uiCRC)
	{
		int		iIndex;

		Send(uiIndex, uiArgument, uiCRC);
		if (WaitForResponse() == -1)
		{
			return -1;
		}
		iIndex = (int)ReadCommandBits(7);
		uiResponse = ReadCommandBits(32);
		iResponseCRC = (int)ReadCommandBits(8);
		return iIndex;
	}

	//As far as a card that has been chosen.
	void Select(void)
	{
		Command(0, 0, 0x95);
		Command(8, 0x1AA, 0x87);
		Command(55, 0, 0x65);
		Command(41, 0x40FF8000, 0x17);
		Send(2, 0, 0x4D);
		WaitForResponse();
		ReadCommandBits(135);
		Command(3, 0, 0x21);
		Command(7, SD_CARD_TEST_RCA, 0x59);
	}

	void Widen(void)
	{
		Command(55, SD_CARD_TEST_RCA, 0xBF);
		Command(6, 2, 0xCB);
	}

	//How many clocks until its start bit; its CRCs are of the bits after it.
	int ReadBlock(size uiBits, uint32* puiCRCs)
	{
		uint32	uiLines;
		int		iWaited;
		size	i;
		size	j;

		iWaited = 0;
		while ((Clock() & 1) != 0)
		{
			iWaited++;
			if (iWaited == SD_CARD_TEST_LONGEST)
			{
				return -1;
			}
		}
		memset(auiSector, 0, SD_CARD_SECTOR_SIZE);
		for (i = 0; i < SD_CARD_SECTOR_SIZE * 8; i += uiBits)
		{
			uiLines = Clock() & ((1 << uiBits) - 1);
			auiSector[i / 8] = (uint8)((auiSector[i / 8] << uiBits) | uiLines);
		}
		memset(puiCRCs, 0, SD_CARD_LINES * sizeof(uint32));
		for (i = 0; i < 16; i++)
		{
			uiLines = Clock();
			for (j = 0; j < uiBits; j++)
			{
				puiCRCs[j] = (puiCRCs[j] << 1) | ((uiLines >> j) & 1);
			}
		}
		return iWaited;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// From its power coming to being chosen, and what it says of itself.
//
//////////////////////////////////////////////////////////////////////////
static void TestSDCardIdentify(void)
{
	SSDCardTest	sTest;

	sTest.Init(true);
	sTest.Start();
	AssertString("SD Card", sTest.pcChip->GetType());
	AssertTrue(sTest.pcChip->HasCard());
	AssertSize(1024, sTest.pcChip->GetNumSectors());
	AssertInt(-1, sTest.Command(0, 0, 0x95));
	AssertInt(8, sTest.Command(8, 0x1AA, 0x87));
	AssertInt(0x1AA, sTest.uiResponse);
	AssertInt(0x13, sTest.iResponseCRC);

	//Only asked, it isn't ready; asked by a host that can use a high capacity card, it is.
	AssertInt(55, sTest.Command(55, 0, 0x65));
	AssertInt(SD_CARD_TEST_STATUS(SDCS_Idle) | 0x20, sTest.uiResponse);
	AssertInt(0x3F, sTest.Command(41, 0, 0xE5));
	AssertInt(0x00FF8000, sTest.uiResponse);
	AssertInt(0xFF, sTest.iResponseCRC);
	AssertInt(55, sTest.Command(55, 0, 0x65));
	AssertInt(0x3F, sTest.Command(41, 0x40FF8000, 0x17));
	AssertInt((int)0xC0FF8000, (int)sTest.uiResponse);

	//Its identity, 5 clocks after it's asked for.
	sTest.Send(2, 0, 0x4D);
	AssertInt(5, sTest.WaitForResponse());
	AssertInt(0x3F, sTest.ReadCommandBits(7));
	AssertInt(0x7F43444C, sTest.ReadCommandBits(32));
	sTest.ReadCommandBits(96);
	AssertInt(TV_Undriven, sTest.Clock() & 0x10 ? sTest.Level(SDCR_Command) : TV_Low);

	AssertInt(3, sTest.Command(3, 0, 0x21));
	AssertInt(SD_CARD_TEST_RCA | SD_CARD_TEST_STATUS(SDCS_Identification), sTest.uiResponse);
	AssertInt(7, sTest.Command(7, SD_CARD_TEST_RCA, 0x59));
	AssertInt(SD_CARD_TEST_STATUS(SDCS_StandBy), sTest.uiResponse);
	AssertInt(13, sTest.Command(13, SD_CARD_TEST_RCA, 0xD7));
	AssertInt(SD_CARD_TEST_STATUS(SDCS_Transfer), sTest.uiResponse);

	//Another card is chosen, and it's quiet.
	AssertInt(-1, sTest.Command(7, 0, 0x83));
	AssertInt(13, sTest.Command(13, SD_CARD_TEST_RCA, 0xD7));
	AssertInt(SD_CARD_TEST_STATUS(SDCS_StandBy), sTest.uiResponse);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A command it can't do or whose CRC is wrong isn't answered, and the next
// response says so, once.
//
//////////////////////////////////////////////////////////////////////////
static void TestSDCardErrors(void)
{
	SSDCardTest	sTest;

	sTest.Init(true);
	sTest.Start();
	sTest.Select();
	AssertInt(-1, sTest.Command(5, 0, 0x5B));
	AssertInt(13, sTest.Command(13, SD_CARD_TEST_RCA, 0xD7));
	AssertInt(SD_CARD_TEST_STATUS(SDCS_Transfer) | 0x400000, sTest.uiResponse);
	AssertInt(-1, sTest.Command(17, 1, 0x45));
	AssertInt(13, sTest.Command(13, SD_CARD_TEST_RCA, 0xD7));
	AssertInt(SD_CARD_TEST_STATUS(SDCS_Transfer) | 0x800000, sTest.uiResponse);
	AssertInt(13, sTest.Command(13, SD_CARD_TEST_RCA, 0xD7));
	AssertInt(SD_CARD_TEST_STATUS(SDCS_Transfer), sTest.uiResponse);

	//A sector past its last.
	AssertInt(17, sTest.Command(17, 0x500, 0x1B));
	AssertInt((int)(SD_CARD_TEST_STATUS(SDCS_Transfer) | 0x80000000), (int)sTest.uiResponse);
	AssertInt(13, sTest.Command(13, SD_CARD_TEST_RCA, 0xD7));
	AssertInt(SD_CARD_TEST_STATUS(SDCS_Transfer), sTest.uiResponse);

	//Asked for its SPI bus, it answers nothing more.
	sTest.DriveBit(SDCR_Data, 3, false);
	AssertInt(-1, sTest.Command(0, 0, 0x95));
	sTest.LetGo(SDCR_Data);
	AssertInt(-1, sTest.Command(8, 0x1AA, 0x87));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertCounting(SSDCardTest* psTest)
{
	size	i;

	for (i = 0; i < SD_CARD_SECTOR_SIZE; i++)
	{
		AssertInt(SSDCardTest::CountingByte(i), psTest->auiSector[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On DAT0 alone and on all four, each line with its own CRC, 8 clocks after
// the response; and block after block until it's stopped.
//
//////////////////////////////////////////////////////////////////////////
static void TestSDCardRead(void)
{
	SSDCardTest	sTest;
	uint32		auiCRCs[SD_CARD_LINES];

	sTest.Init(true);
	sTest.Start();
	sTest.Select();
	AssertInt(17, sTest.Command(17, 1, 0x47));
	AssertInt(8, sTest.ReadBlock(1, auiCRCs));
	AssertCounting(&sTest);
	AssertInt(0xced3, auiCRCs[0]);
	AssertInt(0x1F, sTest.Clock());
	sTest.Clock();
	AssertInt(TV_Undriven, sTest.Level(SDCR_Data));

	sTest.Widen();
	AssertInt(17, sTest.Command(17, 1, 0x47));
	AssertInt(8, sTest.ReadBlock(4, auiCRCs));
	AssertCounting(&sTest);
	AssertInt(0x5c14, auiCRCs[0]);
	AssertInt(0xd111, auiCRCs[1]);
	AssertInt(0xd79f, auiCRCs[2]);
	AssertInt(0x168a, auiCRCs[3]);
	AssertInt(0x1F, sTest.Clock());

	//Its second sector is past its contents.  It goes on while its status is asked for.
	AssertInt(18, sTest.Command(18, 1, 0xF3));
	sTest.ReadBlock(4, auiCRCs);
	AssertCounting(&sTest);
	AssertInt(0x1F, sTest.Clock());
	AssertInt(8, sTest.ReadBlock(4, auiCRCs));
	AssertInt(0, sTest.auiSector[0]);
	AssertInt(0, sTest.auiSector[SD_CARD_SECTOR_SIZE - 1]);
	AssertInt(13, sTest.Command(13, SD_CARD_TEST_RCA, 0xD7));
	AssertInt(SD_CARD_TEST_STATUS(SDCS_SendingData), sTest.uiResponse);
	AssertInt(TV_Low, sTest.Level(SDCR_Data));
	AssertInt(12, sTest.Command(12, 0, 0x61));
	AssertInt(TV_Undriven, sTest.Level(SDCR_Data));
	AssertInt(13, sTest.Command(13, SD_CARD_TEST_RCA, 0xD7));
	AssertInt(SD_CARD_TEST_STATUS(SDCS_Transfer), sTest.uiResponse);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A block of ones on all four lines, and its status, 7 bits of DAT0 from two
// clocks after its end.
//
//////////////////////////////////////////////////////////////////////////
static uint32 WriteOnes(SSDCardTest* psTest, uint32 uiCRC)
{
	uint32	uiStatus;
	size	i;

	psTest->Drive(SDCR_Data, 0);
	psTest->Clock();
	psTest->Drive(SDCR_Data, 0xF);
	for (i = 0; i < SD_CARD_SECTOR_SIZE * 2; i++)
	{
		psTest->Clock();
	}
	for (i = 0; i < 16; i++)
	{
		psTest->Drive(SDCR_Data, ((uiCRC >> (15 - i)) & 1) ? 0xF : 0);
		psTest->Clock();
	}
	psTest->Drive(SDCR_Data, 0xF);
	psTest->Clock();
	psTest->LetGo(SDCR_Data);
	uiStatus = 0;
	for (i = 0; i < 9; i++)
	{
		uiStatus = (uiStatus << 1) | (psTest->Clock() & 1);
	}
	return uiStatus;
}


//////////////////////////////////////////////////////////////////////////
//
// One with a wrong CRC isn't written.  A card started again is as it was made.
//
//////////////////////////////////////////////////////////////////////////
static void TestSDCardWrite(void)
{
	SSDCardTest	sTest;
	uint32		auiCRCs[SD_CARD_LINES];

	sTest.Init(true);
	sTest.Start();
	sTest.Select();
	sTest.Widen();
	AssertInt(24, sTest.Command(24, 2, 0x4B));
	sTest.Clock();
	AssertInt(0x1AC, WriteOnes(&sTest, 0xEDA8));
	sTest.pcChip->GetSector(2, sTest.auiSector);
	AssertInt(0, sTest.auiSector[0]);
	sTest.Command(13, SD_CARD_TEST_RCA, 0xD7);

	AssertInt(24, sTest.Command(24, 2, 0x4B));
	sTest.Clock();
	AssertInt(0x194, WriteOnes(&sTest, 0xEDA9));
	AssertInt(TV_Low, sTest.Level(SDCR_Data));
	AssertInt(13, sTest.Command(13, SD_CARD_TEST_RCA, 0xD7));
	AssertInt(TV_Undriven, sTest.Level(SDCR_Data));
	AssertInt(17, sTest.Command(17, 2, 0x71));
	AssertInt(8, sTest.ReadBlock(4, auiCRCs));
	AssertInt(0xFF, sTest.auiSector[0]);
	AssertInt(0xFF, sTest.auiSector[SD_CARD_SECTOR_SIZE - 1]);
	AssertInt(0xEDA9, auiCRCs[3]);

	sTest.pcChip->ResetState();
	sTest.pcChip->GetSector(2, sTest.auiSector);
	AssertInt(0, sTest.auiSector[0]);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestSDCardEmpty(void)
{
	SSDCardTest	sTest;

	sTest.Init(false);
	sTest.Start();
	AssertFalse(sTest.pcChip->HasCard());
	AssertInt(-1, sTest.Command(8, 0x1AA, 0x87));
	AssertInt(TV_Undriven, sTest.Level(SDCR_Command));
	AssertInt(TV_Undriven, sTest.Level(SDCR_Data));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What it drives itself isn't held to its inputs' times; what the host does is.
//
//////////////////////////////////////////////////////////////////////////
static void TestSDCardTimes(void)
{
	SSDCardTest		sTest;
	CSignalWatch	cWatch;
	uint32			auiCRCs[SD_CARD_LINES];
	float64			fDelay;

	sTest.Init(true);
	sTest.Start();
	sTest.Run(20);
	cWatch.Init();
	cWatch.Start(sTest.cBoard.mpSimulation->GetCircuit(), sTest.cBoard.mpcTimeline);
	sTest.Select();
	sTest.Command(17, 1, 0x47);
	sTest.ReadBlock(1, auiCRCs);
	AssertSize(0, cWatch.NumTimings());

	//The start bit begins to fall 14ns after the clock does, and then has to get to low.
	sTest.Clock();
	sTest.Send(13, SD_CARD_TEST_RCA, 0xD7);
	sTest.Clock();
	sTest.Clock();
	sTest.Clock();
	sTest.Clock();
	sTest.Clock();
	fDelay = sTest.TimeTo(SDCR_Command, TV_Low, 20);
	AssertTrue((fDelay > 14.0) && (fDelay < 17.0));
	sTest.ReadCommandBits(48);
	AssertSize(0, cWatch.NumTimings());

	sTest.Drive(SDCR_Command, 1);
	sTest.Run(18);
	sTest.Drive(SDCR_Command, 0);
	sTest.Run(2);
	sTest.Drive(SDCR_Clock, 1);
	sTest.Run(20);
	AssertSize(1, cWatch.NumTimings());
	AssertInt(STG_Setup, cWatch.GetTiming(0)->eTiming);
	cWatch.Kill();
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Saved in the middle of a block, having been written to.
//
//////////////////////////////////////////////////////////////////////////
static void TestSDCardState(void)
{
	SSDCardTest	sTest;
	CXMLWriter	cWriter;
	SLogConfig	sLogConfig;
	uint32		auiCRCs[SD_CARD_LINES];
	uint32		uiNibble;

	sTest.Init(true);
	sTest.Start();
	sTest.Select();
	sTest.Widen();
	sTest.Command(24, 2, 0x4B);
	sTest.Clock();
	WriteOnes(&sTest, 0xEDA9);
	sTest.Command(13, SD_CARD_TEST_RCA, 0xD7);
	sTest.Command(17, 1, 0x47);
	while ((sTest.Clock() & 1) != 0)
	{
	}
	sTest.Clock();
	sTest.Clock();
	sTest.Clock();
	sTest.Save(&cWriter);
	sTest.Kill();

	sTest.Init(true);
	sTest.Start();
	AssertTrue(LoadTestChipState(cWriter.GetText(), sTest.pcChip));
	cWriter.Kill();
	//The bit it was driving is its pins' to remember, which this board's haven't.
	sTest.Clock();
	uiNibble = sTest.Clock() & 0xF;
	AssertInt(0, uiNibble);
	uiNibble = sTest.Clock() & 0xF;
	AssertInt(2, uiNibble);
	sTest.pcChip->GetSector(2, sTest.auiSector);
	AssertInt(0xFF, sTest.auiSector[0]);
	AssertInt(12, sTest.Command(12, 0, 0x61));
	AssertInt(17, sTest.Command(17, 2, 0x71));
	sTest.ReadBlock(4, auiCRCs);
	AssertInt(0xEDA9, auiCRCs[0]);

	gcLogger.GetConfig(&sLogConfig);
	gcLogger.SetSilent();
	AssertFalse(LoadTestChipState("<SDCardState clock=\"0\"/>", sTest.pcChip));
	gcLogger.SetConfig(&sLogConfig);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSDCard(void)
{
	BeginTests();

	TestSDCardIdentify();
	TestSDCardErrors();
	TestSDCardRead();
	TestSDCardWrite();
	TestSDCardEmpty();
	TestSDCardTimes();
	TestSDCardState();

	TestStatistics();
}

