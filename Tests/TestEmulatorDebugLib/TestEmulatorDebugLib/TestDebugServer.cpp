#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "BaseLib/ListenSocket.h"
#include "BaseLib/Chars.h"
#include "ThreadLib/NetworkConnection.h"
#include "ThreadLib/SharedMemoryChannel.h"
#include "EmulatorDebugLib/DebugServer.h"
#include "EmulatorDebugLib/DebugClient.h"
#include "EmulatorDebugLib/FlatW65C816DebugTarget.h"
#include "EmulatorDebugLib/Flat65C64DebugTarget.h"
#include "EmulatorDebugLib/DebugFormat.h"
#include "EmulatorDebugLib/DebugProfiler.h"
#include "EmulatorDebugLib/W65C816DebugRegisters.h"
#include "TestLib/Assert.h"
#include "../../TestMicroprocessorLib/TestMicroprocessorLib/Test65C64Context.h"


#define TEST_DEBUG_TIMEOUT			5000	//Milliseconds to wait for the server's answer.
#define TEST_DEBUG_BUDGET			1000	//Instructions the target runs each Tick.
#define TEST_DEBUG_W65C816_MEMORY	0x20000


enum ETestDebugTransport
{
	TDT_Network,
	TDT_SharedMemory,
};


//Both ends of one channel, in this process.
struct STestDebugLink
{
	CListenSocket			cListen;
	CNetworkConnection		cServerNetwork;
	CNetworkConnection		cClientNetwork;
	CSharedMemoryChannel	cServerShared;
	CSharedMemoryChannel	cClientShared;
	CProcessChannel*		pcServer;
	CProcessChannel*		pcClient;
	CDebugServer			cServer;
	CDebugClient			cClient;
};


static int	giTestDebugChannels = 0;


