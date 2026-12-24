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
#ifndef __MESH_ROCK_H__
#define __MESH_ROCK_H__
#include "MeshGenerator.h"


//A rock's settings, in its table's order.  A holder keeps them by number: a new one goes at the end.
enum EMeshRockSetting
{
	MRS_Radius,
	MRS_Flatness,
	MRS_Cuts,
	MRS_Sharpness,
	MRS_Roughness,
	MRS_RoughSize,
	MRS_Detail,  //How many of the smallest cells it's meshed with are across it.
	MRS_Seed,

	MRS_NumSettings,
};


//A rock: a block with planes cut off it at random, roughened (CShapeRock), and meshed as an isosurface.  Its cells are shares of its
//size, so a pebble and a boulder of the same settings have as many faces.
//Design page: Docs/libraries/procedurallib/generators.md
class CMeshRock : public CMeshGenerator
{
CONSTRUCTABLE(CMeshRock);
public:
	void		Class(void) override;

	void		Generate(CMeshEditor* pcMeshEditor) override;
	Ptr<CShape>	MakeShape(ELifetime eLifetime) override;

protected:
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	float32		SmallestCell(void);
};


#endif // __MESH_ROCK_H__

