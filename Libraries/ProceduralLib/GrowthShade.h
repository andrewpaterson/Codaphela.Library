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
#ifndef __GROWTH_SHADE_H__
#define __GROWTH_SHADE_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Float32Vec3.h"


#define GROWTH_SHADE_DEPTH	6		//How many cells down something's shade reaches.
#define GROWTH_SHADE_BLOCK	8		//Cells along a block's side.
#define GROWTH_SHADE_ONE	65536	//A shade of 1, as a cell counts it.


typedef CArrayLargeTemplate<int32>	CArrayGrowthCells;


//How shaded each place about a plant is, as it grows (Palubicki 2009's shadow propagation): cells of space, each with what the
//parts above it take of its light.  A part shades the cell it's in and a pyramid of cells under it, each layer wider by one cell each way
//and half as strong.
//
//A cell counts in whole numbers, so a part taken away leaves what there was before it, to the bit.  Only the blocks of cells
//something has shaded are kept, so it has no size to be given: anywhere else is in full light.
//Design page: Docs/libraries/procedurallib/growth.md
class CGrowthShade
{
protected:
	float32				mfCell;  //A cell's side.
	int32				maiDepths[GROWTH_SHADE_DEPTH + 1];  //What a part takes of the light in each layer, its own first.
	int32				maiFrom[3];  //The table's first block along each axis,
	int32				maiNum[3];  //and how many it has.
	CArrayGrowthCells	maiTable;  //Which block of maiCells each is, -1 for one nothing has shaded: x first, then z, then y.
	CArrayGrowthCells	maiCells;

public:
	void	Init(float32 fCell, float32 fShade);  //fShade is what a part takes of the light where it is.
	void	Kill(void);

	void	Add(SFloat32Vec3* psPosition, int32 iTimes);  //A part there, or for -1 one there taken away.
	float32	Get(SFloat32Vec3* psPosition);  //0 for full light, with no end above.
	void	Lighter(SFloat32Vec3* psDest, SFloat32Vec3* psPosition);  //The way it gets lighter from there, a unit; none if it's as light every way.

protected:
	int32	CellAt(float32 fPosition);
	int32*	FindCell(int32 x, int32 y, int32 z);  //NULL for one in no block.
	int32*	MakeCell(int32 x, int32 y, int32 z);
	void	MakeRoom(int32* piBlock);
	lsize	TableIndex(int32* piBlock);
};


#endif // __GROWTH_SHADE_H__

