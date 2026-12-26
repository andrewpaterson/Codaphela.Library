#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/NumberControl.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/MeshEditor.h"
#include "RenderLib/CookedMesh.h"
#include "RasterLib/RasterMesh.h"
#include "RasterRenderLib/RasterMeshBuild.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMaterial> TestCookedMaterial(float32 fAlpha, float32 fRed, float32 fBlue)
{
	Ptr<CMaterial>	pMaterial;

	pMaterial = OPMalloc<CMaterial>();
	pMaterial->msProperties.mcDiffuseColour.Init(fAlpha, fRed, 0.0f, fBlue);
	return pMaterial;
}


//////////////////////////////////////////////////////////////////////////
//
// A square of two faces, red then half transparent blue, and a red face
// beside it whose corner it shares with the square has another UV there.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshEditor> TestCookedSquare(void)
{
	Ptr<CMeshEditor>	pEditor;
	CMesh*				pcMesh;
	CMeshUVLayer*		pcLayer;
	int					aiFaceUVs[3][3] = { { 0, 1, 2 }, { 0, 2, 3 }, { 4, 1, 2 } };
	int					i;
	int					k;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pcMesh = &pEditor->mpMesh;
	pcMesh->mcUVs.mbInUse = true;
	pcMesh->mcUVs.AddLayer(pcMesh->GetConnectivity());
	pcMesh->mcMaterials.mbInUse = true;
	pcMesh->mcMaterials.mapMaterials.Add(TestCookedMaterial(1.0f, 1.0f, 0.0f));
	pcMesh->mcMaterials.mapMaterials.Add(TestCookedMaterial(0.5f, 0.0f, 1.0f));

	pEditor->AddCorner(0, 0, 0);
	pEditor->AddCorner(1, 0, 0);
	pEditor->AddCorner(1, 1, 0);
	pEditor->AddCorner(0, 1, 0);
	pEditor->AddCorner(2, 0, 0);
	pEditor->AddFace(0, 1, 2);
	pEditor->AddFace(0, 2, 3);
	pEditor->AddFace(1, 4, 2);

	pcLayer = pcMesh->mcUVs.mcLayers.Get(0);
	for (i = 0; i < 5; i++)
	{
		pcLayer->mcUVs.Add()->Init((float32)i, 0.5f);
	}
	for (i = 0; i < 3; i++)
	{
		for (k = 0; k < 3; k++)
		{
			pcLayer->mcFaces.Get(i)->aiUVs[k] = aiFaceUVs[i][k];
		}
	}
	pcMesh->mcMaterials.mcFaces.SetValue(0, 0);
	pcMesh->mcMaterials.mcFaces.SetValue(1, 1);
	pcMesh->mcMaterials.mcFaces.SetValue(2, 0);
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// A corner is one vertex unless its faces give it different UVs.  The
// triangles are by submesh, each in the order its faces are, and a
// submesh is a material and whether it's transparent, with the material's
// diffuse colour.  A raster mesh built from it has those colours.
//
//////////////////////////////////////////////////////////////////////////
void TestCookedMeshVerticesAndSubmeshes(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CCookedMesh>	pCooked;
	Ptr<CRasterMesh>	pRaster;
	SCookedSubmesh*		psSubmesh;
	int32				aiCorners[6] = { 0, 1, 2, 3, 1, 4 };
	uint32				auiIndices[9] = { 0, 1, 2,  4, 5, 2,  0, 2, 3 };
	CWorkProgress		cProgress;
	uint16				uiDone;
	size				i;

	pEditor = TestCookedSquare();
	pCooked = OTMalloc<CCookedMesh>();
	cProgress.Init(&uiDone);
	pCooked->Cook(&pEditor->mpMesh, true, &cProgress);
	AssertInt(WORK_PROGRESS_WHOLE, uiDone);

	AssertSize(6, pCooked->NumVertices());
	AssertSize(3, pCooked->NumTriangles());
	for (i = 0; i < 6; i++)
	{
		AssertInt(aiCorners[i], pCooked->maiCorners.GetValue(i));
	}
	for (i = 0; i < 9; i++)
	{
		AssertInt((int)auiIndices[i], (int)pCooked->mauiIndices.GetValue(i));
	}
	AssertTrue(pCooked->HasUVs());
	AssertFalse(pCooked->HasColours());
	AssertFalse(pCooked->IsSkinned());
	AssertFloat(4.0f, pCooked->masUVs.Get(4)->x, 3);
	AssertFloat(1.0f, pCooked->masUVs.Get(1)->x, 3);
	AssertFloat(0.0f, pCooked->masNormals.Get(0)->z, 3);
	AssertFloat(2.0f, pCooked->msMax.x, 3);
	AssertFloat(1.0f, pCooked->msMax.y, 3);
	AssertFloat(0.0f, pCooked->msMin.x, 3);

	AssertSize(2, pCooked->masSubmeshes.NumElements());
	psSubmesh = pCooked->masSubmeshes.Get(0);
	AssertInt(0, psSubmesh->iSlot);
	AssertIntHex((int32)0xFFFF0000, (int32)psSubmesh->uiColour);
	AssertFalse(psSubmesh->bTransparent);
	AssertInt(0, (int)psSubmesh->uiFirstIndex);
	AssertInt(6, (int)psSubmesh->uiNumIndices);
	psSubmesh = pCooked->masSubmeshes.Get(1);
	AssertInt(1, psSubmesh->iSlot);
	AssertIntHex((int32)0x800000FF, (int32)psSubmesh->uiColour);
	AssertTrue(psSubmesh->bTransparent);
	AssertInt(6, (int)psSubmesh->uiFirstIndex);
	AssertTrue(&pCooked->mapMaterials.Get(1) == &pEditor->mpMesh->mcMaterials.mapMaterials.Get(1));

	pRaster = OTMalloc<CRasterMesh>();
	BuildRasterMesh(&pRaster, &pCooked, 100);
	AssertSize(6, pRaster->masVertices.NumElements());
	AssertSize(2, pRaster->masOpaque.NumElements());
	AssertSize(1, pRaster->masTransparent.NumElements());
	AssertIntHex((int32)0xFFFF0000, (int32)pRaster->masOpaque.Get(1)->uiColour);
	AssertIntHex((int32)0x800000FF, (int32)pRaster->masTransparent.Get(0)->uiColour);
	AssertInt(200, pRaster->msMax.x);
}


//////////////////////////////////////////////////////////////////////////
//
// A vertex's colour is its corner's in that face, and a corner with two
// colours is two vertices.  A face whose first corner is transparent is.
// A mesh with no materials has one submesh, grey.
//
//////////////////////////////////////////////////////////////////////////
void TestCookedMeshColours(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CCookedMesh>	pCooked;
	CMesh*				pcMesh;
	int					k;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pcMesh = &pEditor->mpMesh;
	pcMesh->mcColours.mbInUse = true;
	pEditor->AddCorner(0, 0, 0);
	pEditor->AddCorner(1, 0, 0);
	pEditor->AddCorner(0, 1, 0);
	pEditor->AddCorner(1, 1, 0);
	pEditor->AddFace(0, 1, 2);
	pEditor->AddFace(2, 1, 3);
	pcMesh->mcColours.mcColours.Add(Set32BitColour(255u, 0u, 0u, 255u));
	pcMesh->mcColours.mcColours.Add(Set32BitColour(0u, 255u, 0u, 128u));
	for (k = 0; k < 3; k++)
	{
		pcMesh->mcColours.mcFaces.Get(0)->aiCornerColours[k] = 0;
		pcMesh->mcColours.mcFaces.Get(1)->aiCornerColours[k] = 1;
	}

	pCooked = OTMalloc<CCookedMesh>();
	pCooked->Cook(pcMesh);
	AssertTrue(pCooked->HasColours());
	AssertSize(6, pCooked->NumVertices());
	AssertIntHex((int32)0xFFFF0000, (int32)pCooked->mauiColours.GetValue(0));
	AssertIntHex((int32)0x8000FF00, (int32)pCooked->mauiColours.GetValue(3));
	AssertSize(2, pCooked->masSubmeshes.NumElements());
	AssertInt(-1, pCooked->masSubmeshes.Get(0)->iSlot);
	AssertIntHex((int32)0xFFCCCCCC, (int32)pCooked->masSubmeshes.Get(0)->uiColour);
	AssertTrue(pCooked->masSubmeshes.Get(1)->bTransparent);
	AssertTrue(pCooked->mapMaterials.Get(0).IsNull());
}


//////////////////////////////////////////////////////////////////////////
//
// A vertex's weights are its corner's, made to add up to one, most first,
// and none of nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestCookedMeshSkin(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CCookedMesh>	pCooked;
	CMesh*				pcMesh;
	SSkinWeight*		psWeight;
	SCookedSkinVertex*	psSkin;
	SFloat4x4			sIdentity;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pcMesh = &pEditor->mpMesh;
	pcMesh->mcSkin.mbInUse = true;
	pEditor->AddCorner(0, 0, 0);
	pEditor->AddCorner(1, 0, 0);
	pEditor->AddCorner(0, 1, 0);
	pEditor->AddFace(0, 1, 2);
	psWeight = pcMesh->mcSkin.mcSkinVerts.Get(1)->mcWeights.Add();
	psWeight->iMatrix = 0;
	psWeight->fWeight = 1.0f;
	psWeight = pcMesh->mcSkin.mcSkinVerts.Get(1)->mcWeights.Add();
	psWeight->iMatrix = 1;
	psWeight->fWeight = 3.0f;
	psWeight = pcMesh->mcSkin.mcSkinVerts.Get(1)->mcWeights.Add();
	psWeight->iMatrix = 2;
	psWeight->fWeight = 0.0f;
	sIdentity.Identity();
	pcMesh->mcSkin.mcInverseSkinMatricies.Add(&sIdentity);
	pcMesh->mcSkin.mcInverseSkinMatricies.Add(&sIdentity);
	pcMesh->mcSkin.mcInverseSkinMatricies.Add(&sIdentity);

	pCooked = OTMalloc<CCookedMesh>();
	pCooked->Cook(pcMesh);
	AssertTrue(pCooked->IsSkinned());
	AssertInt(3, (int)pCooked->muiNumMatrices);
	AssertSize(3, pCooked->masSkinVertices.NumElements());
	AssertInt(0, (int)pCooked->masSkinVertices.Get(0)->uiCount);
	psSkin = pCooked->masSkinVertices.Get(1);
	AssertInt(2, (int)psSkin->uiCount);
	AssertInt(1, (int)pCooked->masSkinWeights.Get(psSkin->uiFirst)->uiMatrix);
	AssertFloat(0.75f, pCooked->masSkinWeights.Get(psSkin->uiFirst)->fWeight, 3);
	AssertInt(0, (int)pCooked->masSkinWeights.Get(psSkin->uiFirst + 1)->uiMatrix);
	AssertFloat(0.25f, pCooked->masSkinWeights.Get(psSkin->uiFirst + 1)->fWeight, 3);
}


