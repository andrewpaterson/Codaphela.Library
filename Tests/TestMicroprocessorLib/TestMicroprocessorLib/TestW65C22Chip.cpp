#include "BaseLib/Logger.h"
#include "MicroprocessorLib/W65C22Chip.h"
#include "TestGroupChip.h"


//////////////////////////////////////////////////////////////////////////
//
//
// A W65C22S whose PHI2 the test cycles, 200ns each.  Its inputs begin unselected,
// reading and out of reset, but for a reset to begin with.
//
//
//////////////////////////////////////////////////////////////////////////
struct SW65C22Test : public SGroupChipTest<CW65C22Chip>
{
	void Init(void)
	{
		uint32	auiValues[VIR_Count] = { 0, 1, 1, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0 };

		SGroupChipTest<CW65C22Chip>::Init(auiValues);
	}

	void Reset(void)
	{
		Start();
		Drive(VIR_Reset, 0);
		Cycles(2);
		Drive(VIR_Reset, 1);
		Cycles(1);
	}

	void Cycles(size uiCycles)
	{
		size	i;

		for (i = 0; i < uiCycles; i++)
		{
			Drive(VIR_Clock, 1);
			Run(100);
			Drive(VIR_Clock, 0);
			Run(100);
		}
	}

	int ReadRegister(uint32 uiRegister)
	{
		int		iValue;

		Drive(VIR_Register, uiRegister);
		Drive(VIR_SelectInverse, 0);
		Run(20);
		Drive(VIR_Clock, 1);
		Run(80);
		iValue = Read(VIR_Data);
		Drive(VIR_Clock, 0);
		Run(20);
		Drive(VIR_SelectInverse, 1);
		Run(80);
		return iValue;
	}

