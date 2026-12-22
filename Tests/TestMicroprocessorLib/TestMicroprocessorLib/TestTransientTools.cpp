#include "BaseLib/Chars.h"
#include "StandardLib/Objects.h"
#include "MicroprocessorLib/Circuit.h"
#include "MicroprocessorLib/CircuitSimulation.h"
#include "MicroprocessorLib/Pins.h"
#include "MicroprocessorLib/Pull.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertTransient.h"


//////////////////////////////////////////////////////////////////////////
//
// Each class objects.md lists here ("The tools that are transient") is
// transient (its Class() calls Transient()), and an OP allocation of one
// is the logged error: the circuit simulation, its circuits, components and pins.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientTools(void)
{
	CChars	szWrong;

	BeginTests();

	szWrong.Init();
	CheckTransientClass<CCircuitSimulation>("CCircuitSimulation", &szWrong);
	CheckTransientClass<CCircuit>("CCircuit", &szWrong);
	CheckTransientClass<CPull>("CPull", &szWrong);  //CCircuitComponent is abstract.
	CheckTransientClass<CPins>("CPins", &szWrong);
	AssertString("", szWrong.Text());
	szWrong.Kill();

	TestStatistics();
}
