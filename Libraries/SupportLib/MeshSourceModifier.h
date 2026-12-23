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
#include "BaseLib/GeometricTypes.h"
#include "MeshModifier.h"


#define MESH_SHAPE_SMALLEST_LENGTH	0.0001	//A length a source modifier's parameter sets is no less.
#define MESH_SHAPE_LARGEST_LENGTH	100000.0  //A panel's limit.
#define MESH_SHAPE_MOST_SEGMENTS	200		//A panel's limit, 3ds Max's.


//A modifier that adds a shape from its own settings to what it is given, so that a stack can add many to one mesh.
//A stack starts from its source, or an empty mesh if it hasn't one (see CMeshModifierStack).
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
	static void	WedgeDirection(SFloat32Vec3* psDest, SFloat32Vec3* psZDirection);
	void		GenerateRevolved(CMeshEditor* pcMeshEditor, SFloat32Vec3* psZDirection, SFloat32Vec3* psStart, float32* pafRadii, float32* pafZs, int* paiFaceNames, int iNumPoints, int iWedgeSegments, bool bFlipFaces);
};


#endif // __MESH_SOURCE_MODIFIER_H__