//////////////////////////////////////////////////////////////////////////
//
// A triangle with two UV layers: the unwrap's on the first and a tiling
// texture's (UVs past one, to repeat) on the second.  Its vertices take
// the UVs of the layer its material's diffuse image reads.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestCookedLayer(EUVSource eSource, float32 fExpectedU)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMaterial>		pMaterial;
	Ptr<CCookedMesh>	pCooked;
	CMesh*				pcMesh;
	CMeshUVLayer*		pcLayer;
	int					iLayer;
	int					k;

	pMaterial = TestCookedMaterial(1.0f, 1.0f, 1.0f);
	pMaterial->GetImage(MI_Diffuse)->meUVSource = eSource;
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pcMesh = &pEditor->mpMesh;
	pcMesh->mcUVs.mbInUse = true;
	pcMesh->mcUVs.AddLayer(pcMesh->GetConnectivity());
	pcMesh->mcUVs.AddLayer(pcMesh->GetConnectivity());
	pcMesh->mcMaterials.mbInUse = true;
	pcMesh->mcMaterials.mapMaterials.Add(pMaterial);
	pEditor->AddCorner(0, 0, 0);
	pEditor->AddCorner(1, 0, 0);
	pEditor->AddCorner(0, 1, 0);
	pEditor->AddFace(0, 1, 2);
	pcMesh->mcMaterials.mcFaces.SetValue(0, 0);
	for (iLayer = 0; iLayer < 2; iLayer++)
	{
		pcLayer = pcMesh->mcUVs.mcLayers.Get((size)iLayer);
		for (k = 0; k < 3; k++)
		{
			pcLayer->mcUVs.Add()->Init((iLayer == 0) ? 0.25f : 3.0f, (float32)k);
			pcLayer->mcFaces.Get(0)->aiUVs[k] = k;
		}
	}

	pCooked = OTMalloc<CCookedMesh>();
	pCooked->Cook(pcMesh);
	AssertTrue(pCooked->HasUVs());
	AssertSize(3, pCooked->NumVertices());
	for (k = 0; k < 3; k++)
	{
		AssertFloat(fExpectedU, pCooked->masUVs.Get((size)k)->x, 3);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first layer unless the material says, and the first if the mesh
// hasn't the layer it says.
//
//////////////////////////////////////////////////////////////////////////
void TestCookedMeshUVLayers(void)
{
	AssertTestCookedLayer(UVS_0, 0.25f);
	AssertTestCookedLayer(UVS_1, 3.0f);
	AssertTestCookedLayer(UVS_5, 0.25f);
}


//////////////////////////////////////////////////////////////////////////
//
// A strip of two squares facing +z, from x 0 to 2, whose UVs are mirrored
// at x 1: U grows along +x on the left and along -x on the right, and
// down the image is -y on both.  Every corner has the one normal, tilted
// towards +x if bTilted, and every face is pMaterial.
//
//////////////////////////////////////////////////////////////////////////
static void TestCookedMirroredStrip(CMesh* pcMesh, Ptr<CMaterial> pMaterial, bool bTilted)
{
	CMeshUVLayer*	pcLayer;
	int				aiFaces[4][3] = { { 0, 1, 4 }, { 0, 4, 3 }, { 1, 2, 5 }, { 1, 5, 4 } };
	int				i;
	int				k;
	int				x;

	pcMesh->mcNormals.mbInUse = true;
	pcMesh->mcUVs.mbInUse = true;
	pcMesh->mcUVs.AddLayer(pcMesh->GetConnectivity());
	pcMesh->mcMaterials.mbInUse = true;
	pcMesh->mcMaterials.mapMaterials.Add(pMaterial);
	for (i = 0; i < 6; i++)
	{
		pcMesh->AddCorner((float32)(i % 3), (float32)(i / 3), 0.0f);
	}
	for (i = 0; i < 4; i++)
	{
		pcMesh->AddFace(aiFaces[i][0], aiFaces[i][1], aiFaces[i][2]);
	}

	pcLayer = pcMesh->mcUVs.mcLayers.Get(0);
	for (i = 0; i < 6; i++)
	{
		x = i % 3;
		pcLayer->mcUVs.Add()->Init((float32)((x <= 1) ? x : 2 - x), 1.0f - (float32)(i / 3));
	}
	//One corner normal, after the four flat ones.
	if (bTilted)
	{
		pcMesh->AddNormal(0.6f, 0.0f, 0.8f);
	}
	else
	{
		pcMesh->AddNormal(0.0f, 0.0f, 1.0f);
	}
	for (i = 0; i < 4; i++)
	{
		pcMesh->mcMaterials.mcFaces.SetValue((size)i, 0);
		for (k = 0; k < 3; k++)
		{
			pcLayer->mcFaces.Get(i)->aiUVs[k] = aiFaces[i][k];
			pcMesh->mcNormals.mcFaces.Get(i)->aiCornerNormals[k] = 4;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A material whose bump image is in eSpace.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMaterial> TestCookedBumpMaterial(EBumpSpace eSpace, bool bUnlit)
{
	Ptr<CMaterial>	pMaterial;
	Ptr<CImage>		pImage;

	pImage = OPMalloc<CImage>(1, 1, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	memset(pImage->GetData(), 128, 3);
	pMaterial = TestCookedMaterial(1.0f, 1.0f, 1.0f);
	pMaterial->GetImage(MI_Bump)->mpImage = pImage;
	pMaterial->msProperties.meBumpSpace = eSpace;
	pMaterial->msProperties.mbUnlit = bUnlit;
	return pMaterial;
}


//////////////////////////////////////////////////////////////////////////
//
// Each vertex's tangent is the way U grows, at right angles to its normal,
// and w says down the image is the normal crossed with it (1) or the other
// way (-1): -1 on the left, where the normal crossed with the tangent is
// +y, and 1 on the right.  The corners on the mirror line are two
// vertices each, one with each w.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestCookedTangents(bool bTilted)
{
	Ptr<CMesh>			pMesh;
	Ptr<CCookedMesh>	pCooked;
	SFloat32Vec4*		psTangent;
	SFloat32Vec3*		psNormal;
	size				i;
	float32				fX;
	float32				fZ;
	float32				fSide;

	pMesh = OPMalloc<CMesh>();
	TestCookedMirroredStrip(&pMesh, TestCookedBumpMaterial(BS_Tangent, false), bTilted);
	pCooked = OTMalloc<CCookedMesh>();
	pCooked->Cook(&pMesh);

	AssertTrue(pCooked->HasTangents());
	AssertTrue(pCooked->masSubmeshes.Get(0)->bTangentBump);
	AssertSize(8, pCooked->NumVertices());
	AssertSize(8, pCooked->masTangents.NumElements());
	fX = bTilted ? 0.8f : 1.0f;
	fZ = bTilted ? -0.6f : 0.0f;
	for (i = 0; i < 12; i++)
	{
		fSide = (i < 6) ? 1.0f : -1.0f;
		psTangent = pCooked->masTangents.Get(pCooked->mauiIndices.GetValue(i));
		AssertFloat(fSide * fX, psTangent->x, 3);
		AssertFloat(0.0f, psTangent->y, 3);
		AssertFloat(fSide * fZ, psTangent->z, 3);
		AssertFloat(-fSide, psTangent->w, 3);
		psNormal = pCooked->masNormals.Get(pCooked->mauiIndices.GetValue(i));
		AssertFloat(0.0f, psNormal->x * psTangent->x + psNormal->y * psTangent->y + psNormal->z * psTangent->z, 3);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only a mesh with a bump image in tangent space, drawn lit and cooked
// with tangents (bTangents), has tangents; the others' corners on the
// mirror line are one vertex each.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestCookedNoTangents(EBumpSpace eSpace, bool bUnlit, bool bTangents)
{
	Ptr<CMesh>			pMesh;
	Ptr<CCookedMesh>	pCooked;

	pMesh = OPMalloc<CMesh>();
	TestCookedMirroredStrip(&pMesh, TestCookedBumpMaterial(eSpace, bUnlit), false);
	pCooked = OTMalloc<CCookedMesh>();
	pCooked->Cook(&pMesh, bTangents);
	AssertFalse(pCooked->HasTangents());
	AssertFalse(pCooked->masSubmeshes.Get(0)->bTangentBump);
	AssertSize(6, pCooked->NumVertices());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCookedMeshTangents(void)
{
	AssertTestCookedTangents(false);
	AssertTestCookedTangents(true);
	AssertTestCookedNoTangents(BS_Mesh, false, true);
	AssertTestCookedNoTangents(BS_Tangent, true, true);
	AssertTestCookedNoTangents(BS_Tangent, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// A submesh is two sided if its material is, and if the one it's dressed in
// is.  A raster mesh of it has runs that say so, though it has no textures,
// and twice as many vertices on the screen as it has.
//
//////////////////////////////////////////////////////////////////////////
void TestCookedMeshTwoSided(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CCookedMesh>	pCooked;
	Ptr<CRasterMesh>	pRaster;
	Ptr<CMaterial>		pOneSided;
	CArrayMaterial		apOwn;

	pEditor = TestCookedSquare();
	pEditor->mpMesh->mcMaterials.mapMaterials.Get(0)->msProperties.mbTwoSided = true;
	pCooked = OTMalloc<CCookedMesh>();
	pCooked->Cook(&pEditor->mpMesh);
	AssertSize(2, pCooked->masSubmeshes.NumElements());
	AssertTrue(pCooked->masSubmeshes.Get(0)->bTwoSided);
	AssertFalse(pCooked->masSubmeshes.Get(1)->bTwoSided);

	pRaster = OTMalloc<CRasterMesh>();
	BuildRasterMesh(&pRaster, &pCooked, 100);
	AssertTrue(pRaster->IsTwoSided());
	AssertSize(6, pRaster->masVertices.NumElements());
	AssertSize(12, pRaster->NumScreenVertices());
	AssertSize(0, pRaster->masUVs.NumElements());
	AssertSize(1, pRaster->masOpaqueRuns.NumElements());
	AssertInt(1, pRaster->masOpaqueRuns.Get(0)->iTwoSided);
	AssertInt(2, (int)pRaster->masOpaqueRuns.Get(0)->uiNumTriangles);
	AssertInt(RASTER_NO_TEXTURE, pRaster->masOpaqueRuns.Get(0)->iTexture);
	AssertSize(1, pRaster->masTransparentRuns.NumElements());
	AssertInt(0, pRaster->masTransparentRuns.Get(0)->iTwoSided);

	pOneSided = TestCookedMaterial(1.0f, 0.0f, 1.0f);
	apOwn.Init();
	apOwn.Add(pOneSided);
	AssertTrue(pCooked->Dress(&apOwn));
	AssertFalse(pCooked->masSubmeshes.Get(0)->bTwoSided);
	pRaster = OTMalloc<CRasterMesh>();
	BuildRasterMesh(&pRaster, &pCooked, 100);
	AssertFalse(pRaster->IsTwoSided());
	AssertSize(6, pRaster->NumScreenVertices());
	AssertSize(0, pRaster->masOpaqueRuns.NumElements());
	AssertTrue(pCooked->Dress(NULL));
	AssertTrue(pCooked->masSubmeshes.Get(0)->bTwoSided);
	apOwn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many edges are found in a mesh of these corners and faces.
//
//////////////////////////////////////////////////////////////////////////
static size TestCookedNumEdges(SFloat32Vec3* asCorners, int iNumCorners, int (*aaiFaces)[3], int iNumFaces)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CCookedMesh>	pCooked;
	size				i;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	for (i = 0; i < (size)iNumCorners; i++)
	{
		pEditor->AddCorner(asCorners[i].x, asCorners[i].y, asCorners[i].z);
	}
	for (i = 0; i < (size)iNumFaces; i++)
	{
		pEditor->AddFace(aaiFaces[i][0], aaiFaces[i][1], aaiFaces[i][2]);
	}
	pCooked = OTMalloc<CCookedMesh>();
	pCooked->Cook(&pEditor->GetOutput());
	AssertFalse(pCooked->HasEdges());
	AssertSize(0, pCooked->NumEdges());
	pCooked->FindEdges();
	AssertTrue(pCooked->HasEdges());
	for (i = 0; i < pCooked->mauiEdges.NumElements(); i++)
	{
		AssertTrue(pCooked->mauiEdges.GetValue(i) < pCooked->NumVertices());
	}

	//Found again they're the same, not twice as many.
	i = pCooked->NumEdges();
	pCooked->FindEdges();
	AssertSize(i, pCooked->NumEdges());
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// A box has twelve edges, though its corners are three vertices each and
// its sides two triangles; so it has with every face's corners its own.  A
// flat square has its four sides, and one folded its diagonal too, however
// far, right over included.  An edge three triangles share is one edge.  A
// triangle with no area has none, and cooking again forgets them.
//
//////////////////////////////////////////////////////////////////////////
void TestCookedMeshEdges(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CCookedMesh>	pCooked;
	SFloat32Vec3		asBox[8];
	SFloat32Vec3		asApart[36];
	SFloat32Vec3		asSquare[5];
	int					aaiBox[12][3] = { { 0, 2, 3 }, { 0, 3, 1 }, { 4, 5, 7 }, { 4, 7, 6 }, { 0, 1, 5 }, { 0, 5, 4 }, { 2, 6, 7 }, { 2, 7, 3 }, { 0, 4, 6 }, { 0, 6, 2 }, { 1, 3, 7 }, { 1, 7, 5 } };
	int					aaiApart[12][3];
	int					aaiSquare[4][3] = { { 0, 1, 2 }, { 0, 2, 3 }, { 0, 2, 4 }, { 0, 1, 1 } };
	int					i;

	for (i = 0; i < 8; i++)
	{
		asBox[i].Init((i & 1) ? 1.0f : 0.0f, (i & 2) ? 2.0f : 0.0f, (i & 4) ? 3.0f : -0.0f);
	}
	for (i = 0; i < 36; i++)
	{
		asApart[i] = asBox[aaiBox[i / 3][i % 3]];
		aaiApart[i / 3][i % 3] = i;
	}
	AssertSize(12, TestCookedNumEdges(asBox, 8, aaiBox, 12));
	AssertSize(12, TestCookedNumEdges(asApart, 36, aaiApart, 12));

	asSquare[0].Init(0.0f, 0.0f, 0.0f);
	asSquare[1].Init(1.0f, 0.0f, 0.0f);
	asSquare[2].Init(1.0f, 1.0f, 0.0f);
	asSquare[3].Init(0.0f, 1.0f, 0.0f);
	asSquare[4].Init(0.0f, 0.0f, 1.0f);
	AssertSize(3, TestCookedNumEdges(asSquare, 5, aaiSquare, 1));
	AssertSize(4, TestCookedNumEdges(asSquare, 5, aaiSquare, 2));
	AssertSize(7, TestCookedNumEdges(asSquare, 5, aaiSquare, 3));
	AssertSize(3, TestCookedNumEdges(asSquare, 5, &aaiSquare[0], 1));
	AssertSize(0, TestCookedNumEdges(asSquare, 5, &aaiSquare[3], 1));
	asSquare[3].Init(0.0f, 1.0f, 0.01f);
	AssertSize(5, TestCookedNumEdges(asSquare, 5, aaiSquare, 2));
	asSquare[3].Init(1.0f, 0.2f, 0.0f);
	AssertSize(5, TestCookedNumEdges(asSquare, 5, aaiSquare, 2));

	//The three faces of TestCookedSquare in a plane, of two materials and with a corner of two UVs: a shape of five sides.
	pEditor = TestCookedSquare();
	pCooked = OTMalloc<CCookedMesh>();
	pCooked->Cook(&pEditor->mpMesh);
	pCooked->FindEdges();
	AssertSize(5, pCooked->NumEdges());
	pCooked->Cook(&pEditor->mpMesh);
	AssertFalse(pCooked->HasEdges());
	AssertSize(0, pCooked->NumEdges());
}


//////////////////////////////////////////////////////////////////////////
//
// A sheet of iAcross by iDown squares, two faces each, whose corners are
// the vertices it's cooked to.  Each corner has iWeights weights, all the
// same, if there are any.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshEditor> TestCookedSheet(int iAcross, int iDown, int iWeights)
{
	Ptr<CMeshEditor>	pEditor;
	CMesh*				pcMesh;
	SSkinWeight*		psWeight;
	int					x;
	int					y;
	int					i;
	int					iCorner;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pcMesh = &pEditor->mpMesh;
	pcMesh->mcSkin.mbInUse = iWeights > 0;
	for (y = 0; y <= iDown; y++)
	{
		for (x = 0; x <= iAcross; x++)
		{
			iCorner = pcMesh->NumCorners();
			pEditor->AddCorner((float32)x, (float32)y, 0);
			for (i = 0; i < iWeights; i++)
			{
				psWeight = pcMesh->mcSkin.mcSkinVerts.Get((size)iCorner)->mcWeights.Add();
				psWeight->iMatrix = i;
				psWeight->fWeight = 1.0f;
			}
		}
	}
	for (y = 0; y < iDown; y++)
	{
		for (x = 0; x < iAcross; x++)
		{
			iCorner = y * (iAcross + 1) + x;
			pEditor->AddFace(iCorner, iCorner + 1, iCorner + iAcross + 2);
			pEditor->AddFace(iCorner, iCorner + iAcross + 2, iCorner + iAcross + 1);
		}
	}
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// The sheet is cooked, a vertex for each corner.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestCookedSheet(CCookedMesh* pcCooked, int iAcross, int iDown, int iWeights)
{
	Ptr<CMeshEditor>	pEditor;
	size				uiVertices;
	bool				bCooked;

	pEditor = TestCookedSheet(iAcross, iDown, iWeights);
	uiVertices = (size)((iAcross + 1) * (iDown + 1));
	bCooked = pcCooked->Cook(&pEditor->mpMesh);
	AssertTrue(bCooked);
	if (!bCooked)
	{
		return;
	}
	AssertSize(uiVertices, pcCooked->NumVertices());
	AssertSize(uiVertices, pcCooked->masNormals.NumElements());
	AssertSize(uiVertices, pcCooked->maiCorners.NumElements());
	AssertSize((size)(iAcross * iDown * 2), pcCooked->NumTriangles());
	AssertFloat((float32)iAcross, pcCooked->msMax.x, 3);
	AssertFloat((float32)iDown, pcCooked->msMax.y, 3);
	AssertInt((iAcross + 1) * (iDown + 1) * iWeights, (int)pcCooked->masSkinWeights.NumElements());
	AssertInt(iAcross * iDown * 6, (int)pcCooked->masSubmeshes.Get(0)->uiNumIndices);
}


//////////////////////////////////////////////////////////////////////////
//
// The sheet is too big where size is 16 bits: it isn't cooked, and nothing
// is left of it.  It is cooked where size is wider.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestCookedTooBig(CCookedMesh* pcCooked, int iAcross, int iDown, int iWeights)
{
#if defined(SIZE_16)
	Ptr<CMeshEditor>	pEditor;

	pEditor = TestCookedSheet(iAcross, iDown, iWeights);
	AssertFalse(pcCooked->Cook(&pEditor->mpMesh));
	AssertSize(0, pcCooked->NumVertices());
	AssertSize(0, pcCooked->NumTriangles());
	AssertSize(0, pcCooked->masSubmeshes.NumElements());
	AssertSize(0, pcCooked->mapMaterials.NumElements());
	AssertFalse(pcCooked->IsSkinned());
	AssertFloat(0.0f, pcCooked->msMax.x, 3);
#else
	AssertTestCookedSheet(pcCooked, iAcross, iDown, iWeights);
#endif // SIZE_16
}


//////////////////////////////////////////////////////////////////////////
//
// The most vertices and the most triangles the HCP65 draws, 4096 of each,
// are cooked where size is 16 bits too: past 2430 vertices each corner's
// was made again for each of its faces.  A mesh with more vertices, triangles
// or weights than an array holds there (each in turn) isn't cooked (it
// wrote through NULL), and another can be after it.
//
//////////////////////////////////////////////////////////////////////////
void TestCookedMeshBig(void)
{
	Ptr<CCookedMesh>	pCooked;

	pCooked = OTMalloc<CCookedMesh>();
	AssertTestCookedSheet(&pCooked, 1, 2047, 0);
	AssertTestCookedSheet(&pCooked, 64, 32, 0);
	AssertTestCookedSheet(&pCooked, 31, 63, 3);

	AssertTestCookedTooBig(&pCooked, 1, 2187, 0);
	AssertTestCookedTooBig(&pCooked, 99, 29, 0);
	AssertTestCookedTooBig(&pCooked, 1, 999, 4);
	AssertTestCookedSheet(&pCooked, 2, 2, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCookedMesh(void)
{
	BeginTests();

	DataIOInit();
	NumberInit();
	ObjectsInit();

	TestCookedMeshVerticesAndSubmeshes();
	TestCookedMeshColours();
	TestCookedMeshSkin();
	TestCookedMeshUVLayers();
	TestCookedMeshTangents();
	TestCookedMeshTwoSided();
	TestCookedMeshEdges();
	TestCookedMeshBig();

	ObjectsKill(false);
	NumberKill();
	DataIOKill();

	TestStatistics();
}

