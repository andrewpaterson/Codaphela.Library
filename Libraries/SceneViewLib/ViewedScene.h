/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SceneViewLib

Codaphela SceneViewLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SceneViewLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SceneViewLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __VIEWED_SCENE_H__
#define __VIEWED_SCENE_H__
#include "BaseLib/Chars.h"
#include "RasterRenderLib/RasterRenderFactory.h"
#include "RasterLib/Rasteriser.h"
#include "RenderLib/RenderScene.h"
#include "StandardLib/ArrayWeakObject.h"
#include "SupportLib/AnimationPlayer.h"
#include "SupportLib/Scene.h"
#include "SupportLib/ScenePick.h"
#include "VulkanLib/VulkanRenderFactory.h"
#include "VulkanLib/VulkanRenderer.h"
#include "WindowLib/ComponentEvent.h"


class CSceneCanvasDraw;


//Design page: Docs/libraries/supportlib/scenes.md
//
//A scene as one view or several look at it (CSceneCanvasDraw, each with its own camera, lines and history): the renderers and what
//they've made of its meshes, once for all the views, where it is and how far it goes, what was picked in it and its
//animations.  A draw given none makes its own; one that's to look at the same scene as another is given that one's
//(CSceneCanvasDraw::GetViewed).  The views are held weakly, so one closed just goes.
//
//It's drawn with Vulkan or by the raster renderer, the same one in every view (SwitchRenderer).  With no device that has
//Vulkan 1.3, or told not to (UseVulkan), it's the rasteriser.  The Vulkan renderer is made on the window's device
//(SetVulkanDevice), or moved to the one of the canvas it's to draw into (UseDevice).
//
//The animations loop.  They're moved on by a view about to be drawn that has already shown the pose they're in (Advance), so
//views drawn one after another show one pose.
//
//SetScene draws a scene made rather than read; SceneChanged says it changed.  Its bounds, GetCentre and GetRadius, are as
//they were last found: FindBounds finds them again if it has changed.  Bounds and picks ask the scene's editors for their outputs,
//except one whoever makes its mesh has given ready to pick (SetMade): give it beside SetCooked, for the same mesh, and NULL for an
//editor no longer in the scene.
//
//GetMeshesWantedEvent is called before the first frame a renderer draws, when it's switched to too: it has no meshes, and an
//editor whose output was given it (SetCooked) and let go once it was drawn would be made again from its stack.  Whoever makes
//meshes elsewhere gives them again.
class CViewedScene : public CObject
{
CONSTRUCTABLE(CViewedScene);
DESTRUCTABLE(CViewedScene);
protected:
	CArrayWeakObject				maViews;  //CSceneCanvasDraws.
	Ptr<CScene>						mpScene;
	CChars							mszName;  //The file's name, for the views' statuses.
	Ptr<CScenePick>					mpPick;
	Ptr<CInstanceMesh>				mpPicked;  //What the last pick picked, NULL for nothing.

	CVulkanRenderFactory			mcVulkanFactory;
	Ptr<CVulkanDevice>				mpVulkanDevice;  //The window's (SetVulkanDevice), which the first renderer is made on; NULL for one of its own.
	Ptr<CVulkanRenderer>			mpVulkanRenderer;
	Ptr<CRenderScene>				mpVulkanScene;
	CRasterRenderFactory			mcRasterFactory;
	CRasteriser						mcRasteriser;  //Every view's, one after another: it keeps room for a frame's vertices, which is hundreds of megabytes for a wood.
	Ptr<CRenderScene>				mpRasterScene;  //Made when it's first drawn by the rasteriser.
	bool							mbVulkan;  //Drawn with Vulkan, not the rasteriser.
	bool							mbUseVulkan;  //A scene is drawn with Vulkan if there's a device for it (UseVulkan).
	CComponentEvent<CViewedScene>	mcMeshesWanted;  //The renderer about to draw may have none of the meshes made elsewhere.
	bool							mbMeshesWanted;  //It's called before the next frame.

	SFloat32Vec3					msCentre;  //Of the scene as it was posed when they were found,
	float32							mfRadius;  //and how far it goes from there.
	bool							mbBoundsStale;  //The scene changed since.

	CArray<CAnimationPlayer>		mapPlayers;
	bool							mbPlaying;
	int64							miLastPose;  //When the animations were last moved on, 0 if they haven't been.
	uint32							muiPose;  //How many times they have.

public:
	void							Init(void);
	void							Class(void) override;
	void							Free(void) override;

	void							AddView(CSceneCanvasDraw* pcView);
	size							NumViews(void);

	void							UseVulkan(bool bUse);
	void							SetVulkanDevice(Ptr<CVulkanDevice> pDevice);
	bool							ReadScene(const char* szFilename);
	void							SetScene(Ptr<CScene> pScene, const char* szName);
	void							SceneChanged(const char* szName);
	void							SetCooked(Ptr<CMeshEditor> pEditor, Ptr<CCookedMesh> pCooked);
	void							SetMade(Ptr<CMeshEditor> pEditor, Ptr<CScenePickMade> pMade);
	//noinspection UnusedLibraryFunction: Sculpt calls it (CSculptBuilder), which the analysed solutions don't build.
	void							KeepMesh(Ptr<CMeshEditor> pEditor);
	CComponentEvent<CViewedScene>*	GetMeshesWantedEvent(void);
	void							SwitchRenderer(void);
	void							SwitchPlaying(void);

	Ptr<CScene>						GetScene(void) const;
	const char*						GetSceneName(void) const;
	void							AppendRenderer(CChars* pszDest);
	bool							IsVulkan(void) const;
	bool							IsPlaying(void) const;
	bool							HasAnimations(void);
	Ptr<CInstanceMesh>				GetPicked(void) const;
	Ptr<CVulkanDevice>				GetVulkanDevice(void);

	bool							UseDevice(Ptr<CVulkanDevice> pDevice);
	Ptr<CRenderScene>				GetRenderScene(void);
	CRasteriser*					GetRasteriser(void);
	void							GiveMeshes(void);
	void							Advance(int64 iNow, uint32* puiPose);
	uint32							GetPose(void) const;
	void							FindBounds(void);
	SFloat32Vec3					GetCentre(void) const;
	float32							GetRadius(void) const;
	Ptr<CInstanceMesh>				Pick(SFloat32Ray* psRay, SScenePickHit* psHit, ScenePickPassFunc fPass, void* pvPass);

protected:
	CSceneCanvasDraw*				GetView(size uiIndex);
	void							Redraw(bool bChanged);
	void							MakePlayers(void);
	void							Pose(float32 fSeconds);
	void							MeasureBounds(void);
	void							MakeVulkanScene(Ptr<CVulkanDevice> pDevice);
	Ptr<CRenderScene>				FindRenderScene(void) const;
};


#endif // __VIEWED_SCENE_H__