//The few W65C816 instructions the tests' programs use.  The real decoder is with the W65C816's assembler, in the
//HCP65 repository; EmulatorDebugLib has none of its own.
class CTestDebugW65C816Decoder : public CDebugDecoder
{
public:
	size Decode(CDebugTarget* pcTarget, uint32 uiAddress, size uiCount, SDebugInstruction* asDest) override
	{
		size				i;
		uint8				uiOpcode;
		SDebugInstruction*	psInstruction;

		for (i = 0; i < uiCount; i++)
		{
			if (pcTarget->PeekMemory(uiAddress, &uiOpcode, 1) != 1)
			{
				break;
			}
			psInstruction = &asDest[i];
			StartDebugInstruction(psInstruction, pcTarget, uiAddress, ((uiOpcode == 0x20) ? 3 : ((uiOpcode == 0x80) ? 2 : 1)));
			switch (uiOpcode)
			{
			case 0xE8:	strcpy(psInstruction->szText, "inx");	break;
			case 0xC8:	strcpy(psInstruction->szText, "iny");	break;
			case 0x48:	strcpy(psInstruction->szText, "pha");	break;
			case 0x68:	strcpy(psInstruction->szText, "pla");	break;
			case 0xDB:	strcpy(psInstruction->szText, "stp");	break;
			case 0xEA:	strcpy(psInstruction->szText, "nop");	break;
			case 0x60:
				strcpy(psInstruction->szText, "rts");
				psInstruction->uiKind = DI_Return;
				break;
			case 0x20:
				psInstruction->uiKind = DI_Call;
				psInstruction->uiTarget = (uiAddress & 0xFF0000) | psInstruction->auiBytes[1] | (psInstruction->auiBytes[2] << 8);
				psInstruction->uiHasTarget = true;
				sprintf(psInstruction->szText, "jsr $%04X", psInstruction->uiTarget & 0xFFFF);
				break;
			case 0x80:
				psInstruction->uiKind = DI_Jump;
				psInstruction->uiTarget = (uiAddress & 0xFF0000) | ((uiAddress + 2 + (int8)psInstruction->auiBytes[1]) & 0xFFFF);
				psInstruction->uiHasTarget = true;
				sprintf(psInstruction->szText, "bra $%04X", psInstruction->uiTarget & 0xFFFF);
				break;
			default:
				strcpy(psInstruction->szText, "?");
				break;
			}
			uiAddress += psInstruction->uiLength;
		}
		return i;
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestDebugLinkInit(STestDebugLink* psLink, ETestDebugTransport eTransport, CDebugTarget* pcTarget)
{
	CChars	szName;
	bool	bResult;

	psLink->cServerNetwork.Init();
	psLink->cClientNetwork.Init();
	psLink->cServerShared.Init();
	psLink->cClientShared.Init();

	if (eTransport == TDT_Network)
	{
		bResult = psLink->cListen.Init(NETWORK_LOOPBACK_ADDRESS, 0);
		bResult = bResult && psLink->cClientNetwork.Connect(NETWORK_LOOPBACK_ADDRESS, psLink->cListen.GetPort());
		bResult = bResult && psLink->cServerNetwork.Accept(&psLink->cListen, TEST_DEBUG_TIMEOUT);
		psLink->pcServer = &psLink->cServerNetwork;
		psLink->pcClient = &psLink->cClientNetwork;
	}
	else
	{
		giTestDebugChannels++;
		szName.Init("TestDebugChannel")->Append(giTestDebugChannels);
		bResult = psLink->cServerShared.Create(szName.Text());
		bResult = bResult && psLink->cClientShared.Connect(szName.Text());
		szName.Kill();
		psLink->pcServer = &psLink->cServerShared;
		psLink->pcClient = &psLink->cClientShared;
	}

	psLink->cServer.Init(psLink->pcServer, pcTarget);
	psLink->cClient.Init(psLink->pcClient);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestDebugLinkKill(STestDebugLink* psLink, ETestDebugTransport eTransport)
{
	psLink->cClient.Kill();
	psLink->cServer.Kill();
	psLink->cClientShared.Kill();
	psLink->cServerShared.Kill();
	psLink->cClientNetwork.Kill();
	psLink->cServerNetwork.Kill();
	if (eTransport == TDT_Network)
	{
		psLink->cListen.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Ticks the server and polls the client until the client has counted
// uiCount of what fCount counts.
//
//////////////////////////////////////////////////////////////////////////
static bool TestDebugWait(STestDebugLink* psLink, size (CDebugClient::*fCount)(void), size uiCount)
{
	int		i;

	for (i = 0; i < TEST_DEBUG_TIMEOUT; i++)
	{
		psLink->cServer.Tick(TEST_DEBUG_BUDGET);
		psLink->cClient.Poll(1);
		if ((psLink->cClient.*fCount)() >= uiCount)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads memory as a debugger's window does: what hasn't been read since
// the stop is fetched (one request for all of it) and read again once it
// has come.
//
//////////////////////////////////////////////////////////////////////////
static bool TestDebugRead(STestDebugLink* psLink, uint32 uiAddress, void* pvDest, size uiSize)
{
	CDebugClient*	pcClient;

	pcClient = &psLink->cClient;
	if (pcClient->ReadMemory(DEBUG_SPACE_ANY, uiAddress, pvDest, uiSize))
	{
		return true;
	}
	return (pcClient->FetchMemory() != 0) && TestDebugWait(psLink, &CDebugClient::NumMemoryReplies, pcClient->NumMemoryReplies() + 1) &&
		   pcClient->ReadMemory(DEBUG_SPACE_ANY, uiAddress, pvDest, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
// The next stop, which must be at uiAddress for eReason.
//
//////////////////////////////////////////////////////////////////////////
static void TestDebugWaitForStop(STestDebugLink* psLink, EDebugStop eReason, uint32 uiAddress)
{
	size	uiStops;

	uiStops = psLink->cClient.NumStops() + 1;
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumStops, uiStops));
	AssertTrue(psLink->cClient.IsStopped());
	AssertInt(eReason, psLink->cClient.GetStopReason());
	AssertIntHex(uiAddress, psLink->cClient.GetStopAddress());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestDebugWaitForRunning(STestDebugLink* psLink)
{
	int		i;

	for (i = 0; (i < TEST_DEBUG_TIMEOUT) && !psLink->cClient.IsRunning(); i++)
	{
		psLink->cServer.Tick(TEST_DEBUG_BUDGET);
		psLink->cClient.Poll(1);
	}
	AssertTrue(psLink->cClient.IsRunning());
	AssertInt(DSS_Running, psLink->cServer.GetState());
}


//////////////////////////////////////////////////////////////////////////
//
// Everything sent so far has been handled: a DM_ReadRegisters sent after
// it has been answered.
//
//////////////////////////////////////////////////////////////////////////
static void TestDebugSync(STestDebugLink* psLink)
{
	size	uiReplies;

	uiReplies = psLink->cClient.NumRegisterReplies() + 1;
	AssertTrue(psLink->cClient.ReadRegisters());
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumRegisterReplies, uiReplies));
}


//////////////////////////////////////////////////////////////////////////
//
// A loop with a call, on a W65C816 in emulation mode:
//
//	$1000	INX
//	$1001	INX
//	$1002	JSR $2000
//	$1005	INY
//	$1006	BRA $1000
//
//	$2000	INX
//	$2001	PHA
//	$2002	PLA
//	$2003	RTS
//
//////////////////////////////////////////////////////////////////////////
static void TestDebugServerW65C816(ETestDebugTransport eTransport)
{
	CFlatW65C816DebugTarget		cTarget;
	CTestDebugW65C816Decoder	cDecoder;
	STestDebugLink				sLink;
	STestDebugLink*				psLink;
	CDebugClient*				pcClient;
	SDebugBreakpoint			sBreakpoint;
	SDebugInstruction*			psInstruction;
	uint32						uiRequest;
	CChars						sz;
	SDebugRange					sLine;
	SDebugRange					sFunction;
	SDebugRegister*				psRegister;
	uint8						auiRead[16];
	static uint8				auiMain[] = { 0xE8, 0xE8, 0x20, 0x00, 0x20, 0xC8, 0x80, 0xF8 };
	static uint8				auiFunction[] = { 0xE8, 0x48, 0x68, 0x60 };
	static uint8				auiText[] = { 'a', 'b', 'c' };
	static uint8				auiStop[] = { 0xDB };

	cTarget.Init(TEST_DEBUG_W65C816_MEMORY);
	cTarget.SetDecoder(&cDecoder);
	psLink = &sLink;
	AssertTrue(TestDebugLinkInit(psLink, eTransport, &cTarget));
	pcClient = &psLink->cClient;

	//Welcomed, and stopped from the start.  The hello is a request answered by the state.
	uiRequest = pcClient->Hello();
	AssertInt(1, uiRequest);
	AssertTrue(pcClient->IsBusy());
	TestDebugWaitForStop(psLink, DS_Start, 0);
	AssertFalse(pcClient->IsBusy());

	//A bare processor stops in no space or process of its own.
	AssertIntHex(DEBUG_SPACE_ANY, pcClient->GetStopSpace());
	AssertIntHex(DEBUG_PROCESS_ANY, pcClient->GetStopProcess());
	AssertString("W65C816", pcClient->GetProcessorName());
	AssertSize(24, pcClient->NumAddressBits());
	AssertInt(DAF_Bank, pcClient->GetAddressFormat());
	AssertTrue(pcClient->CanDecode());
	AssertString("NVMXDIZC", pcClient->GetRegister(DW65C816R_P)->szFlags);
	AssertString("", pcClient->GetRegister(DW65C816R_C)->szFlags);
	AssertSize(DW65C816R_NumRegisters, pcClient->NumRegisters());
	psRegister = pcClient->GetRegister(DW65C816R_PC);
	AssertString("PC", psRegister->szName);
	AssertInt(16, psRegister->uiBits);
	AssertInt(DRK_Flags, pcClient->GetRegister(DW65C816R_P)->uiKind);
	AssertNull(pcClient->GetRegister(DW65C816R_NumRegisters));

	//Loaded and started at $1000.
	AssertTrue(pcClient->Load(0x1000, auiMain, sizeof(auiMain)));
	AssertTrue(pcClient->Load(0x2000, auiFunction, sizeof(auiFunction)));
	AssertTrue(pcClient->SetProgramAddress(0x1000));
	TestDebugSync(psLink);
	AssertLongLongIntHex(0x1000, pcClient->GetRegisterValue(DW65C816R_PC));
	AssertTrue(TestDebugRead(psLink, 0x1000, auiRead, sizeof(auiMain)));
	AssertSize(1, pcClient->NumMemoryReplies());
	AssertMemory(auiMain, auiRead, sizeof(auiMain));

	//Read again from what came, with nothing to fetch; the function's page and main's together in one request.
	AssertTrue(pcClient->ReadMemory(DEBUG_SPACE_ANY, 0x1000 + 1, auiRead, 2));
	AssertIntHex(auiMain[1], auiRead[0]);
	AssertInt(0, pcClient->FetchMemory());
	AssertFalse(pcClient->ReadMemory(DEBUG_SPACE_ANY, 0x0FFE, auiRead, 4));
	AssertFalse(pcClient->ReadMemory(DEBUG_SPACE_ANY, 0x2000, auiRead, sizeof(auiFunction)));
	AssertTrue(TestDebugRead(psLink, 0x0FFE, auiRead, 4));
	AssertTrue(pcClient->ReadMemory(DEBUG_SPACE_ANY, 0x2000, auiRead, sizeof(auiFunction)));
	AssertMemory(auiFunction, auiRead, sizeof(auiFunction));
	AssertSize(2, pcClient->NumMemoryReplies());

	//Continue to the breakpoint at INY, and round the loop to it again.
	AssertTrue(pcClient->AddBreakpoint(0x1005, true));
	AssertTrue(pcClient->Continue());
	TestDebugWaitForStop(psLink, DS_Breakpoint, 0x1005);
	AssertLongLongIntHex(3, pcClient->GetRegisterValue(DW65C816R_X));
	AssertTrue(pcClient->Continue());
	TestDebugWaitForStop(psLink, DS_Breakpoint, 0x1005);
	AssertLongLongIntHex(6, pcClient->GetRegisterValue(DW65C816R_X));
	AssertLongLongIntHex(1, pcClient->GetRegisterValue(DW65C816R_Y));

	//One instruction, then Continue goes on from there.  Memory read before it is forgotten: it may have changed.
	AssertTrue(pcClient->Step(1));
	TestDebugWaitForStop(psLink, DS_Step, 0x1006);
	AssertFalse(pcClient->ReadMemory(DEBUG_SPACE_ANY, 0x1000, auiRead, 1));
	AssertLongLongIntHex(2, pcClient->GetRegisterValue(DW65C816R_Y));
	AssertTrue(pcClient->Continue());
	TestDebugWaitForStop(psLink, DS_Breakpoint, 0x1005);
	AssertLongLongIntHex(9, pcClient->GetRegisterValue(DW65C816R_X));

	//Step over the line $1000 to $1004 (the call is stepped over), stopping at INY where the breakpoint is.
	sLine.uiStart = 0x1000;
	sLine.uiEnd = 0x1005;
	AssertTrue(pcClient->Step(2));
	TestDebugWaitForStop(psLink, DS_Step, 0x1000);
	AssertTrue(pcClient->StepRange(&sLine, 1, true));
	TestDebugWaitForStop(psLink, DS_Step, 0x1005);
	AssertLongLongIntHex(12, pcClient->GetRegisterValue(DW65C816R_X));

	//Step into it: the call stops at the function.
	AssertTrue(pcClient->Step(2));
	TestDebugWaitForStop(psLink, DS_Step, 0x1000);
	AssertTrue(pcClient->StepRange(&sLine, 1, false));
	TestDebugWaitForStop(psLink, DS_Step, 0x2000);

	//Step out of the function: the whole of it stepped over.
	sFunction.uiStart = 0x2000;
	sFunction.uiEnd = 0x2004;
	AssertTrue(pcClient->StepRange(&sFunction, 1, true));
	TestDebugWaitForStop(psLink, DS_Step, 0x1005);
	AssertLongLongIntHex(15, pcClient->GetRegisterValue(DW65C816R_X));

	//Step over the JSR: the instruction after it.
	AssertTrue(pcClient->Step(4));
	TestDebugWaitForStop(psLink, DS_Step, 0x1002);
	AssertTrue(pcClient->StepOver());
	TestDebugWaitForStop(psLink, DS_Step, 0x1005);
	AssertLongLongIntHex(18, pcClient->GetRegisterValue(DW65C816R_X));

	//Into it; over an INX and a PHA (one instruction each, though PHA moves the stack), then out of it.
	AssertTrue(pcClient->Step(5));
	TestDebugWaitForStop(psLink, DS_Step, 0x2000);
	AssertTrue(pcClient->StepOver());
	TestDebugWaitForStop(psLink, DS_Step, 0x2001);
	AssertTrue(pcClient->StepOver());
	TestDebugWaitForStop(psLink, DS_Step, 0x2002);
	AssertTrue(pcClient->StepOut());
	TestDebugWaitForStop(psLink, DS_Step, 0x1005);
	AssertLongLongIntHex(21, pcClient->GetRegisterValue(DW65C816R_X));

	//The emulator's decoder disassembles: the call's and the branch's targets, and the flow they make.
	uiRequest = pcClient->Disassemble(0x1000, 5);
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumDisassemblies, 1));
	AssertInt(uiRequest, pcClient->GetDisassemblyRequest());
	AssertSize(5, pcClient->NumInstructions());
	psInstruction = pcClient->GetInstruction(2);
	AssertIntHex(0x1002, psInstruction->uiAddress);
	AssertInt(3, psInstruction->uiLength);
	AssertInt(DI_Call, psInstruction->uiKind);
	AssertIntHex(0x2000, psInstruction->uiTarget);
	AssertString("jsr $2000", psInstruction->szText);
	AssertIntHex(0x20, psInstruction->auiBytes[0]);
	AssertIntHex(0x1006, pcClient->GetInstruction(4)->uiAddress);
	AssertString("bra $1000", pcClient->GetInstruction(4)->szText);
	AssertInt(DI_Jump, pcClient->GetInstruction(4)->uiKind);
	AssertNull(pcClient->GetInstruction(5));

	//From the middle of the jsr the instructions are wrong; landing on $1005 starts them there instead.
	AssertTrue(pcClient->Disassemble(0x1003, 3, 0x1005));
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumDisassemblies, 2));
	AssertIntHex(0x1005, pcClient->GetInstruction(0)->uiAddress);
	AssertString("iny", pcClient->GetInstruction(0)->szText);

	//Instructions that end before the address landed on start there too; ones that include it are kept.
	AssertTrue(pcClient->Disassemble(0x1000, 2, 0x2000));
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumDisassemblies, 3));
	AssertIntHex(0x2000, pcClient->GetInstruction(0)->uiAddress);
	AssertTrue(pcClient->Disassemble(0x1000, 4, 0x1002));
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumDisassemblies, 4));
	AssertIntHex(0x1000, pcClient->GetInstruction(0)->uiAddress);

	//Pause answers even when it is already stopped; a step's answer clears busy.
	uiRequest = pcClient->Pause();
	AssertTrue(pcClient->IsBusy());
	TestDebugWaitForStop(psLink, DS_Pause, 0x1005);
	AssertFalse(pcClient->IsBusy());
	AssertTrue(pcClient->Step(1));
	AssertTrue(pcClient->IsBusy());
	TestDebugWaitForStop(psLink, DS_Step, 0x1006);
	AssertFalse(pcClient->IsBusy());

	//Addresses and registers written as the welcome describes them.
	sz.Init();
	pcClient->AppendAddress(&sz, 0x016590);
	AssertString("$01:6590", sz.Text());
	sz.Kill();
	sz.Init();
	AppendDebugRegisterValue(&sz, pcClient->GetRegister(DW65C816R_P), 0x34);
	AssertString("$34 nvMXdIzc", sz.Text());
	sz.Kill();
	AssertTrue(pcClient->Step(8));
	TestDebugWaitForStop(psLink, DS_Step, 0x1005);

	//A breakpoint in a function being stepped over stops it.
	AssertTrue(pcClient->AddBreakpoint(0x2001, true));
	AssertTrue(pcClient->Step(2));
	TestDebugWaitForStop(psLink, DS_Step, 0x1000);
	AssertTrue(pcClient->StepRange(&sLine, 1, true));
	TestDebugWaitForStop(psLink, DS_Breakpoint, 0x2001);

	//Disabled breakpoints are kept but passed; Pause stops it anywhere.
	AssertTrue(pcClient->EnableBreakpoint(0x2001, false));
	AssertTrue(pcClient->EnableBreakpoint(0x1005, false));
	AssertTrue(pcClient->Continue());
	TestDebugWaitForRunning(psLink);
	psLink->cServer.Tick(TEST_DEBUG_BUDGET);
	AssertTrue(pcClient->Pause());
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumStops, pcClient->NumStops() + 1));
	AssertInt(DS_Pause, pcClient->GetStopReason());
	AssertSize(2, cTarget.GetBreakpoints()->NumBreakpoints());
	AssertSize(0, cTarget.GetBreakpoints()->NumEnabled());
	AssertTrue(pcClient->EnableAllBreakpoints(true));
	TestDebugSync(psLink);
	AssertSize(2, cTarget.GetBreakpoints()->NumEnabled());

	//Registers and memory written.
	AssertTrue(pcClient->WriteRegister(DW65C816R_X, 0x55));
	TestDebugSync(psLink);
	AssertLongLongIntHex(0x55, pcClient->GetRegisterValue(DW65C816R_X));
	AssertTrue(pcClient->WriteMemory(0x3000, auiText, sizeof(auiText)));
	AssertTrue(TestDebugRead(psLink, 0x2FFF, auiRead, 5));
	AssertMemory(auiText, &auiRead[1], sizeof(auiText));

	//Past the memory there is nothing; a missing breakpoint is an error.
	AssertFalse(TestDebugRead(psLink, TEST_DEBUG_W65C816_MEMORY - 2, auiRead, 16));
	AssertTrue(pcClient->ReadMemory(DEBUG_SPACE_ANY, TEST_DEBUG_W65C816_MEMORY - 2, auiRead, 2));
	AssertInt(0, pcClient->FetchMemory());
	uiRequest = pcClient->RemoveBreakpoint(0x9999);
	AssertTrue(uiRequest != 0);
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumErrors, 1));
	AssertInt(DM_RemoveBreakpoint, pcClient->GetErrorType());
	AssertInt(uiRequest, pcClient->GetErrorRequest());
	AssertString("No breakpoint there.", pcClient->GetError());

	//A breakpoint for a process, on a processor with none.
	uiRequest = pcClient->AddBreakpoint(0x1000, true, DEBUG_SPACE_ANY, 3);
	AssertTrue(uiRequest != 0);
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumErrors, 2));
	AssertInt(DM_AddBreakpoint, pcClient->GetErrorType());
	AssertString("No breakpoints for a process there.", pcClient->GetError());
	AssertFalse(pcClient->HasProcesses());
	AssertSize(0, pcClient->NumProcesses());

	//The breakpoints replaced by one at $1000.
	sBreakpoint.Init(0x1000, true);
	AssertTrue(pcClient->SetBreakpoints(&sBreakpoint, 1));
	AssertTrue(pcClient->Continue());
	TestDebugWaitForStop(psLink, DS_Breakpoint, 0x1000);
	AssertSize(1, cTarget.GetBreakpoints()->NumBreakpoints());

	//STP stops the processor; reset starts it again.
	AssertTrue(pcClient->WriteMemory(0x1000, auiStop, sizeof(auiStop)));
	AssertTrue(pcClient->SetBreakpoints(NULL, 0));
	AssertTrue(pcClient->Continue());
	TestDebugWaitForStop(psLink, DS_Stopped, 0x1001);
	AssertTrue(cTarget.IsStopped());
	AssertTrue(pcClient->Continue());
	TestDebugWaitForStop(psLink, DS_Stopped, 0x1001);
	AssertTrue(pcClient->Reset(false));
	TestDebugWaitForStop(psLink, DS_Reset, 0xEAEA);
	AssertFalse(cTarget.IsStopped());

	//Reset and run on: answered as running.
	uiRequest = pcClient->Reset(true);
	TestDebugWaitForRunning(psLink);
	AssertFalse(pcClient->IsBusy());
	AssertFalse(pcClient->IsStepping());
	AssertTrue(pcClient->Pause());
	TestDebugWait(psLink, &CDebugClient::NumStops, pcClient->NumStops() + 1);
	AssertInt(DS_Pause, pcClient->GetStopReason());

	//Detached: the breakpoints go and it runs on (round the loop, without the STP).
	AssertTrue(pcClient->Load(0x1000, auiMain, sizeof(auiMain)));
	AssertTrue(pcClient->SetProgramAddress(0x1000));
	AssertTrue(pcClient->AddBreakpoint(0x1000, true));
	AssertTrue(pcClient->Detach());
	AssertInt(DCS_Closed, pcClient->GetState());
	TestDebugWait(psLink, &CDebugClient::NumErrors, 1000);
	AssertTrue(psLink->cServer.IsClosed());
	AssertFalse(psLink->cServer.IsConnected());
	AssertInt(DSS_Running, psLink->cServer.GetState());
	AssertSize(0, cTarget.GetBreakpoints()->NumBreakpoints());

	TestDebugLinkKill(psLink, eTransport);
	cTarget.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same debugger on a 65C64 with 32 bit addresses: a loop calling a
