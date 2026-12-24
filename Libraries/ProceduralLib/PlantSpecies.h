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
#ifndef __PLANT_SPECIES_H__
#define __PLANT_SPECIES_H__
#include "MeshGenerator.h"
#include "SolidMaterials.h"


//What a species has to have where it stands, apart from what it looks like.
struct SPlantNeeds
{
	float32	fLight;  //The least share of the open sky's light it lives with: little for one that grows in shade.
};


//A kind of plant to start one from, a preset of its generator (CMeshGenerator::UsePreset): the settings of its shape that aren't the
//generator's defaults, its needs, and its stem's and leaf's materials.
//Design page: Docs/libraries/procedurallib/plants.md
struct SPlantSpecies
{
	const char*				szName;
	const SGeneratorValue*	pasShape;
	int32					iNumShape;
	SPlantNeeds				sNeeds;
	SSolidBark				sStem;
	SSolidLeaf				sLeaf;
};


#endif // __PLANT_SPECIES_H__

