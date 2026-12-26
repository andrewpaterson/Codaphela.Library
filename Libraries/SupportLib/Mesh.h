#ifndef __MESH_H__
#define __MESH_H__
/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2009 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MeshLib

Codaphela MeshLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MeshLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MeshLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/ArrayBit.h"
#include "BaseLib/Float64Vec3.h"
#include "StandardLib/Object.h"
#include "MeshFaceReturn.h"
#include "MeshPositions.h"
#include "MeshConnectivity.h"
#include "MeshNormals.h"
#include "MeshUVCoords.h"
#include "MeshSkin.h"
#include "MeshMaterials.h"
#include "MeshColours.h"
#include "MeshPolygons.h"
#include "MeshSmoothing.h"


//A mesh is right handed with y up and -z forward, as a scene file is (SceneFileGeneral.h).  Readers of other conventions
//turn what they read to it (the VRML reader turns KiCad's z up).
//Design page: Docs/libraries/supportlib/scenes.md
class CMesh : public CObject
{
CONSTRUCTABLE(CMesh);
DESTRUCTABLE(CMesh);
protected:
	CMeshPositions		mcPositions;
	CMeshConnectivity	mcConnectivity;

public:
	CMeshNormals		mcNormals;
	CMeshUVCoords		mcUVs;
	CMeshMaterials		mcMaterials;
	CMeshColours		mcColours;
	CMeshSkin			mcSkin;
	CMeshPolygons		mcPolygons;  //Only built by a CMeshEditor's AddFace.
	CMeshSmoothing		mcSmoothing;

	void			Init(void);
	void			Free(void) override;
	void			Class(void) override;

	bool			Load(CObjectReader* pcFile) override;
	bool			Save(CObjectWriter* pcFile) override;

	int				NumCorners(void) const;
	int				NumFaces(void) const;
	int				NumEdges(void);
	int				TestNumPositions(void);  //For testing.  NumCorners should always be equal to NumPositions.

	int				FaceChunkSize(void);
	int				CornerChunkSize(void);
	int				TestPositionChunkSize(void);

	SFloat32Vec3*	GetPosition(int iIndex);
	CMeshCorner*	GetCorner(int iIndex);
	CMeshEdge*		GetEdge(int iIndex);
	CMeshFace*		GetFace(int iIndex);
	int*			GetFaceCorners(int iIndex);  //Doesn't generate the mesh's connectivity, GetFace does.
	void			GetFaceCross(int iIndex, SFloat64Vec3* psCross);  //Along the face's normal and twice its area long, from its positions in 64 bits.
	int				GetFaceName(int iIndex);
	void			SetFaceName(int iIndex, int iName);

	void			ClearConnectivity(void);

	void			CopyFrom(CMesh* pcSource);  //Into an empty mesh.  It keeps everything.
	void			CopyDetailsFrom(CMesh* pcSource);  //Normals, colours, UVs, materials and skin of the faces and corners it already has from pcSource.
	void			CopyUVsFrom(CMesh* pcSource);  //Of pcSource's faces, which it has as its first.
	void			CopyMaterialsFrom(CMesh* pcSource);  //The same.
	void			CopySkinFrom(CMesh* pcSource);  //Of pcSource's corners, which it has as its first.  Its others have none.

	void			AddCorner(float32 x, float32 y, float32 z);
	void			AddCorner(SFloat32Vec3* psPosition);

	CMFRet			AddFace(int iCorner1, int iCorner2, int iCorner3);
	CMFRet			AddQuad(int iCorner1, int iCorner2, int iCorner3, int iCorner4);  //Cut 2 to 4, or 1 to 3 where it's concave or that folds less.
	CMFRet			AddPolygon(CArrayInt* paiCorners);  //More than 4 corners are cut by CutMeshPolygon, and overflow what's returned.

	//Removing faces keeps every detail in step: the faces after one move down.  paiNewFace, if given, gets each old face's new
	//index, or -1 for one removed.  A polygon left in pieces is split into polygons of the same name.
	void			RemoveFace(int iFace, CArrayLargeInt* paiNewFace = NULL);
	void			RemoveFaces(CArrayInt* paiFaces, CArrayLargeInt* paiNewFace = NULL);

	//Removes every face using the corner, leaving the hole, then the corner: the corners after it move down one.
	void			RemoveCorner(int iCorner, CArrayLargeInt* paiNewFace = NULL);

	//Set puts positions at a place, Move moves them by an offset.  SetPositions puts the first listed position at psPosition
	//and moves the others as far, so they keep their shape.  A position listed twice moves once.  The flat normals of the
	//faces they touch are made again, and with smoothing groups in use the corner normals too.
	void			SetPosition(int iPosition, SFloat32Vec3* psPosition);
	void			SetPositions(CArrayInt* paiPositions, SFloat32Vec3* psPosition);
	void			MovePosition(int iPosition, SFloat32Vec3* psOffset);
	void			MovePositions(CArrayInt* paiPositions, SFloat32Vec3* psOffset);
	void			SetAllPositions(SFloat32Vec3* pasPositions);  //Every position at once, NumCorners of them.
	void			Scale(float32 fScale);  //Every position, by more than 0.  Normals don't change, and neither do a skin's matrices yet.

	void			AddUV(float32 u, float32 v, size iLayer = 0);
	void			AddNormal(float32 x, float32 y, float32 z);

	void			Dump(void) override;

	CMeshConnectivity*	GetConnectivity(void);

protected:
	void	PrivateInit(void);
	void	RemoveFacesAndCorner(CArrayLargeInt* paiNewFace, int iRemovedCorner);
	void	PositionsMoved(CArrayBit* pabMoved);
};


#endif // __MESH_H__