	void WriteRegister(uint32 uiRegister, uint8 uiValue)
	{
		Drive(VIR_Register, uiRegister);
		Drive(VIR_SelectInverse, 0);
		Drive(VIR_ReadWrite, 0);
		Run(20);
		Drive(VIR_Clock, 1);
		Drive(VIR_Data, uiValue);
		Run(80);
		Drive(VIR_Clock, 0);
		Run(20);
		LetGo(VIR_Data);
		Drive(VIR_SelectInverse, 1);
		Drive(VIR_ReadWrite, 1);
		Run(80);
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
// After reset every port pin is an input, reads what it's driven to and holds
// that when it's let go.  Outputs drive, and only a selected read drives the
// data.
//
//
//////////////////////////////////////////////////////////////////////////
void TestW65C22Ports(void)
{
	SW65C22Test		sTest;

	sTest.Init();
	AssertString("W65C22S", sTest.pcChip->GetType());
	sTest.Reset();
	AssertInt(TV_Undriven, sTest.Level(VIR_PortA));
	AssertInt(TV_High, sTest.Level(VIR_Interrupt));
	AssertInt(0, sTest.ReadRegister(VIG_DDRA));
	sTest.Drive(VIR_PortA, 0xA5);
	sTest.Run(20);
	AssertInt(0xA5, sTest.ReadRegister(VIG_ORA));
	sTest.LetGo(VIR_PortA);
	AssertInt(0xA5, sTest.ReadRegister(VIG_ORANoHandshake));

	sTest.WriteRegister(VIG_ORB, 0x3C);
	sTest.WriteRegister(VIG_DDRB, 0x0F);
	AssertInt(TV_Low, sTest.Level(VIR_PortB, 0));
	AssertInt(TV_High, sTest.Level(VIR_PortB, 2));
	AssertInt(TV_Undriven, sTest.Level(VIR_PortB, 4));
	sTest.DriveBit(VIR_PortB, 4, false);
	sTest.DriveBit(VIR_PortB, 5, true);
	sTest.DriveBit(VIR_PortB, 6, false);
	sTest.DriveBit(VIR_PortB, 7, true);
	sTest.Run(20);
	AssertInt(0xAC, sTest.ReadRegister(VIG_ORB));
	AssertInt(0x0F, sTest.ReadRegister(VIG_DDRB));

	sTest.Drive(VIR_Register, VIG_DDRB);
	sTest.Drive(VIR_Clock, 1);
	sTest.Run(100);
	AssertInt(TV_Undriven, sTest.Level(VIR_Data));
	sTest.Drive(VIR_Clock, 0);
	sTest.Run(100);
	sTest.Drive(VIR_Reset, 0);
	sTest.Run(100);
	AssertInt(TV_Undriven, sTest.Level(VIR_PortB, 0));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// A read's data comes the datasheet's 25ns at 3.3V after PHI2 rises, and a
// port changes 50ns after PHI2 falls on the write.
//
//
//////////////////////////////////////////////////////////////////////////
void TestW65C22Times(void)
{
	SW65C22Test		sTest;
	float64			fTime;

	sTest.Init();
	sTest.Reset();
	sTest.WriteRegister(VIG_DDRA, 0x01);
	sTest.Drive(VIR_Register, VIG_DDRA);
	sTest.Drive(VIR_SelectInverse, 0);
	sTest.Run(20);
	sTest.Drive(VIR_Clock, 1);
	fTime = sTest.TimeTo(VIR_Data, TV_High, 100);
	AssertTrue((fTime > 24) && (fTime < 29));
	sTest.Drive(VIR_Clock, 0);
	fTime = sTest.TimeTo(VIR_Data, TV_Undriven, 100);
	AssertTrue((fTime >= 10) && (fTime < 15));

	sTest.Drive(VIR_Register, VIG_ORA);
	sTest.Drive(VIR_ReadWrite, 0);
	sTest.Drive(VIR_Data, 0x01);
	sTest.Run(20);
	sTest.Drive(VIR_Clock, 1);
	sTest.Run(100);
	sTest.Drive(VIR_Clock, 0);
	fTime = sTest.TimeTo(VIR_PortA, TV_High, 100);
	AssertTrue((fTime > 49) && (fTime < 58));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// T1 written with 5 has its flag 6.5 cycles later, once, and continuous each 7
// cycles, PB7 turning over.  An interrupt that's enabled pulls IRQ low until
// its flag is cleared.
//
//
//////////////////////////////////////////////////////////////////////////
void TestW65C22Timer1(void)
{
	SW65C22Test		sTest;
	size			uiCycles;
	size			i;

	sTest.Init();
	sTest.Reset();
	sTest.WriteRegister(VIG_InterruptEnables, 0xC0);
	AssertInt(0xC0, sTest.ReadRegister(VIG_InterruptEnables));
	sTest.WriteRegister(VIG_T1CounterLow, 5);
	sTest.WriteRegister(VIG_T1CounterHigh, 0);
	sTest.Cycles(6);
	AssertInt(TV_High, sTest.Level(VIR_Interrupt));
	sTest.Drive(VIR_Clock, 1);
	sTest.Run(100);
	AssertInt(TV_Low, sTest.Level(VIR_Interrupt));
	sTest.Drive(VIR_Clock, 0);
	sTest.Run(100);
	AssertInt(0xC0, sTest.ReadRegister(VIG_InterruptFlags));
	sTest.ReadRegister(VIG_T1CounterLow);
	AssertInt(TV_High, sTest.Level(VIR_Interrupt));
	AssertInt(0, sTest.ReadRegister(VIG_InterruptFlags));
	sTest.Cycles(20);
	AssertInt(TV_High, sTest.Level(VIR_Interrupt));

	sTest.WriteRegister(VIG_AuxiliaryControl, 0xC0);
	sTest.WriteRegister(VIG_T1CounterHigh, 0);
	AssertInt(TV_Low, sTest.Level(VIR_PortB, 7));
	uiCycles = 0;
	for (i = 0; i < 4; i++)
	{
		for (uiCycles = 0; (sTest.Level(VIR_PortB, 7) == ((i & 1) ? TV_High : TV_Low)) && (uiCycles < 20); uiCycles++)
		{
			sTest.Cycles(1);
		}
		AssertSize(7, uiCycles);
	}
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// T2 times once, or counts PB6's falls.
//
//
//////////////////////////////////////////////////////////////////////////
void TestW65C22Timer2(void)
{
	SW65C22Test		sTest;
	size			i;

	sTest.Init();
	sTest.Reset();
	sTest.WriteRegister(VIG_InterruptEnables, 0xA0);
	sTest.WriteRegister(VIG_T2CounterLow, 3);
	sTest.WriteRegister(VIG_T2CounterHigh, 0);
	sTest.Cycles(4);
	AssertInt(TV_High, sTest.Level(VIR_Interrupt));
	sTest.Cycles(1);
	AssertInt(TV_Low, sTest.Level(VIR_Interrupt));
	sTest.WriteRegister(VIG_InterruptFlags, 0x20);
	AssertInt(TV_High, sTest.Level(VIR_Interrupt));

	sTest.WriteRegister(VIG_AuxiliaryControl, 0x20);
	sTest.DriveBit(VIR_PortB, 6, true);
	sTest.Cycles(1);
	sTest.WriteRegister(VIG_T2CounterHigh, 0);
	for (i = 0; i < 3; i++)
	{
		AssertInt(TV_High, sTest.Level(VIR_Interrupt));
		sTest.DriveBit(VIR_PortB, 6, false);
		sTest.Cycles(2);
		sTest.DriveBit(VIR_PortB, 6, true);
		sTest.Cycles(2);
	}
	AssertInt(TV_Low, sTest.Level(VIR_Interrupt));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// CA1's edge sets its flag and latches port A.  CA2 follows as a handshake,
// low from a read of port A to CA1's edge, or as a pulse of a cycle, or as
// it's told.
//
//
//////////////////////////////////////////////////////////////////////////
void TestW65C22Handshake(void)
{
	SW65C22Test		sTest;

	sTest.Init();
	sTest.Reset();
	sTest.Drive(VIR_ControlA1, 1);
	sTest.WriteRegister(VIG_AuxiliaryControl, 0x01);
	sTest.WriteRegister(VIG_PeripheralControl, 0x08);
	sTest.WriteRegister(VIG_InterruptEnables, 0x82);
	AssertInt(TV_High, sTest.Level(VIR_ControlA2));
	sTest.Drive(VIR_PortA, 0x5A);
	sTest.Run(20);
	sTest.Drive(VIR_ControlA1, 0);
	sTest.Run(100);
	AssertInt(TV_Low, sTest.Level(VIR_Interrupt));
	sTest.Drive(VIR_PortA, 0xFF);
	sTest.Run(20);
	AssertInt(0x5A, sTest.ReadRegister(VIG_ORA));
	AssertInt(TV_High, sTest.Level(VIR_Interrupt));
	AssertInt(TV_Low, sTest.Level(VIR_ControlA2));
	AssertInt(0xFF, sTest.ReadRegister(VIG_ORANoHandshake));
	sTest.Drive(VIR_ControlA1, 1);
	sTest.Run(100);
	AssertInt(TV_Low, sTest.Level(VIR_ControlA2));
	sTest.Drive(VIR_ControlA1, 0);
	sTest.Run(100);
	AssertInt(TV_High, sTest.Level(VIR_ControlA2));

	sTest.WriteRegister(VIG_PeripheralControl, 0x0A);
	sTest.ReadRegister(VIG_ORA);
	AssertInt(TV_Low, sTest.Level(VIR_ControlA2));
	sTest.Cycles(1);
	AssertInt(TV_High, sTest.Level(VIR_ControlA2));
	sTest.WriteRegister(VIG_PeripheralControl, 0x0C);
	AssertInt(TV_Low, sTest.Level(VIR_ControlA2));
	sTest.WriteRegister(VIG_PeripheralControl, 0x0E);
	AssertInt(TV_High, sTest.Level(VIR_ControlA2));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// Port B's lines: CB2 as an input that's independent, whose flag reading port
// B leaves, and as a write's handshake, which a read isn't.
//
//
//////////////////////////////////////////////////////////////////////////
void TestW65C22PortBHandshake(void)
{
	SW65C22Test		sTest;

	sTest.Init();
	sTest.Reset();
	sTest.Drive(VIR_ControlB2, 0);
	sTest.WriteRegister(VIG_PeripheralControl, 0x60);
	sTest.Drive(VIR_ControlB2, 1);
	sTest.Run(50);
	AssertInt(0x08, sTest.ReadRegister(VIG_InterruptFlags));
	sTest.ReadRegister(VIG_ORB);
	AssertInt(0x08, sTest.ReadRegister(VIG_InterruptFlags));
	sTest.WriteRegister(VIG_InterruptFlags, 0x7F);
	AssertInt(0x00, sTest.ReadRegister(VIG_InterruptFlags));

	sTest.LetGo(VIR_ControlB2);
	sTest.Drive(VIR_ControlB1, 1);
	sTest.WriteRegister(VIG_PeripheralControl, 0x80);
	sTest.ReadRegister(VIG_ORB);
	AssertInt(TV_High, sTest.Level(VIR_ControlB2));
	sTest.WriteRegister(VIG_ORB, 0);
	AssertInt(TV_Low, sTest.Level(VIR_ControlB2));
	sTest.Drive(VIR_ControlB1, 0);
	sTest.Run(100);
	AssertInt(TV_High, sTest.Level(VIR_ControlB2));
	AssertInt(0x10, sTest.ReadRegister(VIG_InterruptFlags));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
// A byte shifted out at PHI2's rate, its highest bit first, on CB1's falls, and
// one shifted in on an outside clock's rises.
//
//
//////////////////////////////////////////////////////////////////////////
void TestW65C22Shift(void)
{
	SW65C22Test		sTest;
	int				iShifted;
	size			uiRises;
	size			i;
	bool			bHigh;
	bool			bWasHigh;

	sTest.Init();
	sTest.Reset();
	sTest.LetGo(VIR_ControlB1);
	sTest.WriteRegister(VIG_AuxiliaryControl, 6 << 2);
	sTest.WriteRegister(VIG_Shift, 0xB2);
	iShifted = 0;
	uiRises = 0;
	bWasHigh = true;
	for (i = 0; i < 40; i++)
	{
		sTest.Cycles(1);
		bHigh = sTest.IsHigh(VIR_ControlB1);
		if (bHigh && !bWasHigh)
		{
			uiRises++;
			iShifted = (iShifted << 1) | (sTest.IsHigh(VIR_ControlB2) ? 1 : 0);
		}
		bWasHigh = bHigh;
	}
	AssertSize(8, uiRises);
	AssertInt(0xB2, iShifted);
	AssertInt(0x04, sTest.ReadRegister(VIG_InterruptFlags));

	sTest.WriteRegister(VIG_AuxiliaryControl, 3 << 2);
	sTest.Drive(VIR_ControlB1, 1);
	sTest.Run(50);
	sTest.ReadRegister(VIG_Shift);
	AssertInt(0x00, sTest.ReadRegister(VIG_InterruptFlags) & 0x04);
	for (i = 0; i < 8; i++)
	{
		sTest.Drive(VIR_ControlB1, 0);
		sTest.Drive(VIR_ControlB2, (0x4D >> (7 - i)) & 1);
		sTest.Cycles(1);
		sTest.Drive(VIR_ControlB1, 1);
		sTest.Cycles(1);
	}
	AssertInt(0x04, sTest.ReadRegister(VIG_InterruptFlags) & 0x04);
	AssertInt(0x4D, sTest.ReadRegister(VIG_Shift));
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestW65C22State(void)
{
	SW65C22Test		sTest;
	CXMLWriter		cWriter;
	SLogConfig		sLogConfig;

	sTest.Init();
	sTest.Reset();
	sTest.WriteRegister(VIG_DDRA, 0x81);
	sTest.WriteRegister(VIG_T1CounterLow, 9);
	sTest.WriteRegister(VIG_T1CounterHigh, 0);
	sTest.WriteRegister(VIG_InterruptEnables, 0xC0);
	sTest.Save(&cWriter);
	sTest.Kill();

	sTest.Init();
	sTest.Reset();
	AssertTrue(LoadTestChipState(cWriter.GetText(), sTest.pcChip));
	cWriter.Kill();
	AssertInt(0x81, sTest.ReadRegister(VIG_DDRA));
	AssertInt(TV_High, sTest.Level(VIR_Interrupt));
	sTest.Cycles(10);
	AssertInt(TV_Low, sTest.Level(VIR_Interrupt));

	gcLogger.GetConfig(&sLogConfig);
	gcLogger.SetSilent();
	AssertFalse(LoadTestChipState("<W65C22State ora=\"0\"/>", sTest.pcChip));
	gcLogger.SetConfig(&sLogConfig);
	sTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestW65C22Chip(void)
{
	BeginTests();

	TestW65C22Ports();
	TestW65C22Times();
	TestW65C22Timer1();
	TestW65C22Timer2();
	TestW65C22Handshake();
	TestW65C22PortBHandshake();
	TestW65C22Shift();
	TestW65C22State();

	TestStatistics();
}

