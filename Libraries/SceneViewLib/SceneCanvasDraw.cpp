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
#include <math.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/Timer.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "RenderLib/RenderScene.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/NativeCanvas.h"
#include "WindowLib/Window.h"
#include "SceneCanvasDraw.h"
#include "SceneGuides.h"


#define SCENE_FRAME_MILLISECONDS	16		//From the start of a frame to the start of the next while it plays, about 60 a second.
#define SCENE_STATUS_MILLISECONDS	500		//After a frame, when the status shows its time.
#define SCENE_VIEW_HISTORY			100		//Changes to the view kept for UndoView.
#define SCENE_LONGEST_STEP			0.1f	//Seconds the animations move on by at most in a frame, after a pause say.
#define SCENE_RASTER_UNITS			(1 << 20)	//The raster renderer's units the scene's radius is.
#define SCENE_FARTHEST_LINES		300.0f	//The scene's radiuses in front of the eye that lines are drawn to at most, which the raster renderer's units have room for.
#define SCENE_NEAR_SHARE		0.01f	//The near plane is never farther than this much of the way to what's looked at.
#define SCENE_FLAT_BACK			1.1f	//A flat view's camera is this many times as far from what's looked at as the scene goes.
#define SCENE_GRID_LIGHT			0.13f	//How far from the background's colour the grid's are, towards white or black.
#define SCENE_GRID_HEAVY			0.32f


