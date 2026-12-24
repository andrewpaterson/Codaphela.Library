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
#include "PlantSpecies.h"


//The species a tree can be started from, CMeshTree's presets.  A tree's need of light is its Shedding (MTS_Shed): a branch with less for each of its
//lengths is shed.
int32					NumTreeSpecies(void);
const SPlantSpecies*	GetTreeSpecies(int32 iSpecies);  //NULL past the last.


#endif // __TREE_SPECIES_H__

