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
#include "IsosurfaceOctree.h"
#include "MeshShapeEditor.h"


//Shares of the shape's size (the radius of a unit sphere), as a panel shows a distance: the defaults are HCP65-Sculpt's.
//The smallest cell's least is where a union of two spheres about a unit across takes half a second to mesh, with the
//centre tolerance a tenth of it (isosurface.md, "What it measured").
static const SMeshModifierParameter gasMeshShapeEditorParameters[] =
{
	{ "Smallest cell",		MMPK_Float,	MMPU_Distance,	MESH_SHAPE_LEAST_CELL,	0.5,	0.05,	NULL,	0 },
	{ "Largest cell",		MMPK_Float,	MMPU_Distance,	0.05,					2.0,	0.8,	NULL,	0 },
	{ "Split angle",		MMPK_Float,	MMPU_Degrees,	1.0,					90.0,	30.0,	NULL,	0 },
	{ "Centre tolerance",	MMPK_Float,	MMPU_Distance,	0.0005,					0.05,	0.005,	NULL,	0 },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshShapeEditor::Init(Ptr<CShape> pShape, float32 fSmallest, float32 fLargest)
{
	PreInit();
	CMeshSourceModifier::Init();
	mpShape = pShape;
	mfSmallest = fSmallest;
	mfLargest = fLargest;
	mfSplitAngle = MESH_SHAPE_SPLIT_ANGLE;
	mfCentreTolerance = fSmallest * 0.1f;
	miSegments = MESH_SHAPE_SEGMENTS;
	miFaceName = 0;
	mpiStop = NULL;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshShapeEditor::Class(void)
{
	CMeshSourceModifier::Class();
	M_Pointer(mpShape);
	U_Float32(mfSmallest);
	U_Float32(mfLargest);
	U_Float32(mfSplitAngle);
	U_Float32(mfCentreTolerance);
	U_SInt(miSegments);
	U_SInt(miFaceName);
	U_Pointer(mpiStop);
}


//////////////////////////////////////////////////////////////////////////
//
// Not known until it's meshed.
//
//////////////////////////////////////////////////////////////////////////
int CMeshShapeEditor::ExpectedFaceChunkSize(void)
{
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshShapeEditor::ExpectedCornerChunkSize(void)
{
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The isosurface's octree covers the shape's bounds and a smallest cell
// more, so the surface is inside it.
//
//////////////////////////////////////////////////////////////////////////
void CMeshShapeEditor::Generate(CMeshEditor* pcMeshEditor)
{
	CIsosurfaceOctree	cOctree;
	SFloat32Bounds		sBounds;
	SFloat32Vec3		sMargin;

	if (mpShape.IsNull())
	{
		return;
	}
	if (mpShape->AddMesh(pcMeshEditor, miSegments))
	{
		return;
	}

	mpShape->GetBounds(&sBounds);
	if (sBounds.IsEmpty() || (sBounds.sMaximum.x >= FLOAT32_BOUNDS_LARGEST) || (sBounds.sMinimum.x <= -FLOAT32_BOUNDS_LARGEST) ||
		(sBounds.sMaximum.y >= FLOAT32_BOUNDS_LARGEST) || (sBounds.sMinimum.y <= -FLOAT32_BOUNDS_LARGEST) ||
		(sBounds.sMaximum.z >= FLOAT32_BOUNDS_LARGEST) || (sBounds.sMinimum.z <= -FLOAT32_BOUNDS_LARGEST) || (mfSmallest <= 0.0f))
	{
		return;
	}
	sMargin.Init(mfSmallest, mfSmallest, mfSmallest);
	sBounds.sMinimum -= sMargin;
	sBounds.sMaximum += sMargin;

	cOctree.Init(&sBounds, mfSmallest, mfLargest, mfSplitAngle, mfCentreTolerance);
	cOctree.SetStop(mpiStop);
	cOctree.Build(&mpShape);
	if (!cOctree.IsStopped())
	{
		cOctree.Generate(pcMeshEditor, &mpShape, miFaceName);
	}
	cOctree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What stops an isosurface early (the class says how); NULL for never.
// It isn't saved, and isn't a change: nothing is meshed again for it.
//
//////////////////////////////////////////////////////////////////////////
void CMeshShapeEditor::SetStop(int32* piStop)
{
	mpiStop = piStop;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshShapeEditor::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshShapeEditorParameters) / sizeof(gasMeshShapeEditorParameters[0]));
	return gasMeshShapeEditorParameters;
}


//////////////////////////////////////////////////////////////////////////
//
// The split angle in degrees; it's kept in radians.
//
//////////////////////////////////////////////////////////////////////////
float64 CMeshShapeEditor::ReadParameter(int32 iIndex)
{
	switch (iIndex)
	{
	case 0:		return mfSmallest;
	case 1:		return mfLargest;
	case 2:		return mfSplitAngle * MESH_MODIFIER_DEGREES;
	default:	return mfCentreTolerance;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshShapeEditor::WriteParameter(int32 iIndex, float64 fValue)
{
	switch (iIndex)
	{
	case 0:		mfSmallest = (float32)fValue;								break;
	case 1:		mfLargest = (float32)fValue;								break;
	case 2:		mfSplitAngle = (float32)(fValue / MESH_MODIFIER_DEGREES);	break;
	default:	mfCentreTolerance = (float32)fValue;						break;
	}
}