//////////////////////////////////////////////////////////////////////////
//
// sColour, fHowFar of the way to white, or to black if it's light itself.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 SceneAgainst(ARGB32 sColour, float32 fHowFar)
{
	float32	fRed;
	float32	fGreen;
	float32	fBlue;
	float32	fTo;

	fRed = (float32)Get8BitRedColour(sColour);
	fGreen = (float32)Get8BitGreenColour(sColour);
	fBlue = (float32)Get8BitBlueColour(sColour);
	fTo = ((fRed + fGreen + fBlue) > (127.5f * 3.0f)) ? 0.0f : 255.0f;
	fRed += (fTo - fRed) * fHowFar;
	fGreen += (fTo - fGreen) * fHowFar;
	fBlue += (fTo - fBlue) * fHowFar;
	return Set32BitColour((uint8)fRed, (uint8)fGreen, (uint8)fBlue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::Init(Ptr<CWindowTheme> pTheme, CLabel* pcStatus)
{
	ARGB32	sColour;

	PreInit();

	CCanvasDraw::Init();
	mpCelDraw = OLMalloc<CImageCanvasDraw>(Lifetime(), Ptr<CImageCel>(), false);
	sColour = pTheme->GetColour(TC_Editor);
	muiBackground = 0xFF000000 | ((uint32)Get8BitRedColour(sColour) << 16) | ((uint32)Get8BitGreenColour(sColour) << 8) | (uint32)Get8BitBlueColour(sColour);
	msSize.Init(-1, -1);

	mszName.Init();
	mapPlayers.Init();
	mpCamera = OLMalloc<CCamera>(Lifetime());
	mpCamera->mpConnection = OLMalloc<CConnection>(Lifetime());
	mpPick = NULL;
	mpPicked = NULL;
	mpLines = OTMalloc<CArrayRenderLines>();
	mpGrid = OTMalloc<CRenderLines>(false);
	muiGridLight = SceneAgainst(sColour, SCENE_GRID_LIGHT);
	muiGridHeavy = SceneAgainst(sColour, SCENE_GRID_HEAVY);
	mfGridSpacing = HOME_GRID_SPACING;
	mfGridShown = HOME_GRID_SPACING;
	mbPlaneGrid = false;
	MakeHomeGrid(&mpGrid, mfGridSpacing, HOME_GRID_LINES, HOME_GRID_HEAVY, muiGridLight, muiGridHeavy);
	mpGrid->SetShown(false);
	mpLines->Add(mpGrid);
	mpTripod = OTMalloc<CRenderLines>(true);
	mpTripod->SetShown(false);
	mpLines->Add(mpTripod);
	mcDrawing.Init();
	mcMeshesWanted.Init();
	mbMeshesWanted = false;
	mfFocus = NULL;
	mpvFocus = NULL;

	mcVulkanFactory.Init();
	mpVulkanDevice = NULL;
	mcRasteriser.Init();
	mcRasteriser.SetFilter(RF_Bilinear);
	memset(&mcTarget, 0, sizeof(mcTarget));
	mbRasterFactory = false;
	mbVulkan = true;
	mbUseVulkan = true;

	msCentre.Init(0, 0, 0);
	mfRadius = 1.0f;
	muiView = 0;
	msStart.Init();
	msView.Init();
	mfBack = msView.fDistance;
	masViewUndo.Init();
	masViewRedo.Init();
	mbBoundsStale = false;
	mbWalking = false;
	mszWalking.Init();
	PlaceCamera();

	mbPlaying = true;
	miLastFrame = 0;
	mfDrawMilliseconds = 0;
	mbSceneChanged = false;
	mpcStatus = pcStatus;
	mpcCanvas = NULL;
	mpcWindow = NULL;
	mbPosted = false;
	mbStatusPosted = false;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::Class(void)
{
	CCanvasDraw::Class();
	M_Pointer(mpCelDraw);
	M_Pointer(mpImage);
	U_UInt32(muiBackground);
	U_2Int32(msSize);
	M_Pointer(mpScene);
	U_String(mszName);
	M_Embedded(mapPlayers);
	M_Pointer(mpCamera);
	M_Pointer(mpPick);
	M_Pointer(mpPicked);
	M_Pointer(mpLines);
	M_Pointer(mpGrid);
	M_Pointer(mpTripod);
	U_UInt32(muiGridLight);
	U_UInt32(muiGridHeavy);
	U_Float32(mfGridSpacing);
	U_Float32(mfGridShown);
	U_Bool(mbPlaneGrid);
	U_Unknown(SceneFocusFunc, mfFocus);
	U_Pointer(mpvFocus);
	U_Unknown(CComponentEvent<CSceneCanvasDraw>, mcDrawing);
	U_Unknown(CComponentEvent<CSceneCanvasDraw>, mcMeshesWanted);
	U_Bool(mbMeshesWanted);
	U_Unknown(CVulkanRenderFactory, mcVulkanFactory);
	Nes(M_Pointer(mpVulkanDevice));  //The device is freed after the renderers made on it.
	M_Pointer(mpVulkanRenderer);
	M_Pointer(mpVulkanFrame);
	U_Unknown(CRasterRenderFactory, mcRasterFactory);
	U_Unknown(CRasteriser, mcRasteriser);
	U_Unknown(CRasterTarget, mcTarget);
	U_Bool(mbRasterFactory);
	M_Pointer(mpRasterFrame);
	U_Bool(mbVulkan);
	U_Bool(mbUseVulkan);
	U_3Float32(msCentre);
	U_Float32(mfRadius);
	U_Size(muiView);
	U_Unknown(STurntable, msStart);
	U_Unknown(STurntable, msView);
	U_Float32(mfBack);
	U_Unknown(CArrayTurntable, masViewUndo);
	U_Unknown(CArrayTurntable, masViewRedo);
	U_Bool(mbBoundsStale);
	U_Bool(mbWalking);
	U_String(mszWalking);
	U_Bool(mbPlaying);
	U_Int64(miLastFrame);
	U_Float64(mfDrawMilliseconds);
	U_Bool(mbSceneChanged);
	U_Pointer(mpcStatus);
	U_Pointer(mpcCanvas);
	U_Pointer(mpcWindow);
	U_Bool(mbPosted);
	U_Bool(mbStatusPosted);
}


//////////////////////////////////////////////////////////////////////////
//
// The frames go before their renderers, and the meshes, which the render
// scenes hold, before their device.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::Free(void)
{
	if (mbPosted || mbStatusPosted)
	{
		mpcWindow->CancelPosted(this);
	}
	mpRasterFrame = NULL;
	mpVulkanFrame = NULL;
	mpVulkanRenderer = NULL;
	if (mcTarget.mpiDepths != NULL)
	{
		mcTarget.Kill();
	}
	mcRasteriser.Kill();
	if (mbRasterFactory)
	{
		mcRasterFactory.Kill();
	}
	mcVulkanFactory.Kill();
	masViewRedo.Kill();
	masViewUndo.Kill();
	mszWalking.Kill();
	mszName.Kill();
	mcMeshesWanted.Kill();
	mcDrawing.Kill();
	CCanvasDraw::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// Before a scene is set or read: false has it drawn by the rasteriser
// whether or not there's a device for Vulkan, which is then never looked
// for.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::UseVulkan(bool bUse)
{
	mbUseVulkan = bUse;
}


//////////////////////////////////////////////////////////////////////////
//
// Before a scene is set or read: the device the window's canvases are on,
// which Vulkan draws the scene on rather than on a device of its own.
// NULL for its own.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetVulkanDevice(Ptr<CVulkanDevice> pDevice)
{
	mpVulkanDevice = pDevice;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads the scene, starts its animations and sets the view.  False if it
// can't be read, which leaves nothing drawn.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneCanvasDraw::ReadScene(const char* szFilename)
{
	CFileUtil	cFileUtil;
	Ptr<CScene>	pScene;
	CChars		szName;

	pScene = OLMalloc<CScene>(Lifetime());
	if (!pScene->ReadFile(szFilename))
	{
		return false;
	}
	szName.Init();
	cFileUtil.GetFileName(&szName, szFilename);
	SetScene(pScene, szName.Text());
	szName.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A scene made rather than read: its view starts as a read one's does,
// from its first camera or framed on it.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetScene(Ptr<CScene> pScene, const char* szName)
{
	mpScene = pScene;
	mszName.Set(szName);
	mpPick = OTMalloc<CScenePick>(mpScene);
	mpPicked = NULL;

	MakePlayers();
	Advance(0);
	FindBounds();
	mbBoundsStale = false;
	masViewUndo.ReInit();
	masViewRedo.ReInit();
	StartView();

	mbVulkan = false;
	if (mbUseVulkan)
	{
		MakeVulkanFrame(mpVulkanRenderer.IsNotNull() ? mpVulkanRenderer->GetVulkanDevice() : mpVulkanDevice);
	}
	SetStatus();
}


//////////////////////////////////////////////////////////////////////////
//
// The Vulkan renderer and frame, on pDevice (a window's) or, if NULL, on
// a device of its own.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::MakeVulkanFrame(Ptr<CVulkanDevice> pDevice)
{
	mpVulkanFrame = NULL;
	if (pDevice.IsNull())
	{
		mpVulkanRenderer = mcVulkanFactory.CreateRenderer();
	}
	else
	{
		mpVulkanRenderer = OTMalloc<CVulkanRenderer>(pDevice);
	}
	mbVulkan = mpVulkanRenderer->IsReady();
	if (mbVulkan)
	{
		mpVulkanFrame = OTMalloc<CVulkanFrame>(OTMalloc<CRenderScene>(mpScene, &mcVulkanFactory, mpVulkanRenderer), mpCamera);
		mpVulkanFrame->SetLines(mpLines);
		mbMeshesWanted = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The canvas's native canvas if Vulkan draws the scene into it, its
// renderer moved to the native canvas's device; NULL if the frame is read
// back into the cel.
//
//////////////////////////////////////////////////////////////////////////
CVulkanTarget* CSceneCanvasDraw::FindVulkanTarget(Ptr<CCanvas> pCanvas)
{
	CVulkanTarget*	pcTarget;

	if (!mbVulkan)
	{
		return NULL;
	}
	pcTarget = dynamic_cast<CVulkanTarget*>(pCanvas->GetNativeCanvas());
	if (pcTarget == NULL)
	{
		return NULL;
	}
	if (&pcTarget->GetTargetDevice() != &mpVulkanRenderer->GetVulkanDevice())
	{
		MakeVulkanFrame(pcTarget->GetTargetDevice());
		if (!mbVulkan)
		{
			//Not on that device, so not on any: the rasteriser draws it.
			mpVulkanRenderer = NULL;
			return NULL;
		}
	}
	return pcTarget;
}


//////////////////////////////////////////////////////////////////////////
//
// What the status calls the scene (NULL keeps the name it has), and that
// it changed: its meshes' editors' counters say what to make again, and
// the canvas is drawn again.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SceneChanged(const char* szName)
{
	if (szName != NULL)
	{
		mszName.Set(szName);
	}
	mbSceneChanged = true;
	mbBoundsStale = true;
	SetStatus();
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// pCooked is the editor's output as the editor is now, cooked elsewhere
// (on the thread that made the output, say): whichever renderer draws the
// scene makes the editor's next mesh of it, without the editor being
// asked for its output or that being cooked as the canvas is drawn (see
// CRenderScene::SetCooked).  Before the rasteriser has first drawn there
// is nothing to give it to, and it is cooked then as it would be.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetCooked(Ptr<CMeshEditor> pEditor, Ptr<CCookedMesh> pCooked)
{
	if (mbVulkan && mpVulkanFrame.IsNotNull())
	{
		mpVulkanFrame->GetRenderScene()->SetCooked(pEditor, pCooked);
	}
	else if (!mbVulkan && mpRasterFrame.IsNotNull())
	{
		mpRasterFrame->GetRenderScene()->SetCooked(pEditor, pCooked);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pEditor's instances are picked, and their bounds found, by pMade, and
// it isn't asked for its output for either (CScenePick::SetMade); NULL
// for it to be asked.  There must be a scene.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetMade(Ptr<CMeshEditor> pEditor, Ptr<CScenePickMade> pMade)
{
	mpPick->SetMade(pEditor, pMade);
}


//////////////////////////////////////////////////////////////////////////
//
// The mesh drawn for pEditor is kept though the editor has changed, until
// it's given the editor's next (SetCooked; CRenderScene::KeepMesh).
// Before the canvas has first drawn there is nothing to keep.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::KeepMesh(Ptr<CMeshEditor> pEditor)
{
	if (mbVulkan && mpVulkanFrame.IsNotNull())
	{
		mpVulkanFrame->GetRenderScene()->KeepMesh(pEditor);
	}
	else if (!mbVulkan && mpRasterFrame.IsNotNull())
	{
		mpRasterFrame->GetRenderScene()->KeepMesh(pEditor);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the ray through the middle of the canvas's pixel x, y meets the
// plane of the screen through what the view turns about.  False before
// the canvas has been drawn.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneCanvasDraw::ScreenToPlane(int32 x, int32 y, SFloat32Vec3* psDest)
{
	return msView.ScreenToPlane(x, y, msSize.x, msSize.y, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The ray from the eye through the middle of the canvas's pixel x, y.
// False before the canvas has been drawn.  A flat view's is from where its
// camera stands, with all of the scene in front.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneCanvasDraw::ScreenRay(int32 x, int32 y, SFloat32Ray* psDest)
{
	SFloat32Vec3	sEye;
	SFloat32Vec3	sDirection;

	if (!msView.ScreenRay(x, y, msSize.x, msSize.y, psDest))
	{
		return false;
	}
	if (msView.IsFlat())
	{
		PlaceCamera();
		sDirection = psDest->sDirection;
		sEye = psDest->sOrigin - sDirection * (mfBack - msView.fDistance);
		return psDest->Init(&sEye, &sDirection);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance mesh drawn at the canvas's pixel x, y, as the scene is
// posed now, kept for the status; NULL for none, or before the canvas has
// been drawn.  psHit, if it isn't NULL, is given what was met when
// something was.  What fPass passes over is picked through.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CInstanceMesh> CSceneCanvasDraw::PickAt(int32 x, int32 y, SScenePickHit* psHit, ScenePickPassFunc fPass, void* pvPass)
{
	SFloat32Ray		sRay;
	SScenePickHit	sHit;

	mpPicked = NULL;
	if (mpScene.IsNotNull() && ScreenRay(x, y, &sRay) && mpPick->Pick(&sRay, FLOAT32_BOUNDS_LARGEST, &sHit, fPass, pvPass))
	{
		mpPicked = sHit.pcInstanceMesh;
		if (psHit != NULL)
		{
			*psHit = sHit;
		}
	}
	SetStatus();
	return mpPicked;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::AddLines(Ptr<CRenderLines> pLines)
{
	mpLines->Add(pLines);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::RemoveLines(Ptr<CRenderLines> pLines)
{
	mpLines->Remove(pLines);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// A set added has other lines, or is shown or hidden.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::LinesChanged(void)
{
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetGridShown(bool bShown)
{
	mpGrid->SetShown(bShown);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetTripodShown(bool bShown)
{
	mpTripod->SetShown(bShown);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// How far apart the grid's lines are, but where a flat view has them
// further.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetGridSpacing(float32 fSpacing)
{
	if (fSpacing == mfGridSpacing)
	{
		return;
	}
	mfGridSpacing = fSpacing;
	mbPlaneGrid = true;  //So that the ground's is made again.
	Changed();
}


float32 CSceneCanvasDraw::GetGridShown(void) const { return mfGridShown; }
bool CSceneCanvasDraw::IsGridShown(void) { return mpGrid->IsShown(); }
bool CSceneCanvasDraw::IsTripodShown(void) { return mpTripod->IsShown(); }


//////////////////////////////////////////////////////////////////////////
//
// The camera as the view is now, as lines see it.  False before the
// canvas has been drawn.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneCanvasDraw::GetLinesView(SRenderLinesView* psDest)
{
	PlaceCamera();
	return psDest->Init(&mpCamera, msSize.x, msSize.y);
}


CComponentEvent<CSceneCanvasDraw>* CSceneCanvasDraw::GetDrawingEvent(void) { return &mcDrawing; }
CComponentEvent<CSceneCanvasDraw>* CSceneCanvasDraw::GetMeshesWantedEvent(void) { return &mcMeshesWanted; }


//////////////////////////////////////////////////////////////////////////
//
// The line with a handle nearest the canvas's pixel x, y as the view is
// now, no more than fWithin pixels from its edge, of those on top or, with
// none of them there, of the rest.  False, leaving psHit as it was, for
// none, or before the canvas has been drawn.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneCanvasDraw::HitLines(int32 x, int32 y, float32 fWithin, SRenderLinesHit* psHit)
{
	Ptr<CRenderLines>	pLines;
	SRenderLinesView	sView;
	SRenderLinesHit		sHit;
	size				i;
	bool				bHit;

	if (!GetLinesView(&sView))
	{
		return false;
	}

	bHit = false;
	for (i = 0; i < mpLines->NumElements(); i++)
	{
		pLines = mpLines->Get(i);
		if (!pLines->IsShown() || (bHit && psHit->pcLines->IsOnTop() && !pLines->IsOnTop()) || !pLines->Hit(&sView, x, y, fWithin, &sHit))
		{
			continue;
		}
		if (!bHit || (pLines->IsOnTop() && !psHit->pcLines->IsOnTop()) || (sHit.fPixels < psHit->fPixels) || ((sHit.fPixels == psHit->fPixels) && (sHit.fDepth < psHit->fDepth)))
		{
			*psHit = sHit;
			bHit = true;
		}
	}
	return bHit;
}


//////////////////////////////////////////////////////////////////////////
//
// What was last drawn, its bytes B, G, R, X: NULL before the first draw,
// and while Vulkan draws into the canvas's native canvas.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CSceneCanvasDraw::GetImage(void) const
{
	return mpImage;
}


//////////////////////////////////////////////////////////////////////////
//
// What's drawn, NULL before a scene is read or set.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CScene> CSceneCanvasDraw::GetScene(void) const
{
	return mpScene;
}


//////////////////////////////////////////////////////////////////////////
//
// The device Vulkan draws the scene on: NULL if it isn't drawn by Vulkan.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CVulkanDevice> CSceneCanvasDraw::GetVulkanDevice(void)
{
	if (!mbVulkan || mpVulkanRenderer.IsNull())
	{
		return NULL;
	}
	return mpVulkanRenderer->GetVulkanDevice();
}


//////////////////////////////////////////////////////////////////////////
//
// A skeleton's animation is played on each instance of the skeleton, and
// the scene's own on the scene.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::MakePlayers(void)
{
	Ptr<CSceneAnimation>	pAnimation;
	Ptr<CInstance>			pInstance;
	size					i;
	size					j;

	mapPlayers.RemoveAll();
	for (i = 0; i < mpScene->mapAnimations.NumElements(); i++)
	{
		pAnimation = mpScene->mapAnimations.Get(i);
		if (pAnimation->mpSkeleton.IsNull())
		{
			mapPlayers.Add(OLMalloc<CAnimationPlayer>(Lifetime(), pAnimation, true));
		}
		else
		{
			for (j = 0; j < mpScene->mapInstances.NumElements(); j++)
			{
				pInstance = mpScene->mapInstances.Get(j);
				if (pInstance->mpSkeleton == pAnimation->mpSkeleton)
				{
					mapPlayers.Add(OLMalloc<CAnimationPlayer>(Lifetime(), pAnimation, pInstance, true));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Moves the animations on to iNow, by the time since the last frame, or
// none for the first, and places the scene's connections.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::Advance(int64 iNow)
{
	Ptr<CAnimationPlayer>	pPlayer;
	float32					fSeconds;
	size					i;

	fSeconds = 0;
	if ((miLastFrame != 0) && mbPlaying)
	{
		fSeconds = (float32)(iNow - miLastFrame) / 1000.0f;
		if (fSeconds > SCENE_LONGEST_STEP)
		{
			fSeconds = SCENE_LONGEST_STEP;
		}
	}
	miLastFrame = iNow;

	for (i = 0; i < mapPlayers.NumElements(); i++)
	{
		pPlayer = mapPlayers.Get(i);
		pPlayer->Advance(fSeconds);
		pPlayer->Apply();
	}
	mpScene->UpdateConnections();
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of where the scene's meshes are posed, and how far they go
// from it.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::FindBounds(void)
{
	Ptr<CInstance>	pInstance;
	SFloat32Bounds	sWorld;
	SFloat32Vec3	sOut;
	float32			fRadius;
	size			i;
	size			j;

	sWorld.Init();
	for (i = 0; i < mpScene->mapInstances.NumElements(); i++)
	{
		pInstance = mpScene->mapInstances.Get(i);
		for (j = 0; j < pInstance->mapMeshes.NumElements(); j++)
		{
			mpPick->AddBounds(&pInstance->mapMeshes.Get(j), &sWorld);
		}
	}
	msCentre.Init(0, 0, 0);
	mfRadius = 1.0f;
	if (sWorld.IsEmpty())
	{
		return;
	}

	sWorld.GetCenter(&msCentre);
	sOut = sWorld.sMaximum - msCentre;
	fRadius = sqrtf(sOut.x * sOut.x + sOut.y * sOut.y + sOut.z * sOut.z);
	mfRadius = (fRadius > 0) ? fRadius : 1.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// The scene's first camera, or the framed view if it has none.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::StartView(void)
{
	muiView = 0;
	if ((mpScene->mapCameras.NumElements() == 0) || !StartFromCamera(mpScene->mapCameras.Get(0)))
	{
		muiView = mpScene->mapCameras.NumElements();
		StartFramed();
	}
	ResetView();
}


//////////////////////////////////////////////////////////////////////////
//
// The next scene camera, or the last, going round through the framed view
// after the last camera.  A camera that isn't placed is passed over.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::StepView(bool bForward)
{
	size	uiNumViews;
	size	i;

	uiNumViews = mpScene->mapCameras.NumElements() + 1;
	for (i = 0; i < uiNumViews; i++)
	{
		muiView = bForward ? ((muiView + 1) % uiNumViews) : ((muiView + uiNumViews - 1) % uiNumViews);
		if (muiView == uiNumViews - 1)
		{
			StartFramed();
			break;
		}
		if (StartFromCamera(mpScene->mapCameras.Get(muiView)))
		{
			break;
		}
	}
	ResetView();
	SetStatus();
}


//////////////////////////////////////////////////////////////////////////
//
// Where pCamera is now (STurntable::From).  False if it isn't placed.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneCanvasDraw::StartFromCamera(Ptr<CCamera> pCamera)
{
	if (pCamera.IsNull() || pCamera->mpConnection.IsNull())
	{
		return false;
	}
	return msStart.From(&pCamera->mpConnection->msWorldMatrix, pCamera->mfFOV, &msCentre, mfRadius);
}


//////////////////////////////////////////////////////////////////////////
//
// Looking at all of the scene (STurntable::Frame).
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::StartFramed(void)
{
	msStart.Frame(&msCentre, mfRadius);
}


//////////////////////////////////////////////////////////////////////////
//
// A flat view stays the way it looks, at what the view started at.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::ResetView(void)
{
	STurntable	sWas;

	sWas = msView;
	msView = msStart;
	if (sWas.IsFlat())
	{
		msView.fYaw = sWas.fYaw;
		msView.fPitch = sWas.fPitch;
		msView.fRoll = sWas.fRoll;
		msView.SetKind(sWas.eKind);
	}
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// STurntable::SetKind.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetKind(ETurntableKind eKind)
{
	msView.SetKind(eKind);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// The camera is where the view is.  Near and far keep the scene, and the
// lines shown over it, between them, but for lines very far off: with a
// small scene the grid goes a long way in the raster renderer's units.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::PlaceCamera(void)
{
	SFloat4x4*		psWorld;
	SFloat32Vec3	sEye;
	float32			fLines;

	if (msView.IsFlat() && mpScene.IsNotNull())
	{
		PlaceFlatCamera();
		return;
	}
	mfBack = msView.fDistance;
	psWorld = &mpCamera->mpConnection->msWorldMatrix;
	msView.World(psWorld);
	mpCamera->mpConnection->msLocalMatrix = *psWorld;
	mpCamera->meCameraType = CAT_Perspective;
	mpCamera->mfFOV = msView.fFOV;
	mpCamera->mfNear = fminf(mfRadius * 0.001f, msView.fDistance * SCENE_NEAR_SHARE);  //Nearer once something small in a large scene is close to.
	mpCamera->mfFar = (msView.fDistance + mfRadius) * 4.0f;

	sEye.Init(psWorld->pos.x, psWorld->pos.y, psWorld->pos.z);
	fLines = FindLinesReach(&sEye);
	if (fLines > mpCamera->mfFar)
	{
		mpCamera->mfFar = fLines;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far from psWhere the lines shown over the scene go, but not past
// SCENE_FARTHEST_LINES of its radius.  A flat view's grid isn't one of them:
// it goes behind everything, wherever that is.
//
//////////////////////////////////////////////////////////////////////////
float32 CSceneCanvasDraw::FindLinesReach(SFloat32Vec3* psWhere)
{
	Ptr<CRenderLines>	pLines;
	float32				fFarthest;
	float32				fReach;
	size				i;

	fFarthest = 0.0f;
	for (i = 0; i < mpLines->NumElements(); i++)
	{
		pLines = mpLines->Get(i);
		if (pLines->IsShown() && !pLines->IsOnTop() && !((pLines == mpGrid) && msView.IsNamed()))
		{
			fReach = pLines->FarthestFrom(psWhere);
			fFarthest = (fReach > fFarthest) ? fReach : fFarthest;
		}
	}
	fReach = mfRadius * SCENE_FARTHEST_LINES;
	return (fFarthest < fReach) ? fFarthest : fReach;
}


//////////////////////////////////////////////////////////////////////////
//
// The camera of a flat view: as far back as has all of the scene, and the
// lines shown over it, in front of it and before its far plane.  How far
// back makes no difference to how anything looks.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::PlaceFlatCamera(void)
{
	SFloat4x4*		psWorld;
	SFloat32Vec3	sOut;
	float32			fReach;
	float32			fLines;

	FindChangedBounds();
	sOut = msView.sTarget - msCentre;
	fReach = (float32)sOut.Magnitude() + mfRadius;
	fLines = FindLinesReach(&msView.sTarget);
	fReach = (fLines > fReach) ? fLines : fReach;
	mfBack = fReach * SCENE_FLAT_BACK;

	psWorld = &mpCamera->mpConnection->msWorldMatrix;
	msView.World(psWorld);
	psWorld->pos.x += psWorld->z.x * (mfBack - msView.fDistance);
	psWorld->pos.y += psWorld->z.y * (mfBack - msView.fDistance);
	psWorld->pos.z += psWorld->z.z * (mfBack - msView.fDistance);
	mpCamera->mpConnection->msLocalMatrix = *psWorld;
	mpCamera->meCameraType = CAT_Orthonormal;
	mpCamera->mfFOV = msView.fFOV;
	mpCamera->mfWidth = msView.GetWidth();
	mpCamera->mfNear = fReach * (SCENE_FLAT_BACK - 1.0f) * 0.5f;
	mpCamera->mfFar = mfBack + fReach * SCENE_FLAT_BACK;
}


//////////////////////////////////////////////////////////////////////////
//
// The axis tripod as the view looks, and the grid if it's a named flat
// view's, once its camera is placed.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::MakeGuides(void)
{
	SRenderLinesView	sView;

	if (!sView.Init(&mpCamera, msSize.x, msSize.y))
	{
		return;
	}
	if (mpTripod->IsShown())
	{
		MakeAxisTripod(&mpTripod, &sView);
	}
	if (msView.IsNamed())
	{
		mfGridShown = MakePlaneGrid(&mpGrid, &sView, mfGridSpacing, HOME_GRID_HEAVY, muiGridLight, muiGridHeavy);
		mbPlaneGrid = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The ground's grid, if the lines there are aren't it and the view shows
// that one: before the camera is placed, which goes by how far it reaches.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::MakeGroundGrid(void)
{
	if (mbPlaneGrid && !msView.IsNamed())
	{
		MakeHomeGrid(&mpGrid, mfGridSpacing, HOME_GRID_LINES, HOME_GRID_HEAVY, muiGridLight, muiGridHeavy);
		mfGridShown = mfGridSpacing;
		mbPlaneGrid = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// About what's being worked on, if there's a focus (SetFocus), or what's
// looked at.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::Orbit(int32 iRight, int32 iDown)
{
	SFloat32Vec3	sCentre;
	float32			fRadius;

	if ((mfFocus != NULL) && mfFocus(&sCentre, &fRadius, mpvFocus))
	{
		msView.OrbitAbout(&sCentre, iRight, iDown);
	}
	else
	{
		msView.Orbit(iRight, iDown);
	}
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::Pan(int32 iRight, int32 iDown)
{
	msView.Pan(iRight, iDown, msSize.x);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// More than 1 is closer.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::Zoom(float32 fFactor)
{
	msView.Zoom(fFactor);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// More than 1 is closer, towards what's under the pixel x, y of the view,
// which stays under it (STurntable::ZoomAbout).
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::ZoomAbout(float32 fFactor, int32 x, int32 y)
{
	msView.ZoomAbout(fFactor, x, y, msSize.x, msSize.y);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// Looking the way it does at what's being worked on, if there's a focus
// (SetFocus), or at all of the scene (STurntable::Fit), its bounds found
// again if it changed (FindChangedBounds).
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::ZoomExtents(void)
{
	SFloat32Vec3	sCentre;
	float32			fRadius;

	FindChangedBounds();
	if ((mfFocus != NULL) && mfFocus(&sCentre, &fRadius, mpvFocus) && (fRadius > 0.0f))
	{
		msView.Fit(&sCentre, fRadius, msSize.x, msSize.y);
	}
	else
	{
		msView.Fit(&msCentre, mfRadius, msSize.x, msSize.y);
	}
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// fFocus says what ZoomExtents fits and Orbit turns about, whenever they
// ask; NULL for the scene and what's looked at.  Whoever sets it sets NULL
// before it goes.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetFocus(SceneFocusFunc fFocus, void* pvFocus)
{
	mfFocus = fFocus;
	mpvFocus = pvFocus;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps where the view is, before a change to it, for UndoView: what was
// undone can no longer be redone.  The oldest of more than
// SCENE_VIEW_HISTORY goes.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::KeepView(void)
{
	if (masViewUndo.NumElements() >= SCENE_VIEW_HISTORY)
	{
		masViewUndo.RemoveAt(0);
	}
	masViewUndo.Add(&msView);
	masViewRedo.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Back to where the view was before its last kept change.  False if
// there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneCanvasDraw::UndoView(void)
{
	if (masViewUndo.NumElements() == 0)
	{
		return false;
	}
	masViewRedo.Add(&msView);
	msView = *masViewUndo.Tail();
	masViewUndo.RemoveTail();
	Changed();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// To where the view was before the last UndoView.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneCanvasDraw::RedoView(void)
{
	if (masViewRedo.NumElements() == 0)
	{
		return false;
	}
	masViewUndo.Add(&msView);
	msView = *masViewRedo.Tail();
	masViewRedo.RemoveTail();
	Changed();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSceneCanvasDraw::NumViewUndos(void) const
{
	return masViewUndo.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// Where the view is.
//
//////////////////////////////////////////////////////////////////////////
STurntable CSceneCanvasDraw::GetView(void) const
{
	return msView;
}


//////////////////////////////////////////////////////////////////////////
//
// The view is put where psView says, as a file kept it (GetView).  It's
// a change to the view kept for UndoView, as any other.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetView(STurntable* psView)
{
	KeepView();
	msView = *psView;
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// How far the scene goes from its middle, its bounds found again if it
// changed (as ZoomExtents finds them).
//
//////////////////////////////////////////////////////////////////////////
float32 CSceneCanvasDraw::GetRadius(void)
{
	FindChangedBounds();
	return mfRadius;
}


//////////////////////////////////////////////////////////////////////////
//
// The bounds found again if the scene changed (SceneChanged), when the
// meshes' editors hold their outputs (as SceneChanged's caller has given
// them), so nothing is made again.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::FindChangedBounds(void)
{
	if (mbBoundsStale)
	{
		FindBounds();
		mbBoundsStale = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A drag right looks right and down looks down, by TURNTABLE_ORBIT_RADIANS
// a pixel, the eye staying where it is (STurntable::Look).  The pixels
// may be scaled, so are fractions.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::Look(float32 fRight, float32 fDown)
{
	msView.Look(-fRight * TURNTABLE_ORBIT_RADIANS, fDown * TURNTABLE_ORBIT_RADIANS);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::Level(void)
{
	msView.Level();
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// STurntable::Roll.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::Roll(float32 fRadians)
{
	msView.Roll(fRadians);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// STurntable::Walk.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::Walk(float32 fForward, float32 fRight, float32 fUp)
{
	msView.Walk(fForward, fRight, fUp);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetWalking(bool bWalking, const char* szHow)
{
	mbWalking = bWalking;
	mszWalking.Set(bWalking && (szHow != NULL) ? szHow : "");
	SetStatus();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SwitchPlaying(void)
{
	mbPlaying = !mbPlaying;
	SetStatus();
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// The raster renderer's scale makes the scene's radius SCENE_RASTER_UNITS
// of its units.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SwitchRenderer(void)
{
	if (mpVulkanRenderer.IsNull() || !mpVulkanRenderer->IsReady())
	{
		return;
	}
	mbVulkan = !mbVulkan;
	mbMeshesWanted = true;
	mfDrawMilliseconds = 0;
	SetStatus();
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// Something drawn has changed: the canvas is drawn again at the next paint.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::Changed(void)
{
	if (mpcCanvas)
	{
		mpcCanvas->Invalidate();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Posted by Draw while it plays.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::NextFrame(void)
{
	mbPosted = false;
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// Posted by Draw, SCENE_STATUS_MILLISECONDS after a frame: the status
// shows the last frame's time.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::PostedStatus(void)
{
	mbStatusPosted = false;
	SetStatus();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetStatus(void)
{
	CChars	szStatus;

	if (mpcStatus == NULL)
	{
		return;
	}
	szStatus.Init(mszName.Text());
	szStatus.Append(": ");
	if (mbVulkan)
	{
		szStatus.Append("Vulkan on ");
		szStatus.Append(mpVulkanRenderer->GetDeviceName());
	}
	else if (mpVulkanRenderer.IsNotNull() && mpVulkanRenderer->IsReady())
	{
		szStatus.Append("the raster renderer");
	}
	else
	{
		szStatus.Append("the raster renderer, as there's no device with Vulkan 1.3");
	}
	if (mfDrawMilliseconds > 0)
	{
		szStatus.Append(", ");
		szStatus.Append((int32)(mfDrawMilliseconds + 0.5));
		szStatus.Append(" ms a frame");
	}
	if (mapPlayers.NumElements() > 0)
	{
		szStatus.Append(mbPlaying ? ", playing" : ", paused");
	}
	if (mbWalking)
	{
		szStatus.Append(", walking");
		if (!mszWalking.Empty())
		{
			szStatus.Append(" (");
			szStatus.Append(mszWalking);
			szStatus.Append(')');
		}
	}
	if (mpScene->mapCameras.NumElements() > 0)
	{
		if (muiView < mpScene->mapCameras.NumElements())
		{
			szStatus.Append(", camera ");
			szStatus.Append((int32)(muiView + 1));
			szStatus.Append(" of ");
			szStatus.Append((int32)mpScene->mapCameras.NumElements());
		}
		else
		{
			szStatus.Append(", the whole scene");
		}
	}
	if (mpPicked.IsNotNull())
	{
		szStatus.Append(", picked ");
		if (mpPicked->mpEditor->mszName.Empty())
		{
			szStatus.Append("a mesh");
		}
		else
		{
			szStatus.Append(mpPicked->mpEditor->mszName);
		}
	}
	szStatus.Append(".");
	mpcStatus->SetText(szStatus.Text());
	szStatus.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The rasteriser's frame is made the first time it's to draw.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::MakeRasterFrame(void)
{
	int32	iScale;

	if (mpRasterFrame.IsNull())
	{
		iScale = (int32)(SCENE_RASTER_UNITS / mfRadius);
		mcRasterFactory.Init((iScale > 0) ? iScale : 1);
		mbRasterFactory = true;
		mpRasterFrame = OTMalloc<CRasterFrame>(OTMalloc<CRenderScene>(mpScene, &mcRasterFactory, mcRasterFactory.CreateRenderer()), mpCamera);
		mpRasterFrame->SetLines(mpLines);
		mbMeshesWanted = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The rasteriser's target is made the first time, and at each size.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneCanvasDraw::DrawRaster(void)
{
	if (mcTarget.mpiDepths == NULL)
	{
		if (!mcTarget.Init((uint32*)mpImage->GetData(), msSize.x, msSize.y, msSize.x))
		{
			return false;
		}
	}
	mcTarget.Clear(muiBackground);
	mpRasterFrame->Draw(&mcRasteriser, &mcTarget);
	mpImage->Changed();  //Drawn through the target's pointer to its pixels.
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// B, G, R, X is what both renderers write and what the window's canvas
// holds.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneCanvasDraw::Draw(Ptr<CCanvas> pCanvas)
{
	SInt32Vec2		sSize;
	SInt32Vec2		sOrigin;
	int64			iNow;
	int64			iStart;
	int64			iSpent;
	float64			fMilliseconds;
	bool			bDrawn;
	CVulkanTarget*	pcTarget;

	sSize = pCanvas->GetActualSize();
	if ((sSize.x <= 0) || (sSize.y <= 0) || mpScene.IsNull())
	{
		return true;
	}
	mpcCanvas = &pCanvas;
	mpcWindow = &pCanvas->GetWindow();

	pcTarget = FindVulkanTarget(pCanvas);
	if (pcTarget)
	{
		if (mpImage.IsNotNull())
		{
			mpImage = NULL;
			mpCelDraw->SetCel(Ptr<CImageCel>());
		}
		msSize = sSize;
	}
	else if ((sSize.x != msSize.x) || (sSize.y != msSize.y) || mpImage.IsNull())
	{
		if (mcTarget.mpiDepths != NULL)
		{
			mcTarget.Kill();
			memset(&mcTarget, 0, sizeof(mcTarget));
		}
		mpImage = OLMalloc<CImage>(Lifetime(), sSize.x, sSize.y, PT_uint8, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, IMAGE_IGNORED, CHANNEL_STOP);
		mpCelDraw->SetCel(OLMalloc<CImageCel>(Lifetime(), mpImage));
		msSize = sSize;
	}

	iNow = GetDebugTickCount();
	Advance(iNow);
	MakeGroundGrid();
	mcDrawing.Call(this);
	PlaceCamera();
	MakeGuides();
	if (!mbVulkan)
	{
		MakeRasterFrame();
	}
	if (mbMeshesWanted)
	{
		mbMeshesWanted = false;
		mcMeshesWanted.Call(this);
	}

	iStart = GetDebugTickCount();
	if (pcTarget)
	{
		sOrigin = pCanvas->GetNativeOrigin();
		bDrawn = mpVulkanFrame->Draw(pcTarget, msSize.x, msSize.y, sOrigin.x, sOrigin.y, muiBackground);
	}
	else if (mbVulkan)
	{
		bDrawn = mpVulkanFrame->Draw((uint32*)mpImage->GetData(), msSize.x, msSize.y, muiBackground);
	}
	else
	{
		bDrawn = DrawRaster();
	}
	fMilliseconds = (float64)(GetDebugTickCount() - iStart);
	if (mbSceneChanged)
	{
		//The frame that first shows a changed scene makes and copies its meshes: not the time to turn the view.
		mbSceneChanged = false;
	}
	else
	{
		mfDrawMilliseconds = fMilliseconds;
	}
	if (!mbStatusPosted)
	{
		mpcWindow->PostAfter(SCENE_STATUS_MILLISECONDS, this, &CSceneCanvasDraw::PostedStatus);
		mbStatusPosted = true;
	}

	if (mbPlaying && !mbPosted && (mapPlayers.NumElements() > 0))
	{
		//Less the time this frame took, so it's drawn every SCENE_FRAME_MILLISECONDS, not that long after the last; a frame that
		//took longer has the next straight after it.
		iSpent = GetDebugTickCount() - iNow;
		mpcWindow->PostAfter((iSpent < SCENE_FRAME_MILLISECONDS) ? (uint32)(SCENE_FRAME_MILLISECONDS - iSpent) : 0, this, &CSceneCanvasDraw::NextFrame);
		mbPosted = true;
	}
	if (!bDrawn)
	{
		return false;
	}
	if (pcTarget)
	{
		return true;
	}
	return mpCelDraw->Draw(pCanvas);
}

