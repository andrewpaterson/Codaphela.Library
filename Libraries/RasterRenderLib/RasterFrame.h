/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RasterRenderLib

Codaphela RasterRenderLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RasterRenderLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RasterRenderLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __RASTER_FRAME_H__
#define __RASTER_FRAME_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Float4x4.h"
#include "BaseLib/HashSetTemplate.h"
#include "BaseLib/IndexedGeneral.h"
#include "StandardLib/Array.h"
#include "SupportLib/Camera.h"
#include "SupportLib/Material.h"
#include "SupportLib/VirtualTexture.h"
#include "RasterLib/Rasteriser.h"
#include "RasterLib/RasterVirtual.h"
#include "RenderLib/RenderLines.h"
#include "RenderLib/RenderScene.h"
#include "RenderLib/RenderShading.h"


class CInstance;
class CInstanceMesh;


//A skinned instance mesh's own vertices, kept from one frame to the next.  It's found by the instance mesh's object index,
//so the frame doesn't keep the instance mesh, and one that's gone can't be taken for another.  It goes in a frame that
//doesn't draw it.  bMirrorReported is whether a bone mirroring has been logged for it.
struct SRasterFramePosed
{
	OIndex			oiInstanceMesh;
	CRasterPosed*	pcPosed;
	bool			bMirrorReported;
	bool			bUsed;
};


typedef CArrayTemplate<SRasterInstance>		CArrayRasterInstance;
typedef CHashSetTemplate<CRasterMesh*>		CHashSetRasterMesh;
typedef CArrayTemplate<SRasterFramePosed>	CArrayRasterFramePosed;
typedef CArrayTemplate<SRasterBone>			CArrayRasterBone;


#define RASTER_FRAME_VIRTUAL_SLOTS		32
#define RASTER_FRAME_PAGES_A_FRAME		16
#define RASTER_FRAME_MOST_REQUESTS		64	//Pages baking in the background at once.


//A frame of a scene as the raster renderer draws it, made by Extract from a CRenderScene whose renderer is a CRasterRenderer,
//after Extract updates the render scene.
//
//Each rigid mesh of each instance is an SRasterInstance placed by its connection's world matrix, at the renderer's scale.  Its
//axes are the matrix's, scale, mirror and all, and its light axes their rotation alone.  The frame holds the raster meshes its
//instances point at, so that they stay while they're drawn.
//
//A skinned mesh is posed by the frame, each of its matrices being its inverse matrix times the world matrix of the instance
//mesh's connection for it, placed as a rigid mesh would be.  Its instance has the posed vertices, and no axes of its own.  It
//isn't drawn if a connection is missing, which binding it logged (CInstanceMesh::BindBones), or if a matrix mirrors, which is
//an error logged the first frame it happens, and not again while the instance mesh is drawn or tried.  A skin its raster mesh
//couldn't take isn't drawn.
//
//The camera is the scene camera, if there is one.  It's set from it when the scene camera moves, with the eye where the scene
//camera is and the point it turns around in front of it: as far as the middle of what's drawn the first time, and as far as
//it was after.  The viewer's controls then move it (GetCamera), and the next Extract writes where it is back into the scene
//camera's connection.  The scene's field of view is across, and makes the focal length for the target's width.  Its near
//plane (mfNear, at the renderer's scale) is how near the eye a vertex may be and be drawn (CRasterCamera::SetNearDistance,
//at least RASTER_MIN_NEAR_DISTANCE); a camera with none keeps the rasteriser's RASTER_NEAR_DISTANCE.
//
//The rasteriser's lights are the scene's: ambient lights add up to its ambient, directional lights are far away, and omni and
//spot lights are point lights, a spot's cone not being used yet.  A light's amount is its intensity times its colour's
//brightness, of the most a shade can be.  A scene with no lights keeps the light the rasteriser has always had.
//
//A scene with a virtual texture (CScene::mpVirtualTexture, SupportLib's unwrapping.md) is drawn from a page cache the frame
//keeps (CRasterVirtual, miVirtualSlots pages a side, 32 unless SetVirtualCache says: 4,096 texels), which starts with the
//last level's page.  After each frame the pages it wanted and the cache hasn't are loaded, the coarsest first, at most
//miPagesAFrame of them (GetPage: read from the database if stored, else baked), and each is let go as soon as it's in the
//cache.  With jobs baking in the background (CVirtualTexture::SetJobs, D6), a page never baked is asked for rather than
//baked (at most RASTER_FRAME_MOST_REQUESTS at once) and put in the cache after the frame it's done by, so no frame waits for
//a bake; only the last level's page, which every frame needs, is baked at once.
//
//The lines it's given (SetLines, NULL for none) are drawn after the scene as ribbons facing the eye (CRenderLines), those on top
//once the depths are cleared.
//
//SetShading says how it draws its meshes: with no lights, as wireframes, or with their edges (SRenderShading).  Particles and lines
//are drawn the same in each.
class CRasterFrame : public CObject
{
CONSTRUCTABLE(CRasterFrame);
DESTRUCTABLE(CRasterFrame);
protected:
	Ptr<CRenderScene>		mpRenderScene;
	Ptr<CCamera>			mpCamera;
	CArrayRasterInstance	masInstances;
	CArray<CRasterMesh>		mapMeshes;
	CHashSetRasterMesh		mcHeld;  //Those of them that are the scene's, each held once however many instances it has: a Ptr for each of ten thousand took most of a frame.
	CArrayRasterFramePosed	masPosed;
	CArrayFloat4x4			masPalette;  //The skinned mesh being posed's matrices,
	CArrayRasterBone		masBones;  //and them as the rasteriser has them.
	CRasterCamera			mcCamera;
	SFloat4x4				msCameraWorld;  //The scene camera's world matrix when the camera last matched it.
	size					muiCameraChanges;  //The camera's changes when it last matched the scene camera.
	bool					mbCameraSet;
	bool					mbPoseRotations;  //This frame poses its bumped meshes' rotations too (the renderer's bumps aren't REB_None).
	Ptr<CMaterial>			mpParticleDisc;  //What particles with no material of their own are drawn with, made when first needed.
	CRasterVirtual			mcVirtual;  //The scene's virtual texture's page cache, made when first drawn from.
	bool					mbVirtual;
	int32					miVirtualSlots;  //The cache's slots a side (pages), RASTER_FRAME_VIRTUAL_SLOTS unless set.
	int32					miPagesAFrame;  //The most pages loaded after a frame.
	size					muiPagesLoaded;  //Since Init.
	CBC7Encoder*			mpcEncoder;  //For pages baked: made when first needed.
	Ptr<CArrayRenderLines>	mpLines;  //What it draws over the scene, whoever draws it's.
	CArray<CRasterMesh>		mapLineMeshes;  //Each of those's ribbons this frame.
	CArrayRasterInstance	masTop;  //The ones on top, drawn after everything else.
	CArrayFloat32Vec3		masLineCorners;
	CArrayRenderColour		mauiLineColours;
	SRenderShading			msShading;

public:
	void				Init(Ptr<CRenderScene> pRenderScene, Ptr<CCamera> pCamera);
	void				Class(void) override;
	void				Free(void) override;

