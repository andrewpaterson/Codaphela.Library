#ifndef __TEST_CIRCUIT_BOARD_H__
#define __TEST_CIRCUIT_BOARD_H__
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "MicroprocessorLib/CircuitSimulation.h"
#include "MicroprocessorLib/PowerSource.h"
#include "MicroprocessorLib/FamilyVoltageConfigurationStore.h"
#include "MicroprocessorLib/AndGate.h"
#include "MicroprocessorLib/OrGate.h"
#include "MicroprocessorLib/XorGate.h"
#include "MicroprocessorLib/Buffer.h"
#include "MicroprocessorLib/Constant.h"
#include "MicroprocessorLib/Probe.h"


enum EGate
{
	G_And,
	G_Nand,
	G_Or,
	G_Nor,
	G_Xor,
	G_Xnor,
};


//////////////////////////////////////////////////////////////////////////
//
// A circuit simulation powered at 3.3V with LVC parts from Logicim's
// propagation times, and helpers to wire it.
//
//////////////////////////////////////////////////////////////////////////
class CTestBoard
{
public:
	Ptr<CCircuitSimulation>				mpSimulation;
	CFamilyVoltageConfigurationStore	mcStore;
	CVoltageConfigurationSource*		mpcFamily;
	CSubcircuitSimulation*				mpcTop;
	CTimeline*							mpcTimeline;
	CTrace*								mpcVCC;
	CTrace*								mpcGND;
	CPowerSource*						mpcPower;  //VCC.

	void Init(void)
	{
		CPowerSource*	pcPower;

		CEvent::ResetNextID();
		CTrace::ResetNextID();
		mcStore.Init();
		mcStore.Load("Input/PropagationTimes.csv");
		mpcFamily = mcStore.Get("LVC");

		mpSimulation = OPMalloc<CCircuitSimulation>("Board");
		ORoot()->Add(mpSimulation);
		mpcTop = mpSimulation->GetSubcircuitTopSimulation();
		mpcTimeline = mpSimulation->GetTimeline();
		mpcVCC = NewTrace();
		mpcGND = NewTrace();
		mpcPower = &OPMalloc<CPowerSource>(mpcTop, "VCC", 3.3f);
		mpcPower->GetPowerOutPort()->Connect(mpcVCC);
		pcPower = &OPMalloc<CPowerSource>(mpcTop, "GND", 0.0f);
		pcPower->GetPowerOutPort()->Connect(mpcGND);
	}

	void Kill(void)
	{
		ORoot()->Remove(mpSimulation);
		mpSimulation = NULL;
		mcStore.Kill();
	}

	CTrace* NewTrace(void)
	{
		return mpSimulation->GetCircuit()->AddTrace();
	}

	void Power(CIntegratedCircuit* pcIntegratedCircuit)
	{
		pcIntegratedCircuit->GetPins()->GetVoltageCommon()->Connect(mpcVCC);
		pcIntegratedCircuit->GetPins()->GetVoltageGround()->Connect(mpcGND);
	}

	//A constant on a new trace, driven when the simulation starts.
	CConstant* Input(const char* szName, int64 iValue, size uiBits, CTrace** apcTraces)
	{
		CConstantPins*	pcPins;
		CConstant*		pcConstant;
		size			i;

		pcConstant = &OPMalloc<CConstant>(mpcTop, szName, OPMalloc<CConstantPins>(mpcFamily, uiBits), iValue);
		pcPins = pcConstant->GetConstantPins();
		Power(pcConstant);
		for (i = 0; i < uiBits; i++)
		{
			apcTraces[i] = NewTrace();
			pcPins->GetOutput(i)->Connect(apcTraces[i]);
		}
		return pcConstant;
	}

	CTrace* Input(const char* szName, bool bValue)
	{
		CTrace*	pcTrace;

		Input(szName, bValue ? 1 : 0, 1, &pcTrace);
		return pcTrace;
	}

