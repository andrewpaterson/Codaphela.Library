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
#ifndef __SCENE_CANVAS_DRAW_H__
#define __SCENE_CANVAS_DRAW_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "RasterLib/RasterTarget.h"
#include "RasterRenderLib/RasterFrame.h"
#include "RenderLib/RenderLines.h"
#include "SupportLib/Camera.h"
#include "SupportLib/Image.h"
#include "SupportLib/Scene.h"
#include "VulkanLib/VulkanFrame.h"
#include "WindowLib/CanvasDraw.h"
#include "WindowLib/ComponentEvent.h"
#include "WindowLib/ImageCanvasDraw.h"
#include "WindowLib/Label.h"
#include "WindowLib/WindowTheme.h"
#include "SceneGuides.h"
#include "Turntable.h"
#include "ViewedScene.h"


class CWindow;
class CSceneViews;


typedef CArrayTemplate<STurntable>	CArrayTurntable;


//What a view is worked on about, a page's selection: its middle and the radius of a sphere about it, false for nothing, when the
//view is about the whole scene.  pvData is whoever set it's own (CSceneCanvasDraw::SetFocus).
typedef bool (*SceneFocusFunc)(SFloat32Vec3* psCentre, float32* pfRadius, void* pvData);


//A view of a scene (CViewedScene, its own or one other views look at too), drawn with Vulkan or by the raster renderer into a cel
//the size of the canvas, which an image draw puts on the canvas.  Vulkan's frame is read back into the cel, whose bytes are B, G,
//R, X as the window's canvas has them.  What's drawn and with what is the viewed scene's: a program with one view of it may say
//it here (SetScene, SceneChanged, SwitchRenderer and the rest).
//
//On a canvas whose native canvas is on a Vulkan device (a CVulkanTarget, VulkanWindowLib's canvases) Vulkan draws the frame
//into it on the device, with no cel and nothing read back: GetImage is NULL.  The window's factory gives its device up front
//(CVulkanDeviceSource, which CSceneView asks and passes on with SetVulkanDevice), so the renderer is made on it once.  On a
//canvas on another device the renderer is made again on that one, and later scenes' renderers are made on it too.
//
//While the scene's animations play the canvas is drawn again every SCENE_FRAME_MILLISECONDS, from the start of one frame to the
//start of the next (the window's PostAfter, less the time the frame took).  Paused, or not drawn as its tab isn't showing,
//nothing is posted and the window waits.
//
//The view is the draw's own camera, not the scene's: a turntable (STurntable), turning about a point so up stays up.
//It starts where the scene's first camera is, with its field of view, or with none it's framed on the scene posed at the
//start.  StepView goes to the scene's next or last camera, and after the last to the framed view, and round.  ResetView
//puts the view back where its camera, or the framed view, started it.
//
//The status label, which the page holds, says what's drawn and how (not which keys do what: those are whoever holds
//it's to say); it's set outside the paint.
//
//ScreenToPlane is where a point on the canvas is on the plane of the screen through what the view turns about.  ScreenRay is the
//ray through a point of the canvas, and PickAt picks the instance mesh drawn there, or none, which the status names until the
//next pick or scene; with a hit given, the face it met and where too.
//
//AddLines has a set of lines drawn over the scene (CRenderLines: a grid, a gizmo, brackets), which stays its adder's to change:
//LinesChanged draws them again as they are.  They're the view's, not the scene's, so another scene leaves them.  HitLines is the
//line with a handle nearest a pixel, one on top before any that isn't.
//
//GetDrawingEvent is called before each frame, for lines made from the view or only when they're drawn: its functions change their
//sets, with no LinesChanged, which would draw again.  GetLinesView is the camera as lines see it: where a point of the world is on
//the canvas, and the other way.
//
//SetFocus gives it a function that says what's being worked on, a page's selection: ZoomExtents fits that, and Orbit turns about its
//middle, while there is any.
//
//The draw has two sets of its own (SceneGuides.h), hidden until they're asked for: the home grid (SetGridShown), and the axis
//tripod (SetTripodShown), made again for each frame as the view looks.
//
//One of several views (CSceneViews, SetViews) asks when it may be drawn again, as the one being worked in goes first.
//
//SetKind makes the view a flat one, Top or Front or another (STurntable), or puts it in perspective again.  A flat one's camera
//stands far enough back that all of the scene is in front of it, and a named one's grid is its own plane's (MakePlaneGrid), made
//again for each frame; the others have the ground's.  GetKindEvent says that it's another kind than it was, however that came about.
//
//SetShading makes the view a wireframe, or unlit, and SetEdgesShown draws the meshes' edges over their faces (SRenderShading), in the
//colours SetEdgeColour's function says.  SwitchWireframe goes between a wireframe and what the view was before it.  They're no change
//of where the view is, so UndoView leaves them.  GetShadingEvent says that one of them has changed.
class CSceneCanvasDraw : public CCanvasDraw
{
CONSTRUCTABLE(CSceneCanvasDraw);
DESTRUCTABLE(CSceneCanvasDraw);
protected:
	Ptr<CImageCanvasDraw>		mpCelDraw;
	Ptr<CImage>					mpImage;  //What it's drawn on, unless Vulkan draws into the canvas's native canvas.
	uint32						muiBackground;  //0xAARRGGBB.
	SInt32Vec2					msSize;  //The canvas size mpImage was made for, -1, -1 for none yet.

