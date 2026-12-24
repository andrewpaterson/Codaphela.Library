#include "BaseLib/Logger.h"
#include "MicroprocessorLib/TL16C550Chip.h"
#include "TestGroupChip.h"


#define TL16C550_TEST_CHARACTER		160  //Clocks, with a divisor of one: a start bit, eight of data and a stop bit.


//////////////////////////////////////////////////////////////////////////
//
//
// A UART on a 10MHz clock the test cycles, selected but for CS2.  Its receiver
// runs from its own baud rate, as boards have it.
//
//
//////////////////////////////////////////////////////////////////////////
struct STL16C550Test : public SGroupChipTest<CTL16C550Chip>
{
	void Init(void)
	{
		uint32	auiValues[UAR_Count] = { 0, 0, 1, 1, 1, 1, 0, 1, 0, 0, 1, 1, 1, 1, 1 };

		SGroupChipTest<CTL16C550Chip>::Init(auiValues);
		Join(UAR_ReceiverClock, UAR_BaudOut);
	}

	void Join(size uiInput, size uiOutput)
	{
		pcPins->GetPin(uiInput, 0)->Disconnect(cBoard.mpcTimeline);
		pcPins->GetPin(uiInput, 0)->Connect(Trace(uiOutput));
	}

	//Reset, and then with a divisor and characters of eight bits.
	void Reset(uint16 uiDivisor)
	{
		Start();
		Run(100);
		Drive(UAR_Reset, 1);
		Run(2000);
		Drive(UAR_Reset, 0);
		Run(100);
		WriteRegister(UAG_LineControl, 0x83);
		WriteRegister(UAG_Buffer, (uint8)uiDivisor);
		WriteRegister(UAG_InterruptEnables, (uint8)(uiDivisor >> 8));
		WriteRegister(UAG_LineControl, 0x03);
	}

	void Clocks(size uiClocks)
	{
		size	i;

		for (i = 0; i < uiClocks; i++)
		{
			Drive(UAR_ClockIn, 1);
			Run(50);
			Drive(UAR_ClockIn, 0);
			Run(50);
		}
	}

	int ReadRegister(uint32 uiRegister)
	{
		int		iValue;

		Drive(UAR_Address, uiRegister);
		Drive(UAR_Select2, 0);
		Run(10);
		Drive(UAR_Read1, 0);
		Run(60);
		iValue = Read(UAR_Data);
		Drive(UAR_Read1, 1);
		Run(30);
		Drive(UAR_Select2, 1);
		Run(60);
		return iValue;
	}

