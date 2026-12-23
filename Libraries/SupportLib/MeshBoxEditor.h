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
#ifndef __MESH_BOX_EDITOR_H__
#define __MESH_BOX_EDITOR_H__
#include "BaseLib/GeometricTypes.h"
#include "MeshSourceModifier.h"


//A box from msStart along three directions, of faces named 1 to 6.  Its faces are outward when msZDirection is along the
//cross product of the other two.
//
//Its parameters are 3ds Max's Box's: the length, width and height (along y, x and z), then the segments along each.  A length or
//width set is set about the middle of the base, the side at msStart, and a height from it, so the base stays where it is.  None
//is less than MESH_SHAPE_SMALLEST_LENGTH, as a direction of no length has lost which way it was.
class CMeshBoxEditor : public CMeshSourceModifier
{
CONSTRUCTABLE(CMeshBoxEditor);
DESTRUCTABLE(CMeshBoxEditor);
public:
	SFloat32Vec3	msXDirection;
	SFloat32Vec3	msYDirection;
	SFloat32Vec3	msZDirection;
	SFloat32Vec3	msStart;
	int			miXSegments;
	int			miYSegments;
	int			miZSegments;

	void	Init(SFloat32Vec3* psXDirection, SFloat32Vec3* psYDirection, SFloat32Vec3* psZDirection, SFloat32Vec3* psStart, int iXSegments, int iYSegments, int iZSegments);
	void	Class(void) override;

	void	Generate(CMeshEditor* pcMeshEditor) override;

	int		ExpectedFaceChunkSize(void) override;
	int		ExpectedCornerChunkSize(void) override;

	void	AddXStrip(CMeshEditor* pcMeshEditor, int iIndex1, int iIndex2, int iIndex3, int iIndex4, bool bFlipFaces, int iName);
	void	AddXStrip(CMeshEditor* pcMeshEditor, int iIndex1, int iIndex3, bool bFlipFaces, int iName);
	void	AddYStrip(CMeshEditor* pcMeshEditor, int iIndex1, int iIndex2, int iIndex3, int iIndex4, bool bFlipFaces, int iName);
	void	AddYStrip(CMeshEditor* pcMeshEditor, int iIndex1, int iIndex3, bool bFlipFaces, int iName);
	void	AddZStrip(CMeshEditor* pcMeshEditor, int iIndex1, int iIndex2, int iIndex3, int iIndex4, bool bFlipFaces, int iName);
	void	AddZStrip(CMeshEditor* pcMeshEditor, int iIndex1, int iIndex3, bool bFlipFaces, int iName);

protected:
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	float64							ReadParameter(int32 iIndex) override;
	void							WriteParameter(int32 iIndex, float64 fValue) override;
	SFloat32Vec3*					GetDirection(int32 iIndex);
	int*							GetSegments(int32 iIndex);
};


#endif // __MESH_BOX_EDITOR_H__

