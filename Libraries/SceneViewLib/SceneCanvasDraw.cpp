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
#include "SceneViews.h"
#include "SceneGuides.h"


#define SCENE_FRAME_MILLISECONDS	16		//From the start of a frame to the start of the next while it plays, about 60 a second.
#define SCENE_STATUS_MILLISECONDS	500		//After a frame, when the status shows its time.
#define SCENE_VIEW_HISTORY			100		//Changes to the view kept for UndoView.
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
// pViewed is what it draws, with whatever other views there are of it; NULL
// for one of its own.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::Init(Ptr<CWindowTheme> pTheme, CLabel* pcStatus, Ptr<CViewedScene> pViewed)
{
	ARGB32	sColour;

	PreInit();

	CCanvasDraw::Init();
	mpCelDraw = OLMalloc<CImageCanvasDraw>(Lifetime(), Ptr<CImageCel>(), false);
	sColour = pTheme->GetColour(TC_Editor);
	muiBackground = 0xFF000000 | ((uint32)Get8BitRedColour(sColour) << 16) | ((uint32)Get8BitGreenColour(sColour) << 8) | (uint32)Get8BitBlueColour(sColour);
	msSize.Init(-1, -1);

	mpViewed = pViewed;
	if (mpViewed.IsNull())
	{
		mpViewed = OLMalloc<CViewedScene>(Lifetime());
	}
	mpViewed->AddView(this);
	muiPose = mpViewed->GetPose();
	mpCamera = OLMalloc<CCamera>(Lifetime());
	mpCamera->mpConnection = OLMalloc<CConnection>(Lifetime());
	mpLines = OTMalloc<CArrayRenderLines>();
	mpGrid = OTMalloc<CRenderLines>(false);
	msGrid.fSpacing = HOME_GRID_SPACING;
	msGrid.iHeavy = HOME_GRID_HEAVY;
	msGrid.uiLight = SceneAgainst(sColour, SCENE_GRID_LIGHT);
	msGrid.uiHeavy = SceneAgainst(sColour, SCENE_GRID_HEAVY);
	mfGridShown = HOME_GRID_SPACING;
	mbPlaneGrid = false;
	MakeHomeGrid(&mpGrid, &msGrid, HOME_GRID_LINES);
	mpGrid->SetShown(false);
	mpLines->Add(mpGrid);
	mpTripod = OTMalloc<CRenderLines>(true);
	mpTripod->SetShown(false);
	mpLines->Add(mpTripod);
	mcDrawing.Init();
	mcKind.Init();
	meKind = TTK_Perspective;
	msShading.Init();
	meFaces = RSH_Shaded;
	mcShading.Init();
	mfFocus = NULL;
	mpvFocus = NULL;

	memset(&mcTarget, 0, sizeof(mcTarget));

	muiView = 0;
	msStart.Init();
	msView.Init();
	mfBack = msView.fDistance;
	masViewUndo.Init();
	masViewRedo.Init();
	mbWalking = false;
	mszWalking.Init();
	PlaceCamera();

	mfDrawMilliseconds = 0;
	mbSceneChanged = false;
	miLastDrawn = 0;
	mpcViews = NULL;
	mpcStatus = pcStatus;
	mpcCanvas = NULL;
	mpcWindow = NULL;
	mbPosted = false;
	mbStatusPosted = false;
	if (mpViewed->GetScene().IsNotNull())
	{
		SceneStarted();
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::Class(void)
{
	CCanvasDraw::Class();
	//noinspection RepeatedExpression: the fields described, as each class describes its own.
	M_Pointer(mpCelDraw);
	M_Pointer(mpImage);
	U_UInt32(muiBackground);
	U_2Int32(msSize);
	M_Pointer(mpViewed);
	U_UInt32(muiPose);
	M_Pointer(mpCamera);
	M_Pointer(mpLines);
	M_Pointer(mpGrid);
	M_Pointer(mpTripod);
	U_Data(SGridLook, msGrid);
	U_Float32(mfGridShown);
	U_Bool(mbPlaneGrid);
	U_Unknown(SceneFocusFunc, mfFocus);
	U_Pointer(mpvFocus);
	U_Unknown(CComponentEvent<CSceneCanvasDraw>, mcDrawing);
	//noinspection RepeatedExpression: the fields described, as each class describes its own.
	U_Unknown(CComponentEvent<CSceneCanvasDraw>, mcKind);
	U_Enum(meKind);
	U_Unknown(SRenderShading, msShading);
	U_Enum(meFaces);
	U_Unknown(CComponentEvent<CSceneCanvasDraw>, mcShading);
	M_Pointer(mpVulkanFrame);
	U_Unknown(CRasterTarget, mcTarget);
	M_Pointer(mpRasterFrame);
	U_Size(muiView);
	U_Unknown(STurntable, msStart);
	U_Unknown(STurntable, msView);
	U_Float32(mfBack);
	U_Unknown(CArrayTurntable, masViewUndo);
	U_Unknown(CArrayTurntable, masViewRedo);
	U_Bool(mbWalking);
	U_String(mszWalking);
	U_Float64(mfDrawMilliseconds);
	U_Bool(mbSceneChanged);
	U_Int64(miLastDrawn);
	U_Pointer(mpcViews);
	U_Pointer(mpcStatus);
	U_Pointer(mpcCanvas);
	U_Pointer(mpcWindow);
	U_Bool(mbPosted);
	U_Bool(mbStatusPosted);
}


//////////////////////////////////////////////////////////////////////////
//
// The frames go before what they're of.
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
	if (mcTarget.mpiDepths != NULL)
	{
		mcTarget.Kill();
	}
	masViewRedo.Kill();
	masViewUndo.Kill();
	mszWalking.Kill();
	mcShading.Kill();
	mcKind.Kill();
	mcDrawing.Kill();
	CCanvasDraw::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// Another scene is viewed: it's looked at from its first camera, or framed.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SceneStarted(void)
{
	mpRasterFrame = NULL;
	mpVulkanFrame = NULL;
	muiPose = mpViewed->GetPose();
	masViewUndo.ReInit();
	masViewRedo.ReInit();
	StartView();
	SetStatus();
}


//////////////////////////////////////////////////////////////////////////
//
// The renderer that draws the scene now is another.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::RendererSwitched(void)
{
	mfDrawMilliseconds = 0;
	SetStatus();
	Changed();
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

	if (!mpViewed->IsVulkan())
	{
		return NULL;
	}
	pcTarget = dynamic_cast<CVulkanTarget*>(pCanvas->GetNativeCanvas());
	if ((pcTarget == NULL) || !mpViewed->UseDevice(pcTarget->GetTargetDevice()))
	{
		return NULL;
	}
	return pcTarget;
}


//////////////////////////////////////////////////////////////////////////
//
// It's drawn again.  bChanged is whether the scene has changed, whose next
// frame makes what's drawn of it.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SceneRedraw(bool bChanged)
{
	mbSceneChanged |= bChanged;
	SetStatus();
	Changed();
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
// The instance mesh drawn at the canvas's pixel x, y (CViewedScene::Pick);
// NULL for none, or before the canvas has been drawn.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CInstanceMesh> CSceneCanvasDraw::PickAt(int32 x, int32 y, SScenePickHit* psHit, ScenePickPassFunc fPass, void* pvPass)
{
	Ptr<CInstanceMesh>	pPicked;
	SFloat32Ray			sRay;

	pPicked = mpViewed->Pick(ScreenRay(x, y, &sRay) ? &sRay : NULL, psHit, fPass, pvPass);
	SetStatus();
	return pPicked;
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
	if (fSpacing == msGrid.fSpacing)
	{
		return;
	}
	msGrid.fSpacing = fSpacing;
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
CComponentEvent<CSceneCanvasDraw>* CSceneCanvasDraw::GetKindEvent(void) { return &mcKind; }
CComponentEvent<CSceneCanvasDraw>* CSceneCanvasDraw::GetShadingEvent(void) { return &mcShading; }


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
// What's viewed, for a program with one view of it: what they do is
// CViewedScene's, and every view of it sees it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CViewedScene> CSceneCanvasDraw::GetViewed(void) const { return mpViewed; }
void CSceneCanvasDraw::UseVulkan(bool bUse) { mpViewed->UseVulkan(bUse); }
void CSceneCanvasDraw::SetVulkanDevice(Ptr<CVulkanDevice> pDevice) { mpViewed->SetVulkanDevice(pDevice); }
bool CSceneCanvasDraw::ReadScene(const char* szFilename) { return mpViewed->ReadScene(szFilename); }
void CSceneCanvasDraw::SetScene(Ptr<CScene> pScene, const char* szName) { mpViewed->SetScene(pScene, szName); }
void CSceneCanvasDraw::SceneChanged(const char* szName) { mpViewed->SceneChanged(szName); }
Ptr<CScene> CSceneCanvasDraw::GetScene(void) { return mpViewed->GetScene(); }
Ptr<CVulkanDevice> CSceneCanvasDraw::GetVulkanDevice(void) { return mpViewed->GetVulkanDevice(); }
bool CSceneCanvasDraw::IsVulkan(void) { return mpViewed->IsVulkan(); }
void CSceneCanvasDraw::SwitchRenderer(void) { mpViewed->SwitchRenderer(); }
void CSceneCanvasDraw::SwitchPlaying(void) { mpViewed->SwitchPlaying(); }


//////////////////////////////////////////////////////////////////////////
//
// The scene's first camera, or the framed view if it has none.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::StartView(void)
{
	Ptr<CScene>	pScene;

	pScene = mpViewed->GetScene();
	muiView = 0;
	if ((pScene->mapCameras.NumElements() == 0) || !StartFromCamera(pScene->mapCameras.Get(0)))
	{
		muiView = pScene->mapCameras.NumElements();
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
	Ptr<CScene>	pScene;
	size		uiNumViews;
	size		i;

	pScene = mpViewed->GetScene();
	uiNumViews = pScene->mapCameras.NumElements() + 1;
	for (i = 0; i < uiNumViews; i++)
	{
		muiView = bForward ? ((muiView + 1) % uiNumViews) : ((muiView + uiNumViews - 1) % uiNumViews);
		if (muiView == uiNumViews - 1)
		{
			StartFramed();
			break;
		}
		if (StartFromCamera(pScene->mapCameras.Get(muiView)))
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
	SFloat32Vec3	sCentre;

	if (pCamera.IsNull() || pCamera->mpConnection.IsNull())
	{
		return false;
	}
	sCentre = mpViewed->GetCentre();
	return msStart.From(&pCamera->mpConnection->msWorldMatrix, pCamera->mfFOV, &sCentre, mpViewed->GetRadius());
}


//////////////////////////////////////////////////////////////////////////
//
// Looking at all of the scene (STurntable::Frame).
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::StartFramed(void)
{
	SFloat32Vec3	sCentre;

	sCentre = mpViewed->GetCentre();
	msStart.Frame(&sCentre, mpViewed->GetRadius());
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
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetShading(ERenderShading eShading)
{
	if (msShading.eShading == eShading)
	{
		return;
	}
	msShading.eShading = eShading;
	if (eShading != RSH_Wireframe)
	{
		meFaces = eShading;
	}
	mcShading.Call(this);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// In a wireframe it's kept, for when the faces are drawn again.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetEdgesShown(bool bShown)
{
	if (msShading.bEdges == bShown)
	{
		return;
	}
	msShading.bEdges = bShown;
	mcShading.Call(this);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// The function says each mesh's edges' colour whenever a frame is drawn,
// NULL for the usual colour.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetEdgeColour(RenderEdgeColourFunc fColour, void* pvColour)
{
	msShading.fEdgeColour = fColour;
	msShading.pvEdgeColour = pvColour;
	if (msShading.HasEdges())
	{
		Changed();
	}
}


ERenderShading CSceneCanvasDraw::GetShading(void) const { return msShading.eShading; }
bool CSceneCanvasDraw::AreEdgesShown(void) const { return msShading.bEdges; }
void CSceneCanvasDraw::SwitchWireframe(void) { SetShading((msShading.eShading == RSH_Wireframe) ? meFaces : RSH_Wireframe); }


//////////////////////////////////////////////////////////////////////////
//
// How it's drawn, for after the name of its kind: ", Wireframe", or nothing
// for lit with no edges.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::AppendShading(CChars* pszDest)
{
	if (msShading.eShading == RSH_Wireframe)
	{
		pszDest->Append(", Wireframe");
		return;
	}
	if (msShading.eShading == RSH_Unlit)
	{
		pszDest->Append(", Unlit");
	}
	if (msShading.bEdges)
	{
		pszDest->Append(", Edged Faces");
	}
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
	float32			fRadius;

	if (msView.IsFlat() && mpViewed->GetScene().IsNotNull())
	{
		PlaceFlatCamera();
		return;
	}
	mfBack = msView.fDistance;
	fRadius = mpViewed->GetRadius();
	psWorld = &mpCamera->mpConnection->msWorldMatrix;
	msView.World(psWorld);
	mpCamera->mpConnection->msLocalMatrix = *psWorld;
	mpCamera->meCameraType = CAT_Perspective;
	mpCamera->mfFOV = msView.fFOV;
	mpCamera->mfNear = fminf(fRadius * 0.001f, msView.fDistance * SCENE_NEAR_SHARE);  //Nearer once something small in a large scene is close to.
	mpCamera->mfFar = (msView.fDistance + fRadius) * 4.0f;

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
	fReach = mpViewed->GetRadius() * SCENE_FARTHEST_LINES;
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

	mpViewed->FindBounds();
	sOut = msView.sTarget - mpViewed->GetCentre();
	fReach = (float32)sOut.Magnitude() + mpViewed->GetRadius();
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
		mfGridShown = MakePlaneGrid(&mpGrid, &sView, &msGrid);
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
		MakeHomeGrid(&mpGrid, &msGrid, HOME_GRID_LINES);
		mfGridShown = msGrid.fSpacing;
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
// again if it changed (CViewedScene::FindBounds).
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::ZoomExtents(void)
{
	SFloat32Vec3	sCentre;
	float32			fRadius;

	mpViewed->FindBounds();
	if ((mfFocus == NULL) || !mfFocus(&sCentre, &fRadius, mpvFocus) || (fRadius <= 0.0f))
	{
		sCentre = mpViewed->GetCentre();
		fRadius = mpViewed->GetRadius();
	}
	msView.Fit(&sCentre, fRadius, msSize.x, msSize.y);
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
	mpViewed->FindBounds();
	return mpViewed->GetRadius();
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
// Where it says what it's drawing on, NULL for nowhere.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::SetStatusLabel(CLabel* pcStatus)
{
	mpcStatus = pcStatus;
	SetStatus();
}


void CSceneCanvasDraw::SetViews(CSceneViews* pcViews) { mpcViews = pcViews; }
float64 CSceneCanvasDraw::GetDrawMilliseconds(void) const { return mfDrawMilliseconds; }
int64 CSceneCanvasDraw::GetLastDrawn(void) const { return miLastDrawn; }


//////////////////////////////////////////////////////////////////////////
//
// Something drawn has changed: the canvas is drawn again at the next
// paint, or in its turn as one of several views.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::Changed(void)
{
	if (meKind != msView.eKind)
	{
		meKind = msView.eKind;
		mcKind.Call(this);
	}
	if (mpcCanvas && ((mpcViews == NULL) || !mpcViews->AskTurn(this)))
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
	CChars				szStatus;
	Ptr<CScene>			pScene;
	Ptr<CInstanceMesh>	pPicked;

	pScene = mpViewed->GetScene();
	if ((mpcStatus == NULL) || pScene.IsNull())
	{
		return;
	}
	szStatus.Init(mpViewed->GetSceneName());
	szStatus.Append(": ");
	mpViewed->AppendRenderer(&szStatus);
	if (mfDrawMilliseconds > 0)
	{
		szStatus.Append(", ");
		szStatus.Append((int32)(mfDrawMilliseconds + 0.5));
		szStatus.Append(" ms a frame");
	}
	if (mpViewed->HasAnimations())
	{
		szStatus.Append(mpViewed->IsPlaying() ? ", playing" : ", paused");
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
	if (pScene->mapCameras.NumElements() > 0)
	{
		if (muiView < pScene->mapCameras.NumElements())
		{
			szStatus.Append(", camera ");
			szStatus.Append((int32)(muiView + 1));
			szStatus.Append(" of ");
			szStatus.Append((int32)pScene->mapCameras.NumElements());
		}
		else
		{
			szStatus.Append(", the whole scene");
		}
	}
	pPicked = mpViewed->GetPicked();
	if (pPicked.IsNotNull())
	{
		szStatus.Append(", picked ");
		if (pPicked->mpEditor->mszName.Empty())
		{
			szStatus.Append("a mesh");
		}
		else
		{
			szStatus.Append(pPicked->mpEditor->mszName);
		}
	}
	szStatus.Append(".");
	mpcStatus->SetText(szStatus.Text());
	szStatus.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The frame of the renderer that draws the scene, made the first time it's
// to draw and again when what it draws was made again, as for another
// device.
//
//////////////////////////////////////////////////////////////////////////
void CSceneCanvasDraw::MakeFrame(void)
{
	Ptr<CRenderScene>	pRenderScene;

	pRenderScene = mpViewed->GetRenderScene();
	if (mpViewed->IsVulkan())
	{
		if (mpVulkanFrame.IsNull() || (mpVulkanFrame->GetRenderScene() != pRenderScene))
		{
			mpVulkanFrame = OTMalloc<CVulkanFrame>(pRenderScene, mpCamera);
			mpVulkanFrame->SetLines(mpLines);
		}
		mpVulkanFrame->SetShading(&msShading);
	}
	else
	{
		if (mpRasterFrame.IsNull() || (mpRasterFrame->GetRenderScene() != pRenderScene))
		{
			mpRasterFrame = OTMalloc<CRasterFrame>(pRenderScene, mpCamera);
			mpRasterFrame->SetLines(mpLines);
		}
		mpRasterFrame->SetShading(&msShading);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The rasteriser's target is made the first time, and at each size.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneCanvasDraw::DrawRaster(void)
{
	bool	bDrawn;

	if (mcTarget.mpiDepths == NULL)
	{
		if (!mcTarget.Init((uint32*)mpImage->GetData(), msSize.x, msSize.y, msSize.x))
		{
			return false;
		}
	}
	mcTarget.Clear(muiBackground);
	bDrawn = mpRasterFrame->Draw(mpViewed->GetRasteriser(), &mcTarget);
	mpImage->Changed();  //Drawn through the target's pointer to its pixels.
	return bDrawn;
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
	if ((sSize.x <= 0) || (sSize.y <= 0) || mpViewed->GetScene().IsNull())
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
	mpViewed->Advance(iNow, &muiPose);
	MakeGroundGrid();
	mcDrawing.Call(this);
	PlaceCamera();
	MakeGuides();
	MakeFrame();
	mpViewed->GiveMeshes();

	iStart = GetDebugTickCount();
	if (pcTarget)
	{
		sOrigin = pCanvas->GetNativeOrigin();
		bDrawn = mpVulkanFrame->Draw(pcTarget, msSize.x, msSize.y, sOrigin.x, sOrigin.y, muiBackground);
	}
	else if (mpViewed->IsVulkan())
	{
		bDrawn = mpVulkanFrame->Draw((uint32*)mpImage->GetData(), msSize.x, msSize.y, muiBackground);
	}
	else
	{
		bDrawn = DrawRaster();
	}
	miLastDrawn = GetDebugTickCount();
	fMilliseconds = (float64)(miLastDrawn - iStart);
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

	if (mpViewed->IsPlaying() && mpViewed->HasAnimations() && !mbPosted)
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

