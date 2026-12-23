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
#ifndef __MESH_SOURCE_MODIFIER_H__
#define __MESH_SOURCE_MODIFIER_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Float32Vec2.h"
#include "BaseLib/GeometricTypes.h"
#include "MeshModifier.h"


#define MESH_SHAPE_SMALLEST_LENGTH	0.0001	//A length a source modifier's parameter sets is no less.
#define MESH_SHAPE_LARGEST_LENGTH	100000.0  //A panel's limit.
#define MESH_SHAPE_MOST_SEGMENTS	200		//A panel's limit, 3ds Max's.


//What one of a source modifier's parameters sets: a length, or a number of segments, which is iMore less than what's kept
//(a wall of one segment has two rings of corners).
struct SMeshSourceSetting
{
	float32*	pfLength;  //NULL for segments.
	int*		piSegments;
	int			iMore;
};


//A round shape's outline from pole to pole: each point's radius (x) and how far along the axis it is (y).
typedef CArrayTemplate<SFloat32Vec2>	CMeshRoundProfile;


//A modifier that adds a shape from its own settings to what it is given, so that a stack can add many to one mesh.
//A stack starts from its source, or an empty mesh if it hasn't one (see CMeshModifierStack).
//
//Each describes its settings as its parameters, 3ds Max's names for them, and says where each is kept (GetSetting).  A length is
//kept to MESH_SHAPE_SMALLEST_LENGTH and up, and a number of segments to the least its parameter has.
class CMeshEditor;
class CMeshSourceModifier : public CMeshModifier
{
CONSTRUCTABLE(CMeshSourceModifier);
public:
	void		Class(void) override;
	virtual int	ExpectedFaceChunkSize(void) =0;
	virtual int	ExpectedCornerChunkSize(void) =0;

	virtual void	Generate(CMeshEditor* pcMeshEditor) =0;

	Ptr<CMesh>	Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override;

protected:
	virtual SMeshSourceSetting	GetSetting(int32 iIndex);
	float64						ReadParameter(int32 iIndex) override;
	void						WriteParameter(int32 iIndex, float64 fValue) override;
	static SMeshSourceSetting	LengthSetting(float32* pfLength);
	static SMeshSourceSetting	SegmentsSetting(int* piSegments, int iMore = 0);
	static float64				KeptLength(float64 fLength);
	static void					SetDirectionLength(SFloat32Vec3* psDirection, float64 fLength, SFloat32Vec3* psStart = NULL);

	static void	WedgeDirection(SFloat32Vec3* psDest, SFloat32Vec3* psZDirection);
	void		GenerateRevolved(CMeshEditor* pcMeshEditor, SFloat32Vec3* psZDirection, SFloat32Vec3* psStart, float32* pafRadii, float32* pafZs, int* paiFaceNames, int iNumPoints, int iWedgeSegments, bool bFlipFaces);
	void		GenerateRound(CMeshEditor* pcMeshEditor, SFloat32Vec3* psZDirection, SFloat32Vec3* psStart, CMeshRoundProfile* pcProfile, int iWedgeSegments, int iFaceName, bool bFlipFaces);
};


#endif // __MESH_SOURCE_MODIFIER_H__

