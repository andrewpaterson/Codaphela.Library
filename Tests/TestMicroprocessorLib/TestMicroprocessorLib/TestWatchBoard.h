#ifndef __TEST_WATCH_BOARD_H__
#define __TEST_WATCH_BOARD_H__
#include "MicroprocessorLib/GroupPins.h"
#include "MicroprocessorLib/LongTime.h"
#include "MicroprocessorLib/Register.h"
#include "MicroprocessorLib/SignalWatch.h"
#include "TestCircuitBoard.h"


//////////////////////////////////////////////////////////////////////////
//
// A board, watched, whose chips' inputs are let go of and driven at will.
//
//////////////////////////////////////////////////////////////////////////
struct SWatchTest
{
	CTestBoard		cBoard;
	CSignalWatch	cWatch;

	void Init(void)
	{
		cBoard.Init();
		cWatch.Init();
	}

	void Kill(void)
	{
		cWatch.Kill();
		cBoard.Kill();
	}

	//An output on the trace, driving bValue.
	CLogicPort* Output(CTrace* pcTrace, bool bValue)
	{
		CConstant*	pcConstant;

		pcConstant = &OTMalloc<CConstant>(cBoard.mpcTop, "", OTMalloc<CConstantPins>(cBoard.mpcFamily, (size)1), bValue ? 1 : 0);
		cBoard.Power(pcConstant);
		pcConstant->GetConstantPins()->GetOutput(0)->Connect(pcTrace);
		return pcConstant->GetConstantPins()->GetOutput(0);
	}

	CRegister* Register(bool bTransparent, CTrace* pcData, CTrace* pcClock, CTrace* pcEnable, const char* szPart = "")
	{
		SGroupPinRole	asRoles[4];
		size			uiRoles;
		CRegister*		pcRegister;

		uiRoles = CRegister::GetRoles(asRoles, 1, bTransparent, false);
		pcRegister = &OTMalloc<CRegister>(cBoard.mpcTop, "U1", OTMalloc<CGroupPins>((size)1, asRoles, uiRoles, cBoard.mpcFamily), bTransparent, false);
		cBoard.Power(pcRegister);
		pcRegister->SetPartNumber(szPart);
		pcRegister->GetGroupPins()->GetPin(RR_Data, 0)->Connect(pcData);
		pcRegister->GetGroupPins()->GetPin(RR_Clock, 0)->Connect(pcClock);
		pcRegister->GetGroupPins()->GetPin(RR_OutputEnable, 0)->Connect(pcEnable);
		return pcRegister;
	}

	void Start(void)
	{
		cBoard.Start();
		cBoard.Run();
		cWatch.Start(cBoard.mpSimulation->GetCircuit(), cBoard.mpcTimeline);
	}

	void Run(float64 fNanoseconds)
	{
		cBoard.mpcTimeline->RunToTime(NanosecondsToTime(fNanoseconds));
	}

	void Write(CLogicPort* pcPort, bool bValue) { pcPort->WriteBool(cBoard.mpcTimeline, bValue); }
	void LetGo(CLogicPort* pcPort) { pcPort->WriteImpedance(cBoard.mpcTimeline); }
	float64 Longest(size uiFight) { return TimeToNanoseconds(cWatch.GetFight(uiFight)->iLongest); }
};


#endif // __TEST_WATCH_BOARD_H__

