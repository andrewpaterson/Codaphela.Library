/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela MicroprocessorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MicroprocessorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MicroprocessorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "CircuitSimulation.h"


const char*	gaszPowerUpStateNames[POWER_UP_STATES] = { "Zero", "Random", "HalfSupply" };


//The id the next circuit simulation is given.
int64	giNextCircuitSimulationID = 1;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCircuitSimulation::Init(const char* szName)
{
	Init(giNextCircuitSimulationID, szName);
}


//////////////////////////////////////////////////////////////////////////
//
// Later circuit simulations are given ids after iID.
//
//////////////////////////////////////////////////////////////////////////
void CCircuitSimulation::Init(int64 iID, const char* szName)
{
	PreInit();

	mszName.Init(szName);
	mcTimeline.Init(this);
	mpCircuit = OLMalloc<CCircuit>(Lifetime(), Ptr<CCircuitSimulation>(this));

	miID = iID;
	if (iID >= giNextCircuitSimulationID)
	{
		giNextCircuitSimulationID = iID + 1;
	}

	mpcSubcircuitTopSimulation = NewMalloc<CSubcircuitTopSimulation>();
	mpcSubcircuitTopSimulation->Init(this);
	mapcInstanceSimulations.Init();
	mePowerUpState = PUS_Zero;
	muiPowerUpSeed = 1;
	mcPowerUpRandom.Init(muiPowerUpSeed);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCircuitSimulation::Class(void)
{
	M_Pointer(mpCircuit);
	U_Unknown(CTimeline, mcTimeline);
	U_Int64(miID);
	U_String(mszName);
	U_Pointer(mpcSubcircuitTopSimulation);
	U_Unknown(CArraySubcircuitSimulationPtr, mapcInstanceSimulations);
	U_Enum(mePowerUpState);
	U_UInt32(muiPowerUpSeed);
	U_Unknown(CRandom, mcPowerUpRandom);
}


//////////////////////////////////////////////////////////////////////////
//
// The circuit and its components have been freed already, see the class
// comment, so the subcircuit simulations and the timeline can go.
//
//////////////////////////////////////////////////////////////////////////
void CCircuitSimulation::Free(void)
{
	size					i;
	CSubcircuitSimulation*	pcSubcircuitSimulation;

	for (i = 0; i < mapcInstanceSimulations.NumElements(); i++)
	{
		pcSubcircuitSimulation = mapcInstanceSimulations.GetPtr(i);
		SafeKill(pcSubcircuitSimulation);
	}
	mapcInstanceSimulations.Kill();
	SafeKill(mpcSubcircuitTopSimulation);
	mcPowerUpRandom.Kill();

	mcTimeline.Kill();
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A simulation is saved by LogicimLib's simulation state XML, not as an
// object.
//
//////////////////////////////////////////////////////////////////////////
bool CCircuitSimulation::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCircuitSimulation::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A new timeline.  Fails if the circuit still has components; they are
// made again against the new timeline.
//
//////////////////////////////////////////////////////////////////////////
bool CCircuitSimulation::Reset(void)
{
	CChars	sz;

	if (!mpCircuit->IsEmpty())
	{
		sz.Init(" Cannot reset Circuit Simulation [");
		AppendDescription(&sz);
		sz.Append("].  Its Circuit still contains components.");
		gcLogger.Error2(__METHOD__, sz.Text(), NULL);
		sz.Kill();
		return false;
	}
	mcTimeline.Kill();
	mcTimeline.Init(this);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Resets every component, as Logicim does when a simulation starts, the
// power-up bits drawn again from the seed.
//
//////////////////////////////////////////////////////////////////////////
void CCircuitSimulation::SimulationStarted(void)
{
	mcPowerUpRandom.Kill();
	mcPowerUpRandom.Init(muiPowerUpSeed);
	mpCircuit->SimulationStarted(&mcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// A bit a chip remembers as its power comes: random from the seed, or low
// for Zero and HalfSupply (whose outputs the chip drives at VCC/2).
//
//////////////////////////////////////////////////////////////////////////
bool CCircuitSimulation::NextPowerUpBit(void)
{
	if (mePowerUpState == PUS_Random)
	{
		return mcPowerUpRandom.Next(0, 1) == 1;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The generator starts again from the new seed.
//
//////////////////////////////////////////////////////////////////////////
void CCircuitSimulation::SetPowerUpSeed(uint32 uiSeed)
{
	muiPowerUpSeed = uiSeed;
	mcPowerUpRandom.Kill();
	mcPowerUpRandom.Init(muiPowerUpSeed);
}


//////////////////////////////////////////////////////////////////////////
//
// The simulation of an instance of a subcircuit in this circuit; it
// shares this circuit and timeline.
//
//////////////////////////////////////////////////////////////////////////
CSubcircuitInstanceSimulation* CCircuitSimulation::AddInstanceSimulation(CSubcircuitInstance* pcSubcircuitInstance)
{
	CSubcircuitInstanceSimulation*	pcSimulation;

	pcSimulation = NewMalloc<CSubcircuitInstanceSimulation>();
	pcSimulation->Init(this, pcSubcircuitInstance);
	mapcInstanceSimulations.Add(pcSimulation);
	return pcSimulation;
}


//////////////////////////////////////////////////////////////////////////
//
// For a loaded simulation.
//
//////////////////////////////////////////////////////////////////////////
CSubcircuitInstanceSimulation* CCircuitSimulation::AddInstanceSimulation(int64 iID)
{
	CSubcircuitInstanceSimulation*	pcSimulation;

	pcSimulation = NewMalloc<CSubcircuitInstanceSimulation>();
	pcSimulation->Init(this, iID);
	mapcInstanceSimulations.Add(pcSimulation);
	return pcSimulation;
}


//////////////////////////////////////////////////////////////////////////
//
// Kills and frees the simulation of an instance that has been taken out
// of the circuit.
//
//////////////////////////////////////////////////////////////////////////
bool CCircuitSimulation::RemoveInstanceSimulation(CSubcircuitInstanceSimulation* pcSimulation)
{
	size	i;

	for (i = 0; i < mapcInstanceSimulations.NumElements(); i++)
	{
		if (mapcInstanceSimulations.GetPtr(i) == pcSimulation)
		{
			mapcInstanceSimulations.RemoveAt(i, true);
			SafeKill(pcSimulation);
			return true;
		}
	}
	return gcLogger.Error2(__METHOD__, " Could not remove an instance simulation from Circuit Simulation [", mszName.Text(), "].", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Like "Main (1)", or just the id when there is no name.
//
//////////////////////////////////////////////////////////////////////////
void CCircuitSimulation::AppendDescription(CChars* psz)
{
	if (mszName.Empty())
	{
		psz->Append(miID);
	}
	else
	{
		psz->Append(mszName);
		psz->Append(" (");
		psz->Append(miID);
		psz->Append(")");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCircuitSimulation::ResetNextID(void)
{
	giNextCircuitSimulationID = 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCircuit* CCircuitSimulation::GetCircuit(void) { return &mpCircuit; }
CTimeline* CCircuitSimulation::GetTimeline(void) { return &mcTimeline; }
int64 CCircuitSimulation::GetTime(void) const { return mcTimeline.GetTime(); }
bool CCircuitSimulation::RunSimultaneous(void) { return mcTimeline.RunSimultaneous(); }
bool CCircuitSimulation::RunToTime(int64 iTimeForward) { return mcTimeline.RunToTime(iTimeForward); }
bool CCircuitSimulation::RemoveEvent(CEvent* pcEvent) { return mcTimeline.Remove(pcEvent); }
int64 CCircuitSimulation::GetID(void) const { return miID; }
const char* CCircuitSimulation::GetName(void) const { return mszName.Text(); }
CSubcircuitTopSimulation* CCircuitSimulation::GetSubcircuitTopSimulation(void) const { return mpcSubcircuitTopSimulation; }
size CCircuitSimulation::NumInstanceSimulations(void) const { return mapcInstanceSimulations.NumElements(); }
CSubcircuitInstanceSimulation* CCircuitSimulation::GetInstanceSimulation(size uiIndex) { return (CSubcircuitInstanceSimulation*)mapcInstanceSimulations.SafeGetPtr(uiIndex); }
void CCircuitSimulation::SetPowerUpState(EPowerUpState ePowerUpState) { mePowerUpState = ePowerUpState; }
EPowerUpState CCircuitSimulation::GetPowerUpState(void) const { return mePowerUpState; }
uint32 CCircuitSimulation::GetPowerUpSeed(void) const { return muiPowerUpSeed; }
bool CCircuitSimulation::IsPoweringUp(void) { return mpCircuit->IsPoweringUp(); }

