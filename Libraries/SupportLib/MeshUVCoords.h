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
#ifndef __MESH_UV_COORDS_H__
#define __MESH_UV_COORDS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/GeometricTypes.h"
#include "MeshDefines.h"
#include "MeshDetail.h"


struct SMeshUVFace
{
	int		aiUVs[NUM_FACE_CORNERS];  //If aiUVs[0] == -1 then this face is not textured.
};


typedef CArrayLargeTemplate<SMeshUVFace>	CArrayMeshFaceUV;


class CMeshUVLayer
{
public:
	CArrayLargeFloat32Vec2	mcUVs;
	CArrayMeshFaceUV	mcFaces;  //mcFaces.NumElements == mpcMesh->mcFaces.NumElements
	int					miLayoutWidth;  //When the UVs are a layout (CMeshUnwrap's), the texels 0 to 1 spans: its texture's size.
	int					miLayoutHeight;  //0 when they aren't.

	void	Init(void);
	void	Kill(void);
	bool	Load(CFileReader* pcFile);
	bool	Save(CFileWriter* pcFile);
	int		AddFace(int iUV1, int iUV2, int iUV3);
};


typedef CArrayTemplate<CMeshUVLayer>	CArrayMeshUVLayer;


class CMeshConnectivity;
class CMeshUVCoords : public CMeshDetail
{
CONSTRUCTABLE(CMeshUVCoords)
DESTRUCTABLE(CMeshUVCoords);
public:
	CArrayMeshUVLayer	mcLayers;

	void			Init(void);
	void			Free(void) override;
	void			Class(void) override;
	void			KillUVLayers(void);

	void			Clear(void);

	bool			Load(CObjectReader* pcFile) override;
	bool			Save(CObjectWriter* pcFile) override;

	void			AddFace(void);
	void			RemoveFaces(CArrayLargeInt* paiNewFace);
	int				AddLayer(CMeshConnectivity* pcConn);
	CMeshUVLayer*	EnsureLayerExists(size iLayer, CMeshConnectivity* pcConn);

	int				NumUVs(void);
};


#endif // __MESH_UV_COORDS_H__

