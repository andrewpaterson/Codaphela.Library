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
#ifndef __MESH_FLOWERS_H__
#define __MESH_FLOWERS_H__
#include "MeshLeaves.h"


//The rows of a generator's table that say what its flowers are like, for one that has flowers (GetMeshFlowerSettings).  Their size is in
//what the generator measures a leaf's by.
#define MESH_FLOWER_PARAMETERS \
	{ "Flower size",	MMPK_Float,	MMPU_None,		0.01,	5.0,						0.25,	NULL,	0 }, \
	{ "Petals",			MMPK_Whole,	MMPU_None,		1.0,	40.0,						5.0,	NULL,	0,	true }, \
	{ "Petal rings",	MMPK_Whole,	MMPU_None,		1.0,	8.0,						1.0,	NULL,	0,	true }, \
	{ "Petals open",	MMPK_Float,	MMPU_Degrees,	0.0,	150.0,						70.0,	NULL,	0,	true }, \
	{ "Inner open",		MMPK_Float,	MMPU_Degrees,	0.0,	150.0,						30.0,	NULL,	0,	true }, \
	{ "Inner size",		MMPK_Float,	MMPU_None,		0.05,	1.5,						0.6,	NULL,	0,	true }, \
	{ "Centre",			MMPK_Float,	MMPU_None,		0.0,	0.9,						0.2,	NULL,	0,	true }, \
	{ "Petal width",	MMPK_Float,	MMPU_None,		0.02,	2.0,						0.6,	NULL,	0,	true }, \
	{ "Petal widest",	MMPK_Float,	MMPU_None,		0.1,	0.9,						0.6,	NULL,	0,	true }, \
	{ "Petal pointed",	MMPK_Float,	MMPU_None,		0.3,	4.0,						0.7,	NULL,	0,	true }, \
	{ "Petal fold",		MMPK_Float,	MMPU_Degrees,	0.0,	80.0,						10.0,	NULL,	0,	true }, \
	{ "Petal curl",		MMPK_Float,	MMPU_Degrees,	-180.0,	180.0,						20.0,	NULL,	0,	true }, \
	{ "Petal rows",		MMPK_Whole,	MMPU_None,		2.0,	16.0,						3.0,	NULL,	0,	true }, \
	{ "Flower faces",	MMPK_Whole,	MMPU_None,		0.0,	1000000.0,					100000.0,	NULL,	0,	true },


//Where each of MESH_FLOWER_PARAMETERS is, from the first.
enum EMeshFlowerSetting
{
	MFS_Size,
	MFS_Petals,
	MFS_Rings,
	MFS_Open,
	MFS_InnerOpen,
	MFS_InnerSize,
	MFS_Centre,
	MFS_Width,
	MFS_Widest,
	MFS_Point,
	MFS_Fold,
	MFS_Curl,
	MFS_Rows,
	MFS_Faces,

	MFS_NumSettings,
};


//A flower: rings of petals round a centre.  Lengths are in a petal's of the outer ring, and angles in radians.
struct SFlower
{
	int32	iPetals;  //In each ring.
	int32	iRings;
	float32	fOpen;  //How far from the way the flower faces the outer ring's petals lean,
	float32	fInnerOpen;  //and the inner one's.  Those between are between.
	float32	fInnerSize;  //How long the inner one's are.
	float32	fCentre;  //The centre's radius, 0 for none.
	SLeaf	sPetal;
};


//Adds flowers to a mesh.  A petal is a leaf (CMeshLeaves) of another shape, whose foot is on the centre's edge, and a ring's petals are
//between the last ring's.  Where many are crowded they may pass through each other.  A flower's length (SMeshLeaf::fSize) is an outer petal's, and
//it faces the way it goes (SMeshLeaf::sAlong).
//
//The petals share a sheet as leaves do, and the centres one of their own (MakeCentreSheet), so each may have its own material.  A centre is a low
//dome, closed underneath.  Its sheet is where its texture is read: a disc of radius 1 about the origin, facing z.
//Design page: Docs/libraries/procedurallib/leaves.md
class CMeshFlowers : public CMeshFoliage
{
protected:
	SFlower		msFlower;
	CMeshLeaves	mcPetals;
	int32		miCentreUVs;  //Where a centre's corners' UVs start.
	int32		miPetalSheet;  //The materials its faces are given.
	int32		miCentreSheet;

public:
	void					Init(CMeshPart* pcPart, SFlower* psFlower, uint32 uiSeed, int32 iPetalSheet, int32 iCentreSheet);
	void					Kill(void);

	void					AddLeaf(SMeshLeaf* psPlace) override;
	int32					NumLeafFaces(void) override;

	static Ptr<CMeshSheet>	MakeCentreSheet(ELifetime eLifetime);
	static int32			NumFlowerFaces(SFlower* psFlower, uint32 uiSeed);  //What one adds, before there are any.

protected:
	void					AddRing(SMeshLeaf* psPlace, SFloat32Vec3* psSide, int32 iRing);
	void					AddCentre(SMeshLeaf* psPlace, SFloat32Vec3* psSide);
	static void				AddCentreUVs(CMesh* pcMesh);
	static void				GetCentreCorner(SFloat32Vec3* psPosition, int32 iCorner);
	static void				GetCentreFace(int32* piCorners, int32 iFace);
};


void	GetMeshFlowerSettings(SFlower* psFlower, CMeshGenerator* pcGenerator, int32 iFirst);  //From its settings from iFirst on, MESH_FLOWER_PARAMETERS.


#endif // __MESH_FLOWERS_H__

