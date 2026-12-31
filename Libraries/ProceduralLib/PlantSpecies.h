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


//Where a species grows by itself: what part of the world it's from, in what climate, and on what ground.  A sentence's part each.
struct SPlantHabitat
{
	const char*	szFrom;
	const char*	szClimate;
	const char*	szGround;
};


//What a flower's petals and centre are.  A petal's image is a leaf's.  A centre is of small plates, as a bark is.  One that hasn't a centre
//has a material for it all the same, for when its settings are changed to give it one.
struct SPlantFlower
{
	SSolidLeaf			sPetal;
	const SSolidBark*	psCentre = NULL;  //NULL for one without.
};


//The order a plant's generators have their slots in.
enum EPlantSlot
{
	PSL_Stem,
	PSL_Leaf,
	PSL_Petal,
	PSL_Centre,

	PSL_NumSlots,
};


//Which generator makes a plant.  Each has its own species to start one from.
enum EPlantGenerator
{
	PGN_Tree,  //CMeshTree, and TreeSpecies.h has its species.
	PGN_Climber,  //CMeshClimber, and ClimberKinds.h.
	PGN_Plant,  //CMeshPlant, and PlantKinds.h.

	PGN_NumGenerators,
};


//A kind of plant to start one from, a preset of its generator (CMeshGenerator::UsePreset): the settings of its shape that aren't the
//generator's defaults, its needs, and its slots' materials.
//Design page: Docs/libraries/procedurallib/plants.md
struct SPlantSpecies
{
	const char*				szName;
	const SGeneratorValue*	pasShape;
	int32					iNumShape;
	SPlantNeeds				sNeeds;
	SSolidBark				sStem;
	SSolidLeaf				sLeaf;
	const SPlantFlower*		psFlower = NULL;  //NULL for one without.
	const char*				szLatin = NULL;  //NULL for a kind that's no one species, which has no habitat either.
	const SPlantHabitat*	psHabitat = NULL;
	float32					fHigh = 0.0f;  //A typical grown one, in metres, and not what its generator makes.  0 without szLatin.
};


int32					NumPlantSpecies(EPlantGenerator eGenerator);
const SPlantSpecies*	GetPlantSpecies(EPlantGenerator eGenerator, int32 iSpecies);  //NULL past the last.
int32					FindPlantSpecies(EPlantGenerator eGenerator, const char* szName);  //-1 for none of that name.
Ptr<CSolidTexture>		MakePlantMaterial(ELifetime eLifetime, const SPlantSpecies* psSpecies, int32 iSlot, uint32 uiSeed);  //NULL for a flower's when it has none.


#endif // __PLANT_SPECIES_H__