// function, stepped over, into and out of.
//
//////////////////////////////////////////////////////////////////////////
static void TestDebugServer65C64(ETestDebugTransport eTransport)
{
	CFlat65C64DebugTarget	cTarget;
	CTest65C64Context*		pcProgram;
	STestDebugLink			sLink;
	STestDebugLink*			psLink;
	CDebugClient*			pcClient;
	SDebugRange				sLine;
	SDebugRange				sFunction;
	uint32					uiAddY;
	uint32					uiFunctionEnd;
	CChars					sz;
	SDebugBreakpoint		sWatch;

	pcProgram = (CTest65C64Context*)malloc(sizeof(CTest65C64Context));
	pcProgram->Init(0x1000);
	pcProgram->Op(Op65RE(C65_ADD, R65_X, 1));
	pcProgram->OpLong(Op65Jump(R65_S, OPERAND_MODE_IMMEDIATE, 4, false, true, false), 0x1100);
	uiAddY = pcProgram->Here();
	pcProgram->Op(Op65RE(C65_ADD, R65_Y, 1));
	pcProgram->OpLong(Op65Jump(R65_S, OPERAND_MODE_IMMEDIATE, 4, false, false, false), 0x1000);
	pcProgram->Org(0x1100);
	pcProgram->Op(Op65RE(C65_ADD, R65_X, 2));
	pcProgram->Op(Op65Return(R65_S, false, true, false));
	uiFunctionEnd = pcProgram->Here();

	cTarget.Init(TEST_65C64_LOW_SIZE);
	psLink = &sLink;
	AssertTrue(TestDebugLinkInit(psLink, eTransport, &cTarget));
	pcClient = &psLink->cClient;

	AssertTrue(pcClient->Hello());
	TestDebugWaitForStop(psLink, DS_Start, 0);
	AssertString("65C64", pcClient->GetProcessorName());
	AssertSize(32, pcClient->NumAddressBits());
	AssertInt(DAF_Flat, pcClient->GetAddressFormat());
	AssertTrue(pcClient->CanDecode());
	AssertString("C", pcClient->GetRegister(F64R_C)->szName);
	AssertString("ELFGNVZC", pcClient->GetRegister(F64R_P)->szFlags);
	sz.Init();
	pcClient->AppendAddress(&sz, 0x1000);
	AssertString("$00001000", sz.Text());
	sz.Kill();

	AssertTrue(pcClient->Load(0, pcProgram->mauiLow, TEST_65C64_LOW_SIZE));
	AssertTrue(pcClient->SetProgramAddress(0x1000));

	//MicroprocessorLib's decoding: the jsr is a call of its words' length, the function's ret a return.
	AssertTrue(pcClient->Disassemble(0x1000, 2));
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumDisassemblies, 1));
	AssertSize(2, pcClient->NumInstructions());
	AssertInt(2, pcClient->GetInstruction(0)->uiLength);
	AssertIntHex(0x1002, pcClient->GetInstruction(1)->uiAddress);
	AssertInt(DI_Call, pcClient->GetInstruction(1)->uiKind);
	AssertIntHex(uiAddY, (uint32)(0x1002 + pcClient->GetInstruction(1)->uiLength));
	AssertTrue(strncmp(pcClient->GetInstruction(1)->szText, ".word $", 7) == 0);
	AssertTrue(pcClient->Disassemble(0x1102, 1));
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumDisassemblies, 2));
	AssertInt(DI_Return, pcClient->GetInstruction(0)->uiKind);
	AssertTrue(pcClient->AddBreakpoint(uiAddY, true));
	AssertTrue(pcClient->Continue());
	TestDebugWaitForStop(psLink, DS_Breakpoint, uiAddY);
	AssertLongLongIntHex(3, pcClient->GetRegisterValue(F64R_X));
	AssertLongLongIntHex(0x1FFFF, pcClient->GetRegisterValue(F64R_S));

	//Over the line with the call.
	sLine.uiStart = 0x1000;
	sLine.uiEnd = uiAddY;
	AssertTrue(pcClient->Step(2));
	TestDebugWaitForStop(psLink, DS_Step, 0x1000);
	AssertTrue(pcClient->StepRange(&sLine, 1, true));
	TestDebugWaitForStop(psLink, DS_Step, uiAddY);
	AssertLongLongIntHex(6, pcClient->GetRegisterValue(F64R_X));

	//Into it, then out of the function.
	AssertTrue(pcClient->Step(2));
	TestDebugWaitForStop(psLink, DS_Step, 0x1000);
	AssertTrue(pcClient->StepRange(&sLine, 1, false));
	TestDebugWaitForStop(psLink, DS_Step, 0x1100);
	AssertTrue(pcClient->GetRegisterValue(F64R_S) < 0x1FFFF);
	sFunction.uiStart = 0x1100;
	sFunction.uiEnd = uiFunctionEnd;
	AssertTrue(pcClient->StepRange(&sFunction, 1, true));
	TestDebugWaitForStop(psLink, DS_Step, uiAddY);
	AssertLongLongIntHex(9, pcClient->GetRegisterValue(F64R_X));
	AssertLongLongIntHex(0x1FFFF, pcClient->GetRegisterValue(F64R_S));

	//Over the jsr, then into it and out.
	AssertTrue(pcClient->Step(3));
	TestDebugWaitForStop(psLink, DS_Step, 0x1002);
	AssertTrue(pcClient->StepOver());
	TestDebugWaitForStop(psLink, DS_Step, uiAddY);
	AssertLongLongIntHex(12, pcClient->GetRegisterValue(F64R_X));
	AssertTrue(pcClient->Step(4));
	TestDebugWaitForStop(psLink, DS_Step, 0x1100);
	AssertTrue(pcClient->StepOut());
	TestDebugWaitForStop(psLink, DS_Step, uiAddY);
	AssertLongLongIntHex(15, pcClient->GetRegisterValue(F64R_X));
	AssertLongLongIntHex(0x1FFFF, pcClient->GetRegisterValue(F64R_S));

	//A breakpoint at a 32 bit address past the memory is kept and never hit.
	AssertTrue(pcClient->AddBreakpoint(0xFFFF0000, true));
	AssertTrue(pcClient->Continue());
	TestDebugWaitForStop(psLink, DS_Breakpoint, uiAddY);
	AssertTrue(cTarget.GetBreakpoints()->Contains(0xFFFF0000));
	AssertSize(0, pcClient->NumErrors());

	//A data breakpoint on the stack: the jsr's push writes it, and it stops in the function.
	AssertTrue(pcClient->SetBreakpoints(NULL, 0));
	AssertTrue(pcClient->CanWatch());
	sWatch.Init(0x1FFFE, true, DEBUG_SPACE_ANY, DEBUG_PROCESS_ANY, DBK_Write, 1);
	AssertTrue(pcClient->ChangeBreakpoint(DM_AddBreakpoint, &sWatch));
	AssertTrue(pcClient->Continue());
	TestDebugWaitForStop(psLink, DS_DataBreakpoint, 0x1100);
	AssertIntHex(0x1FFFE, pcClient->GetStopDataAddress());
	AssertSize(0, pcClient->NumErrors());

	AssertTrue(pcClient->Quit());
	TestDebugWait(psLink, &CDebugClient::NumErrors, 1000);
	AssertTrue(psLink->cServer.IsQuitting());

	TestDebugLinkKill(psLink, eTransport);
	cTarget.Kill();
	free(pcProgram);
}