	void WriteRegister(uint32 uiRegister, uint8 uiValue)
	{
		Drive(UAR_Address, uiRegister);
		Drive(UAR_Select2, 0);
		Drive(UAR_Data, uiValue);
		Run(10);
		Drive(UAR_Write1, 0);
		Run(50);
		Drive(UAR_Write1, 1);
		Run(10);
		LetGo(UAR_Data);
		Drive(UAR_Select2, 1);
		Run(60);
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
// Reset turns every interrupt off and its modem outputs high, and it's ready
// to send.  What the modem lines are to begin with isn't a change.
//
//
//////////////////////////////////////////////////////////////////////////
void TestTL16C550Reset(void)
{
	STL16C550Test	sTest;

	sTest.Init();
	AssertString("TL16C550D", sTest.pcChip->GetType());
	sTest.Reset(3);
	AssertInt(0x00, sTest.ReadRegister(UAG_InterruptEnables));
	AssertInt(0x01, sTest.ReadRegister(UAG_InterruptIdentity));
	AssertInt(0x03, sTest.ReadRegister(UAG_LineControl));
	AssertInt(0x00, sTest.ReadRegister(UAG_ModemControl));
	AssertInt(0x60, sTest.ReadRegister(UAG_LineStatus));
	AssertInt(0x00, sTest.ReadRegister(UAG_ModemStatus));
	sTest.WriteRegister(UAG_LineControl, 0x83);
	AssertInt(0x03, sTest.ReadRegister(UAG_Buffer));
	AssertInt(0x00, sTest.ReadRegister(UAG_InterruptEnables));
	sTest.WriteRegister(UAG_LineControl, 0x03);
	sTest.WriteRegister(UAG_Scratch, 0x5A);
	AssertInt(0x5A, sTest.ReadRegister(UAG_Scratch));
	AssertInt(TV_High, sTest.Level(UAR_SerialOut));
	AssertInt(TV_Low, sTest.Level(UAR_Interrupt));
	AssertInt(TV_High, sTest.Level(UAR_RequestToSend));
	AssertInt(TV_Low, sTest.Level(UAR_TransmitReady));
	AssertInt(TV_High, sTest.Level(UAR_ReceiveReady));

	sTest.WriteRegister(UAG_ModemControl, 0x0B);
	AssertInt(TV_Low, sTest.Level(UAR_RequestToSend));
	AssertInt(TV_Low, sTest.Level(UAR_DataTerminalReady));
	AssertInt(TV_High, sTest.Level(UAR_Out1));
	AssertInt(TV_Low, sTest.Level(UAR_Out2));
	AssertInt(TV_Undriven, sTest.Level(UAR_Data));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// BAUDOUT is the clock itself for a divisor of one, and for more a pulse low
// once in each divisor of its cycles.
//
//
//////////////////////////////////////////////////////////////////////////
void TestTL16C550Baud(void)
{
	STL16C550Test	sTest;
	size			uiHighs;
	size			i;

	sTest.Init();
	sTest.Reset(5);
	uiHighs = 0;
	for (i = 0; i < 20; i++)
	{
		sTest.Clocks(1);
		uiHighs += sTest.IsHigh(UAR_BaudOut) ? 1 : 0;
	}
	AssertSize(12, uiHighs);
	sTest.Drive(UAR_Address, 7);
	sTest.Drive(UAR_Select2, 0);
	sTest.Run(10);
	sTest.Drive(UAR_Read1, 0);
	sTest.Run(35);
	AssertInt(TV_Undriven, sTest.Level(UAR_Data));
	sTest.Run(15);
	AssertTrue(sTest.Level(UAR_Data) != TV_Undriven);
	AssertInt(TV_Low, sTest.Level(UAR_DriverDisable));
	sTest.Drive(UAR_Read1, 1);
	sTest.Run(60);
	AssertInt(TV_High, sTest.Level(UAR_DriverDisable));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// The bits of a character on SOUT, its lowest first, looked at in their
// middles, with parity.
//
//
//////////////////////////////////////////////////////////////////////////
void TestTL16C550Send(void)
{
	STL16C550Test	sTest;
	int				iFrame;
	size			i;

	sTest.Init();
	sTest.Reset(1);
	sTest.WriteRegister(UAG_LineControl, 0x1B);
	sTest.WriteRegister(UAG_Buffer, 0x57);
	AssertInt(0x00, sTest.ReadRegister(UAG_LineStatus) & 0x60);
	for (i = 0; (i < 30) && sTest.IsHigh(UAR_SerialOut); i++)
	{
		sTest.Clocks(1);
	}
	AssertTrue((i >= 8) && (i <= 24));
	AssertInt(0x20, sTest.ReadRegister(UAG_LineStatus) & 0x60);
	sTest.Clocks(8);
	iFrame = 0;
	for (i = 0; i < 11; i++)
	{
		iFrame |= sTest.IsHigh(UAR_SerialOut) ? (1 << i) : 0;
		sTest.Clocks(16);
	}
	AssertInt(0x400 | 0x200 | (0x57 << 1), iFrame);
	AssertInt(0x60, sTest.ReadRegister(UAG_LineStatus) & 0x60);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// What it sends joined to what it receives: a character without the FIFOs,
// with its interrupts, and then a full FIFO of them.
//
//
//////////////////////////////////////////////////////////////////////////
void TestTL16C550Receive(void)
{
	STL16C550Test	sTest;
	size			i;

	sTest.Init();
	sTest.Join(UAR_SerialIn, UAR_SerialOut);
	sTest.Reset(1);
	sTest.WriteRegister(UAG_InterruptEnables, 0x01);
	sTest.WriteRegister(UAG_Buffer, 0xC5);
	AssertInt(TV_Low, sTest.Level(UAR_Interrupt));
	sTest.Clocks(TL16C550_TEST_CHARACTER + 30);
	AssertInt(TV_High, sTest.Level(UAR_Interrupt));
	AssertInt(0x04, sTest.ReadRegister(UAG_InterruptIdentity));
	AssertInt(0x61, sTest.ReadRegister(UAG_LineStatus));
	AssertInt(0xC5, sTest.ReadRegister(UAG_Buffer));
	AssertInt(TV_Low, sTest.Level(UAR_Interrupt));
	AssertInt(0x60, sTest.ReadRegister(UAG_LineStatus));

	sTest.WriteRegister(UAG_FIFOControl, 0xC1);
	for (i = 0; i < TL16C550_FIFO; i++)
	{
		sTest.WriteRegister(UAG_Buffer, (uint8)(i * 17));
	}
	sTest.Clocks(13 * TL16C550_TEST_CHARACTER + 30);
	AssertInt(0xC1, sTest.ReadRegister(UAG_InterruptIdentity));
	sTest.Clocks(TL16C550_TEST_CHARACTER);
	AssertInt(0xC4, sTest.ReadRegister(UAG_InterruptIdentity));
	sTest.Clocks(TL16C550_TEST_CHARACTER * 3);
	for (i = 0; i < TL16C550_FIFO; i++)
	{
		AssertInt((int)i * 17, sTest.ReadRegister(UAG_Buffer));
	}
	AssertInt(0x60, sTest.ReadRegister(UAG_LineStatus));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// Characters left in the FIFO interrupt after the time of four, a character
// more than it holds is an overrun, and one with a stop bit that's low a
// framing error or a break.
//
//
//////////////////////////////////////////////////////////////////////////
void TestTL16C550Errors(void)
{
	STL16C550Test	sTest;
	size			i;

	sTest.Init();
	sTest.Join(UAR_SerialIn, UAR_SerialOut);
	sTest.Reset(1);
	sTest.WriteRegister(UAG_FIFOControl, 0xC1);
	sTest.WriteRegister(UAG_InterruptEnables, 0x05);
	sTest.WriteRegister(UAG_Buffer, 0x31);
	sTest.Clocks(TL16C550_TEST_CHARACTER * 4);
	AssertInt(0xC1, sTest.ReadRegister(UAG_InterruptIdentity));
	sTest.Clocks(TL16C550_TEST_CHARACTER * 2);
	AssertInt(0xCC, sTest.ReadRegister(UAG_InterruptIdentity));
	AssertInt(0x31, sTest.ReadRegister(UAG_Buffer));
	AssertInt(0xC1, sTest.ReadRegister(UAG_InterruptIdentity));

	for (i = 0; i < TL16C550_FIFO + 1; i++)
	{
		sTest.WriteRegister(UAG_Buffer, (uint8)i);
		sTest.Clocks(TL16C550_TEST_CHARACTER + 30);
	}
	AssertInt(0xC6, sTest.ReadRegister(UAG_InterruptIdentity));
	AssertInt(0x63, sTest.ReadRegister(UAG_LineStatus));
	AssertInt(0x61, sTest.ReadRegister(UAG_LineStatus));

	sTest.WriteRegister(UAG_FIFOControl, 0x00);
	sTest.WriteRegister(UAG_LineControl, 0x43);
	sTest.Clocks(TL16C550_TEST_CHARACTER * 3);
	AssertInt(TV_Low, sTest.Level(UAR_SerialOut));
	AssertInt(0x79, sTest.ReadRegister(UAG_LineStatus));
	AssertInt(0x00, sTest.ReadRegister(UAG_Buffer));
	sTest.WriteRegister(UAG_LineControl, 0x03);
	sTest.Clocks(TL16C550_TEST_CHARACTER);
	AssertInt(0x60, sTest.ReadRegister(UAG_LineStatus));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// With automatic flow control CTS high holds the next character back, and the
// receiver turns RTS off at its trigger until its FIFO is empty.
//
//
//////////////////////////////////////////////////////////////////////////
void TestTL16C550FlowControl(void)
{
	STL16C550Test	sTest;
	size			i;

	sTest.Init();
	sTest.Join(UAR_SerialIn, UAR_SerialOut);
	sTest.Reset(1);
	sTest.WriteRegister(UAG_FIFOControl, 0x41);
	sTest.WriteRegister(UAG_ModemControl, 0x22);
	sTest.Clocks(20);
	for (i = 0; i < 4; i++)
	{
		sTest.WriteRegister(UAG_Buffer, (uint8)i);
	}
	sTest.Clocks(TL16C550_TEST_CHARACTER * 2);
	AssertInt(0x00, sTest.ReadRegister(UAG_LineStatus));
	sTest.Drive(UAR_ClearToSend, 0);
	sTest.Clocks(TL16C550_TEST_CHARACTER * 3 + 30);
	AssertInt(TV_Low, sTest.Level(UAR_RequestToSend));
	sTest.Clocks(TL16C550_TEST_CHARACTER);
	AssertInt(TV_High, sTest.Level(UAR_RequestToSend));
	for (i = 0; i < 4; i++)
	{
		AssertInt(TV_High, sTest.Level(UAR_RequestToSend));
		AssertInt((int)i, sTest.ReadRegister(UAG_Buffer));
	}
	AssertInt(TV_Low, sTest.Level(UAR_RequestToSend));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// A modem line's change shows once, and interrupts.  Looped back, the lines
// are its own outputs, and what it sends comes back without SOUT moving.
//
//
//////////////////////////////////////////////////////////////////////////
void TestTL16C550Modem(void)
{
	STL16C550Test	sTest;

	sTest.Init();
	sTest.Reset(1);
	sTest.WriteRegister(UAG_InterruptEnables, 0x08);
	sTest.Drive(UAR_DataSetReady, 0);
	sTest.Drive(UAR_RingIndicator, 0);
	sTest.Run(100);
	AssertInt(TV_High, sTest.Level(UAR_Interrupt));
	AssertInt(0x00, sTest.ReadRegister(UAG_InterruptIdentity));
	AssertInt(0x62, sTest.ReadRegister(UAG_ModemStatus));
	AssertInt(TV_Low, sTest.Level(UAR_Interrupt));
	sTest.Drive(UAR_RingIndicator, 1);
	sTest.Run(100);
	AssertInt(0x24, sTest.ReadRegister(UAG_ModemStatus));

	sTest.WriteRegister(UAG_ModemControl, 0x12);
	AssertInt(TV_High, sTest.Level(UAR_RequestToSend));
	AssertInt(0x13, sTest.ReadRegister(UAG_ModemStatus));
	sTest.Clocks(4);
	sTest.WriteRegister(UAG_Buffer, 0x00);
	sTest.Clocks(TL16C550_TEST_CHARACTER / 2);
	AssertInt(TV_High, sTest.Level(UAR_SerialOut));
	sTest.Clocks(TL16C550_TEST_CHARACTER);
	AssertInt(0x61, sTest.ReadRegister(UAG_LineStatus));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTL16C550State(void)
{
	STL16C550Test	sTest;
	CXMLWriter		cWriter;
	SLogConfig		sLogConfig;

	sTest.Init();
	sTest.Join(UAR_SerialIn, UAR_SerialOut);
	sTest.Reset(1);
	sTest.WriteRegister(UAG_FIFOControl, 0x01);
	sTest.WriteRegister(UAG_Buffer, 0x12);
	sTest.WriteRegister(UAG_Buffer, 0x34);
	sTest.Clocks(TL16C550_TEST_CHARACTER / 2);
	sTest.Save(&cWriter);
	sTest.Kill();

	sTest.Init();
	sTest.Join(UAR_SerialIn, UAR_SerialOut);
	sTest.Start();
	sTest.Run(100);
	AssertTrue(LoadTestChipState(cWriter.GetText(), sTest.pcChip));
	cWriter.Kill();
	sTest.pcChip->WriteOutputs(sTest.cBoard.mpcTimeline);
	sTest.Run(100);
	sTest.Clocks(TL16C550_TEST_CHARACTER * 2);
	AssertInt(0x12, sTest.ReadRegister(UAG_Buffer));
	AssertInt(0x34, sTest.ReadRegister(UAG_Buffer));

	gcLogger.GetConfig(&sLogConfig);
	gcLogger.SetSilent();
	AssertFalse(LoadTestChipState("<TL16C550State ier=\"0\"/>", sTest.pcChip));
	gcLogger.SetConfig(&sLogConfig);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTL16C550Chip(void)
{
	BeginTests();

	TestTL16C550Reset();
	TestTL16C550Baud();
	TestTL16C550Send();
	TestTL16C550Receive();
	TestTL16C550Errors();
	TestTL16C550FlowControl();
	TestTL16C550Modem();
	TestTL16C550State();

	TestStatistics();
}

