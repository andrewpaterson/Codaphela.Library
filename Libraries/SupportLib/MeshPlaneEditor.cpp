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
#include "Mesh.h"
#include "MeshDetail.h"
#include "MeshPlaneEditor.h"
#include "MeshEditor.h"


#define MESH_PLANE_LENGTHS	2	//Its first parameters, its length and its width.


//CMeshPlaneEditor's parameters, in the order its GetSetting takes them.
static const SMeshModifierParameter gasMeshPlaneParameters[] =
{
	{ "Length",				MMPK_Float,	MMPU_Length,	0.0,	MESH_SHAPE_LARGEST_LENGTH,	1.0,	NULL,	0 },
	{ "Width",				MMPK_Float,	MMPU_Length,	0.0,	MESH_SHAPE_LARGEST_LENGTH,	1.0,	NULL,	0 },
	{ "Length segments",	MMPK_Whole,	MMPU_None,		1.0,	MESH_SHAPE_MOST_SEGMENTS,	4.0,	NULL,	0 },
	{ "Width segments",		MMPK_Whole,	MMPU_None,		1.0,	MESH_SHAPE_MOST_SEGMENTS,	4.0,	NULL,	0 },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPlaneEditor::Init(SFloat32Vec3* psXDirection, SFloat32Vec3* psYDirection, SFloat32Vec3* psStart, int iXSegments, int iYSegments)
{
	PreInit();

	msXDirection.Init(psXDirection->x, psXDirection->y, psXDirection->z);
	msYDirection.Init(psYDirection->x, psYDirection->y, psYDirection->z);
	msStart.Init(psStart->x, psStart->y, psStart->z);
	miXSegments = iXSegments;
	miYSegments = iYSegments;
	miXI = 0;
	miXE = 0;
	miYI = 0;
	miYE = 0;
	mbFlipFaces = false;
	miFaceName = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPlaneEditor::Class(void)
{
	CMeshSourceModifier::Class();
	U_3Float32(msXDirection);
	U_3Float32(msYDirection);
	U_3Float32(msStart);
	U_SInt(miXSegments);
	U_SInt(miYSegments);
	U_SInt(miXI);
	U_SInt(miXE);
	U_SInt(miYI);
	U_SInt(miYE);
	U_Bool(mbFlipFaces);
	U_SInt(miFaceName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPlaneEditor::SetXOffsets(int iXStartOffset, int iXEndOffset)
{
	miXI = iXStartOffset;
	miXE = iXEndOffset;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPlaneEditor::SetYOffsets(int iYStartOffset, int iYEndOffset)
{
	miYI = iYStartOffset;
	miYE = iYEndOffset;
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPlaneEditor::SetFlipFaces(bool bFlipFaces)
{
	mbFlipFaces = bFlipFaces;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPlaneEditor::SetFaceName(int iFaceName)
{
	miFaceName = iFaceName;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshPlaneEditor::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshPlaneParameters) / sizeof(gasMeshPlaneParameters[0]));
	return gasMeshPlaneParameters;
}


SMeshSourceSetting CMeshPlaneEditor::GetSetting(int32 iIndex)
{
	switch (iIndex)
	{
	case 2:		return SegmentsSetting(&miYSegments);
	default:	return SegmentsSetting(&miXSegments);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first two are how long its sides are, along y and x, which grow both
// ways from its middle.
//
//////////////////////////////////////////////////////////////////////////
float64 CMeshPlaneEditor::ReadParameter(int32 iIndex)
{
	if (iIndex < MESH_PLANE_LENGTHS)
	{
		return (iIndex == 0) ? msYDirection.Magnitude() : msXDirection.Magnitude();
	}
	return CMeshSourceModifier::ReadParameter(iIndex);
}


void CMeshPlaneEditor::WriteParameter(int32 iIndex, float64 fValue)
{
	if (iIndex < MESH_PLANE_LENGTHS)
	{
		SetDirectionLength((iIndex == 0) ? &msYDirection : &msXDirection, fValue, &msStart);
		return;
	}
	CMeshSourceModifier::WriteParameter(iIndex, fValue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshPlaneEditor::ExpectedFaceChunkSize(void)
{
	int iNumFaces;

	iNumFaces = miXSegments * miYSegments * 2;
	return iNumFaces;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshPlaneEditor::ExpectedCornerChunkSize(void)
{
	int	iNumVerticies;

	iNumVerticies = (miXSegments + 1) * (miYSegments + 1);
	return iNumVerticies;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshPlaneEditor::Generate(CMeshEditor* pcMeshEditor)
{
	int				x;
	int				y;
	SFloat32Vec3	sXFraction;
	SFloat32Vec3	sYFraction;
	int				iBottomLeftCorner;
	int				iBottomRightCorner;
	int				iTopLeftCorner;
	int				iTopRightCorner;
	SFloat32Vec3	sPosition;
	int				iStartPosition;


	sXFraction = msXDirection;
	sXFraction /= (float32)miXSegments;
	sYFraction = msYDirection;
	sYFraction /= (float32)miYSegments;

	iStartPosition = pcMeshEditor->NumCorners();
	for (y = miYI; y < miYSegments - miYE + 1; y++)
	{
		for (x = miXI; x < miXSegments - miXE + 1; x++)
		{
			sPosition = msStart + sXFraction * (float32)x + sYFraction * (float32)y;
			pcMeshEditor->AddCorner(sPosition.x, sPosition.y, sPosition.z);
		}
	}

	for (y = miYI; y < miYSegments - miYE; y++)
	{
		for (x = miXI; x < miXSegments - miXE; x++)
		{
			iBottomLeftCorner = (x - miXI) + (y - miYI) * (miXSegments - miXI - miXE + 1);
			iBottomRightCorner = (x - miXI + 1) + (y - miYI) * (miXSegments - miXI - miXE + 1);
			iTopLeftCorner = (x - miXI) + (y - miYI + 1) * (miXSegments - miXI - miXE + 1);
			iTopRightCorner = (x - miXI + 1) + (y - miYI + 1) * (miXSegments - miXI - miXE + 1);

			pcMeshEditor->AddQuad(iStartPosition + iBottomLeftCorner,
									iStartPosition + iBottomRightCorner,
									iStartPosition + iTopRightCorner,
									iStartPosition + iTopLeftCorner,
									miFaceName,
									mbFlipFaces);
		}
	}
}

