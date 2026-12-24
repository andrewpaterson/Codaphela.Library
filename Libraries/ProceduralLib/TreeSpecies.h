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
#ifndef __TREE_SPECIES_H__
#define __TREE_SPECIES_H__
#include "MeshGenerator.h"
#include "SolidMaterials.h"


//What a species has to have where it stands, apart from what it looks like.
struct STreeNeeds
{
	float32	fLight;  //A branch with less than this for each of its lengths is shed (MTS_Shed): little for a tree that grows in shade.
};


//A kind of tree to start one from (CMeshTree::UsePreset): the settings of its shape that aren't the tree's defaults, its needs, and its bark
//and leaf.
//Design page: Docs/libraries/procedurallib/wood.md
struct STreeSpecies
{
	const char*				szName;
	const SGeneratorValue*	pasShape;
	int32					iNumShape;
	STreeNeeds				sNeeds;
	SSolidBark				sBark;
	SSolidLeaf				sLeaf;
};


int32				NumTreeSpecies(void);
const STreeSpecies*	GetTreeSpecies(int32 iSpecies);  //NULL past the last.


#endif // __TREE_SPECIES_H__

