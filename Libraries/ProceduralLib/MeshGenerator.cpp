/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Atomic.h"
#include "BaseLib/Noise.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "MeshShapeEditor.h"
#include "MeshGenerator.h"


//////////////////////////////////////////////////////////////////////////
//
// Every setting is its table's default.
//
//////////////////////////////////////////////////////////////////////////
void CMeshGenerator::Init(void)
{
	int32	i;

	PreInit();
	CMeshSourceModifier::Init();
	for (i = 0; i < MESH_GENERATOR_SETTINGS; i++)
	{
		mafSettings[i] = 0.0;
	}
	mbCoarse = false;
	mpiStop = NULL;
	SetParameterDefaults(1.0);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshGenerator::Class(void)
{
	CMeshSourceModifier::Class();
	U_Float64Array(mafSettings, MESH_GENERATOR_SETTINGS);
	U_Unknown(bool, mbCoarse);
	U_Pointer(mpiStop);
	M_TransientPointer(mpSurroundings);
}


bool CMeshGenerator::Load(CObjectReader* pcFile)
{
	ReturnOnFalse(CMeshSourceModifier::Load(pcFile));
	mbCoarse = false;
	return true;
}


int CMeshGenerator::ExpectedFaceChunkSize(void) { return 0; }  //Not known until it's made.
int CMeshGenerator::ExpectedCornerChunkSize(void) { return 0; }
Ptr<CShape> CMeshGenerator::MakeShape(ELifetime eLifetime) { return NULL; }
int32 CMeshGenerator::NumSlots(void) { return 1; }
const char* CMeshGenerator::GetSlotName(int32 iSlot) { return "Material"; }
int32 CMeshGenerator::NumSheets(void) { return 0; }
int32 CMeshGenerator::GetSheetSlot(int32 iSheet) { return 0; }
bool CMeshGenerator::IsSheetTwoSided(int32 iSheet) { return false; }
Ptr<CMeshSheet> CMeshGenerator::MakeSheet(ELifetime eLifetime, int32 iSheet) { return NULL; }
Ptr<CSolidTexture> CMeshGenerator::PlaceTexture(ELifetime eLifetime, int32 iSlot, Ptr<CSolidTexture> pTexture) { return pTexture; }
const char* CMeshGenerator::GetPresetsName(void) { return NULL; }
int32 CMeshGenerator::NumPresets(void) { return 0; }
const char* CMeshGenerator::GetPresetName(int32 iPreset) { return NULL; }
Ptr<CSolidTexture> CMeshGenerator::MakePresetMaterial(ELifetime eLifetime, int32 iPreset, int32 iSlot) { return NULL; }
bool CMeshGenerator::KeepsSetting(int32 iSetting) { return GetParameter(iSetting)->eUnits == MMPU_Seed; }
void CMeshGenerator::GivePreset(int32 iPreset) {}
bool CMeshGenerator::UsesSurroundings(void) { return false; }
void CMeshGenerator::SetSurroundings(Ptr<CSurroundings> pSurroundings) { mpSurroundings = pSurroundings; }
void CMeshGenerator::SetCoarse(bool bCoarse) { mbCoarse = bCoarse; }
bool CMeshGenerator::IsCoarse(void) const { return mbCoarse; }
void CMeshGenerator::SetStop(int32* piStop) { mpiStop = piStop; }
bool CMeshGenerator::IsStopped(void) const { return (mpiStop != NULL) && (AtomicLoad(mpiStop) != 0); }
float64 CMeshGenerator::ReadParameter(int32 iIndex) { return mafSettings[iIndex]; }
float32 CMeshGenerator::Setting(int32 iSetting) const { return (float32)mafSettings[iSetting]; }
int32 CMeshGenerator::WholeSetting(int32 iSetting) const { return (int32)mafSettings[iSetting]; }


//////////////////////////////////////////////////////////////////////////
//
// Kept to the range the table gives.
//
//////////////////////////////////////////////////////////////////////////
void CMeshGenerator::WriteParameter(int32 iIndex, float64 fValue)
{
	const SMeshModifierParameter*	psParameter;

	psParameter = GetParameter(iIndex);
	if ((psParameter->eKind == MMPK_Float) || (psParameter->eKind == MMPK_Whole))
	{
		if (!(fValue >= psParameter->fMinimum))
		{
			fValue = psParameter->fMinimum;
		}
		else if (fValue > psParameter->fMaximum)
		{
			fValue = psParameter->fMaximum;
		}
	}
	mafSettings[iIndex] = fValue;
}


//////////////////////////////////////////////////////////////////////////
//
// What it's given with what's made.  If any face made was given a slot,
// one that wasn't has the first.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshGenerator::Modify(ELifetime eLifetime, Ptr<CMesh> pMesh)
{
	Ptr<CMesh>	pOutput;
	int			iFace;

	pOutput = CMeshSourceModifier::Modify(eLifetime, pMesh);
	if (pOutput->mcMaterials.InUse())
	{
		for (iFace = pMesh->NumFaces(); iFace < pOutput->NumFaces(); iFace++)
		{
			if (pOutput->mcMaterials.mcFaces.GetValue(iFace) == -1)
			{
				pOutput->mcMaterials.mcFaces.SetValue(iFace, 0);
			}
		}
	}
	return pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
// pShape is meshed as an isosurface of cells from fLargest down to
// fSmallest, stopped by this one's stop.
//
//////////////////////////////////////////////////////////////////////////
void CMeshGenerator::GenerateShape(CMeshEditor* pcMeshEditor, Ptr<CShape> pShape, float32 fSmallest, float32 fLargest)
{
	Ptr<CMeshShapeEditor>	pMesher;

	pMesher = OTMalloc<CMeshShapeEditor>(pShape, fSmallest, fLargest);
	pMesher->SetStop(mpiStop);
	pMesher->Generate(pcMeshEditor);
}


//////////////////////////////////////////////////////////////////////////
//
// The faces from iFirstFace on are of the slot.  Those given none are of
// the first, once it's made (Modify).
//
//////////////////////////////////////////////////////////////////////////
void CMeshGenerator::GiveSlot(CMeshEditor* pcMeshEditor, int iFirstFace, int32 iSlot)
{
	Ptr<CMesh>	pMesh;
	int			iFace;

	pMesh = pcMeshEditor->mpMesh;
	pMesh->mcMaterials.mbInUse = true;
	while ((int)pMesh->mcMaterials.mcFaces.NumElements() < pMesh->NumFaces())
	{
		pMesh->mcMaterials.AddFace();
	}
	for (iFace = iFirstFace; iFace < pMesh->NumFaces(); iFace++)
	{
		pMesh->mcMaterials.mcFaces.SetValue(iFace, iSlot);
	}
}


float32 GeneratorRandom(uint32 uiSeed, int32 iFor, int32 iWhich, int32 iPart) { return NoiseHashUnit(NoiseHash(iFor, iWhich, iPart, uiSeed)); }


float32 GeneratorRandomBetween(float32 fFrom, float32 fTo, uint32 uiSeed, int32 iFor, int32 iWhich, int32 iPart)
{
	return fFrom + (fTo - fFrom) * GeneratorRandom(uiSeed, iFor, iWhich, iPart);
}


//////////////////////////////////////////////////////////////////////////
//
// Every setting that isn't one it keeps is the preset's, or its default
// if the preset doesn't say.
//
//////////////////////////////////////////////////////////////////////////
void CMeshGenerator::UsePreset(int32 iPreset)
{
	int32	i;

	if ((iPreset < 0) || (iPreset >= NumPresets()))
	{
		return;
	}
	for (i = 0; i < NumParameters(); i++)
	{
		if (!KeepsSetting(i))
		{
			SetParameterValue(i, GetParameter(i)->fDefault);
		}
	}
	GivePreset(iPreset);
}


void CMeshGenerator::GiveValues(const SGeneratorValue* pasValues, int32 iNumValues)
{
	int32	i;

	for (i = 0; i < iNumValues; i++)
	{
		SetParameterValue(pasValues[i].iSetting, pasValues[i].fValue);
	}
}