//////////////////////////////////////////////////////////////////////////
//
// A message before DM_Hello, and a version the server doesn't speak: the
// client's own hello in one is refused (CDebugClient::IsRefused).
//
//////////////////////////////////////////////////////////////////////////
static void TestDebugServerHello(void)
{
	CFlatW65C816DebugTarget	cTarget;
	STestDebugLink			sLink;
	STestDebugLink*			psLink;
	CDebugClient*			pcClient;
	SDebugHello				sHello;
	uint32					uiRequest;
	struct
	{
		SDebugHeader	sHeader;
		SDebugHello		sHello;
	}						sOldHello;

	cTarget.Init(TEST_DEBUG_W65C816_MEMORY);
	psLink = &sLink;
	AssertTrue(TestDebugLinkInit(psLink, TDT_SharedMemory, &cTarget));
	pcClient = &psLink->cClient;

	uiRequest = pcClient->Continue();
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumErrors, 1));
	AssertInt(DM_Continue, pcClient->GetErrorType());
	AssertInt(uiRequest, pcClient->GetErrorRequest());
	AssertFalse(pcClient->IsBusy());
	AssertInt(DSS_Stopped, psLink->cServer.GetState());

	sHello.uiVersion = DEBUG_PROTOCOL_VERSION + 1;
	sOldHello.sHeader.uiRequest = 99;
	sOldHello.sHeader.uiReserved = 0;
	sOldHello.sHello.uiVersion = 1;
	AssertTrue(psLink->pcClient->Send(DM_Hello, &sOldHello, sizeof(sOldHello)));
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumErrors, 2));
	AssertInt(DM_Hello, pcClient->GetErrorType());
	AssertInt(99, pcClient->GetErrorRequest());
	AssertTrue(psLink->pcClient->Send(DM_Hello, &sHello, sizeof(sHello)));
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumErrors, 3));
	AssertString("Message too short.", pcClient->GetError());
	AssertFalse(psLink->cServer.IsConnected());
	AssertFalse(pcClient->IsRefused());

	//The client's own hello refused: it knows, and stays unconnected, until a hello the server speaks.
	uiRequest = pcClient->HelloVersion(DEBUG_PROTOCOL_VERSION + 1);
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumErrors, 4));
	AssertInt(DM_Hello, pcClient->GetErrorType());
	AssertInt(uiRequest, pcClient->GetErrorRequest());
	AssertString("Protocol version not supported.", pcClient->GetError());
	AssertTrue(pcClient->IsRefused());
	AssertFalse(pcClient->IsBusy());
	AssertInt(DCS_Connecting, pcClient->GetState());
	AssertFalse(psLink->cServer.IsConnected());

	AssertTrue(pcClient->Hello());
	AssertFalse(pcClient->IsRefused());
	TestDebugWaitForStop(psLink, DS_Start, 0);
	AssertTrue(psLink->cServer.IsConnected());
	AssertFalse(pcClient->IsRefused());

	TestDebugLinkKill(psLink, TDT_SharedMemory);
	cTarget.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A server that starts running, with no debugger: it runs the target until
