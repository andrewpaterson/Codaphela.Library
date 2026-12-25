#ifndef __TEST_GROUP_CHIP_H__
#define __TEST_GROUP_CHIP_H__
#include "BaseLib/XMLWriter.h"
#include "MicroprocessorLib/GroupPins.h"
#include "MicroprocessorLib/LongTime.h"
#include "TestCircuitBoard.h"
#include "TestLib/Assert.h"


#define GROUP_CHIP_TEST_ROLES	32
#define GROUP_CHIP_TEST_BITS	16


//////////////////////////////////////////////////////////////////////////
//
//
// A chip whose pins are a CGroupPins, each on a trace of its own that the test
// can drive high or low or leave alone.  Its inputs begin driven to what Init
// is given, a value for each role; its other pins begin left alone.
//
//
//////////////////////////////////////////////////////////////////////////
template<class CHIP>
struct SGroupChipTest
{
	CTestBoard		cBoard;
	CHIP*			pcChip;
	CGroupPins*		pcPins;
	size			uiGroups;
	size			uiRoles;
	CConstant*		apcDrivers[2][GROUP_CHIP_TEST_ROLES][GROUP_CHIP_TEST_BITS];
	CTrace*			apcTraces[2][GROUP_CHIP_TEST_ROLES][GROUP_CHIP_TEST_BITS];

	void Init(const uint32* auiValues, size uiTheGroups = 1)
	{
		SGroupPinRole	asRoles[GROUP_CHIP_TEST_ROLES];

		cBoard.Init();
		uiGroups = uiTheGroups;
		uiRoles = CHIP::GetRoles(asRoles);
		pcChip = &OTMalloc<CHIP>(cBoard.mpcTop, "U1", OTMalloc<CGroupPins>(uiGroups, asRoles, uiRoles, cBoard.mpcFamily));
		pcPins = pcChip->GetGroupPins();
		cBoard.Power(pcChip);
		InitPins(asRoles, auiValues);
	}

	void InitPins(SGroupPinRole* asRoles, const uint32* auiValues)
	{
		size	i;
		size	j;
		size	k;

		for (i = 0; i < uiGroups; i++)
		{
			for (j = 0; j < uiRoles; j++)
			{
				for (k = 0; k < asRoles[j].uiBits; k++)
				{
					apcDrivers[i][j][k] = NULL;
					apcTraces[i][j][k] = NULL;
					if (asRoles[j].eType != PT_Output)
					{
						apcDrivers[i][j][k] = cBoard.Input(asRoles[j].szName, (auiValues[j] >> k) & 1, 1, &apcTraces[i][j][k]);
					}
					else
					{
						apcTraces[i][j][k] = cBoard.NewTrace();
					}
					pcPins->GetPin(j, i, k)->Connect(apcTraces[i][j][k]);
				}
			}
		}
	}

	//Nothing drives its pins that go both ways.
	void Start(void)
	{
		size	i;
		size	j;

		cBoard.Start();
		for (i = 0; i < uiGroups; i++)
		{
			for (j = 0; j < uiRoles; j++)
			{
				if (pcPins->GetPin(j, i)->GetPortType() == PT_Bidirectional)
				{
					LetGo(j, i);
				}
			}
		}
	}

	void Run(float64 fNanoseconds)
	{
		cBoard.mpcTimeline->RunToTime(NanosecondsToTime(fNanoseconds));
	}

	void Drive(size uiRole, uint32 uiValue, size uiGroup = 0)
	{
		size	i;

		for (i = 0; i < pcPins->GetBitCount(uiRole); i++)
		{
			cBoard.Write(apcDrivers[uiGroup][uiRole][i], ((uiValue >> i) & 1) != 0);
		}
	}

	void LetGo(size uiRole, size uiGroup = 0)
	{
		size	i;

		for (i = 0; i < pcPins->GetBitCount(uiRole); i++)
		{
			LetGoBit(uiRole, i, uiGroup);
		}
	}

	void DriveBit(size uiRole, size uiBit, bool bHigh)
	{
		cBoard.Write(apcDrivers[0][uiRole][uiBit], bHigh);
	}

	void LetGoBit(size uiRole, size uiBit, size uiGroup = 0)
	{
		apcDrivers[uiGroup][uiRole][uiBit]->GetConstantPins()->GetOutput(0)->WriteImpedance(cBoard.mpcTimeline);
	}

	CTrace* Trace(size uiRole, size uiBit = 0, size uiGroup = 0)
	{
		return apcTraces[uiGroup][uiRole][uiBit];
	}

	ETraceValue Level(size uiRole, size uiBit = 0, size uiGroup = 0)
	{
		return cBoard.Value(Trace(uiRole, uiBit, uiGroup));
	}

	bool IsHigh(size uiRole)
	{
		return Level(uiRole) == TV_High;
	}

	//-1 if any of them isn't high or low.
	int Read(size uiRole, size uiGroup = 0)
	{
		size			i;
		int				iValue;
		ETraceValue		eValue;

		iValue = 0;
		for (i = 0; i < pcPins->GetBitCount(uiRole); i++)
		{
			eValue = Level(uiRole, i, uiGroup);
			if ((eValue != TV_High) && (eValue != TV_Low))
			{
				return -1;
			}
			iValue |= (eValue == TV_High) ? (1 << i) : 0;
		}
		return iValue;
	}

	//How long until the pin is at the level, in nanoseconds; -1 if it isn't within the time.
	float64 TimeTo(size uiRole, ETraceValue eValue, float64 fNanoseconds, size uiBit = 0)
	{
		int64	iStart;

		iStart = cBoard.mpcTimeline->GetTime();
		while (Level(uiRole, uiBit) != eValue)
		{
			if (TimeToNanoseconds(cBoard.mpcTimeline->GetTime() - iStart) >= fNanoseconds)
			{
				return -1;
			}
			Run(0.1);
		}
		return TimeToNanoseconds(cBoard.mpcTimeline->GetTime() - iStart);
	}

	//What it remembers, saved into the writer.
	//noinspection DuplicatedCode: four lines, as SClockedTest's are; the two tests' chips share no class.
	void Save(CXMLWriter* pcWriter)
	{
		pcWriter->Init();
		pcWriter->Begin(pcChip->GetStateXMLName());
		pcChip->SaveXML(pcWriter);
		pcWriter->End();
	}

	void Kill(void)
	{
		cBoard.Kill();
	}
};


#endif // __TEST_GROUP_CHIP_H__

