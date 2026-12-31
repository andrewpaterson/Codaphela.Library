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
#include "BaseLib/StringHelper.h"
#include "ClimberKinds.h"
#include "PlantKinds.h"
#include "PlantSpecies.h"
#include "TreeSpecies.h"


//One of the tables of species, a generator's.
struct SPlantTable
{
	int32					(*fNum)(void);
	const SPlantSpecies*	(*fGet)(int32);
};


static const SPlantTable	gasPlantTables[PGN_NumGenerators] =
{
	{ NumTreeSpecies,	GetTreeSpecies },
	{ NumClimberKinds,	GetClimberKind },
	{ NumPlantKinds,	GetPlantKind },
};


static const SSolidBarkForm	gsPlantCentreForm	= { { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f };
static const SSolidBark		gsPlantCentre		= { { 214, 170, 90 }, { 150, 70, 80 }, &gsPlantCentreForm };  //For a flower that has none of its own.


int32 NumPlantSpecies(EPlantGenerator eGenerator) { return gasPlantTables[eGenerator].fNum(); }
const SPlantSpecies* GetPlantSpecies(EPlantGenerator eGenerator, int32 iSpecies) { return gasPlantTables[eGenerator].fGet(iSpecies); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 FindPlantSpecies(EPlantGenerator eGenerator, const char* szName)
{
	int32	i;

	for (i = 0; i < NumPlantSpecies(eGenerator); i++)
	{
		if (StringCompare(GetPlantSpecies(eGenerator, i)->szName, szName) == 0)
		{
			return i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> MakePlantMaterial(ELifetime eLifetime, const SPlantSpecies* psSpecies, int32 iSlot, uint32 uiSeed)
{
	if (iSlot == PSL_Stem)
	{
		return MakeSolidBark(eLifetime, &psSpecies->sStem, uiSeed);
	}
	if (iSlot == PSL_Leaf)
	{
		return MakeSolidLeaf(eLifetime, &psSpecies->sLeaf, uiSeed);
	}
	if (psSpecies->psFlower == NULL)
	{
		return NULL;
	}
	if (iSlot == PSL_Petal)
	{
		return MakeSolidLeaf(eLifetime, &psSpecies->psFlower->sPetal, uiSeed);
	}
	return MakeSolidBark(eLifetime, (psSpecies->psFlower->psCentre != NULL) ? psSpecies->psFlower->psCentre : &gsPlantCentre, uiSeed);
}