	//A gate whose inputs are connected to the traces, with its output on a new trace.
	CTrace* Gate(EGate eGate, CTrace* pcA, CTrace* pcB, CTrace* pcC = NULL)
	{
		CIntegratedCircuit*	pcGate;
		CArrayLogicPortPtr*	papcInputs;
		CLogicPort*			pcOutput;
		CTrace*				apcInputs[3];
		size				uiInputs;
		size				i;
		CTrace*				pcOut;

		apcInputs[0] = pcA;
		apcInputs[1] = pcB;
		apcInputs[2] = pcC;
		uiInputs = (pcC == NULL) ? 2 : 3;

		if ((eGate == G_And) || (eGate == G_Nand))
		{
			CAndGate*	pcAnd;

			if (eGate == G_And)
			{
				pcAnd = &OPMalloc<CAndGate>(mpcTop, "", OPMalloc<CAndGatePins>(uiInputs, mpcFamily));
			}
			else
			{
				pcAnd = &OPMalloc<CNandGate>(mpcTop, "", OPMalloc<CAndGatePins>(uiInputs, mpcFamily));
			}
			pcGate = pcAnd;
			papcInputs = pcAnd->GetAndGatePins()->GetInputs();
			pcOutput = pcAnd->GetAndGatePins()->GetOutput();
		}
		else if ((eGate == G_Or) || (eGate == G_Nor))
		{
			COrGate*	pcOr;

			if (eGate == G_Or)
			{
				pcOr = &OPMalloc<COrGate>(mpcTop, "", OPMalloc<COrGatePins>(uiInputs, mpcFamily));
			}
			else
			{
				pcOr = &OPMalloc<CNorGate>(mpcTop, "", OPMalloc<COrGatePins>(uiInputs, mpcFamily));
			}
			pcGate = pcOr;
			papcInputs = pcOr->GetOrGatePins()->GetInputs();
			pcOutput = pcOr->GetOrGatePins()->GetOutput();
		}
		else
		{
			CXorGate*	pcXor;

			if (eGate == G_Xor)
			{
				pcXor = &OPMalloc<CXorGate>(mpcTop, "", OPMalloc<CXorGatePins>(uiInputs, mpcFamily));
			}
			else
			{
				pcXor = &OPMalloc<CXnorGate>(mpcTop, "", OPMalloc<CXorGatePins>(uiInputs, mpcFamily));
			}
			pcGate = pcXor;
			papcInputs = pcXor->GetXorGatePins()->GetInputs();
			pcOutput = pcXor->GetXorGatePins()->GetOutput();
		}

		Power(pcGate);
		for (i = 0; i < uiInputs; i++)
		{
			papcInputs->GetPtr(i)->Connect(apcInputs[i]);
		}
		pcOut = NewTrace();
		pcOutput->Connect(pcOut);
		return pcOut;
	}

	//A gate whose output drives an existing trace, for feedback.
	void GateTo(EGate eGate, CTrace* pcA, CTrace* pcB, CTrace* pcOut)
	{
		CTrace*		pcNew;
		CPort*		pcOutput;

		pcNew = Gate(eGate, pcA, pcB);
		pcOutput = pcNew->GetConnectedPort(0);
		pcOutput->Disconnect(mpcTimeline);
		pcOutput->Connect(pcOut);
	}

	CTrace* Buffer(CTrace* pcIn, bool bInvert)
	{
		CBuffer*		pcBuffer;
		CTrace*			pcOut;

		if (bInvert)
		{
			pcBuffer = &OPMalloc<CInverter>(mpcTop, "", OPMalloc<CBufferPins>(1, mpcFamily));
		}
		else
		{
			pcBuffer = &OPMalloc<CBuffer>(mpcTop, "", OPMalloc<CBufferPins>(1, mpcFamily));
		}
		Power(pcBuffer);
		pcBuffer->GetBufferPins()->GetInput(0)->Connect(pcIn);
		pcOut = NewTrace();
		pcBuffer->GetBufferPins()->GetOutput(0)->Connect(pcOut);
		return pcOut;
	}

	CTrace* Not(CTrace* pcIn)
	{
		return Buffer(pcIn, true);
	}

	CProbe* Probe(CTrace** apcTraces, size uiBits)
	{
		CProbePins*	pcPins;
		CProbe*		pcProbe;
		size		i;

		pcProbe = &OPMalloc<CProbe>(mpcTop, "", OPMalloc<CProbePins>(mpcFamily, uiBits));
		pcPins = pcProbe->GetProbePins();
		Power(pcProbe);
		for (i = 0; i < uiBits; i++)
		{
			pcPins->GetInput(i)->Connect(apcTraces[i]);
		}
		return pcProbe;
	}

	CProbe* Probe(CTrace* pcTrace)
	{
		return Probe(&pcTrace, 1);
	}

	void Start(void)
	{
		mpSimulation->SimulationStarted();
	}

	void Run(void)
	{
		mpcTimeline->Run();
	}

	uint64 Read(CProbe* pcProbe)
	{
		return pcProbe->ReadValue(mpcTimeline);
	}

	ETraceValue Value(CTrace* pcTrace)
	{
		return mpcFamily->GetValue(pcTrace->GetVoltage(mpcTimeline->GetTime()), 3.3f);
	}

	void Write(CConstant* pcConstant, bool bValue)
	{
		pcConstant->GetConstantPins()->GetOutput(0)->Write(mpcTimeline, bValue);
	}
};


#endif // __TEST_CIRCUIT_BOARD_H__

