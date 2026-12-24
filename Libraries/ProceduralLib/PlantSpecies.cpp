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
#include "PlantSpecies.h"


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
	return (iSlot == PSL_Petal) ? MakeSolidLeaf(eLifetime, &psSpecies->psFlower->sPetal, uiSeed) : MakeSolidBark(eLifetime, &psSpecies->psFlower->sCentre, uiSeed);
}