// one is attached, which is told it is running.  After it detaches another
// can attach.
//
//////////////////////////////////////////////////////////////////////////
static void TestDebugServerAttach(void)
{
	CFlatW65C816DebugTarget	cTarget;
	STestDebugLink			sLink;
	STestDebugLink*			psLink;
	CSharedMemoryChannel	cServerShared;
	CSharedMemoryChannel	cClientShared;
	uint64					uiX;
	int						i;
	static uint8			auiMain[] = { 0xE8, 0xE8, 0x20, 0x00, 0x20, 0xC8, 0x80, 0xF8 };
	static uint8			auiFunction[] = { 0xE8, 0x48, 0x68, 0x60 };

	cTarget.Init(TEST_DEBUG_W65C816_MEMORY);
	memcpy(&cTarget.GetMemory()[0x1000], auiMain, sizeof(auiMain));
	memcpy(&cTarget.GetMemory()[0x2000], auiFunction, sizeof(auiFunction));
	cTarget.SetProgramAddress(0x1000);
	psLink = &sLink;
	AssertTrue(TestDebugLinkInit(psLink, TDT_SharedMemory, &cTarget));

	//Running, with no channel.
	psLink->cServer.Kill();
	psLink->cServer.Init(NULL, &cTarget, false);
	for (i = 0; i < 10; i++)
	{
		psLink->cServer.Tick(TEST_DEBUG_BUDGET);
	}
	AssertInt(DSS_Running, psLink->cServer.GetState());
	uiX = cTarget.GetMPU()->NumCycles();
	AssertTrue(uiX > 1000);
	AssertFalse(psLink->cServer.IsConnected());

	//Attached while it runs, then paused somewhere in the loop.
	psLink->cServer.Attach(psLink->pcServer);
	AssertTrue(psLink->cClient.Hello());
	TestDebugWaitForRunning(psLink);
	AssertString("W65C816", psLink->cClient.GetProcessorName());
	AssertTrue(cTarget.GetMPU()->NumCycles() > uiX);
	AssertTrue(psLink->cClient.Pause());
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumStops, 1));
	AssertInt(DS_Pause, psLink->cClient.GetStopReason());

	//Detached, it runs on.
	AssertTrue(psLink->cClient.Detach());
	for (i = 0; (i < TEST_DEBUG_TIMEOUT) && !psLink->cServer.IsClosed(); i++)
	{
		psLink->cServer.Tick(TEST_DEBUG_BUDGET);
	}
	AssertTrue(psLink->cServer.IsClosed());
	AssertInt(DSS_Running, psLink->cServer.GetState());

	//Another debugger attaches on a new channel.
	psLink->cClient.Kill();
	cServerShared.Init();
	cClientShared.Init();
	AssertTrue(cServerShared.Create("TestDebugAttach"));
	AssertTrue(cClientShared.Connect("TestDebugAttach"));
	psLink->cServer.Attach(&cServerShared);
	psLink->cClient.Init(&cClientShared);
	AssertFalse(psLink->cServer.IsClosed());
	AssertTrue(psLink->cClient.Hello());
	TestDebugWaitForRunning(psLink);
	AssertTrue(psLink->cClient.Pause());
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumStops, 1));
	AssertInt(DS_Pause, psLink->cClient.GetStopReason());
	AssertTrue(psLink->cServer.IsConnected());

	psLink->cClient.Kill();
	psLink->cClient.Init(psLink->pcClient);
	TestDebugLinkKill(psLink, TDT_SharedMemory);
	cClientShared.Kill();
	cServerShared.Kill();
	cTarget.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator's own reset, with and without a debugger.  The reset vector
// is a loop at $1000; $2000 is an STP.
//
//////////////////////////////////////////////////////////////////////////
static void TestDebugServerResetTarget(void)
{
	CFlatW65C816DebugTarget	cTarget;
	STestDebugLink			sLink;
	STestDebugLink*			psLink;
	size					uiStops;
	uint8*					puiMemory;

	cTarget.Init(TEST_DEBUG_W65C816_MEMORY);
	puiMemory = cTarget.GetMemory();
	puiMemory[0x1000] = 0x80;
	puiMemory[0x1001] = 0xFE;
	puiMemory[0x2000] = 0xDB;
	puiMemory[0xFFFC] = 0x00;
	puiMemory[0xFFFD] = 0x10;
	psLink = &sLink;
	AssertTrue(TestDebugLinkInit(psLink, TDT_SharedMemory, &cTarget));

	//Held stopped for a debugger to come (--debug-wait): it stays held, at the reset.
	psLink->cServer.Kill();
	psLink->cServer.Init(NULL, &cTarget, true);
	cTarget.SetProgramAddress(0x2000);
	psLink->cServer.ResetTarget();
	AssertInt(DSS_Stopped, psLink->cServer.GetState());
	AssertIntHex(0x1000, cTarget.GetProgramAddress());

	//Stopped itself with no debugger here: nobody would continue it, so it runs.
	psLink->cServer.Kill();
	psLink->cServer.Init(NULL, &cTarget, false);
	cTarget.SetProgramAddress(0x2000);
	psLink->cServer.Tick(TEST_DEBUG_BUDGET);
	AssertInt(DSS_Stopped, psLink->cServer.GetState());
	AssertTrue(cTarget.IsStopped());
	psLink->cServer.ResetTarget();
	AssertInt(DSS_Running, psLink->cServer.GetState());
	AssertFalse(cTarget.IsStopped());
	AssertIntHex(0x1000, cTarget.GetProgramAddress());

	//Running with a debugger: it runs on, and the debugger isn't told it stopped.
	psLink->cServer.Attach(psLink->pcServer);
	AssertTrue(psLink->cClient.Hello());
	TestDebugWaitForRunning(psLink);
	uiStops = psLink->cClient.NumStops();
	psLink->cServer.ResetTarget();
	TestDebugSync(psLink);
	AssertInt(DSS_Running, psLink->cServer.GetState());
	AssertTrue(psLink->cClient.IsRunning());
	AssertSize(uiStops, psLink->cClient.NumStops());

	//Stopped by the debugger: it stays stopped, and the debugger is told it is at the reset.
	AssertTrue(psLink->cClient.Pause());
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumStops, uiStops + 1));
	AssertInt(DS_Pause, psLink->cClient.GetStopReason());
	cTarget.SetProgramAddress(0x2000);
	psLink->cServer.ResetTarget();
	TestDebugWaitForStop(psLink, DS_Reset, 0x1000);
	AssertInt(DSS_Stopped, psLink->cServer.GetState());
	AssertFalse(psLink->cClient.IsBusy());

	TestDebugLinkKill(psLink, TDT_SharedMemory);
	cTarget.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Runs on for a few Ticks, then pauses: the stop must be the pause's.
