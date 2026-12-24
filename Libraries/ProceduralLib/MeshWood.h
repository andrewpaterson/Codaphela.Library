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
#ifndef __MESH_WOOD_H__
#define __MESH_WOOD_H__
#include "SupportLib/MeshEditor.h"
#include "MeshSheet.h"
#include "ShapeStems.h"


#define MESH_WOOD_STRIPS	4	//Of bark, for tubes of so many thicknesses, each twice the last's.
#define MESH_WOOD_SIDES		32	//The most a tube has round it.


//How stems are made into wood.
struct SMeshWood
{
	float32	fTwig;  //The thinnest strip's radius.
	int32	iSides;  //Round the thickest tube; a thinner has fewer, 3 at least.
	int32	iSolidSlot;  //The slot the solid's faces are of,
	int32	iTubeSlot;  //and the tubes'.
};


//Makes wood round stems (CStems), adding it to a mesh: the thick ones as one solid, its joins smooth (CShapeStems), and the rest as
//tubes.
//
//A tube has a ring of corners at each joint of its stem, joined to the next, and is closed: flat at its foot, which is inside what it
//grows from, and to a point at its end.  Where a stem is thick enough for the solid only part of the way, its tube
//starts where the solid ends, with a ring as wide.
//
//A tube's faces have UVs in the strips' sheet (MakeSheet): once round it is once across the strip nearest its thickness, and along it goes up the
//strip and down again, so nothing jumps however long it is.
//
//Every corner has a normal, the solid's from the shape and a tube's straight out from its axis.
//Design page: Docs/libraries/procedurallib/wood.md
class CMeshWood
{
protected:
	SMeshWood			msWood;
	CMeshEditor*		mpcMeshEditor;
	CArrayFloat32Vec3	masNormals;  //Of the corners it adds, in their order.
	int					miFirstCorner;
	int					miFirstFace;

public:
	void	Init(CMeshEditor* pcMeshEditor, SMeshWood* psWood);
	void	Kill(void);

	void	AddSolid(CShapeStems* pcShape, float32 fSmallest, int32* piStop);
	void	AddTubes(CStems* pcStems, float32 fLeast);  //Of all that the solid of those at least fLeast thick leaves; everything, for 0.
	void	Finish(void);  //Gives the faces it added their corners' normals.

	static Ptr<CMeshSheet>	MakeSheet(ELifetime eLifetime, float32 fTwig);

protected:
	void	AddTube(CStems* pcStems, SStem* psStem, int32 iFrom);
	void	AddRing(SFloat32Vec3* psCentre, SFloat32Vec3* psAcross, SFloat32Vec3* psOther, float32 fRadius, int32 iSides);
	void	AddFoot(int32 iRing, int32 iUV, int32 iSides);  //Of the ring whose first corner is iRing, and first UV iUV.
	void	AddSleeve(int32 iRing, int32 iUV, int32 iSides);
	void	AddTubeFace(int32 iCorner1, int32 iCorner2, int32 iCorner3, int32 iUV1, int32 iUV2, int32 iUV3);
};


#endif // __MESH_WOOD_H__

