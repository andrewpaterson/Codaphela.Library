#ifndef __TEST_GROUP_BUS_H__
#define __TEST_GROUP_BUS_H__
#include "MicroprocessorLib/GroupPins.h"
#include "TestCircuitBoard.h"


#define GROUP_TEST_MAX_BITS		16


//////////////////////////////////////////////////////////////////////////
//
// A one bit input for each bit of the value, so each can be written on
// its own, with their traces.
//
//////////////////////////////////////////////////////////////////////////
struct SGroupTestBus
{
	CConstant*	apcBits[GROUP_TEST_MAX_BITS];
	CTrace*		apcTraces[GROUP_TEST_MAX_BITS];
	size		uiBits;

	void Init(CTestBoard* pcBoard, const char* szName, uint32 uiValue, size uiCount)
	{
		size	i;

		uiBits = uiCount;
		for (i = 0; i < uiBits; i++)
		{
			apcBits[i] = pcBoard->Input(szName, (uiValue >> i) & 1, 1, &apcTraces[i]);
		}
	}

	void Write(CTestBoard* pcBoard, uint32 uiValue)
	{
		size	i;

		for (i = 0; i < uiBits; i++)
		{
			pcBoard->Write(apcBits[i], ((uiValue >> i) & 1) != 0);
		}
	}

	void Connect(CGroupPins* pcPins, size uiRole, size uiGroup)
	{
		size	i;

		for (i = 0; i < uiBits; i++)
		{
			pcPins->GetPin(uiRole, uiGroup, i)->Connect(apcTraces[i]);
		}
	}
};


//////////////////////////////////////////////////////////////////////////
//
// New traces on the role's pins of the group, and a probe of them.
//
//////////////////////////////////////////////////////////////////////////
struct SGroupTestOutputs
{
	CTrace*		apcTraces[GROUP_TEST_MAX_BITS];
	size		uiBits;
	CProbe*		pcProbe;

	void Init(CTestBoard* pcBoard, CGroupPins* pcPins, size uiRole, size uiGroup)
	{
		size	i;

		uiBits = pcPins->GetBitCount(uiRole);
		for (i = 0; i < uiBits; i++)
		{
			apcTraces[i] = pcBoard->NewTrace();
			pcPins->GetPin(uiRole, uiGroup, i)->Connect(apcTraces[i]);
		}
		pcProbe = pcBoard->Probe(apcTraces, uiBits);
	}

	uint64 Read(CTestBoard* pcBoard)
	{
		return pcBoard->Read(pcProbe);
	}

	bool IsUndriven(CTestBoard* pcBoard)
	{
		size	i;

		for (i = 0; i < uiBits; i++)
		{
			if (pcBoard->Value(apcTraces[i]) != TV_Undriven)
			{
				return false;
			}
		}
		return true;
	}
};


#endif // __TEST_GROUP_BUS_H__