	Ptr<CViewedScene>			mpViewed;
	uint32						muiPose;  //Its pose, as this view last drew it.
	Ptr<CCamera>				mpCamera;
	Ptr<CVulkanFrame>			mpVulkanFrame;  //Made when it's first drawn with Vulkan.
	CRasterTarget				mcTarget;  //On mpImage, made when it's first drawn by the rasteriser.
	Ptr<CRasterFrame>			mpRasterFrame;  //Made when it's first drawn by the rasteriser.

	size						muiView;  //The scene camera the view started from, or the number of cameras for the framed view.
	STurntable					msStart;  //Where ResetView puts the view.
	STurntable					msView;  //Where it is.
	float32						mfBack;  //How far from what's looked at the camera was last put (PlaceCamera): msView's distance, but in a flat view.
	CArrayTurntable				masViewUndo;  //Where it was before each change kept (KeepView), the last most recent.
	bool						mbWalking;  //The view is walking (CSceneView's SVB_Max): the status says so,
	CChars						mszWalking;  //and with which keys (SetWalking), empty for none said.
	Ptr<CArrayRenderLines>		mpLines;  //Drawn over the scene, by whichever renderer.
	Ptr<CRenderLines>			mpGrid;  //The home grid, and the axis tripod: two of them.
	Ptr<CRenderLines>			mpTripod;
	SGridLook					msGrid;  //How the grid is asked for (SetGridSpacing),
	float32						mfGridShown;  //and how far apart its lines are in the view, as a flat one's may be further.
	bool						mbPlaneGrid;  //mpGrid's lines are a flat view's: the ground's are to be made again.
	SceneFocusFunc				mfFocus;  //What Zoom Extents fits and Orbit turns about, NULL for the scene and what's looked at.
	void*						mpvFocus;
	CComponentEvent<CSceneCanvasDraw>	mcDrawing;  //A frame is about to be drawn: whoever's lines are made from the view makes them.
	CComponentEvent<CSceneCanvasDraw>	mcKind;  //The view's kind isn't what it was.
	ETurntableKind				meKind;  //What it was when mcKind was last called.
	SRenderShading				msShading;
	ERenderShading				meFaces;  //How its faces were last drawn, which a wireframe goes back to.
	CComponentEvent<CSceneCanvasDraw>	mcShading;
	CArrayTurntable				masViewRedo;  //Where it was before each UndoView, the last most recent.

	float64						mfDrawMilliseconds;  //What drawing the last frame took, leaving out one that first showed a changed scene.
	bool						mbSceneChanged;  //The next frame is the first to show a changed scene: its time isn't kept.
	int64						miLastDrawn;  //When its last frame was done, 0 for none.
	CSceneViews*				mpcViews;  //What it's one of (SetViews), NULL for none: not held.
	CLabel*						mpcStatus;  //The page's: not held.
	CCanvas*					mpcCanvas;  //What it last drew, which holds it, and its window: not held.
	CWindow*					mpcWindow;
	bool						mbPosted;  //The next frame is posted to mpcWindow.
	bool						mbStatusPosted;  //PostedStatus is posted to mpcWindow.

public:
	void				Init(Ptr<CWindowTheme> pTheme, CLabel* pcStatus, Ptr<CViewedScene> pViewed = Ptr<CViewedScene>());
	void				Class(void) override;
	void				Free(void) override;

