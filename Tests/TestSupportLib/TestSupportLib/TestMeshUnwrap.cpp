#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshBoxEditor.h"
#include "SupportLib/MeshSphereEditor.h"
#include "SupportLib/MeshTorusEditor.h"
#include "SupportLib/MeshFlatFaces.h"
#include "SupportLib/MeshPlaneEditor.h"
#include "SupportLib/MeshUnwrap.h"
#include "SupportLib/MeshUVMeasures.h"
#include "TestLib/Assert.h"


//The spheres' and tori's segments around and along.  The W65C816 unwraps coarser ones (half the faces), as all its float
//arithmetic is in software: the finer ones take 35.7G cycles there.  The bounds below hold for both.
#ifdef __W65C816__
#define TEST_MESH_UNWRAP_SPHERE		16, 8
#define TEST_MESH_UNWRAP_TORUS		24, 8
#define TEST_MESH_UNWRAP_HELD		16, 8			//The sphere held to a largest layout, and its largest layouts.
#define TEST_MESH_UNWRAP_LARGEST	512, 300, 120
#else
#define TEST_MESH_UNWRAP_SPHERE		24, 12
#define TEST_MESH_UNWRAP_TORUS		32, 12
#define TEST_MESH_UNWRAP_HELD		24, 16
#define TEST_MESH_UNWRAP_LARGEST	2048, 600, 240
#endif // __W65C816__