	void				Extract(CRasteriser* pcRasteriser, int32 iWidth, int32 iHeight);
	void				Draw(CRasteriser* pcRasteriser, CRasterTarget* pcTarget);
	void				SetVirtualCache(int32 iSlots, int32 iPagesAFrame);
	void				SetLines(Ptr<CArrayRenderLines> pLines);
	void				SetShading(SRenderShading* psShading);
	CRasterVirtual*		GetVirtual(void);
	size				NumPagesLoaded(void) const;

	CRasterCamera*		GetCamera(void);
	Ptr<CRenderScene>	GetRenderScene(void) const;
	SRasterInstance*	GetInstances(void) const;
	size				NumInstances(void) const;

protected:
	void				ExtractInstances(int32 iScale);
	void				Hold(Ptr<CRasterMesh>& pRasterMesh);
	void				Shade(SRasterInstance* psInstance, CInstanceMesh* pcInstanceMesh);
	void				ExtractParticles(int32 iWidth, int32 iScale);
	void				ExtractLines(int32 iWidth, int32 iHeight, int32 iScale);
	void				MakeLineMesh(CRasterMesh* pcRasterMesh, int32 iScale);
	bool				ExtractPosed(CInstance* pcInstance, CInstanceMesh* pcInstanceMesh, CRasterMesh* pcRasterMesh, int32 iScale);
	SRasterFramePosed*	GetPosed(OIndex oiInstanceMesh);
	void				ReleaseUnusedPosed(void);
	void				ReleasePosed(SRasterFramePosed* psPosed);
	void				ExtractCamera(int32 iWidth, int32 iScale);
	void				SetCameraFromScene(SFloat4x4* psWorld, int32 iScale);
	void				WriteCamera(int32 iScale);
	void				ExtractLights(CRasterLights* pcLights, int32 iScale);
	int32				FindPivotDistance(SFloat32Vec3* psEye);
	bool				PrepareVirtual(CRasteriser* pcRasteriser);
	void				LoadPage(CVirtualTexture* pcTexture, int32 iLevel, int32 iX, int32 iY);
	void				LoadWanted(CRasteriser* pcRasteriser);
	void				AddPage(CVirtualPage* pcPage);
};


#endif // __RASTER_FRAME_H__