//
//////////////////////////////////////////////////////////////////////////
static void TestDebugRunThenPause(STestDebugLink* psLink)
{
	int		i;

	TestDebugWaitForRunning(psLink);
	for (i = 0; i < 10; i++)
	{
		psLink->cServer.Tick(TEST_DEBUG_BUDGET);
	}
	AssertTrue(psLink->cClient.Pause());
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumStops, psLink->cClient.NumStops() + 1));
	AssertInt(DS_Pause, psLink->cClient.GetStopReason());
}


//////////////////////////////////////////////////////////////////////////
//
// Data breakpoints (protocol 8) on a W65C816 in emulation mode:
//
//	$1000	INX
//	$1001	STX $3000
//	$1004	LDA $3001
//	$1007	BRA $1000
//
// A write breakpoint stops after the STX, a read-write one after the LDA,
// a step stops at one; a disabled one, one for another process and one
// cleared with the rest don't stop; a bad one is refused.
//
//////////////////////////////////////////////////////////////////////////
static void TestDebugServerDataBreakpoints(void)
{
	CFlatW65C816DebugTarget	cTarget;
	STestDebugLink			sLink;
	STestDebugLink*			psLink;
	CDebugClient*			pcClient;
	SDebugBreakpoint		sWrite;
	SDebugBreakpoint		sRead;
	SDebugBreakpoint		sOther;
	SDebugBreakpoint		sBad;
	uint8					auiData[DEBUG_MAX_WATCH_BYTES];
	static uint8			auiLoop[] = { 0xE8, 0x8E, 0x00, 0x30, 0xAD, 0x01, 0x30, 0x80, 0xF7 };

	cTarget.Init(TEST_DEBUG_W65C816_MEMORY);
	psLink = &sLink;
	AssertTrue(TestDebugLinkInit(psLink, TDT_SharedMemory, &cTarget));
	pcClient = &psLink->cClient;
	AssertTrue(pcClient->Hello());
	TestDebugWaitForStop(psLink, DS_Start, 0);
	AssertTrue(pcClient->CanWatch());
	AssertTrue(pcClient->Load(0x1000, auiLoop, sizeof(auiLoop)));
	AssertTrue(pcClient->SetProgramAddress(0x1000));

	//After the STX, each time round.
	sWrite.Init(0x3000, true, DEBUG_SPACE_ANY, DEBUG_PROCESS_ANY, DBK_Write, 1);
	AssertTrue(pcClient->ChangeBreakpoint(DM_AddBreakpoint, &sWrite));
	AssertTrue(pcClient->Continue());
	TestDebugWaitForStop(psLink, DS_DataBreakpoint, 0x1004);
	AssertIntHex(0x3000, pcClient->GetStopDataAddress());
	AssertTrue(pcClient->IsStopDataWrite());
	AssertIntHex(0x3000, pcClient->GetStopDataBreakpoint());
	AssertSize(1, pcClient->GetStopData(auiData, sizeof(auiData)));
	AssertInt(1, auiData[0]);
	AssertLongLongIntHex(1, pcClient->GetRegisterValue(DW65C816R_X));
	AssertTrue(pcClient->Continue());
	TestDebugWaitForStop(psLink, DS_DataBreakpoint, 0x1004);
	AssertLongLongIntHex(2, pcClient->GetRegisterValue(DW65C816R_X));

	//A read of two bytes' second, after the LDA; then a step stops at it.
	AssertTrue(pcClient->ChangeBreakpoint(DM_RemoveBreakpoint, &sWrite));
	sRead.Init(0x3000, true, DEBUG_SPACE_ANY, DEBUG_PROCESS_ANY, DBK_ReadWrite, 2);
	AssertTrue(pcClient->ChangeBreakpoint(DM_AddBreakpoint, &sRead));
	AssertTrue(pcClient->Continue());
	TestDebugWaitForStop(psLink, DS_DataBreakpoint, 0x1007);
	AssertIntHex(0x3001, pcClient->GetStopDataAddress());
	AssertFalse(pcClient->IsStopDataWrite());
	AssertTrue(pcClient->Step(5));
	TestDebugWaitForStop(psLink, DS_DataBreakpoint, 0x1004);
	AssertIntHex(0x3000, pcClient->GetStopDataAddress());
	AssertTrue(pcClient->IsStopDataWrite());

	//Disabled, and for a process the target never runs: watched, but no stop.
	sRead.uiEnabled = false;
	AssertTrue(pcClient->ChangeBreakpoint(DM_EnableBreakpoint, &sRead));
	sOther.Init(0x3000, true, DEBUG_SPACE_ANY, 5, DBK_Write, 1);
	AssertTrue(pcClient->ChangeBreakpoint(DM_AddBreakpoint, &sOther));
	AssertTrue(pcClient->Continue());
	TestDebugRunThenPause(psLink);
	AssertTrue(cTarget.GetSpaceWatches(0)->AnyWrites());
	AssertFalse(cTarget.GetSpaceWatches(0)->AnyReads());

	//Refused: no bytes, too many, and one that isn't there.
	sBad.Init(0x3000, true, DEBUG_SPACE_ANY, DEBUG_PROCESS_ANY, DBK_Write, 0);
	AssertTrue(pcClient->ChangeBreakpoint(DM_AddBreakpoint, &sBad));
	sBad.uiBytes = 9;
	AssertTrue(pcClient->ChangeBreakpoint(DM_AddBreakpoint, &sBad));
	sBad.uiBytes = 4;
	AssertTrue(pcClient->ChangeBreakpoint(DM_RemoveBreakpoint, &sBad));
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumErrors, 3));
	AssertString("No breakpoint there.", pcClient->GetError());

	//Replacing the breakpoints clears the data ones too.
	AssertTrue(pcClient->SetBreakpoints(NULL, 0));
	TestDebugSync(psLink);
	AssertFalse(cTarget.GetSpaceWatches(0)->Any());

	TestDebugLinkKill(psLink, TDT_SharedMemory);
	cTarget.Kill();
}


//A W65C816 with another bus master (a device's DMA) that sees its memory at muiOffset higher: a watch space of its own
//(space 1, only aliases of space 0's) that the test's DMA write (muiDma, made at the start of each Run or Step)
//reaches.  The test moves the offset (Move), as a computer's memory map changes.
class CTestDebugAliasTarget : public CFlatW65C816DebugTarget
{
public:
	CDataWatches	mcShadow;
	SDataWatchHit	msShadowHit;
	uint32			muiOffset;
	uint32			muiDma;		//0 for none.
	bool			mbMoved;

	void Init(uint32 uiMemorySize)
	{
		CFlatW65C816DebugTarget::Init(uiMemorySize);
		mcShadow.Init();
		msShadowHit.Clear();
		muiOffset = 0x10000;
		muiDma = 0;
		mbMoved = false;
	}

	void Kill(void)
	{
		mcShadow.Kill();
		CFlatW65C816DebugTarget::Kill();
	}

