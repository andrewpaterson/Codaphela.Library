#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshSmoothGroups.h"
#include "TestLib/Assert.h"


//What a face had before a removal, to compare it with after.
struct STestMeshEditFace
{
	int		aiCorners[NUM_FACE_CORNERS];
	int		iName;
	int		aiUVs[NUM_FACE_CORNERS];
	int		aiLayer1UVs[NUM_FACE_CORNERS];
	int		iColour;
	int		iSlot;
	uint32	uiGroups;
};


//////////////////////////////////////////////////////////////////////////
//
// A flat grid of 2 by 2 squares on 3 by 3 corners (corner y * 3 + x),
// each square a polygon of two faces named for the square, its diagonal
// hidden.  Every per face detail is in use and differs from face to face:
// two UV layers, colours, material slots and smoothing groups, and the
// normals have corner normals made from the groups.  Each corner has a
// skin weight on a matrix of its own number.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshEditor> MakeTestMeshEditGrid(void)
{
	Ptr<CMeshEditor>	pEditor;
	CMesh*				pcMesh;
	CMeshSkinVert*		pcVert;
	SSkinWeight*		psWeight;
	CMeshUVLayer*		pcLayer;
	SMeshUVFace*		psUVFace;
	SMeshFaceColour*	psColour;
	int					x;
	int					y;
	int					iFace;
	int					k;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pcMesh = &pEditor->mpMesh;
	pcMesh->mcNormals.mbInUse = true;
	pcMesh->mcColours.mbInUse = true;
	pcMesh->mcMaterials.mbInUse = true;
	pcMesh->mcSmoothing.mbInUse = true;
	pcMesh->mcSkin.mbInUse = true;
	pcMesh->mcUVs.mbInUse = true;
	pcMesh->mcUVs.AddLayer(pcMesh->GetConnectivity());
	pcMesh->mcUVs.AddLayer(pcMesh->GetConnectivity());

	for (y = 0; y < 3; y++)
	{
		for (x = 0; x < 3; x++)
		{
			pEditor->AddCorner((float32)x, (float32)y, 0.0f);
		}
	}
	for (k = 0; k < pcMesh->NumCorners(); k++)
	{
		pcVert = pcMesh->mcSkin.mcSkinVerts.Get(k);
		psWeight = pcVert->mcWeights.Add();
		psWeight->fWeight = 1.0f;
		psWeight->iMatrix = k;
	}

	for (y = 0; y < 2; y++)
	{
		for (x = 0; x < 2; x++)
		{
			pEditor->AddQuad(y * 3 + x, y * 3 + x + 1, (y + 1) * 3 + x + 1, (y + 1) * 3 + x, y * 2 + x + 1);
		}
	}

	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			pcMesh->AddUV((float32)iFace, (float32)k, 0);
			pcMesh->AddUV((float32)k, (float32)iFace, 1);
		}
		pcLayer = pcMesh->mcUVs.mcLayers.Get(0);
		psUVFace = pcLayer->mcFaces.Get(iFace);
		pcLayer = pcMesh->mcUVs.mcLayers.Get(1);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psUVFace->aiUVs[k] = iFace * NUM_FACE_CORNERS + k;
			pcLayer->mcFaces.Get(iFace)->aiUVs[k] = iFace * NUM_FACE_CORNERS + (NUM_FACE_CORNERS - 1 - k);
		}

		pcMesh->mcColours.mcColours.Add((uint32)(0xFF000000 | iFace));
		psColour = pcMesh->mcColours.mcFaces.Get(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psColour->aiCornerColours[k] = iFace;
		}

		pcMesh->mcMaterials.mcFaces.SetValue(iFace, iFace % 3);
		pcMesh->mcSmoothing.mauiGroups.SetValue(iFace, (uint32)1 << (iFace % 4));
	}
	CMeshSmoothGroups::GenerateNormals(pcMesh);
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void GetTestMeshEditFaces(CMesh* pcMesh, CArrayTemplate<STestMeshEditFace>* pasFaces)
{
	STestMeshEditFace*	psFace;
	int					iFace;
	int					k;

	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		psFace = pasFaces->Add();
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psFace->aiCorners[k] = pcMesh->GetFaceCorners(iFace)[k];
			psFace->aiUVs[k] = pcMesh->mcUVs.mcLayers.Get(0)->mcFaces.Get(iFace)->aiUVs[k];
			psFace->aiLayer1UVs[k] = pcMesh->mcUVs.mcLayers.Get(1)->mcFaces.Get(iFace)->aiUVs[k];
		}
		psFace->iName = pcMesh->GetFaceName(iFace);
		psFace->iColour = pcMesh->mcColours.mcFaces.Get(iFace)->aiCornerColours[0];
		psFace->iSlot = pcMesh->mcMaterials.mcFaces.GetValue(iFace);
		psFace->uiGroups = pcMesh->mcSmoothing.mauiGroups.GetValue(iFace);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every face's details are those of the face it was (paiNewFace maps old
