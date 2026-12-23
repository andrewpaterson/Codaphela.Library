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
#include "MeshCylinderEditor.h"


//CMeshCylinderEditor's parameters, in the order its GetSetting takes them.
static const SMeshModifierParameter gasMeshCylinderParameters[] =
{
	{ "Radius",				MMPK_Float,	MMPU_Length,	0.0,	MESH_SHAPE_LARGEST_LENGTH,	1.0,	NULL,	0 },
	{ "Height",				MMPK_Float,	MMPU_Length,	0.0,	MESH_SHAPE_LARGEST_LENGTH,	1.0,	NULL,	0 },
	{ "Height segments",	MMPK_Whole,	MMPU_None,		1.0,	MESH_SHAPE_MOST_SEGMENTS,	5.0,	NULL,	0 },
	{ "Cap segments",		MMPK_Whole,	MMPU_None,		1.0,	MESH_SHAPE_MOST_SEGMENTS,	1.0,	NULL,	0 },
	{ "Sides",				MMPK_Whole,	MMPU_None,		3.0,	MESH_SHAPE_MOST_SEGMENTS,	18.0,	NULL,	0 },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshCylinderEditor::Init(SFloat32Vec3* psZDirection, SFloat32Vec3* psStart, float32 fRadius, float32 fLength, int iWedgeSegments, int iCircleSegments, int iRingSegments)
{
	CMeshConeEditor::Init(psZDirection, psStart, fRadius, fRadius, fLength, iWedgeSegments, iCircleSegments, iCircleSegments, iRingSegments);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshCylinderEditor::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshCylinderParameters) / sizeof(gasMeshCylinderParameters[0]));
	return gasMeshCylinderParameters;
}


SMeshSourceSetting CMeshCylinderEditor::GetSetting(int32 iIndex)
{
	return (iIndex == 0) ? LengthSetting(&mfBottomRadius) : CMeshConeEditor::GetSetting(iIndex + 1);  //It has no second radius.
}


//////////////////////////////////////////////////////////////////////////
//
// Its ends are as wide as each other.
//
//////////////////////////////////////////////////////////////////////////
void CMeshCylinderEditor::WriteParameter(int32 iIndex, float64 fValue)
{
	CMeshConeEditor::WriteParameter(iIndex, fValue);
	mfTopRadius = mfBottomRadius;
}