	Ptr<CViewedScene>	GetViewed(void) const;
	void				UseVulkan(bool bUse);
	void				SetVulkanDevice(Ptr<CVulkanDevice> pDevice);
	bool				ReadScene(const char* szFilename);
	void				SetScene(Ptr<CScene> pScene, const char* szName);
	void				SceneChanged(const char* szName);
	Ptr<CScene>			GetScene(void);
	Ptr<CVulkanDevice>	GetVulkanDevice(void);
	bool				IsVulkan(void);
	void				SwitchRenderer(void);
	void				SwitchPlaying(void);
	void				SetStatusLabel(CLabel* pcStatus);
	void				SetViews(CSceneViews* pcViews);
	float64				GetDrawMilliseconds(void) const;
	int64				GetLastDrawn(void) const;

	void				SceneStarted(void);  //Its viewed scene's to call, as the next two are.
	void				SceneRedraw(bool bChanged);
	void				RendererSwitched(void);

	bool				ScreenToPlane(int32 x, int32 y, SFloat32Vec3* psDest);
	bool				ScreenRay(int32 x, int32 y, SFloat32Ray* psDest);
	Ptr<CInstanceMesh>	PickAt(int32 x, int32 y, SScenePickHit* psHit = NULL, ScenePickPassFunc fPass = NULL, void* pvPass = NULL);
	bool				GetLinesView(SRenderLinesView* psDest);
	CComponentEvent<CSceneCanvasDraw>*	GetDrawingEvent(void);
	CComponentEvent<CSceneCanvasDraw>*	GetKindEvent(void);
	void				AddLines(Ptr<CRenderLines> pLines);
	void				RemoveLines(Ptr<CRenderLines> pLines);
	void				LinesChanged(void);
	void				SetGridShown(bool bShown);
	bool				IsGridShown(void);
	void				SetGridSpacing(float32 fSpacing);
	float32				GetGridShown(void) const;
	void				SetTripodShown(bool bShown);
	bool				IsTripodShown(void);
	bool				HitLines(int32 x, int32 y, float32 fWithin, SRenderLinesHit* psHit);
	Ptr<CImage>			GetImage(void) const;
	bool				Draw(Ptr<CCanvas> pCanvas) override;
	void				NextFrame(void);
	void				PostedStatus(void);

	void				ResetView(void);
	void				SetKind(ETurntableKind eKind);
	void				SetShading(ERenderShading eShading);
	ERenderShading		GetShading(void) const;
	void				SwitchWireframe(void);
	void				SetEdgesShown(bool bShown);
	bool				AreEdgesShown(void) const;
	void				SetEdgeColour(RenderEdgeColourFunc fColour, void* pvColour);
	void				AppendShading(CChars* pszDest);
	CComponentEvent<CSceneCanvasDraw>*	GetShadingEvent(void);
	void				StepView(bool bForward);
	void				Orbit(int32 iRight, int32 iDown);
	void				Pan(int32 iRight, int32 iDown);
	void				Zoom(float32 fFactor);
	void				ZoomAbout(float32 fFactor, int32 x, int32 y);
	void				ZoomExtents(void);
	void				SetFocus(SceneFocusFunc fFocus, void* pvFocus);
	void				KeepView(void);
	bool				UndoView(void);
	bool				RedoView(void);
	size				NumViewUndos(void) const;
	STurntable			GetView(void) const;
	void				SetView(STurntable* psView);
	float32				GetRadius(void);
	void				Look(float32 fRight, float32 fDown);
	void				Level(void);
	void				Roll(float32 fRadians);
	void				Walk(float32 fForward, float32 fRight, float32 fUp);
	void				SetWalking(bool bWalking, const char* szHow);

protected:
	void		StartView(void);
	bool		StartFromCamera(Ptr<CCamera> pCamera);
	void		StartFramed(void);
	void		PlaceCamera(void);
	void		PlaceFlatCamera(void);
	float32		FindLinesReach(SFloat32Vec3* psWhere);
	void		MakeGuides(void);
	void		MakeGroundGrid(void);
	CVulkanTarget*	FindVulkanTarget(Ptr<CCanvas> pCanvas);
	void		MakeFrame(void);
	bool		DrawRaster(void);
	void		SetStatus(void);
	void		Changed(void);
};


#endif // __SCENE_CANVAS_DRAW_H__

