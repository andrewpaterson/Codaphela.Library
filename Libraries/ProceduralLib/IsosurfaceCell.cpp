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
#include "IsosurfaceCell.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIsosurfaceCell::Measure(CShape* pcShape)
{
	int	i;

	for (i = 0; i < MARCHING_CUBES_CORNERS; i++)
	{
		afDistances[i] = pcShape->Distance(&asCorners[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 SIsosurfaceCell::GetAverageDistance(void)
{
	float32	fTotal;
	int		i;

	fTotal = 0.0f;
	for (i = 0; i < MARCHING_CUBES_CORNERS; i++)
	{
		fTotal += afDistances[i];
	}
	return fTotal / (float32)MARCHING_CUBES_CORNERS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SIsosurfaceCell::IsCrossed(int iEdge)
{
	return IsosurfaceInside(afDistances[CMarchingCubes::EdgeStartCorner(iEdge)]) != IsosurfaceInside(afDistances[CMarchingCubes::EdgeEndCorner(iEdge)]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIsosurfaceCell::FindCrossing(SIsosurfaceCrossing* psDest, CShape* pcShape, int iEdge, float32 fTolerance)
{
	int	iStart;
	int	iEnd;

	iStart = CMarchingCubes::EdgeStartCorner(iEdge);
	iEnd = CMarchingCubes::EdgeEndCorner(iEdge);
	IsosurfaceFindCrossing(psDest, pcShape, &asCorners[iStart], afDistances[iStart], &asCorners[iEnd], afDistances[iEnd], fTolerance);
}

