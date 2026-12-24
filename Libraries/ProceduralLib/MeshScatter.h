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
#ifndef __MESH_SCATTER_H__
#define __MESH_SCATTER_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Float4x4.h"
#include "MeshGenerator.h"


//A scatter's settings, in its table's order.  A holder keeps them by number: a new one goes at the end.
enum EMeshScatterSetting
{
	MSS_Number,
	MSS_Seed,
	MSS_Apart,  //The least distance between two copies.
	MSS_Size,
	MSS_SizeVaries,
	MSS_Turn,
	MSS_Lean,
	MSS_Along,  //0 they stand straight up, 1 straight out of the surface.
	MSS_Flattest,  //Degrees: they're where the surface slopes from this
	MSS_Steepest,  //to this, 180 being the underside of something.
	MSS_Lowest,
	MSS_Highest,
	MSS_Clump,
	MSS_ClumpSize,

	MSS_NumSettings,
};


//Where a copy is.
struct SScatterPlace
{
	SFloat4x4	sPlace;  //In the scatter's space: how the copy is sized and turned, and the point of the surface it's on.
	float32		fWhich;  //From 0 up to, but never, 1: which of the things copied it's of, as a share of a list of them.
};


typedef CArrayTemplate<SScatterPlace>	CArrayScatterPlaces;


//Copies of something spread over a surface: trees on a hill, pebbles on a rock.  It finds where they go (Scatter) and makes no mesh, so
//its own is empty: whoever holds what's copied draws it at each place.  It's a generator for its table of settings, its seed and its
//stop.
//
//Points are thrown at the surface one after another, as many to a unit of area everywhere, and one is kept if the settings and
//the texture allow it there and it's not too near one kept before.  It goes on until there are as many as the
//settings ask for, or it has thrown so many for each: a surface with no more room has fewer.  So a greater number
//leaves those there were where they are.
//
//Up is y, and a height is from the scatter's own origin.
//Design page: Docs/libraries/procedurallib/scatter.md
class CMeshScatter : public CMeshGenerator
{
CONSTRUCTABLE(CMeshScatter);
public:
	void	Class(void) override;

	void	Generate(CMeshEditor* pcMeshEditor) override;
	bool	Scatter(CMesh* pcSurface, SFloat4x4* psPlace, CSolidTexture* pcTexture, CArrayScatterPlaces* pasDest);  //False if stopped.

protected:
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	bool	IsAllowed(SFloat32Vec3* psPosition, int32 iThrow);
	void	PlaceAt(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, int32 iThrow, SScatterPlace* psDest);
};


#endif // __MESH_SCATTER_H__

