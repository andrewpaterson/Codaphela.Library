/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include "BaseLib/Numbers.h"
#include "MeshEditor.h"
#include "MeshSphereEditor.h"


//CMeshSphereEditor's parameters, in the order its ReadParameter and WriteParameter take them.
static const SMeshModifierParameter gasMeshSphereParameters[] =
{
	{ "Radius",		MMPK_Float,	MMPU_Length,	0.0,	MESH_SHAPE_LARGEST_LENGTH,	1.0,	NULL,	0 },
	{ "Segments",	MMPK_Whole,	MMPU_None,		4.0,	MESH_SHAPE_MOST_SEGMENTS,	32.0,	NULL,	0 },
};


#define MESH_SPHERE_RADIUS			0	//Its first parameter.
#define MESH_SPHERE_LEAST_SEGMENTS	4	//Two bands.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshSphereEditor::Init(SFloat32Vec3* psZDirection, SFloat32Vec3* psCentre, float32 fRadius, int iWedgeSegments, int iRingSegments)
{
	PreInit();

	msZDirection.Init(psZDirection);
	msZDirection.Normalize();
	msCentre.Init(psCentre);
	mfRadius = fRadius;
	miWedgeSegments = iWedgeSegments;
	miRingSegments = iRingSegments;
	mbFlipFaces = false;
	miFaceName = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshSphereEditor::Class(void)
{
	CMeshSourceModifier::Class();
	U_3Float32(msZDirection);
	U_3Float32(msCentre);
	U_Float32(mfRadius);
	U_SInt(miWedgeSegments);
	U_SInt(miRingSegments);
	U_Bool(mbFlipFaces);
	U_SInt(miFaceName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshSphereEditor::SetFlipFaces(bool bFlipFaces)
{
	mbFlipFaces = bFlipFaces;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshSphereEditor::SetFaceName(int iFaceName)
{
	miFaceName = iFaceName;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshSphereEditor::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshSphereParameters) / sizeof(gasMeshSphereParameters[0]));
	return gasMeshSphereParameters;
}


float64 CMeshSphereEditor::ReadParameter(int32 iIndex)
{
	return (iIndex == MESH_SPHERE_RADIUS) ? (float64)mfRadius : (float64)miWedgeSegments;
}


void CMeshSphereEditor::WriteParameter(int32 iIndex, float64 fValue)
{
	if (iIndex == MESH_SPHERE_RADIUS)
	{
		mfRadius = (float32)KeptLength(fValue);
		return;
	}
	miWedgeSegments = (fValue < MESH_SPHERE_LEAST_SEGMENTS) ? MESH_SPHERE_LEAST_SEGMENTS : (int)fValue;
	miRingSegments = miWedgeSegments / 2;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshSphereEditor::ExpectedFaceChunkSize(void)
{
	return miWedgeSegments * (miRingSegments - 1) * 2;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshSphereEditor::ExpectedCornerChunkSize(void)
{
	return 2 + miWedgeSegments * (miRingSegments - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The bands are the same angle each, from pole to pole.
//
//////////////////////////////////////////////////////////////////////////
void CMeshSphereEditor::Generate(CMeshEditor* pcMeshEditor)
{
	float32*	pafRadii;
	float32*	pafZs;
	float32		fRingRad;
	int			k;

	pafRadii = (float32*)malloc(sizeof(float32) * (miRingSegments + 1));
	pafZs = (float32*)malloc(sizeof(float32) * (miRingSegments + 1));
	fRingRad = N_PI / miRingSegments;
	for (k = 0; k <= miRingSegments; k++)
	{
		pafRadii[k] = sinf(fRingRad * k) * mfRadius;
		pafZs[k] = -cosf(fRingRad * k) * mfRadius;
	}
	pafZs[0] = -mfRadius;
	pafZs[miRingSegments] = mfRadius;
	GenerateRound(pcMeshEditor, &msZDirection, &msCentre, pafRadii, pafZs, miRingSegments + 1, miWedgeSegments, miFaceName, mbFlipFaces);
	free(pafZs);
	free(pafRadii);
}

