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
#include <math.h>
#include "BaseLib/IntegerHelper.h"
#include "GrowthShade.h"


#define GROWTH_SHADE_CELLS		(GROWTH_SHADE_BLOCK * GROWTH_SHADE_BLOCK * GROWTH_SHADE_BLOCK)
#define GROWTH_SHADE_ROOM		2	//Blocks the table is made larger by past the one it needs.


//The block a cell is in, along an axis, and which of its cells it is: both hold for cells below 0.
static int32 GrowthBlockOf(int32 iCell) { return (iCell >= 0) ? iCell / GROWTH_SHADE_BLOCK : -((-iCell - 1) / GROWTH_SHADE_BLOCK) - 1; }
static int32 GrowthWithin(int32 iCell) { return iCell - GrowthBlockOf(iCell) * GROWTH_SHADE_BLOCK; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGrowthShade::Init(float32 fCell, float32 fShade)
{
	float32	fDepth;
	int32	i;

	mfCell = fCell;
	fDepth = fShade * GROWTH_SHADE_ONE;
	for (i = 0; i <= GROWTH_SHADE_DEPTH; i++)
	{
		maiDepths[i] = (int32)fDepth;
		fDepth *= 0.5f;
	}
	for (i = 0; i < 3; i++)
	{
		maiFrom[i] = 0;
		maiNum[i] = 0;
	}
	maiTable.Init();
	maiCells.Init();
}


void CGrowthShade::Kill(void)
{
	maiCells.Kill();
	maiTable.Kill();
}


int32 CGrowthShade::CellAt(float32 fPosition) { return (int32)floorf(fPosition / mfCell); }
lsize CGrowthShade::TableIndex(int32* piBlock) { return ((lsize)(piBlock[1] - maiFrom[1]) * maiNum[2] + (piBlock[2] - maiFrom[2])) * maiNum[0] + (piBlock[0] - maiFrom[0]); }


//////////////////////////////////////////////////////////////////////////
//
// The table is made to reach the block, and those it has are put where
// they now are in it.
//
//////////////////////////////////////////////////////////////////////////
void CGrowthShade::MakeRoom(int32* piBlock)
{
	CArrayGrowthCells	aiOld;
	int32				aiFrom[3];
	int32				aiNum[3];
	int32				aiBlock[3];
	int32				iEnd;
	lsize				uiOld;
	int32				i;

	for (i = 0; i < 3; i++)
	{
		aiFrom[i] = maiFrom[i];
		aiNum[i] = maiNum[i];
		iEnd = maiFrom[i] + maiNum[i];
		if (maiNum[i] == 0)
		{
			maiFrom[i] = piBlock[i] - GROWTH_SHADE_ROOM;
			iEnd = piBlock[i] + GROWTH_SHADE_ROOM + 1;
		}
		else if (piBlock[i] < maiFrom[i])
		{
			maiFrom[i] = piBlock[i] - GROWTH_SHADE_ROOM;
		}
		else if (piBlock[i] >= iEnd)
		{
			iEnd = piBlock[i] + GROWTH_SHADE_ROOM + 1;
		}
		maiNum[i] = iEnd - maiFrom[i];
	}

	aiOld.TakeFrom(&maiTable);
	maiTable.Init();
	maiTable.GrowToAtLeastNumElements((lsize)maiNum[0] * maiNum[1] * maiNum[2], true, 0xFF);
	uiOld = 0;
	for (aiBlock[1] = aiFrom[1]; aiBlock[1] < aiFrom[1] + aiNum[1]; aiBlock[1]++)
	{
		for (aiBlock[2] = aiFrom[2]; aiBlock[2] < aiFrom[2] + aiNum[2]; aiBlock[2]++)
		{
			for (aiBlock[0] = aiFrom[0]; aiBlock[0] < aiFrom[0] + aiNum[0]; aiBlock[0]++)
			{
				*maiTable.Get(TableIndex(aiBlock)) = *aiOld.Get(uiOld);
				uiOld++;
			}
		}
	}
	aiOld.Kill();
}


int32* CGrowthShade::FindCell(int32 x, int32 y, int32 z)
{
	int32	aiBlock[3];
	int32	iTable;
	int32	i;

	aiBlock[0] = GrowthBlockOf(x);
	aiBlock[1] = GrowthBlockOf(y);
	aiBlock[2] = GrowthBlockOf(z);
	for (i = 0; i < 3; i++)
	{
		if ((aiBlock[i] < maiFrom[i]) || (aiBlock[i] >= maiFrom[i] + maiNum[i]))
		{
			return NULL;
		}
	}
	iTable = *maiTable.Get(TableIndex(aiBlock));
	return (iTable == -1) ? NULL : maiCells.Get((lsize)iTable * GROWTH_SHADE_CELLS + (GrowthWithin(y) * GROWTH_SHADE_BLOCK + GrowthWithin(z)) * GROWTH_SHADE_BLOCK + GrowthWithin(x));
}


int32* CGrowthShade::MakeCell(int32 x, int32 y, int32 z)
{
	int32*	piCell;
	int32	aiBlock[3];
	lsize	uiBlock;
	int32	i;

	piCell = FindCell(x, y, z);
	if (piCell != NULL)
	{
		return piCell;
	}
	aiBlock[0] = GrowthBlockOf(x);
	aiBlock[1] = GrowthBlockOf(y);
	aiBlock[2] = GrowthBlockOf(z);
	for (i = 0; i < 3; i++)
	{
		if ((aiBlock[i] < maiFrom[i]) || (aiBlock[i] >= maiFrom[i] + maiNum[i]))
		{
			MakeRoom(aiBlock);
			break;
		}
	}
	uiBlock = maiCells.NumElements() / GROWTH_SHADE_CELLS;
	*maiTable.Get(TableIndex(aiBlock)) = (int32)uiBlock;
	maiCells.GrowToAtLeastNumElements((uiBlock + 1) * GROWTH_SHADE_CELLS, true, 0);
	return FindCell(x, y, z);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGrowthShade::Add(SFloat32Vec3* psPosition, int32 iTimes)
{
	int32*	piCell;
	int32	x;
	int32	y;
	int32	z;
	int32	iDepth;
	int32	iShade;
	int32	iFrom;
	int32	iTo;
	int32	i;
	int32	k;

	x = CellAt(psPosition->x);
	y = CellAt(psPosition->y);
	z = CellAt(psPosition->z);
	for (iDepth = 0; iDepth <= GROWTH_SHADE_DEPTH; iDepth++)
	{
		iShade = maiDepths[iDepth] * iTimes;
		for (k = -iDepth; k <= iDepth; k++)
		{
			for (iFrom = x - iDepth; iFrom <= x + iDepth; iFrom = iTo)
			{
				iTo = (GrowthBlockOf(iFrom) + 1) * GROWTH_SHADE_BLOCK;  //As far as the row is in one block.
				iTo = (iTo > x + iDepth + 1) ? x + iDepth + 1 : iTo;
				piCell = MakeCell(iFrom, y - iDepth, z + k);
				for (i = 0; i < iTo - iFrom; i++)
				{
					piCell[i] += iShade;
				}
			}
		}
	}
}


float32 CGrowthShade::Get(SFloat32Vec3* psPosition)
{
	int32*	piCell;

	piCell = FindCell(CellAt(psPosition->x), CellAt(psPosition->y), CellAt(psPosition->z));
	return (piCell == NULL) ? 0.0f : (float32)*piCell / GROWTH_SHADE_ONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The 26 cells about it, each pulling towards itself by how much lighter
// it is.
//
//////////////////////////////////////////////////////////////////////////
void CGrowthShade::Lighter(SFloat32Vec3* psDest, SFloat32Vec3* psPosition)
{
	int32*			piCell;
	SFloat32Vec3	sTowards;
	int32			x;
	int32			y;
	int32			z;
	int32			i;
	int32			j;
	int32			k;

	psDest->Zero();
	x = CellAt(psPosition->x);
	y = CellAt(psPosition->y);
	z = CellAt(psPosition->z);
	for (j = -1; j <= 1; j++)
	{
		for (k = -1; k <= 1; k++)
		{
			for (i = -1; i <= 1; i++)
			{
				piCell = FindCell(x + i, y + j, z + k);
				if ((piCell != NULL) && (*piCell != 0))
				{
					sTowards.Init((float32)i, (float32)j, (float32)k);
					*psDest -= sTowards * ((float32)*piCell / GROWTH_SHADE_ONE);
				}
			}
		}
	}
	if (psDest->SquareMagnitude() > 1e-8f)
	{
		psDest->Normalize();
	}
	else
	{
		psDest->Zero();
	}
}
