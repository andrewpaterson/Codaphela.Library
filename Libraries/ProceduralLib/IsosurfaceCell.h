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
#ifndef __ISOSURFACE_CELL_H__
#define __ISOSURFACE_CELL_H__
#include "SupportLib/Shape.h"
#include "IsosurfaceGrid.h"
#include "MarchingCubes.h"


//A cube by itself, where its corners are and a shape's distance at each: the octree's, whose cells are of many sizes (a grid keeps
//its cells' corners and crossings, shared).  Its corners and edges are numbered as marching cubes' are.
struct SIsosurfaceCell
{
	SFloat32Vec3	asCorners[MARCHING_CUBES_CORNERS];
	float32			afDistances[MARCHING_CUBES_CORNERS];

	void	Measure(CShape* pcShape);  //The distances, from the corners.
	float32	GetAverageDistance(void);
	bool	IsCrossed(int iEdge);
	void	FindCrossing(SIsosurfaceCrossing* psDest, CShape* pcShape, int iEdge, float32 fTolerance);  //On an edge that's crossed.
};


#endif // __ISOSURFACE_CELL_H__