//////////////////////////////////////////////////////////////////////////
//
// Every face has UVs, none is turned over or outside, no two overlap, and
// the layout is whole pages, its size on the layer.  Each chart has a
// rectangle within the layout.
//
//////////////////////////////////////////////////////////////////////////
static void AssertUnwrapped(CMesh* pcMesh, CMeshUnwrap* pcUnwrap)
{
	int		i;
	int*	piRect;

	AssertTrue(pcMesh->mcUVs.InUse());
	AssertInt(0, CountMeshUVFacesMissing(pcMesh, 0));
	AssertInt(0, CountMeshUVFacesTurned(pcMesh, 0));
	AssertInt(0, CountMeshUVsOutside(pcMesh, 0));
	AssertInt(0, CountMeshUVOverlaps(pcMesh, 0));
	AssertTrue(pcUnwrap->miLayoutWidth > 0);
	AssertInt(0, pcUnwrap->miLayoutWidth % MESH_UNWRAP_PAGE);
	AssertInt(0, pcUnwrap->miLayoutHeight % MESH_UNWRAP_PAGE);
	AssertInt(pcUnwrap->miLayoutWidth, pcMesh->mcUVs.mcLayers.Get(0)->miLayoutWidth);
	AssertInt(pcUnwrap->miLayoutHeight, pcMesh->mcUVs.mcLayers.Get(0)->miLayoutHeight);
	AssertSize((size)pcUnwrap->miNumCharts * 4, pcUnwrap->maiChartRects.NumElements());
	for (i = 0; i < pcUnwrap->miNumCharts; i++)
	{
		piRect = pcUnwrap->maiChartRects.Get((size)i * 4);
		AssertTrue((piRect[0] >= 0) && (piRect[1] >= 0) && (piRect[2] > 0) && (piRect[3] > 0));
		AssertTrue(piRect[0] + piRect[2] <= pcUnwrap->miLayoutWidth);
		AssertTrue(piRect[1] + piRect[3] <= pcUnwrap->miLayoutHeight);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A box 2 by 1 by 0.5 at 64 texels to the unit, box projected: six
// charts, one for each side, none stretched, all at 64 texels to the
// unit.  Its normals (made
// before the unwrap) are kept.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshUnwrapBox(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshUnwrap>	pUnwrap;
	Ptr<CMesh>			pMesh;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sStart;
	SMeshUVStretch		sStretch;

	sX.Init(2, 0, 0);
	sY.Init(0, 1, 0);
	sZ.Init(0, 0, 0.5f);
	sStart.Init(-1, -0.5f, -0.25f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 2, 2, 2);
	pEditor->AddModifier<CMeshFlatFaces>();
	pUnwrap = pEditor->AddModifier<CMeshUnwrap>(64.0f, MUC_Box, MUF_Projected);
	pMesh = pEditor->GetOutput();

	AssertUnwrapped(&pMesh, &pUnwrap);
	AssertInt(6, pUnwrap->miNumCharts);
	AssertTrue(pMesh->mcNormals.InUse());
	MeasureMeshUVStretch(&sStretch, &pMesh, 0, (float32)pUnwrap->miLayoutWidth, (float32)pUnwrap->miLayoutHeight, 64.0f);
	AssertInt(pMesh->NumFaces(), sStretch.iNumFaces);
	AssertFloat(1.0f, sStretch.fWorstAngle, 4);
	AssertFloat(1.0f, sStretch.fLeastArea, 4);
	AssertFloat(1.0f, sStretch.fMostArea, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// A sphere box projected: six charts, one about each axis, stretched as
// box projection stretches a slope (at most root 3 between two directions, and never
// more texels than the density).  A torus: unwrapped as well, in more
// charts.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshUnwrapCurved(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshUnwrap>	pUnwrap;
	Ptr<CMesh>			pMesh;
	SFloat32Vec3		sAxis;
	SFloat32Vec3		sCentre;
	SMeshUVStretch		sStretch;

	sAxis.Init(0, 0, 1);
	sCentre.Init(0.3f, -0.2f, 0.1f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshSphereEditor>(&sAxis, &sCentre, 1.0f, TEST_MESH_UNWRAP_SPHERE);
	pUnwrap = pEditor->AddModifier<CMeshUnwrap>(100.0f, MUC_Box, MUF_Projected);
	pMesh = pEditor->GetOutput();
	AssertUnwrapped(&pMesh, &pUnwrap);
	AssertInt(6, pUnwrap->miNumCharts);
	MeasureMeshUVStretch(&sStretch, &pMesh, 0, (float32)pUnwrap->miLayoutWidth, (float32)pUnwrap->miLayoutHeight, 100.0f);
	AssertTrue(sStretch.fWorstAngle < 1.75f);
	AssertTrue(sStretch.fMostArea < 1.001f);
	AssertTrue(sStretch.fLeastArea > 0.5f);

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshTorusEditor>(&sAxis, &sCentre, 2.0f, 0.5f, TEST_MESH_UNWRAP_TORUS);
	pUnwrap = pEditor->AddModifier<CMeshUnwrap>(100.0f, MUC_Box, MUF_Projected);
	pMesh = pEditor->GetOutput();
	AssertUnwrapped(&pMesh, &pUnwrap);
	AssertTrue(pUnwrap->miNumCharts > 6);
}


//////////////////////////////////////////////////////////////////////////
//
// Grown charts laid across their normals: a box's six faces are six
// charts, unstretched; a sphere is a few, each stretched where its faces
// slope from its normal (up to 4.6 times; LSCM keeps their shapes); a
// torus is clean, as charts that overlap themselves laid flat (round its
// inside) are grown again smaller.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshUnwrapGrown(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshUnwrap>	pUnwrap;
	Ptr<CMesh>			pMesh;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sStart;
	SFloat32Vec3		sAxis;
	SFloat32Vec3		sCentre;
	SMeshUVStretch		sStretch;

	sX.Init(2, 0, 0);
	sY.Init(0, 1, 0);
	sZ.Init(0, 0, 0.5f);
	sStart.Init(-1, -0.5f, -0.25f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 2, 2, 2);
	pUnwrap = pEditor->AddModifier<CMeshUnwrap>(64.0f, MUC_Grown, MUF_Projected);
	pMesh = pEditor->GetOutput();
	AssertUnwrapped(&pMesh, &pUnwrap);
	AssertInt(6, pUnwrap->miNumCharts);
	MeasureMeshUVStretch(&sStretch, &pMesh, 0, (float32)pUnwrap->miLayoutWidth, (float32)pUnwrap->miLayoutHeight, 64.0f);
	AssertFloat(1.0f, sStretch.fWorstAngle, 4);
	AssertFloat(1.0f, sStretch.fMostArea, 4);

	sAxis.Init(0, 0, 1);
	sCentre.Init(0.3f, -0.2f, 0.1f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshSphereEditor>(&sAxis, &sCentre, 1.0f, TEST_MESH_UNWRAP_SPHERE);
	pUnwrap = pEditor->AddModifier<CMeshUnwrap>(100.0f, MUC_Grown, MUF_Projected);
	pMesh = pEditor->GetOutput();
	AssertUnwrapped(&pMesh, &pUnwrap);
	MeasureMeshUVStretch(&sStretch, &pMesh, 0, (float32)pUnwrap->miLayoutWidth, (float32)pUnwrap->miLayoutHeight, 100.0f);
	AssertTrue(pUnwrap->miNumCharts <= 12);
	AssertTrue(sStretch.fMeanAngle < 1.5f);

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshTorusEditor>(&sAxis, &sCentre, 2.0f, 0.5f, TEST_MESH_UNWRAP_TORUS);
	pUnwrap = pEditor->AddModifier<CMeshUnwrap>(100.0f, MUC_Grown, MUF_Projected);
	pMesh = pEditor->GetOutput();
	AssertUnwrapped(&pMesh, &pUnwrap);
	AssertTrue(pUnwrap->miNumCharts < 40);
}


//////////////////////////////////////////////////////////////////////////
//
// Charts laid flat by LSCM: a box's six faces as before, unstretched; a
// sphere and a torus in box charts and in grown charts, their faces'
// angles kept to within 1.15 times (laid across their normals, grown
// charts stretch the sphere's 4.6 times) and their texels per area near
// the density.  Their charts cover from 0.44 to 0.63 of their layouts
// (packed as rectangles, 0.31 to 0.53): the rest is gutters, the cells
// round charts' edges and whole pages (so a layout a page taller, as
// builds whose floats differ can pack, covers a tenth less).
//
//////////////////////////////////////////////////////////////////////////
void TestMeshUnwrapConformal(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshUnwrap>	pUnwrap;
	Ptr<CMesh>			pMesh;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sStart;
	SFloat32Vec3		sAxis;
	SFloat32Vec3		sCentre;
	SMeshUVStretch		sStretch;
	float32				afCovered[4];
	int					i;

	sX.Init(2, 0, 0);
	sY.Init(0, 1, 0);
	sZ.Init(0, 0, 0.5f);
	sStart.Init(-1, -0.5f, -0.25f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 2, 2, 2);
	pUnwrap = pEditor->AddModifier<CMeshUnwrap>(64.0f, MUC_Grown, MUF_Conformal);
	pMesh = pEditor->GetOutput();
	AssertUnwrapped(&pMesh, &pUnwrap);
	AssertInt(6, pUnwrap->miNumCharts);
	MeasureMeshUVStretch(&sStretch, &pMesh, 0, (float32)pUnwrap->miLayoutWidth, (float32)pUnwrap->miLayoutHeight, 64.0f);
	AssertFloat(1.0f, sStretch.fWorstAngle, 3);
	AssertFloat(1.0f, sStretch.fLeastArea, 3);
	AssertFloat(1.0f, sStretch.fMostArea, 3);

	sAxis.Init(0, 0, 1);
	sCentre.Init(0.3f, -0.2f, 0.1f);
	for (i = 0; i < 4; i++)
	{
		pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
		if (i < 2)
		{
			pEditor->AddModifier<CMeshSphereEditor>(&sAxis, &sCentre, 1.0f, TEST_MESH_UNWRAP_SPHERE);
		}
		else
		{
			pEditor->AddModifier<CMeshTorusEditor>(&sAxis, &sCentre, 2.0f, 0.5f, TEST_MESH_UNWRAP_TORUS);
		}
		pUnwrap = pEditor->AddModifier<CMeshUnwrap>(100.0f, ((i % 2) == 0) ? MUC_Box : MUC_Grown, MUF_Conformal);
		pMesh = pEditor->GetOutput();
		AssertUnwrapped(&pMesh, &pUnwrap);
		MeasureMeshUVStretch(&sStretch, &pMesh, 0, (float32)pUnwrap->miLayoutWidth, (float32)pUnwrap->miLayoutHeight, 100.0f);
		AssertTrue(sStretch.fWorstAngle < 1.15f);
		AssertTrue(sStretch.fMeanAngle < 1.08f);
		AssertTrue(sStretch.fLeastArea > 0.7f);
		AssertTrue(sStretch.fMostArea < 1.6f);
		afCovered[i] = MeasureMeshUVArea(&pMesh, 0);
	}
	AssertTrue(afCovered[0] > 0.4f);
	AssertTrue(afCovered[1] > 0.4f);
	AssertTrue(afCovered[2] > 0.4f);
	AssertTrue(afCovered[3] > 0.4f);
}


//////////////////////////////////////////////////////////////////////////
//
// A sphere in grown charts by ARAP (the default): clean, its texels per
// area kept nearer the density than LSCM keeps them (0.77 to 1.48 there,
// 0.88 to 1.14 here), its angles a little less kept.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshUnwrapRigid(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshUnwrap>	pUnwrap;
	Ptr<CMesh>			pMesh;
	SFloat32Vec3		sAxis;
	SFloat32Vec3		sCentre;
	SMeshUVStretch		sStretch;

	sAxis.Init(0, 0, 1);
	sCentre.Init(0.3f, -0.2f, 0.1f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshSphereEditor>(&sAxis, &sCentre, 1.0f, TEST_MESH_UNWRAP_SPHERE);
	pUnwrap = pEditor->AddModifier<CMeshUnwrap>(100.0f);
	pMesh = pEditor->GetOutput();
	AssertInt(MUF_Rigid, pUnwrap->meFlatten);
	AssertUnwrapped(&pMesh, &pUnwrap);
	MeasureMeshUVStretch(&sStretch, &pMesh, 0, (float32)pUnwrap->miLayoutWidth, (float32)pUnwrap->miLayoutHeight, 100.0f);
	AssertTrue(sStretch.fLeastArea > 0.85f);
	AssertTrue(sStretch.fMostArea < 1.2f);
	AssertTrue(sStretch.fWorstAngle < 1.3f);
}


//////////////////////////////////////////////////////////////////////////
//
// A flat plane fX by fY units at 128 texels to the unit, unwrapped.  One
// chart would be wider than MESH_UNWRAP_LARGEST, so it's cut until no piece
// is: at least iLeastCharts of them, every face still unstretched.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestMeshUnwrapCut(float32 fX, float32 fY, int iSegmentsX, int iSegmentsY, int iLeastCharts)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshUnwrap>	pUnwrap;
	Ptr<CMesh>			pMesh;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sStart;
	SMeshUVStretch		sStretch;

	sX.Init(fX, 0, 0);
	sY.Init(0, fY, 0);
	sStart.Init(0, 0, 0);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshPlaneEditor>(&sX, &sY, &sStart, iSegmentsX, iSegmentsY);
	pUnwrap = pEditor->AddModifier<CMeshUnwrap>(128.0f);
	pMesh = pEditor->GetOutput();

	AssertUnwrapped(&pMesh, &pUnwrap);
	AssertTrue(pUnwrap->miNumCharts >= iLeastCharts);
	MeasureMeshUVStretch(&sStretch, &pMesh, 0, (float32)pUnwrap->miLayoutWidth, (float32)pUnwrap->miLayoutHeight, 128.0f);
	AssertInt(pMesh->NumFaces(), sStretch.iNumFaces);
	AssertFloat(1.0f, sStretch.fWorstAngle, 2);
	AssertFloat(1.0f, sStretch.fLeastArea, 2);
	AssertFloat(1.0f, sStretch.fMostArea, 2);
}


//////////////////////////////////////////////////////////////////////////
//
// A strip 20 by 1 (2560 texels long) and a square 12 by 12 (1536 across):
// flat, so growing charts again can't split them; they're cut.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshUnwrapCut(void)
{
	AssertTestMeshUnwrapCut(20.0f, 1.0f, 20, 1, 3);
	AssertTestMeshUnwrapCut(12.0f, 12.0f, 6, 6, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// A unit square with a fin a fiftieth of a unit high standing up from one
// of its edges, at 64 texels to the unit.  The fin grows a chart of its
// own, a few texels across, smaller than its gutters, so it joins the
// square's: one chart, unwrapped as every other.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshUnwrapMergeSmall(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshUnwrap>	pUnwrap;
	Ptr<CMesh>			pMesh;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddCorner(0, 0, 0);
	pEditor->AddCorner(1, 0, 0);
	pEditor->AddCorner(1, 1, 0);
	pEditor->AddCorner(0, 1, 0);
	pEditor->AddCorner(1.0f, 0.5f, 0.02f);
	pEditor->AddFace(0, 1, 2);
	pEditor->AddFace(0, 2, 3);
	pEditor->AddFace(1, 4, 2);
	pUnwrap = pEditor->AddModifier<CMeshUnwrap>(64.0f, MUC_Grown, MUF_Conformal);
	pMesh = pEditor->GetOutput();
	AssertUnwrapped(&pMesh, &pUnwrap);
	AssertInt(1, pUnwrap->miNumCharts);
}


//////////////////////////////////////////////////////////////////////////
//
// A square (chart 0), a fin standing on its edge (chart 1) and a second
// fin joined to the first alone (chart 2), each too far from the others to
// grow into them.  Both fins are small: the first joins the square, and the
// second, whose only neighbour was a small chart, stays itself, so every
// face is in a chart that's still there.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshUnwrapMergeChain(void)
{
	Ptr<CMeshEditor>	pEditor;
	CMeshCharts			cCharts;
	CArrayInt			aiSmall;
	int					iFace;
	int					iChart;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddCorner(0, 0, 0);
	pEditor->AddCorner(1, 0, 0);
	pEditor->AddCorner(1, 1, 0);
	pEditor->AddCorner(0, 1, 0);
	pEditor->AddCorner(1.0f, 0.5f, 1.0f);
	pEditor->AddCorner(2.0f, 1.0f, 0.0f);
	pEditor->AddFace(0, 1, 2);
	pEditor->AddFace(0, 2, 3);
	pEditor->AddFace(1, 4, 2);
	pEditor->AddFace(2, 4, 5);

	cCharts.Init();
	cCharts.Grow(&pEditor->mpMesh);
	AssertInt(3, cCharts.NumCharts());
	AssertInt(0, cCharts.maiFaceCharts.GetValue(0));
	AssertInt(1, cCharts.maiFaceCharts.GetValue(2));
	AssertInt(2, cCharts.maiFaceCharts.GetValue(3));

	aiSmall.Init();
	aiSmall.Add(1);
	aiSmall.Add(2);
	AssertTrue(cCharts.Merge(&pEditor->mpMesh, &aiSmall));
	AssertInt(2, cCharts.NumCharts());
	for (iFace = 0; iFace < 4; iFace++)
	{
		iChart = cCharts.maiFaceCharts.GetValue((lsize)iFace);
		AssertTrue((iChart >= 0) && (iChart < cCharts.NumCharts()));
	}
	AssertInt(0, cCharts.maiFaceCharts.GetValue(2));
	AssertInt(1, cCharts.maiFaceCharts.GetValue(3));
	aiSmall.Kill();
	cCharts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A box, a sphere and a torus unwrapped together, mbOnPages and not.  On
// pages, at least half the charts are within a page (or start on a page's
// corner), far more than by chance, and the layout is no more than a tenth
// larger (it is no larger: 16 of 24, 480 by 480 either way).
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshUnwrap> TestMeshUnwrapPagesOf(bool bOnPages, Ptr<CMesh>& pMesh)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshUnwrap>	pUnwrap;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sStart;

	sX.Init(2, 0, 0);
	sY.Init(0, 1, 0);
	sZ.Init(0, 0, 0.5f);
	sStart.Init(-1, -0.5f, -0.25f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 2, 2, 2);
	sStart.Init(3, 0, 0);
	pEditor->AddModifier<CMeshSphereEditor>(&sZ, &sStart, 0.75f, 12, 8);
	sStart.Init(6, 0, 0);
	pEditor->AddModifier<CMeshTorusEditor>(&sZ, &sStart, 1.0f, 0.3f, 12, 6);
	pEditor->AddModifier<CMeshFlatFaces>();
	pUnwrap = pEditor->AddModifier<CMeshUnwrap>(64.0f);
	pUnwrap->mbOnPages = bOnPages;
	pMesh = pEditor->GetOutput();
	return pUnwrap;
}


void TestMeshUnwrapOnPages(void)
{
	Ptr<CMeshUnwrap>	pFree;
	Ptr<CMeshUnwrap>	pPaged;
	Ptr<CMesh>			pMesh;
	int32				iFreeArea;
	int32				iPagedArea;

	pFree = TestMeshUnwrapPagesOf(false, pMesh);
	AssertUnwrapped(&pMesh, &pFree);
	pPaged = TestMeshUnwrapPagesOf(true, pMesh);
	AssertUnwrapped(&pMesh, &pPaged);
	AssertInt(pFree->miNumCharts, pPaged->miNumCharts);

	iFreeArea = (int32)pFree->miLayoutWidth * pFree->miLayoutHeight;
	iPagedArea = (int32)pPaged->miLayoutWidth * pPaged->miLayoutHeight;
	AssertTrue(pPaged->NumChartsOnPages() >= pFree->NumChartsOnPages() * 2);
	AssertTrue(pPaged->NumChartsOnPages() * 2 >= pPaged->miNumCharts);
	AssertTrue(iPagedArea * 10 <= iFreeArea * 11);
}


//////////////////////////////////////////////////////////////////////////
//
// A layout held to a largest: one that's under it is the layout there'd be
// with none, and one over it is made at fewer texels a unit, as many as fill
// at least two thirds of it one way, and is whole in every other way.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshUnwrapLargest(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshUnwrap>	pUnwrap;
	Ptr<CMesh>			pMesh;
	SFloat32Vec3		sAxis;
	SFloat32Vec3		sCentre;
	SFloat32Vec2		sUV;
	int					iWidth;
	int					iHeight;
	int					iSide;
	int					i;
	float32				fWhole;
	static const int	aiLargest[] = { TEST_MESH_UNWRAP_LARGEST };

	pUnwrap = TestMeshUnwrapPagesOf(true, pMesh);
	iWidth = pUnwrap->miLayoutWidth;
	iHeight = pUnwrap->miLayoutHeight;
	sUV = *pMesh->mcUVs.mcLayers.Get(0)->mcUVs.Get(5);
	AssertFloat(64.0f, pUnwrap->GetLayoutTexelsPerUnit(), 4);
	pUnwrap->SetLargestLayout(4096);
	pMesh = pUnwrap->Modify(LT_Persistent, pMesh);
	AssertInt(iWidth, pUnwrap->miLayoutWidth);
	AssertInt(iHeight, pUnwrap->miLayoutHeight);
	AssertFloat(64.0f, pUnwrap->GetLayoutTexelsPerUnit(), 4);
	AssertFloat(sUV.x, pMesh->mcUVs.mcLayers.Get(0)->mcUVs.Get(5)->x, 6);
	AssertFloat(sUV.y, pMesh->mcUVs.mcLayers.Get(0)->mcUVs.Get(5)->y, 6);

	//A sphere 100 across would be a layout about 16,000 a side.
	sAxis.Init(0, 0, 1);
	sCentre.Init(0, 0, 0);
	for (i = 0; i < (int)(sizeof(aiLargest) / sizeof(aiLargest[0])); i++)
	{
		pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
		pEditor->AddModifier<CMeshSphereEditor>(&sAxis, &sCentre, 50.0f, TEST_MESH_UNWRAP_HELD);
		pUnwrap = pEditor->AddModifier<CMeshUnwrap>(128.0f);
		pUnwrap->SetLargestLayout(aiLargest[i]);
		pMesh = pEditor->GetOutput();
		AssertUnwrapped(&pMesh, &pUnwrap);
		iSide = (pUnwrap->miLayoutWidth > pUnwrap->miLayoutHeight) ? pUnwrap->miLayoutWidth : pUnwrap->miLayoutHeight;
		AssertTrue(iSide <= aiLargest[i]);
		AssertTrue(iSide * 3 >= aiLargest[i] * 2);
		AssertTrue(pUnwrap->GetLayoutTexelsPerUnit() < aiLargest[i] / 100.0f);
		AssertFloat(128.0f, pUnwrap->mfTexelsPerUnit, 4);  //The setting isn't changed.
	}

	//A quick look at a quarter of the density has about a quarter of what fits (packed, a layout is larger than was worked out
	//for it, and the whole one is made smaller to fit), not all of it.
	pUnwrap->SetLargestLayout(aiLargest[0]);
	pMesh = pUnwrap->Modify(LT_Persistent, pMesh);
	fWhole = pUnwrap->GetLayoutTexelsPerUnit();
	pUnwrap->mfTexelsPerUnit = 32.0f;
	pUnwrap->SetLargestLayout(aiLargest[0], 0.25f);
	pMesh = pUnwrap->Modify(LT_Persistent, pMesh);
	AssertUnwrapped(&pMesh, &pUnwrap);
	AssertTrue(pUnwrap->GetLayoutTexelsPerUnit() < fWhole * 0.5f);
	AssertTrue(pUnwrap->GetLayoutTexelsPerUnit() > fWhole * 0.2f);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshUnwrap(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestMeshUnwrapBox();
	ObjectsFlush();
	TestMeshUnwrapCurved();
	ObjectsFlush();
	TestMeshUnwrapGrown();
	ObjectsFlush();
	TestMeshUnwrapMergeSmall();
	ObjectsFlush();
	TestMeshUnwrapMergeChain();
	ObjectsFlush();
	TestMeshUnwrapOnPages();
	ObjectsFlush();
	TestMeshUnwrapCut();
	ObjectsDiscard();
	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}


//////////////////////////////////////////////////////////////////////////
//
// Apart from the charts' tests, as the flattening's are.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshUnwrapLargestLayout(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestMeshUnwrapLargest();
	ObjectsDiscard();
	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}


//////////////////////////////////////////////////////////////////////////
//
// Apart from the charts' tests, so each runs in its own program on the
// 65 targets, within its instructions.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshUnwrapFlattening(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestMeshUnwrapConformal();
	ObjectsFlush();
	TestMeshUnwrapRigid();
	ObjectsDiscard();
	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}