// to new), with its corners renumbered past iRemovedCorner.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestMeshEditFaces(CMesh* pcMesh, CArrayTemplate<STestMeshEditFace>* pasOld, CArrayLargeInt* paiNewFace, int iRemovedCorner)
{
	STestMeshEditFace*	psOld;
	size				uiOld;
	int					iFace;
	int					iCorner;
	int					k;
	int					iKept;

	iKept = 0;
	for (uiOld = 0; uiOld < pasOld->NumElements(); uiOld++)
	{
		iFace = paiNewFace->GetValue(uiOld);
		if (iFace < 0)
		{
			continue;
		}
		AssertInt(iKept, iFace);
		iKept++;

		psOld = pasOld->Get(uiOld);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			iCorner = psOld->aiCorners[k];
			if ((iRemovedCorner >= 0) && (iCorner > iRemovedCorner))
			{
				iCorner--;
			}
			AssertInt(iCorner, pcMesh->GetFaceCorners(iFace)[k]);
			AssertInt(psOld->aiUVs[k], pcMesh->mcUVs.mcLayers.Get(0)->mcFaces.Get(iFace)->aiUVs[k]);
			AssertInt(psOld->aiLayer1UVs[k], pcMesh->mcUVs.mcLayers.Get(1)->mcFaces.Get(iFace)->aiUVs[k]);
		}
		AssertInt(psOld->iName, pcMesh->GetFaceName(iFace));
		AssertInt(psOld->iColour, pcMesh->mcColours.mcFaces.Get(iFace)->aiCornerColours[0]);
		AssertInt(psOld->iSlot, pcMesh->mcMaterials.mcFaces.GetValue(iFace));
		AssertInt((int)psOld->uiGroups, (int)pcMesh->mcSmoothing.mauiGroups.GetValue(iFace));
	}
	AssertInt(iKept, pcMesh->NumFaces());
}