	void Move(uint32 uiOffset)
	{
		muiOffset = uiOffset;
		mbMoved = true;
	}

	CDataWatches* GetSpaceWatches(size uiSpace) override
	{
		return (uiSpace == 1) ? &mcShadow : CFlatW65C816DebugTarget::GetSpaceWatches(uiSpace);
	}

	size NumWatchSpaces(void) const override
	{
		return 2;
	}

	bool GetWatchAlias(size uiSpace, uint32 uiProcess, uint32 uiAddress, size* puiAliasSpace, uint32* puiAlias) override
	{
		if (uiSpace != 0)
		{
			return false;
		}
		*puiAliasSpace = 1;
		*puiAlias = uiAddress + muiOffset;
		return true;
	}

	const SDataWatchHit* GetOtherWatchHit(size* puiSpace) const override
	{
		*puiSpace = 1;
		return &msShadowHit;
	}

	bool TakeWatchAliasesChanged(void) override
	{
		bool	bMoved;

		bMoved = mbMoved;
		mbMoved = false;
		return bMoved;
	}

	bool Dma(void)
	{
		msShadowHit.Clear();
		if (muiDma != 0)
		{
			mcShadow.Access(muiDma, 1, true, &msShadowHit);
		}
		return msShadowHit.bHit;
	}

	void Run(uint64 uiBudget) override
	{
		if (!Dma())
		{
			CFlatW65C816DebugTarget::Run(uiBudget);
		}
	}

