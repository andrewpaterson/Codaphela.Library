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
#include "BaseLib/Numbers.h"
#include "Mesh.h"
#include "MeshDetail.h"
#include "MeshDiscEditor.h"
#include "MeshEditor.h"


//CMeshDiscEditor's parameters, in the order its GetSetting takes them.
static const SMeshModifierParameter gasMeshDiscParameters[] =
{
	{ "Radius",				MMPK_Float,	MMPU_Length,	0.0,	MESH_SHAPE_LARGEST_LENGTH,	1.0,	NULL,	0 },
	{ "Cap segments",		MMPK_Whole,	MMPU_None,		1.0,	MESH_SHAPE_MOST_SEGMENTS,	1.0,	NULL,	0 },
	{ "Sides",				MMPK_Whole,	MMPU_None,		3.0,	MESH_SHAPE_MOST_SEGMENTS,	18.0,	NULL,	0 },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshDiscEditor::Init(SFloat32Vec3* psZDirection, SFloat32Vec3* psStart, float32 fInnerRadius, float32 fOuterRadius, int iWedgeSegments, int iCircleSegments)
{
	PreInit();

	msZDirection.Init(psZDirection->x, psZDirection->y, psZDirection->z);
	msZDirection.Normalize();
	msStart.Init(psStart->x, psStart->y, psStart->z);
	miWedgeSegments = iWedgeSegments;
	miCircleSegments = iCircleSegments;
	mfOuterRadius = fOuterRadius;
	mfInnerRadius = fInnerRadius;
	mbFlipFaces = false;
	miFaceName = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshDiscEditor::Class(void)
{
	CMeshSourceModifier::Class();
	U_3Float32(msZDirection);
	U_3Float32(msStart);
	U_Float32(mfInnerRadius);
	U_Float32(mfOuterRadius);
	U_SInt(miWedgeSegments);
	U_SInt(miCircleSegments);
	U_Bool(mbFlipFaces);
	U_SInt(miFaceName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshDiscEditor::SetFlipFaces(bool bFlipFaces)
{
	mbFlipFaces = bFlipFaces;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshDiscEditor::SetFaceName(int iFaceName)
{
	miFaceName = iFaceName;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshDiscEditor::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshDiscParameters) / sizeof(gasMeshDiscParameters[0]));
	return gasMeshDiscParameters;
}


SMeshSourceSetting CMeshDiscEditor::GetSetting(int32 iIndex)
{
	switch (iIndex)
	{
	case 0:		return LengthSetting(&mfOuterRadius);
	case 1:		return SegmentsSetting(&miCircleSegments);
	default:	return SegmentsSetting(&miWedgeSegments);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshDiscEditor::ExpectedFaceChunkSize(void)
{
	int iNumFaces;

	iNumFaces = miWedgeSegments;
	if (miCircleSegments > 1)
	{
		iNumFaces += miWedgeSegments * (miCircleSegments - 1) * 2;
	}
	return iNumFaces;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshDiscEditor::ExpectedCornerChunkSize(void)
{
	int	iNumVerticies;

	iNumVerticies = 1 + miWedgeSegments * miCircleSegments;
	return iNumVerticies;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshDiscEditor::Generate(CMeshEditor* pcMeshEditor)
{
	uint		i;
	uint		j;
	SFloat32Vec3	sDest;
	SFloat32Vec3	sSource;
	SFloat32Vec3	sAcross;
	float32		fWedgeRad;
	float32		fRadius;
	int			iStartPosition;

	fWedgeRad = (N_PI*2.0f) / miWedgeSegments;
	WedgeDirection(&sAcross, &msZDirection);

	iStartPosition = pcMeshEditor->NumCorners();

	pcMeshEditor->AddCorner(&msStart);
	for (j = 0; j < (uint)miCircleSegments; j++)
	{
		fRadius = (mfOuterRadius / miCircleSegments) * (j + 1);
		sSource.Init(&sAcross);
		sSource *= fRadius;
		for (i = 0; i < (uint)miWedgeSegments; i++)
		{
			Float32Vec3RotateAboutNormalisedAxis(&sDest, sSource, fWedgeRad * i, msZDirection);
			sDest.Add(&msStart);
			pcMeshEditor->AddCorner(&sDest);
		}
	}

	for (i = 0; i + 1 < (uint)miWedgeSegments; i++)
	{
		pcMeshEditor->AddFace(iStartPosition + 0, iStartPosition + i + 1, iStartPosition + i + 2, miFaceName, true, true, true, mbFlipFaces);
	}
	pcMeshEditor->AddFace(iStartPosition + 0, iStartPosition + i + 1, iStartPosition + 1, miFaceName, true, true, true, mbFlipFaces);

	for (j = 0; j + 1 < (uint)miCircleSegments; j++)
	{
		for (i = 0; i + 1 < (uint)miWedgeSegments; i++)
		{
			pcMeshEditor->AddQuad(iStartPosition + (j*miWedgeSegments) + (i + 2), iStartPosition + (j*miWedgeSegments) + (i + 1),
				                  iStartPosition + ((j + 1)*miWedgeSegments) + (i + 1), iStartPosition + ((j + 1)*miWedgeSegments) + (i + 2),
								  miFaceName, mbFlipFaces);
		}
		pcMeshEditor->AddQuad(iStartPosition + (j*miWedgeSegments) + (1), iStartPosition + (j*miWedgeSegments) + (i + 1),
			                  iStartPosition + ((j + 1)*miWedgeSegments) + (i + 1), iStartPosition + ((j + 1)*miWedgeSegments) + (1),
			                  miFaceName, mbFlipFaces);
	}
}