//////////////////////////////////////////////////////////////////////////
//
// Every per face array is as long as the faces, every face is in a polygon
// that has it, each flat normal faces as its face does (+z or -z on the
// grid), and every corner normal is one there is.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestMeshEditConsistent(CMesh* pcMesh)
{
	CMeshPolygon*		pcPolygon;
	SMeshNormalFace*	psNormalFace;
	SFloat32Vec3*		psNormal;
	lsize				uiNumFaces;
	int					iFace;
	int					iPolygon;
	int					k;

	uiNumFaces = (lsize)pcMesh->NumFaces();
	AssertLSize(uiNumFaces, pcMesh->mcNormals.mcFaces.NumElements());
	AssertLSize(uiNumFaces, pcMesh->mcUVs.mcLayers.Get(0)->mcFaces.NumElements());
	AssertLSize(uiNumFaces, pcMesh->mcUVs.mcLayers.Get(1)->mcFaces.NumElements());
	AssertLSize(uiNumFaces, pcMesh->mcColours.mcFaces.NumElements());
	AssertLSize(uiNumFaces, pcMesh->mcMaterials.mcFaces.NumElements());
	AssertLSize(uiNumFaces, pcMesh->mcSmoothing.mauiGroups.NumElements());
	AssertLSize(uiNumFaces, pcMesh->mcPolygons.maiFacesToPolygons.NumElements());
	AssertLSize((lsize)pcMesh->NumCorners(), pcMesh->mcSkin.mcSkinVerts.NumElements());
	AssertTrue(pcMesh->mcNormals.mcNormals.NumElements() >= uiNumFaces);

	for (iFace = 0; iFace < (int)uiNumFaces; iFace++)
	{
		iPolygon = pcMesh->mcPolygons.maiFacesToPolygons.GetValue(iFace);
		AssertTrue(iPolygon >= 0);
		pcPolygon = pcMesh->mcPolygons.Get(iPolygon);
		AssertTrue(pcPolygon->maiFaces.Find(iFace) < pcPolygon->maiFaces.NumElements());

		psNormal = pcMesh->mcNormals.GetFaceNormal(iFace);
		AssertFloat(1, (psNormal->z < 0.0f) ? -psNormal->z : psNormal->z, 4);
		psNormalFace = pcMesh->mcNormals.mcFaces.Get(iFace);
		AssertInt(iFace, psNormalFace->iFaceNormal);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			AssertTrue(psNormalFace->aiCornerNormals[k] < (int)pcMesh->mcNormals.mcNormals.NumElements());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Removing one face keeps every detail of the faces after it, moved down
// one.  The square it was half of keeps a polygon of one face, and its
// hidden diagonal stays hidden, as it's still the other half's edge.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEditRemoveFace(void)
{
	Ptr<CMeshEditor>					pEditor;
	CMesh*								pcMesh;
	CArrayTemplate<STestMeshEditFace>	asOld;
	CArrayLargeInt						aiNewFace;
	int									iHidden;

	pEditor = MakeTestMeshEditGrid();
	pcMesh = &pEditor->mpMesh;
	AssertInt(8, pcMesh->NumFaces());
	AssertLSize(4, pcMesh->mcPolygons.mcPolygons.NumElements());
	iHidden = pEditor->NumEdges() - pEditor->NumVisibleEdges(1);
	AssertInt(4, iHidden);

	asOld.Init();
	GetTestMeshEditFaces(pcMesh, &asOld);
	pEditor->RemoveFace(2);

	aiNewFace.Init();
	AssertInt(7, pcMesh->NumFaces());
	aiNewFace.Add(0);
	aiNewFace.Add(1);
	aiNewFace.Add(-1);
	aiNewFace.Add(2);
	aiNewFace.Add(3);
	aiNewFace.Add(4);
	aiNewFace.Add(5);
	aiNewFace.Add(6);
	AssertTestMeshEditFaces(pcMesh, &asOld, &aiNewFace, -1);
	AssertTestMeshEditConsistent(pcMesh);

	AssertLSize(4, pcMesh->mcPolygons.mcPolygons.NumElements());
	AssertSize(1, pcMesh->mcPolygons.Get(1)->maiFaces.NumElements());
	AssertInt(2, pcMesh->mcPolygons.Get(1)->maiFaces.GetValue(0));
	AssertLSize(pcMesh->GetConnectivity()->NumEdges(), pEditor->mcEdgeVisibility.mcEdges.NumElements());
	AssertInt(4, pEditor->NumEdges() - pEditor->NumVisibleEdges(1));

	aiNewFace.Kill();
	asOld.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Both faces of a square removed: its polygon goes, and the polygons after
// it move down.  The square's diagonal goes with it.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEditRemoveFaces(void)
{
	Ptr<CMeshEditor>					pEditor;
	CMesh*								pcMesh;
	CArrayTemplate<STestMeshEditFace>	asOld;
	CArrayLargeInt						aiNewFace;
	CArrayInt							aiFaces;
	int									iFace;

	pEditor = MakeTestMeshEditGrid();
	pcMesh = &pEditor->mpMesh;
	asOld.Init();
	GetTestMeshEditFaces(pcMesh, &asOld);

	aiFaces.Init();
	aiFaces.Add(3);
	aiFaces.Add(2);
	aiFaces.Add(3);
	aiFaces.Add(99);
	aiNewFace.Init();
	pcMesh->RemoveFaces(&aiFaces, &aiNewFace);
	AssertInt(6, pcMesh->NumFaces());
	AssertLSize(8, aiNewFace.NumElements());
	AssertInt(-1, aiNewFace.GetValue(2));
	AssertInt(-1, aiNewFace.GetValue(3));
	AssertInt(2, aiNewFace.GetValue(4));
	AssertTestMeshEditFaces(pcMesh, &asOld, &aiNewFace, -1);
	AssertTestMeshEditConsistent(pcMesh);

	AssertLSize(3, pcMesh->mcPolygons.mcPolygons.NumElements());
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		AssertInt(iFace / 2, pcMesh->mcPolygons.maiFacesToPolygons.GetValue(iFace));
		AssertInt(iFace / 2 + ((iFace >= 2) ? 2 : 1), pcMesh->GetFaceName(iFace));
	}

	aiFaces.Kill();
	aiNewFace.Kill();
	asOld.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A polygon of a fan of three faces loses its middle one: the two left
// touch only at a corner, so they become two polygons of the same name.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEditRemoveSplitsPolygon(void)
{
	Ptr<CMeshEditor>	pEditor;
	CMesh*				pcMesh;
	CArrayInt			aiCorners;
	int					i;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pcMesh = &pEditor->mpMesh;
	pEditor->AddCorner(0, 0, 0);
	pEditor->AddCorner(2, 0, 0);
	pEditor->AddCorner(3, 1, 0);
	pEditor->AddCorner(2, 2, 0);
	pEditor->AddCorner(0, 2, 0);
	aiCorners.Init();
	for (i = 0; i < 5; i++)
	{
		aiCorners.Add(i);
	}
	pEditor->AddPolygon(&aiCorners, 7);
	aiCorners.Kill();

	AssertInt(3, pcMesh->NumFaces());
	AssertLSize(1, pcMesh->mcPolygons.mcPolygons.NumElements());
	AssertTrue(pcMesh->mcPolygons.IsPolygonContiguous(pcMesh->GetConnectivity(), 0));

	pEditor->RemoveFace(1);
	AssertInt(2, pcMesh->NumFaces());
	AssertLSize(2, pcMesh->mcPolygons.mcPolygons.NumElements());
	AssertInt(7, pcMesh->mcPolygons.Get(0)->miName);
	AssertInt(7, pcMesh->mcPolygons.Get(1)->miName);
	AssertSize(1, pcMesh->mcPolygons.Get(0)->maiFaces.NumElements());
	AssertSize(1, pcMesh->mcPolygons.Get(1)->maiFaces.NumElements());
	AssertInt(0, pcMesh->mcPolygons.maiFacesToPolygons.GetValue(0));
	AssertInt(1, pcMesh->mcPolygons.maiFacesToPolygons.GetValue(1));
	AssertTrue(pcMesh->mcPolygons.IsPolygonContiguous(pcMesh->GetConnectivity(), 0));
	AssertTrue(pcMesh->mcPolygons.IsPolygonContiguous(pcMesh->GetConnectivity(), 1));
}


//////////////////////////////////////////////////////////////////////////
//
// How many edges have one face, counted from the faces' corners alone, to
// check the connectivity against.
//
//////////////////////////////////////////////////////////////////////////
static int CountTestMeshEditOpenEdges(CMesh* pcMesh)
{
	int*	piA;
	int*	piB;
	int		iFaceA;
	int		iFaceB;
	int		kA;
	int		kB;
	int		iShared;
	int		iOpen;

	iOpen = 0;
	for (iFaceA = 0; iFaceA < pcMesh->NumFaces(); iFaceA++)
	{
		piA = pcMesh->GetFaceCorners(iFaceA);
		for (kA = 0; kA < NUM_FACE_CORNERS; kA++)
		{
			iShared = 0;
			for (iFaceB = 0; iFaceB < pcMesh->NumFaces(); iFaceB++)
			{
				if (iFaceB == iFaceA)
				{
					continue;
				}
				piB = pcMesh->GetFaceCorners(iFaceB);
				for (kB = 0; kB < NUM_FACE_CORNERS; kB++)
				{
					if ((piA[kA] == piB[(kB + 1) % NUM_FACE_CORNERS]) && (piA[(kA + 1) % NUM_FACE_CORNERS] == piB[kB]))
					{
						iShared++;
					}
					else if ((piA[kA] == piB[kB]) && (piA[(kA + 1) % NUM_FACE_CORNERS] == piB[(kB + 1) % NUM_FACE_CORNERS]))
					{
						iShared++;
					}
				}
			}
			if (iShared == 0)
			{
				iOpen++;
			}
		}
	}
	return iOpen;
}


//////////////////////////////////////////////////////////////////////////
//
// Removing the corner in the middle of the bottom row removes every face
// that uses it and leaves the hole: the corners after it move down one,
// and so do their skin weights.  The top two squares are untouched.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEditRemoveCorner(void)
{
	Ptr<CMeshEditor>					pEditor;
	CMesh*								pcMesh;
	CArrayTemplate<STestMeshEditFace>	asOld;
	CArrayLargeInt						aiNewFace;
	CMeshEdge*							pcEdge;
	int*								piCorners;
	int									iFace;
	int									iEdge;
	int									iOpen;
	int									iUsing;
	int									k;

	pEditor = MakeTestMeshEditGrid();
	pcMesh = &pEditor->mpMesh;
	asOld.Init();
	GetTestMeshEditFaces(pcMesh, &asOld);

	iUsing = 0;
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		piCorners = pcMesh->GetFaceCorners(iFace);
		if ((piCorners[0] == 1) || (piCorners[1] == 1) || (piCorners[2] == 1))
		{
			iUsing++;
		}
	}
	AssertTrue((iUsing >= 2) && (iUsing <= 4));

	aiNewFace.Init();
	pcMesh->RemoveCorner(1, &aiNewFace);
	AssertInt(8, pcMesh->NumCorners());
	AssertInt(8 - iUsing, pcMesh->NumFaces());
	AssertTestMeshEditFaces(pcMesh, &asOld, &aiNewFace, 1);
	AssertTestMeshEditConsistent(pcMesh);
	AssertFloat(2, pcMesh->GetPosition(1)->x, 3);
	AssertFloat(0, pcMesh->GetPosition(1)->y, 3);
	AssertInt(2, pcMesh->mcSkin.mcSkinVerts.Get(1)->mcWeights.Get(0)->iMatrix);
	AssertInt(8, pcMesh->mcSkin.mcSkinVerts.Get(7)->mcWeights.Get(0)->iMatrix);
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			AssertTrue(pcMesh->GetFaceCorners(iFace)[k] < 8);
		}
	}

	iOpen = 0;
	for (iEdge = 0; iEdge < pcMesh->NumEdges(); iEdge++)
	{
		pcEdge = pcMesh->GetEdge(iEdge);
		if (pcEdge->maiFace[1] == -1)
		{
			iOpen++;
		}
	}
	AssertTrue(iOpen >= 6);
	AssertInt(CountTestMeshEditOpenEdges(pcMesh), iOpen);
	for (iFace = 4 - iUsing; iFace < pcMesh->NumFaces(); iFace++)
	{
		AssertTrue(pcMesh->GetFaceName(iFace) >= 3);
	}

	aiNewFace.Kill();
	asOld.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The editor's selections follow their faces and corners.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEditRemoveKeepsSelections(void)
{
	Ptr<CMeshEditor>	pEditor;
	CArrayInt			aiFaces;

	pEditor = MakeTestMeshEditGrid();
	pEditor->mcSelections.mcFaces.Set(3, true);
	pEditor->mcSelections.mcFaces.Set(6, true);
	pEditor->mcSelections.mcVerts.Set(5, true);

	aiFaces.Init();
	aiFaces.Add(1);
	aiFaces.Add(6);
	pEditor->RemoveFaces(&aiFaces);
	aiFaces.Kill();
	AssertLSize(6, pEditor->mcSelections.mcFaces.NumElements());
	AssertTrue(pEditor->mcSelections.mcFaces.Get(2));
	AssertLSize(1, pEditor->mcSelections.mcFaces.CountSet());

	pEditor->RemoveCorner(0);
	AssertLSize(8, pEditor->mcSelections.mcVerts.NumElements());
	AssertTrue(pEditor->mcSelections.mcVerts.Get(4));
	AssertLSize(1, pEditor->mcSelections.mcVerts.CountSet());
	AssertLSize((lsize)pEditor->mpMesh->NumFaces(), pEditor->mcSelections.mcFaces.NumElements());
	AssertLSize(pEditor->mpMesh->GetConnectivity()->NumEdges(), pEditor->mcSelections.mcEdges.NumElements());
	AssertLSize(pEditor->mpMesh->GetConnectivity()->NumEdges(), pEditor->mcEdgeVisibility.mcEdges.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
// Set puts a position at a place, Move moves it by an offset; the plural
// forms keep the positions' shape, and a position listed twice moves once.
// The flat normals of the faces they touch follow.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEditPositions(void)
{
	Ptr<CMeshEditor>	pEditor;
	CMesh*				pcMesh;
	CArrayInt			aiPositions;
	SFloat32Vec3		sPosition;
	SFloat32Vec3*		psNormal;
	size				uiShape;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pcMesh = &pEditor->mpMesh;
	pcMesh->mcNormals.mbInUse = true;
	pEditor->AddCorner(0, 0, 0);
	pEditor->AddCorner(1, 0, 0);
	pEditor->AddCorner(0, 1, 0);
	pEditor->AddFace(0, 1, 2);
	psNormal = pcMesh->mcNormals.GetFaceNormal(0);
	AssertFloat(1, (psNormal->z < 0.0f) ? -psNormal->z : psNormal->z, 4);

	uiShape = pEditor->NumShapeChanges();
	sPosition.Init(0, 0, 1);
	pEditor->SetPosition(1, &sPosition);
	AssertSize(uiShape + 1, pEditor->NumShapeChanges());
	AssertFloat3(sPosition, pcMesh->GetPosition(1), 4);
	psNormal = pcMesh->mcNormals.GetFaceNormal(0);
	AssertFloat(1, (psNormal->x < 0.0f) ? -psNormal->x : psNormal->x, 4);

	sPosition.Init(1, 0, 0);
	pEditor->MovePosition(1, &sPosition);
	AssertFloat(1, pcMesh->GetPosition(1)->x, 4);
	AssertFloat(1, pcMesh->GetPosition(1)->z, 4);

	aiPositions.Init();
	aiPositions.Add(2);
	aiPositions.Add(0);
	aiPositions.Add(2);
	sPosition.Init(0, 0, 5);
	pEditor->MovePositions(&aiPositions, &sPosition);
	AssertFloat(5, pcMesh->GetPosition(0)->z, 4);
	AssertFloat(5, pcMesh->GetPosition(2)->z, 4);
	AssertFloat(1, pcMesh->GetPosition(2)->y, 4);

	sPosition.Init(10, 10, 10);
	pEditor->SetPositions(&aiPositions, &sPosition);
	AssertFloat(10, pcMesh->GetPosition(2)->x, 4);
	AssertFloat(10, pcMesh->GetPosition(2)->y, 4);
	AssertFloat(10, pcMesh->GetPosition(2)->z, 4);
	AssertFloat(10, pcMesh->GetPosition(0)->x, 4);
	AssertFloat(9, pcMesh->GetPosition(0)->y, 4);
	AssertFloat(10, pcMesh->GetPosition(0)->z, 4);
	AssertFloat(1, pcMesh->GetPosition(1)->x, 4);
	aiPositions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdit(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshEditRemoveFace();
	ObjectsFlush();
	TestMeshEditRemoveFaces();
	ObjectsFlush();
	TestMeshEditRemoveSplitsPolygon();
	ObjectsFlush();
	TestMeshEditRemoveCorner();
	ObjectsFlush();
	TestMeshEditRemoveKeepsSelections();
	ObjectsFlush();
	TestMeshEditPositions();
	ObjectsFlush();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}

