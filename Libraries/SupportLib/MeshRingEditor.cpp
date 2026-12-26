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
#include "BaseLib/FloatHelper.h"
#include "MeshEditor.h"
#include "MeshRingEditor.h"


//CMeshRingEditor's parameters, in the order its GetSetting takes them.
static const SMeshModifierParameter gasMeshRingParameters[] =
{
	{ "Radius 1",			MMPK_Float,	MMPU_Length,	0.0,	MESH_SHAPE_LARGEST_LENGTH,	1.0,	NULL,	0 },
	{ "Radius 2",			MMPK_Float,	MMPU_Length,	0.0,	MESH_SHAPE_LARGEST_LENGTH,	1.0,	NULL,	0 },
	{ "Height",				MMPK_Float,	MMPU_Length,	0.0,	MESH_SHAPE_LARGEST_LENGTH,	1.0,	NULL,	0 },
	{ "Height segments",	MMPK_Whole,	MMPU_None,		1.0,	MESH_SHAPE_MOST_SEGMENTS,	1.0,	NULL,	0 },
	{ "Sides",				MMPK_Whole,	MMPU_None,		3.0,	MESH_SHAPE_MOST_SEGMENTS,	18.0,	NULL,	0 },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: a cone's fields and a ring's are named alike, but neither is the other and they share no base for them.
void CMeshRingEditor::Init(SFloat32Vec3* psZDirection, SFloat32Vec3* psStart, float32 fTopRadius, float32 fBottomRadius, float32 fLength, int iWedgeSegments, int iRingSegments)
{
	PreInit();

	msZDirection.Init(psZDirection);
	msStart.Init(psStart);
	mfTopRadius = fTopRadius;
	mfBottomRadius = fBottomRadius;
	mfLength = fLength;
	miWedgeSegments = iWedgeSegments;
	miRingSegments = iRingSegments;
	mbFlipFaces = false;
	miFaceName = 0;
	miZI = 0;
	miZE = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: a cone's fields and a ring's are named alike, but neither is the other and they share no base for them.
void CMeshRingEditor::Class(void)
{
	CMeshSourceModifier::Class();
	U_3Float32(msZDirection);
	U_3Float32(msStart);
	U_Float32(mfTopRadius);
	U_Float32(mfBottomRadius);
	U_Float32(mfLength);
	U_SInt(miWedgeSegments);
	U_SInt(miRingSegments);
	U_Bool(mbFlipFaces);
	U_SInt(miFaceName);
	U_SInt(miZI);
	U_SInt(miZE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshRingEditor::SetFlipFaces(bool bFlipFaces)
{
	mbFlipFaces = bFlipFaces;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshRingEditor::SetFaceName(int iFaceName)
{
	miFaceName = iFaceName;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshRingEditor::SetZOffsets(int iZStartOffset, int iZEndOffset)
{
	miZI = iZStartOffset;
	miZE = iZEndOffset;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshRingEditor::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshRingParameters) / sizeof(gasMeshRingParameters[0]));
	return gasMeshRingParameters;
}


//noinspection NearDuplicate: a list of its own fields, of its own parameters' order.
SMeshSourceSetting CMeshRingEditor::GetSetting(int32 iIndex)
{
	//noinspection DuplicatedCode: a list of its own fields, of its own parameters' order.
	switch (iIndex)
	{
	case 0:		return LengthSetting(&mfBottomRadius);
	case 1:		return LengthSetting(&mfTopRadius);
	case 2:		return LengthSetting(&mfLength);
	case 3:		return SegmentsSetting(&miRingSegments, 1);
	default:	return SegmentsSetting(&miWedgeSegments);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshRingEditor::ExpectedFaceChunkSize(void)
{
	int iNumFaces;

	iNumFaces = miWedgeSegments * (miRingSegments - 1 - miZI - miZE) * 2;
	return iNumFaces;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshRingEditor::ExpectedCornerChunkSize(void)
{
	int	iNumVerticies;

	iNumVerticies = miWedgeSegments * (miRingSegments - miZI - miZE);
	return iNumVerticies;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshRingEditor::Generate(CMeshEditor* pcMeshEditor)
{
	uint		i;
	int			z;
	SFloat32Vec3	sDest;
	SFloat32Vec3	sSource;
	SFloat32Vec3	sAcross;
	float32		fWedgeRad;
	float32		fRadius;
	float32		f;
	float32		fZ;
	SFloat32Vec3	sRingCenter;
	int			iStartPosition;
	int			iZOffset0;
	int			iZOffset1;

	iStartPosition = pcMeshEditor->NumCorners();

	fWedgeRad = (N_PI*2.0f) / miWedgeSegments;
	WedgeDirection(&sAcross, &msZDirection);

	for (z = miZI; z < miRingSegments - miZE; z++)
	{
		f = (float32)z / (float32)(miRingSegments - 1);
		fRadius = InterpolateFloat(mfBottomRadius, mfTopRadius, f);
		fZ = mfLength * f;

		sSource.Init(&sAcross);
		sSource *= fRadius;
		for (i = 0; i < (uint)miWedgeSegments; i++)
		{
			Float32Vec3RotateAboutNormalisedAxis(&sDest, sSource, fWedgeRad * i, msZDirection);
			sDest.Add(&msStart);
			sRingCenter.Init(&msZDirection);
			sRingCenter *= fZ;
			sDest.Add(&sRingCenter);
			pcMeshEditor->AddCorner(&sDest);
		}
	}

	for (z = miZI; z < miRingSegments - 1 - miZE; z++)
	{
		iZOffset0 = (z - miZI);
		iZOffset1 = iZOffset0 + 1;
		AddZStrip(pcMeshEditor, iStartPosition + (iZOffset0 * miWedgeSegments), iStartPosition + (iZOffset1 * miWedgeSegments), !mbFlipFaces);
	}
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshRingEditor::AddZStrip(CMeshEditor* pcMeshEditor, int iStartPosition1, int iStartPosition2, bool bFlipFaces)
{
	uint	i;

	for (i = 0; i + 1 < (uint)miWedgeSegments; i++)
	{
		pcMeshEditor->AddQuad(iStartPosition1 + i + 1, iStartPosition1 + i, iStartPosition2 + i, iStartPosition2 + i + 1, miFaceName, bFlipFaces);
	}
	pcMeshEditor->AddQuad(iStartPosition1, iStartPosition1 + i, iStartPosition2 + i, iStartPosition2, miFaceName, bFlipFaces);
}