	bool Step(void) override
	{
		return !Dma() && CFlatW65C816DebugTarget::Step();
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A data breakpoint seen by another bus master (CDebugTarget::
// GetOtherWatchHit): on $2000, which the loop of TestDebugServer-
// DataBreakpoints never touches, a DMA write to its alias stops the run,
// named as the breakpoint's byte.  Once the alias moves, a write to where
// it was doesn't stop (and the watches are filled again: TakeWatch-
// AliasesChanged), and one to where it is now does, a step too.
//
//////////////////////////////////////////////////////////////////////////
static void TestDebugServerAliasSpace(void)
{
	CTestDebugAliasTarget	cTarget;
	STestDebugLink			sLink;
	STestDebugLink*			psLink;
	CDebugClient*			pcClient;
	SDebugBreakpoint		sWatch;
	static uint8			auiLoop[] = { 0xE8, 0x8E, 0x00, 0x30, 0xAD, 0x01, 0x30, 0x80, 0xF7 };

	cTarget.Init(TEST_DEBUG_W65C816_MEMORY);
	psLink = &sLink;
	AssertTrue(TestDebugLinkInit(psLink, TDT_SharedMemory, &cTarget));
	pcClient = &psLink->cClient;
	AssertTrue(pcClient->Hello());
	TestDebugWaitForStop(psLink, DS_Start, 0);
	AssertTrue(pcClient->Load(0x1000, auiLoop, sizeof(auiLoop)));
	AssertTrue(pcClient->SetProgramAddress(0x1000));

	sWatch.Init(0x2000, true, DEBUG_SPACE_ANY, DEBUG_PROCESS_ANY, DBK_Write, 2);
	AssertTrue(pcClient->ChangeBreakpoint(DM_AddBreakpoint, &sWatch));
	TestDebugSync(psLink);
	AssertTrue(cTarget.mcShadow.GetWrites()->IsEnabled(0x12001));

	//The DMA writes the breakpoint's second byte where it sees it.
	cTarget.muiDma = 0x12001;
	AssertTrue(pcClient->Continue());
	TestDebugWaitForStop(psLink, DS_DataBreakpoint, 0x1000);
	AssertIntHex(0x2001, pcClient->GetStopDataAddress());
	AssertIntHex(0x2000, pcClient->GetStopDataBreakpoint());
	AssertTrue(pcClient->IsStopDataWrite());

	//Moved: where it was isn't the breakpoint's any more, and the watches follow.
	cTarget.Move(0x20000);
	AssertTrue(pcClient->Continue());
	TestDebugRunThenPause(psLink);
	AssertFalse(cTarget.mcShadow.GetWrites()->IsEnabled(0x12001));
	AssertTrue(cTarget.mcShadow.GetWrites()->IsEnabled(0x22001));
	cTarget.muiDma = 0x22000;
	AssertTrue(pcClient->Step(1));
	TestDebugWaitForStop(psLink, DS_DataBreakpoint, pcClient->GetStopAddress());
	AssertIntHex(0x2000, pcClient->GetStopDataAddress());
	AssertTrue(pcClient->Continue());
	TestDebugWaitForStop(psLink, DS_DataBreakpoint, pcClient->GetStopAddress());
	cTarget.muiDma = 0;

	TestDebugLinkKill(psLink, TDT_SharedMemory);
	cTarget.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Stepping over a line of a function that calls itself (DebuggerFixes-
// Plan.txt G2): the line's code run again by the call it makes is the
// call's, so the step stops after the line in the call it started in
// (the stack as it was), not in the deepest.
//
//////////////////////////////////////////////////////////////////////////
static void TestDebugServerStepOverRecursion(void)
{
	CFlatW65C816DebugTarget		cTarget;
	CTestDebugW65C816Decoder	cDecoder;
	STestDebugLink				sLink;
	STestDebugLink*				psLink;
	CDebugClient*				pcClient;
	SDebugRange					sLine;
	uint64						uiS;
	static uint8				auiCountDown[] = { 0xCA, 0xF0, 0x03, 0x20, 0x00, 0x30, 0x60 };	//dex / beq +3 / jsr $3000 / rts

	cTarget.Init(TEST_DEBUG_W65C816_MEMORY);
	cTarget.SetDecoder(&cDecoder);
	psLink = &sLink;
	AssertTrue(TestDebugLinkInit(psLink, TDT_SharedMemory, &cTarget));
	pcClient = &psLink->cClient;
	AssertTrue(pcClient->Hello());
	TestDebugWaitForStop(psLink, DS_Start, 0);
	AssertTrue(pcClient->Load(0x3000, auiCountDown, sizeof(auiCountDown)));
	AssertTrue(pcClient->SetProgramAddress(0x3000));
	AssertTrue(pcClient->WriteRegister(DW65C816R_X, 3));
	TestDebugSync(psLink);
	uiS = pcClient->GetRegisterValue(DW65C816R_S);

	//The line is all but the rts: over it, the calls it makes (three deep) run to their ends.
	sLine.uiStart = 0x3000;
	sLine.uiEnd = 0x3006;
	AssertTrue(pcClient->StepRange(&sLine, 1, true));
	TestDebugWaitForStop(psLink, DS_Step, 0x3006);
	AssertLongLongIntHex(0, pcClient->GetRegisterValue(DW65C816R_X));
	AssertLongLongIntHex(uiS, pcClient->GetRegisterValue(DW65C816R_S));
	TestDebugLinkKill(psLink, TDT_SharedMemory);
	cTarget.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The node under uiParent for calls of uiFunction, or -1.
//
//////////////////////////////////////////////////////////////////////////
static int TestDebugProfileNode(CAsmProfileCounts* pcCounts, int iParent, uint32 uiFunction)
{
	size	ui;

	for (ui = 1; ui < pcCounts->masNodes.NumElements(); ui++)
	{
		if ((pcCounts->masNodes.Get(ui)->iParent == iParent) && (pcCounts->masNodes.Get(ui)->uiFunction == uiFunction))
		{
			return (int)ui;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The calls of uiFunction from line uiLine, or 0.
//
//////////////////////////////////////////////////////////////////////////
static uint64 TestDebugProfileCaller(CAsmProfileCounts* pcCounts, uint32 uiFunction, uint32 uiLine)
{
	size	ui;

	for (ui = 0; ui < pcCounts->masCallers.NumElements(); ui++)
	{
		if ((pcCounts->masCallers.Get(ui)->uiFunction == uiFunction) && (pcCounts->masCallers.Get(ui)->uiLine == uiLine))
		{
			return pcCounts->masCallers.Get(ui)->ulliCalls;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A profiled session on a W65C816: the program's functions and lines go
// to the emulator in parts (more lines than one message carries), it is
// counted as it runs to its stp, and the counts come back in parts when
// asked for.  Breakpoints are refused while it counts.
//
//	$3000	JSR $3100		main, line 0
//	$3003	JSR $3100		line 1
//	$3006	JSR $3200		line 2
//	$3009	STP				line 3
//
//	$3100	INX				leaf, line 5
//	$3101	RTS
//
//	$3200	JSR $3100		mid, line 7
//	$3203	RTS				line 8
//
//////////////////////////////////////////////////////////////////////////
static void TestDebugServerProfile(void)
{
	CFlatW65C816DebugTarget		cTarget;
	CTestDebugW65C816Decoder	cDecoder;
	STestDebugLink				sLink;
	STestDebugLink*				psLink;
	CDebugClient*				pcClient;
	CAsmProfileProgram			cProgram;
	CAsmProfileCounts			cCounts;
	SAsmProfileRange*			psFunction;
	SAsmProfileLineStart*		psLine;
	SAsmProfileNode*			psNode;
	size						ui;
	size						uiChild;
	uint64						ulliChildren;
	int							iMain;
	int							iMid;
	static uint8				auiMain[] = { 0x20, 0x00, 0x31, 0x20, 0x00, 0x31, 0x20, 0x00, 0x32, 0xDB };
	static uint8				auiLeaf[] = { 0xE8, 0x60 };
	static uint8				auiMid[] = { 0x20, 0x00, 0x31, 0x60 };
	static uint32				auiFunctions[] = { 0x3000, 0x300A, 0x3100, 0x3102, 0x3200, 0x3204 };
	static uint32				auiLines[] = { 0x3000, 1, 0x3003, 1, 0x3006, 1, 0x3009, 1, 0x300A, 0, 0x3100, 1, 0x3102, 0, 0x3200, 1, 0x3203, 1, 0x3204, 0 };

	cProgram.Init();
	for (ui = 0; ui < 3; ui++)
	{
		psFunction = cProgram.masFunctions.Add();
		psFunction->uiStart = auiFunctions[ui * 2];
		psFunction->uiEnd = auiFunctions[ui * 2 + 1];
	}
	for (ui = 0; ui < 10; ui++)
	{
		psLine = cProgram.masLines.Add();
		psLine->uiAddress = auiLines[ui * 2];
		psLine->uiCounted = auiLines[ui * 2 + 1];
	}
	for (ui = 0; ui < 5000; ui++)
	{
		psLine = cProgram.masLines.Add();
		psLine->uiAddress = 0x8000 + (uint32)ui;
		psLine->uiCounted = 0;
	}

	cTarget.Init(TEST_DEBUG_W65C816_MEMORY);
	cTarget.SetDecoder(&cDecoder);
	psLink = &sLink;
	AssertTrue(TestDebugLinkInit(psLink, TDT_SharedMemory, &cTarget));
	pcClient = &psLink->cClient;
	AssertTrue(pcClient->Hello());
	TestDebugWaitForStop(psLink, DS_Start, 0);
	AssertTrue(pcClient->CanProfile());
	AssertTrue(pcClient->Load(0x3000, auiMain, sizeof(auiMain)));
	AssertTrue(pcClient->Load(0x3100, auiLeaf, sizeof(auiLeaf)));
	AssertTrue(pcClient->Load(0x3200, auiMid, sizeof(auiMid)));
	AssertTrue(pcClient->SetProgramAddress(0x3000));

	//Nothing is counted yet.
	AssertTrue(pcClient->EndProfile());
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumErrors, 1));
	AssertInt(DM_EndProfile, pcClient->GetErrorType());

	AssertTrue(pcClient->Profile(&cProgram));
	TestDebugSync(psLink);
	AssertTrue(pcClient->AddBreakpoint(0x3100, true));
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumErrors, 2));
	AssertInt(DM_AddBreakpoint, pcClient->GetErrorType());
	AssertTrue(pcClient->Continue());
	TestDebugWaitForStop(psLink, DS_Stopped, 0x300A);
	AssertInt(0, (int)pcClient->NumProfileCounts());
	AssertTrue(pcClient->EndProfile());
	AssertTrue(TestDebugWait(psLink, &CDebugClient::NumProfileCounts, 1));

	cCounts.Init();
	AssertTrue(pcClient->GetProfileCounts(&cCounts));
	AssertTrue(cCounts.Fits(&cProgram));
	AssertLong(1, cCounts.masFunctions.Get(0)->ulliCalls);
	AssertLong(3, cCounts.masFunctions.Get(1)->ulliCalls);
	AssertLong(1, cCounts.masFunctions.Get(2)->ulliCalls);
	AssertInt(0, cCounts.masFunctions.Get(1)->uiRecursive);
	AssertLong(cCounts.mulliCycles, cCounts.masFunctions.Get(0)->ulliTotalCycles);
	AssertLong(cCounts.masLines.Get(5)->ulliCycles, cCounts.masFunctions.Get(1)->ulliTotalCycles);
	AssertLong(cCounts.masLines.Get(7)->ulliCycles + cCounts.masLines.Get(8)->ulliCycles + cCounts.masLines.Get(5)->ulliCycles / 3, cCounts.masFunctions.Get(2)->ulliTotalCycles);
	AssertLong(3, cCounts.masLines.Get(5)->ulliEntries);
	AssertLong(6, cCounts.masLines.Get(5)->ulliInstructions);
	AssertLong(1, cCounts.masLines.Get(0)->ulliInstructions);
	AssertLong(1, cCounts.masLines.Get(3)->ulliInstructions);
	AssertLong(0, cCounts.masLines.Get(4)->ulliInstructions);

	//Call sites: main's first two lines and mid's call leaf, main's third calls mid; main's start was no line's.
	AssertInt(4, (int)cCounts.masCallers.NumElements());
	AssertLong(1, TestDebugProfileCaller(&cCounts, 1, 0));
	AssertLong(1, TestDebugProfileCaller(&cCounts, 1, 1));
	AssertLong(1, TestDebugProfileCaller(&cCounts, 1, 7));
	AssertLong(1, TestDebugProfileCaller(&cCounts, 2, 2));

	//The tree: main, leaf (twice) and mid under it, leaf under mid.
	AssertInt(5, (int)cCounts.masNodes.NumElements());
	iMain = TestDebugProfileNode(&cCounts, 0, 0);
	iMid = TestDebugProfileNode(&cCounts, iMain, 2);
	AssertTrue((iMain > 0) && (iMid > 0));
	AssertLong(1, cCounts.masNodes.Get(iMain)->ulliCalls);
	AssertLong(2, cCounts.masNodes.Get(TestDebugProfileNode(&cCounts, iMain, 1))->ulliCalls);
	AssertLong(1, cCounts.masNodes.Get(iMid)->ulliCalls);
	AssertLong(1, cCounts.masNodes.Get(TestDebugProfileNode(&cCounts, iMid, 1))->ulliCalls);
	AssertLong(0, cCounts.masNodes.Get(0)->ulliOwnCycles);
	for (ui = 1; ui < cCounts.masNodes.NumElements(); ui++)
	{
		psNode = cCounts.masNodes.Get(ui);
		ulliChildren = 0;
		for (uiChild = 1; uiChild < cCounts.masNodes.NumElements(); uiChild++)
		{
			if (cCounts.masNodes.Get(uiChild)->iParent == (int)ui)
			{
				ulliChildren += cCounts.masNodes.Get(uiChild)->ulliCycles;
			}
		}
		AssertLong(psNode->ulliOwnCycles + ulliChildren, psNode->ulliCycles);
	}
	cCounts.Kill();

	//Counting is over: breakpoints are taken again.
	AssertTrue(pcClient->AddBreakpoint(0x3100, true));
	TestDebugSync(psLink);
	AssertInt(2, (int)pcClient->NumErrors());

	TestDebugLinkKill(psLink, TDT_SharedMemory);
	cTarget.Kill();
	cProgram.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDebugServer(void)
{
	BeginTests();

	TestDebugServerHello();
	TestDebugServerW65C816(TDT_SharedMemory);
	TestDebugServerW65C816(TDT_Network);
	TestDebugServer65C64(TDT_SharedMemory);
	TestDebugServer65C64(TDT_Network);
	TestDebugServerAttach();
	TestDebugServerResetTarget();
	TestDebugServerDataBreakpoints();
	TestDebugServerAliasSpace();
	TestDebugServerStepOverRecursion();
	TestDebugServerProfile();

	TestStatistics();
}
