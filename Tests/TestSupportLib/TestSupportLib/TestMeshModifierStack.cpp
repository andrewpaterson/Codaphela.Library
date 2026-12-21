#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshModifierStack.h"
#include "BaseLib/FileUtil.h"
#include "StandardLib/ExternalObjectDeserialiser.h"
#include "StandardLib/ExternalObjectSerialiser.h"
#include "StandardLib/ChunkFileObjectWriter.h"
#include "StandardLib/ChunkFileSystemObjectReader.h"
#include "SupportLib/Image.h"
#include "SupportLib/Material.h"
#include "SupportLib/MeshBake.h"
#include "SupportLib/MeshConeEditor.h"
#include "SupportLib/MeshCornerMerge.h"
#include "SupportLib/MeshCylinderEditor.h"
#include "SupportLib/MeshDiscEditor.h"
#include "SupportLib/MeshEdgeCollapse.h"
#include "SupportLib/MeshFixReversed.h"
#include "SupportLib/MeshFlatFaces.h"
#include "SupportLib/MeshGeosphereEditor.h"
#include "SupportLib/MeshMergeNormals.h"
#include "SupportLib/MeshModifierList.h"
#include "SupportLib/MeshPlaneEditor.h"
#include "SupportLib/MeshQuantise.h"
#include "SupportLib/MeshRemoveDegenerate.h"
#include "SupportLib/MeshRingEditor.h"
#include "SupportLib/MeshSmoothFaces.h"
#include "SupportLib/MeshSmoothGroups.h"
#include "SupportLib/MeshTorusEditor.h"
#include "SupportLib/MeshTubeEditor.h"
#include "SupportLib/MeshUnwrap.h"
#include "SupportLib/MeshWeldCorners.h"
#include "SupportLib/SolidChecker.h"
#include "SupportLib/MeshBoxEditor.h"
#include "SupportLib/MeshSphereEditor.h"
#include "TestLib/Assert.h"
#include "TestMeshModifierStack.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CountMeshMemoryObjects(const char* szClassName)
{
	SIndexesIterator	sIter;
	OIndex				oi;
	CPointer			p;
	size				uiCount;

	uiCount = 0;
	oi = gcObjects.StartMemoryIteration(&sIter);
	while (oi != INVALID_O_INDEX)
	{
		p = gcObjects.TestGetFromMemory(oi);
		if (StringCompare(p->ClassName(), szClassName) == 0)
		{
			uiCount++;
		}
		oi = gcObjects.IterateMemory(&sIter);
	}
	p = NULL;
	return uiCount;
}


//Returns a new mesh of the one corner it is given, moved.
class CMeshTestMoveModifier : public CMeshModifier
{
CONSTRUCTABLE(CMeshTestMoveModifier);
DESTRUCTABLE(CMeshTestMoveModifier);
public:
	float32	mfScale;
	float32	mfAdd;
	int		miCalls;

	void Init(float32 fScale, float32 fAdd)
	{
		PreInit();
		mfScale = fScale;
		mfAdd = fAdd;
		miCalls = 0;
		PostInit();
	}

	void Class(void) override
	{
		CMeshModifier::Class();
		U_Float32(mfScale);
		U_Float32(mfAdd);
		U_SInt(miCalls);
	}

	Ptr<CMesh> Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override
	{
		Ptr<CMesh>	pOutput;

		miCalls++;
		pOutput = OPMalloc<CMesh>();
		pOutput->AddCorner(pMesh->GetPosition(0)->x * mfScale + mfAdd, 0, 0);
		return pOutput;
	}
};


//Finds nothing to do.
class CMeshTestSameModifier : public CMeshModifier
{
CONSTRUCTABLE(CMeshTestSameModifier);
DESTRUCTABLE(CMeshTestSameModifier);
public:
	Ptr<CMesh> Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override
	{
		return pMesh;
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshOneCorner(float32 x)
{
	Ptr<CMesh>	pMesh;

	pMesh = OPMalloc<CMesh>();
	pMesh->AddCorner(x, 0, 0);
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// Each modifier gets the one before's output, the source stays as it was and only the source and the output are left.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshModifierStackOutput(void)
{
	CMeshModifierStack			cStack;
	Ptr<CMesh>					pSource;
	Ptr<CMesh>					pOutput;
	Ptr<CMeshTestMoveModifier>	pDouble;
	Ptr<CMeshTestMoveModifier>	pAdd;

	pSource = TestMeshOneCorner(3);
	cStack.Init(pSource);
	pDouble = cStack.AddModifier<CMeshTestMoveModifier>(2.0f, 0.0f);
	pAdd = cStack.AddModifier<CMeshTestMoveModifier>(1.0f, 1.0f);

	pOutput = cStack.GetOutput();
	AssertFloat(7, pOutput->GetPosition(0)->x, 3);
	AssertFloat(3, pSource->GetPosition(0)->x, 3);
	AssertTrue(cStack.GetSource() == pSource);
	AssertSize(2, CountMeshMemoryObjects("CMesh"));

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The output is kept until a modifier is added or the stack is touched, and each time it starts from the source.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshModifierStackKeepsOutput(void)
{
	CMeshModifierStack			cStack;
	Ptr<CMesh>					pOutput;
	Ptr<CMeshTestMoveModifier>	pAdd;
	Ptr<CMeshTestMoveModifier>	pDouble;

	cStack.Init(TestMeshOneCorner(3));
	pAdd = cStack.AddModifier<CMeshTestMoveModifier>(1.0f, 1.0f);

	pOutput = cStack.GetOutput();
	AssertTrue(cStack.GetOutput() == pOutput);
	AssertInt(1, pAdd->miCalls);

	cStack.Touch();
	AssertFloat(4, cStack.GetOutput()->GetPosition(0)->x, 3);
	AssertFalse(cStack.GetOutput() == pOutput);
	AssertInt(2, pAdd->miCalls);

	pDouble = cStack.AddModifier<CMeshTestMoveModifier>(2.0f, 0.0f);
	AssertFloat(8, cStack.GetOutput()->GetPosition(0)->x, 3);
	AssertInt(3, pAdd->miCalls);

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A modifier with nothing to do, or no modifiers at all, gives the source itself.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshModifierStackNothingToDo(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;

	pSource = TestMeshOneCorner(3);
	cStack.Init(pSource);
	AssertTrue(cStack.GetOutput() == pSource);

	cStack.AddModifier<CMeshTestSameModifier>();
	AssertTrue(cStack.GetOutput() == pSource);
	AssertSize(1, CountMeshMemoryObjects("CMesh"));

	cStack.Flatten();
	AssertTrue(cStack.GetSource() == pSource);
	AssertInt(0, cStack.NumModifiers());

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The output, without working it out again, becomes the source.  The modifiers go, and whoever kept the old source
// still has it as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshModifierStackFlatten(void)
{
	CMeshModifierStack			cStack;
	Ptr<CMesh>					pOldSource;
	Ptr<CMesh>					pOutput;
	Ptr<CMeshTestMoveModifier>	pAdd;

	pOldSource = TestMeshOneCorner(3);
	cStack.Init(pOldSource);
	pAdd = cStack.AddModifier<CMeshTestMoveModifier>(1.0f, 1.0f);
	pOutput = cStack.GetOutput();
	AssertInt(1, pAdd->miCalls);

	cStack.Flatten();

	AssertTrue(cStack.GetSource() == pOutput);
	AssertTrue(cStack.GetOutput() == pOutput);
	AssertInt(0, cStack.NumModifiers());
	AssertFloat(3, pOldSource->GetPosition(0)->x, 3);
	AssertFloat(4, cStack.GetSource()->GetPosition(0)->x, 3);

	pOldSource = NULL;
	pOutput = NULL;
	AssertSize(1, CountMeshMemoryObjects("CMesh"));

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With no modifiers an editor's output is its mesh, and nothing is copied.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEditorOutputIsMesh(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMesh>			pMesh;

	pMesh = OPMalloc<CMesh>();
	pEditor = OPMalloc<CMeshEditor>(pMesh);
	AssertTrue(pEditor->GetOutput() == pMesh);
	AssertTrue(pEditor->mcModifiers.GetSource() == pMesh);

	pEditor->AddCorner(3, 0, 0);
	AssertTrue(pEditor->GetOutput() == pMesh);
	AssertInt(1, pEditor->GetOutput()->NumCorners());
	AssertSize(1, CountMeshMemoryObjects("CMesh"));
}


//////////////////////////////////////////////////////////////////////////
//
// The counters say what changed, and the output is made again when one
// has.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEditorOutputChanges(void)
{
	Ptr<CMeshEditor>			pEditor;
	Ptr<CMesh>					pOutput;
	Ptr<CMeshTestMoveModifier>	pAdd;
	SFloat32Vec3				sPosition;
	size						uiStructure;
	size						uiShape;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddCorner(3, 0, 0);
	pAdd = pEditor->AddModifier<CMeshTestMoveModifier>(1.0f, 1.0f);

	pOutput = pEditor->GetOutput();
	AssertFloat(4, pOutput->GetPosition(0)->x, 3);
	AssertFloat(3, pEditor->mpMesh->GetPosition(0)->x, 3);
	AssertTrue(pEditor->GetOutput() == pOutput);
	AssertInt(1, pAdd->miCalls);

	uiStructure = pEditor->NumStructureChanges();
	uiShape = pEditor->NumShapeChanges();
	sPosition.Init(5, 0, 0);
	pEditor->SetPosition(0, &sPosition);
	AssertSize(uiStructure, pEditor->NumStructureChanges());
	AssertSize(uiShape + 1, pEditor->NumShapeChanges());
	AssertFloat(5, pEditor->mpMesh->GetPosition(0)->x, 3);
	AssertFloat(6, pEditor->GetOutput()->GetPosition(0)->x, 3);
	AssertInt(2, pAdd->miCalls);

	pEditor->AddCorner(1, 1, 1);
	AssertSize(uiStructure + 1, pEditor->NumStructureChanges());
	AssertSize(uiShape + 1, pEditor->NumShapeChanges());
	pOutput = pEditor->GetOutput();
	AssertInt(3, pAdd->miCalls);
	AssertTrue(pEditor->GetOutput() == pOutput);
	AssertInt(3, pAdd->miCalls);

	//Let go, it's made again from the same mesh.
	pEditor->ClearOutput();
	pOutput = NULL;
	AssertSize(1, CountMeshMemoryObjects("CMesh"));
	AssertFloat(6, pEditor->GetOutput()->GetPosition(0)->x, 3);
	AssertInt(4, pAdd->miCalls);
}


//////////////////////////////////////////////////////////////////////////
//
// The modifier counter goes up when what the modifiers do changes, so that
// what uses the output can tell, but not when the output is only let go or
// made again because the mesh changed.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEditorModifierChanges(void)
{
	Ptr<CMeshEditor>			pEditor;
	Ptr<CMeshTestMoveModifier>	pAdd;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddCorner(3, 0, 0);
	AssertSize(0, pEditor->NumModifierChanges());

	pAdd = pEditor->AddModifier<CMeshTestMoveModifier>(1.0f, 1.0f);
	AssertSize(1, pEditor->NumModifierChanges());

	pEditor->GetOutput();
	pEditor->ClearOutput();
	pEditor->AddCorner(1, 1, 1);
	pEditor->GetOutput();
	AssertSize(1, pEditor->NumModifierChanges());
	AssertInt(2, pAdd->miCalls);

	pEditor->mcModifiers.Touch();
	AssertSize(2, pEditor->NumModifierChanges());

	pEditor->Collapse();
	AssertSize(3, pEditor->NumModifierChanges());
	AssertInt(0, pEditor->mcModifiers.NumModifiers());
}


//////////////////////////////////////////////////////////////////////////
//
// An output made elsewhere is the editor's until something changes: it
// counts as a change of the modifiers, no modifier is called for it, and
// once it's let go, or the mesh has changed, the editor makes its own.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEditorSetOutput(void)
{
	Ptr<CMeshEditor>			pEditor;
	Ptr<CMeshTestMoveModifier>	pAdd;
	Ptr<CMesh>					pMade;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddCorner(3, 0, 0);
	pAdd = pEditor->AddModifier<CMeshTestMoveModifier>(1.0f, 1.0f);
	AssertSize(1, pEditor->NumModifierChanges());

	pMade = TestMeshOneCorner(4);
	pEditor->SetOutput(pMade);
	AssertSize(2, pEditor->NumModifierChanges());
	AssertTrue(pEditor->GetOutput() == pMade);
	AssertTrue(pEditor->GetOutput() == pMade);
	AssertInt(0, pAdd->miCalls);

	//Let go, the editor makes it.
	pEditor->ClearOutput();
	AssertSize(2, pEditor->NumModifierChanges());
	AssertFalse(pEditor->GetOutput() == pMade);
	AssertFloat(4, pEditor->GetOutput()->GetPosition(0)->x, 3);
	AssertInt(1, pAdd->miCalls);

	//Given after the mesh changed, it is of the mesh as it is now; another change of the mesh and it is made again.
	pEditor->AddCorner(1, 1, 1);
	pEditor->SetOutput(pMade);
	AssertTrue(pEditor->GetOutput() == pMade);
	AssertInt(1, pAdd->miCalls);
	pEditor->AddCorner(2, 2, 2);
	AssertFalse(pEditor->GetOutput() == pMade);
	AssertInt(2, pAdd->miCalls);

	//A setting changed after it was given: made again.
	pEditor->SetOutput(pMade);
	pEditor->mcModifiers.Touch();
	AssertFalse(pEditor->GetOutput() == pMade);
	AssertInt(3, pAdd->miCalls);
}


//////////////////////////////////////////////////////////////////////////
//
// Scaling moves every position and is a change of shape, so the output is
// made again from the scaled mesh.  Normals stay as they were.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEditorScale(void)
{
	Ptr<CMeshEditor>			pEditor;
	Ptr<CMeshTestMoveModifier>	pAdd;
	SFloat32Vec3*				psPosition;
	SFloat32Vec3				sNormal;
	size						uiStructure;
	size						uiShape;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->mpMesh->mcNormals.mbInUse = true;
	pEditor->AddCorner(1, 2, 3);
	pEditor->AddCorner(4, 0, 0);
	pEditor->AddCorner(0, 4, 0);
	pEditor->AddFace(0, 1, 2);
	pAdd = pEditor->AddModifier<CMeshTestMoveModifier>(1.0f, 1.0f);
	pEditor->GetOutput();
	AssertInt(1, pAdd->miCalls);

	AssertLSize(1, pEditor->mpMesh->mcNormals.mcNormals.NumElements());
	sNormal = *pEditor->mpMesh->mcNormals.mcNormals.Get(0);

	uiStructure = pEditor->NumStructureChanges();
	uiShape = pEditor->NumShapeChanges();
	pEditor->Scale(1000.0f);
	AssertSize(uiStructure, pEditor->NumStructureChanges());
	AssertSize(uiShape + 1, pEditor->NumShapeChanges());

	psPosition = pEditor->mpMesh->GetPosition(0);
	AssertFloat(1000, psPosition->x, 3);
	AssertFloat(2000, psPosition->y, 3);
	AssertFloat(3000, psPosition->z, 3);
	AssertFloat(4000, pEditor->mpMesh->GetPosition(1)->x, 3);
	AssertFloat(sNormal.x, pEditor->mpMesh->mcNormals.mcNormals.Get(0)->x, 5);
	AssertFloat(sNormal.y, pEditor->mpMesh->mcNormals.mcNormals.Get(0)->y, 5);
	AssertFloat(sNormal.z, pEditor->mpMesh->mcNormals.mcNormals.Get(0)->z, 5);

	AssertFloat(1001, pEditor->GetOutput()->GetPosition(0)->x, 3);
	AssertInt(2, pAdd->miCalls);
}


//////////////////////////////////////////////////////////////////////////
//
// Scale is an edit of the editor's own mesh, the start of the stack.  A
// box modifier after it adds its box to the scaled mesh at its own size.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEditorScaleBeforeSource(void)
{
	Ptr<CMeshEditor>		pEditor;
	Ptr<CMesh>				pOutput;
	SFloat32Vec3			sXDirection;
	SFloat32Vec3			sYDirection;
	SFloat32Vec3			sZDirection;
	SFloat32Vec3			sStart;
	SFloat32Vec3*			psPosition;
	int						i;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddCorner(1, 0, 0);
	pEditor->AddCorner(0, 1, 0);
	pEditor->AddCorner(0, 0, 1);
	pEditor->AddFace(0, 1, 2);

	sXDirection.Init(1, 0, 0);
	sYDirection.Init(0, 1, 0);
	sZDirection.Init(0, 0, 1);
	sStart.Init(0, 0, 0);
	pEditor->AddModifier<CMeshBoxEditor>(&sXDirection, &sYDirection, &sZDirection, &sStart, 1, 1, 1);

	pEditor->Scale(10.0f);
	pOutput = pEditor->GetOutput();
	AssertInt(3 + 8, pOutput->NumCorners());
	AssertFloat(10, pOutput->GetPosition(0)->x, 3);
	AssertFloat(10, pOutput->GetPosition(1)->y, 3);
	AssertFloat(10, pOutput->GetPosition(2)->z, 3);
	for (i = 3; i < pOutput->NumCorners(); i++)
	{
		psPosition = pOutput->GetPosition(i);
		AssertTrue((psPosition->x >= 0.0f) && (psPosition->x <= 1.0f));
		AssertTrue((psPosition->y >= 0.0f) && (psPosition->y <= 1.0f));
		AssertTrue((psPosition->z >= 0.0f) && (psPosition->z <= 1.0f));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every SupportLib modifier, each with settings of its own, on an editor
// named szName.  ProceduralLib's are TestProceduralLib's to save.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshEditor> MakeTestMeshEditorAllModifiers(const char* szName)
{
	Ptr<CMeshEditor>	pEditor;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sStart;

	sX.Init(1, 0, 0);
	sY.Init(0, 1, 0);
	sZ.Init(0, 0, 1);
	pEditor = gcObjects.Malloc<CMeshEditor>(LT_Persistent, szName);
	pEditor->Init(OPMalloc<CMesh>());
	pEditor->mpMesh->mcNormals.mbInUse = true;

	sStart.Init(0, 0, 0);
	pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 2, 1, 1);
	sStart.Init(3, 0, 0);
	pEditor->AddModifier<CMeshSphereEditor>(&sZ, &sStart, 0.75f, 6, 4);
	sStart.Init(6, 0, 0);
	pEditor->AddModifier<CMeshGeosphereEditor>(&sZ, &sStart, 0.5f, 1);
	sStart.Init(0, 3, 0);
	pEditor->AddModifier<CMeshConeEditor>(&sZ, &sStart, 0.25f, 0.5f, 1.5f, 6, 1, 1, 1);
	sStart.Init(3, 3, 0);
	pEditor->AddModifier<CMeshCylinderEditor>(&sZ, &sStart, 0.5f, 1.25f, 5, 1, 2);
	sStart.Init(6, 3, 0);
	pEditor->AddModifier<CMeshTubeEditor>(&sZ, &sStart, 0.25f, 0.5f, 1.0f, 6, 1, 1);
	sStart.Init(0, 6, 0);
	pEditor->AddModifier<CMeshTorusEditor>(&sZ, &sStart, 0.75f, 0.25f, 6, 4);
	sStart.Init(3, 6, 0);
	pEditor->AddModifier<CMeshDiscEditor>(&sZ, &sStart, 0.25f, 0.5f, 6, 1);
	sStart.Init(6, 6, 0);
	pEditor->AddModifier<CMeshPlaneEditor>(&sX, &sY, &sStart, 2, 3);
	sStart.Init(9, 6, 0);
	pEditor->AddModifier<CMeshRingEditor>(&sZ, &sStart, 0.5f, 0.75f, 0.5f, 6, 1);

	pEditor->AddModifier<CMeshSmoothGroups>(2);
	pEditor->AddModifier<CMeshFlatFaces>();
	pEditor->AddModifier<CMeshSmoothFaces>();
	pEditor->AddModifier<CMeshMergeNormals>(0.3f);
	pEditor->AddModifier<CMeshWeldCorners>();
	pEditor->AddModifier<CMeshCornerMerge>(0.001f);
	pEditor->AddModifier<CMeshQuantise>(-12, -16, MESH_QUANTISE_NONE);
	pEditor->AddModifier<CMeshEdgeCollapse>(0.0001f, 0.375f, 0.5f, 0.25f);
	pEditor->AddModifier<CMeshRemoveDegenerate>();
	pEditor->AddModifier<CMeshFixReversed>();
	pEditor->AddModifier<CMeshUnwrap>(4.0f, MUC_Grown, MUF_Conformal);
	pEditor->AddModifier<CMeshBake>(OPMalloc<CSolidChecker>(0.5f, Set32BitColour((uint8)0, (uint8)0, (uint8)0), Set32BitColour((uint8)200, (uint8)100, (uint8)50)));
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddTestMeshEditorConstructors(void)
{
	gcObjects.AddConstructor<CMeshEditor>();
	gcObjects.AddConstructor<CMesh>();
	gcObjects.AddConstructor<CMaterial>();
	gcObjects.AddConstructor<CImage>();
	gcObjects.AddConstructor<CSolidChecker>();
	gcObjects.AddConstructor<CMeshBoxEditor>();
	gcObjects.AddConstructor<CMeshSphereEditor>();
	gcObjects.AddConstructor<CMeshGeosphereEditor>();
	gcObjects.AddConstructor<CMeshConeEditor>();
	gcObjects.AddConstructor<CMeshCylinderEditor>();
	gcObjects.AddConstructor<CMeshTubeEditor>();
	gcObjects.AddConstructor<CMeshTorusEditor>();
	gcObjects.AddConstructor<CMeshDiscEditor>();
	gcObjects.AddConstructor<CMeshPlaneEditor>();
	gcObjects.AddConstructor<CMeshRingEditor>();
	gcObjects.AddConstructor<CMeshSmoothGroups>();
	gcObjects.AddConstructor<CMeshFlatFaces>();
	gcObjects.AddConstructor<CMeshSmoothFaces>();
	gcObjects.AddConstructor<CMeshMergeNormals>();
	gcObjects.AddConstructor<CMeshWeldCorners>();
	gcObjects.AddConstructor<CMeshCornerMerge>();
	gcObjects.AddConstructor<CMeshQuantise>();
	gcObjects.AddConstructor<CMeshEdgeCollapse>();
	gcObjects.AddConstructor<CMeshRemoveDegenerate>();
	gcObjects.AddConstructor<CMeshFixReversed>();
	gcObjects.AddConstructor<CMeshUnwrap>();
	gcObjects.AddConstructor<CMeshBake>();
}


//////////////////////////////////////////////////////////////////////////
//
// The same positions, faces, normals and UVs, bit for bit.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestMeshesSame(CMesh* pcExpected, CMesh* pcActual)
{
	int		i;
	int		k;
	size	uiLayer;

	AssertInt(pcExpected->NumCorners(), pcActual->NumCorners());
	AssertInt(pcExpected->NumFaces(), pcActual->NumFaces());
	for (i = 0; i < pcExpected->NumCorners(); i++)
	{
		AssertMemory(pcExpected->GetPosition(i), pcActual->GetPosition(i), sizeof(SFloat32Vec3));
	}
	for (i = 0; i < pcExpected->NumFaces(); i++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			AssertInt(pcExpected->GetFaceCorners(i)[k], pcActual->GetFaceCorners(i)[k]);
		}
	}
	AssertLSize(pcExpected->mcNormals.mcNormals.NumElements(), pcActual->mcNormals.mcNormals.NumElements());
	for (i = 0; i < (int)pcExpected->mcNormals.mcNormals.NumElements(); i++)
	{
		AssertMemory(pcExpected->mcNormals.mcNormals.Get(i), pcActual->mcNormals.mcNormals.Get(i), sizeof(SFloat32Vec3));
	}
	AssertSize(pcExpected->mcUVs.mcLayers.NumElements(), pcActual->mcUVs.mcLayers.NumElements());
	for (uiLayer = 0; uiLayer < pcExpected->mcUVs.mcLayers.NumElements(); uiLayer++)
	{
		AssertLSize(pcExpected->mcUVs.mcLayers.Get(uiLayer)->mcUVs.NumElements(), pcActual->mcUVs.mcLayers.Get(uiLayer)->mcUVs.NumElements());
		for (i = 0; i < (int)pcExpected->mcUVs.mcLayers.Get(uiLayer)->mcUVs.NumElements(); i++)
		{
			AssertMemory(pcExpected->mcUVs.mcLayers.Get(uiLayer)->mcUVs.Get(i), pcActual->mcUVs.mcLayers.Get(uiLayer)->mcUVs.Get(i), sizeof(SFloat32Vec2));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An editor saved and read back has the same modifiers with the same
// settings: its saved output is the output, and made again from its
// modifiers it is the same, bit for bit.  Saved without an output, it
// makes the same one.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEditorSaveLoad(void)
{
	char		szDirectory[] = "Output" _FS_ "TestMeshEditor";
	CFileUtil	cFileUtil;
	int			iNumModifiers;
	int			i;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	ObjectsInit();
	{
		CExternalObjectSerialiser	cSerialiser;
		CChunkFileObjectWriter		cWriter;
		Ptr<CMeshEditor>			pEditor;
		Ptr<CMesh>					pExpected;

		pEditor = MakeTestMeshEditorAllModifiers("Editor");
		iNumModifiers = pEditor->mcModifiers.NumModifiers();
		AssertInt(22, iNumModifiers);
		pExpected = pEditor->GetOutput();
		AssertTrue(pExpected->NumFaces() > 0);
		AssertTrue(pExpected->mcUVs.InUse());

		cWriter.Init(szDirectory, "", "Editor");
		cSerialiser.Init(&cWriter);
		AssertTrue(cSerialiser.Write(&pEditor));
		cSerialiser.Kill();
		cWriter.Kill();
	}
	ObjectsDiscard();
	ObjectsKill();

	ObjectsInit();
	{
		CExternalObjectDeserialiser		cDeserialiser;
		CChunkFileSystemObjectReader	cReader;
		Ptr<CMeshEditor>				pEditor;
		Ptr<CMeshEditor>				pFresh;
		Ptr<CMesh>						pLoaded;
		Ptr<CMeshUnwrap>				pLoadedUnwrap;
		Ptr<CMeshUnwrap>				pFreshUnwrap;
		Ptr<CMeshEdgeCollapse>			pLoadedCollapse;
		Ptr<CMeshQuantise>				pLoadedQuantise;

		AddTestMeshEditorConstructors();
		cReader.Init(szDirectory, "Editor");
		cDeserialiser.Init(&cReader, false, &gcObjects);
		pEditor = cDeserialiser.Read("Editor");
		cDeserialiser.Kill();
		cReader.Kill();

		AssertNotNull(&pEditor);
		if (pEditor.IsNull())
		{
			pEditor = NULL;
			ObjectsDiscard();
			ObjectsKill();
			return;
		}
		AssertInt(iNumModifiers, pEditor->mcModifiers.NumModifiers());
		pFresh = MakeTestMeshEditorAllModifiers("Fresh");
		for (i = 0; i < iNumModifiers; i++)
		{
			AssertString(pFresh->mcModifiers.GetModifier(i)->ClassName(), pEditor->mcModifiers.GetModifier(i)->ClassName());
		}

		pLoaded = pEditor->GetOutput();
		AssertTestMeshesSame(&pFresh->GetOutput(), &pLoaded);

		//The unwrap's charts' rectangles are saved with it.
		pLoadedUnwrap = pEditor->mcModifiers.GetModifier<CMeshUnwrap>();
		pFreshUnwrap = pFresh->mcModifiers.GetModifier<CMeshUnwrap>();
		AssertTrue(pFreshUnwrap->maiChartRects.NumElements() > 0);
		AssertSize(pFreshUnwrap->maiChartRects.NumElements(), pLoadedUnwrap->maiChartRects.NumElements());
		AssertTrue(memcmp(pFreshUnwrap->maiChartRects.GetData(), pLoadedUnwrap->maiChartRects.GetData(), pFreshUnwrap->maiChartRects.ByteSize()) == 0);
		pLoadedUnwrap = NULL;
		pFreshUnwrap = NULL;

		pLoadedCollapse = pEditor->mcModifiers.GetModifier<CMeshEdgeCollapse>();
		AssertFloat(0.0001f, pLoadedCollapse->GetMaxError(), 6);
		AssertFloat(0.375f, pLoadedCollapse->GetMaxWeightChange(), 6);
		AssertFloat(0.5f, pLoadedCollapse->GetUVWeight(), 6);
		AssertFloat(0.25f, pLoadedCollapse->GetNormalWeight(), 6);
		pLoadedCollapse = NULL;
		pLoadedQuantise = pEditor->mcModifiers.GetModifier<CMeshQuantise>();
		AssertInt(-12, pLoadedQuantise->GetUVExponent());
		AssertInt(-16, pLoadedQuantise->GetPositionExponent());
		AssertInt(MESH_QUANTISE_NONE, pLoadedQuantise->GetNormalExponent());
		pLoadedQuantise = NULL;

		pEditor->ClearOutput();
		pLoaded = NULL;
		AssertTestMeshesSame(&pFresh->GetOutput(), &pEditor->GetOutput());

		pEditor = NULL;
		pFresh = NULL;
	}
	ObjectsDiscard();
	ObjectsKill();

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// A modifier is an object its stack holds: GetModifier gives the one
// AddModifier made, a setting changed through it and Touch make the output
// again, and the modifiers go when their editor does.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEditorModifiersAreObjects(void)
{
	Ptr<CMeshEditor>			pEditor;
	Ptr<CMeshTestMoveModifier>	pAdd;
	SFloat32Vec3				sAxis;
	SFloat32Vec3				sCentre;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddCorner(3, 0, 0);
	pAdd = pEditor->AddModifier<CMeshTestMoveModifier>(1.0f, 1.0f);
	AssertInt(1, pEditor->mcModifiers.NumModifiers());
	AssertTrue(&pEditor->mcModifiers.GetModifier<CMeshTestMoveModifier>() == &pAdd);
	AssertNull(&pEditor->mcModifiers.GetModifier<CMeshTestSameModifier>());
	AssertFloat(4, pEditor->GetOutput()->GetPosition(0)->x, 3);

	pAdd->mfAdd = 10;
	pEditor->mcModifiers.Touch();
	AssertFloat(13, pEditor->GetOutput()->GetPosition(0)->x, 3);

	sAxis.Init(0, 0, 1);
	sCentre.Init(0, 0, 0);
	pEditor->AddModifier<CMeshSphereEditor>(&sAxis, &sCentre, 1.0f, 4, 3);
	AssertInt(2, pEditor->mcModifiers.NumModifiers());
	AssertSize(1, CountMeshMemoryObjects("CMeshSphereEditor"));
	AssertSize(1, CountMeshMemoryObjects("CMeshTestMoveModifier"));

	pAdd = NULL;
	pEditor = NULL;
	AssertSize(0, CountMeshMemoryObjects("CMeshSphereEditor"));
	AssertSize(0, CountMeshMemoryObjects("CMeshTestMoveModifier"));
}


//////////////////////////////////////////////////////////////////////////
//
// A modifier inserted, removed or moved changes where it is in the stack
// and so the output, each a change; an index out of the stack does
// nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshModifierStackInsertRemoveMove(void)
{
	CMeshModifierStack			cStack;
	Ptr<CMeshTestMoveModifier>	pDouble;
	Ptr<CMeshTestMoveModifier>	pAddOne;
	Ptr<CMeshTestMoveModifier>	pAddTen;
	size						uiChanges;

	cStack.Init(TestMeshOneCorner(3));
	pDouble = cStack.AddModifier<CMeshTestMoveModifier>(2.0f, 0.0f);
	pAddOne = cStack.AddModifier<CMeshTestMoveModifier>(1.0f, 1.0f);
	AssertFloat(7, cStack.GetOutput()->GetPosition(0)->x, 3);

	pAddTen = OPMalloc<CMeshTestMoveModifier>(1.0f, 10.0f);
	uiChanges = cStack.NumChanges();
	AssertTrue(cStack.InsertModifier(0, pAddTen));
	AssertSize(uiChanges + 1, cStack.NumChanges());
	AssertInt(3, cStack.NumModifiers());
	AssertInt(0, cStack.IndexOf(pAddTen));
	AssertInt(1, cStack.IndexOf(pDouble));
	AssertTrue(cStack.IsEnabled(0));
	AssertFloat(27, cStack.GetOutput()->GetPosition(0)->x, 3);

	AssertTrue(cStack.RemoveModifier(1));
	AssertInt(-1, cStack.IndexOf(pDouble));
	AssertFloat(14, cStack.GetOutput()->GetPosition(0)->x, 3);

	AssertTrue(cStack.InsertModifier(2, pDouble));
	AssertInt(2, cStack.IndexOf(pDouble));
	AssertFloat(28, cStack.GetOutput()->GetPosition(0)->x, 3);
	AssertTrue(cStack.MoveModifier(2, 0));
	AssertInt(0, cStack.IndexOf(pDouble));
	AssertInt(1, cStack.IndexOf(pAddTen));
	AssertInt(2, cStack.IndexOf(pAddOne));
	AssertFloat(17, cStack.GetOutput()->GetPosition(0)->x, 3);
	AssertTrue(cStack.MoveModifier(0, 1));
	AssertInt(0, cStack.IndexOf(pAddTen));
	AssertInt(1, cStack.IndexOf(pDouble));
	AssertFloat(27, cStack.GetOutput()->GetPosition(0)->x, 3);

	uiChanges = cStack.NumChanges();
	AssertFalse(cStack.InsertModifier(4, pAddTen));
	AssertFalse(cStack.InsertModifier(-1, pAddTen));
	AssertFalse(cStack.RemoveModifier(3));
	AssertFalse(cStack.MoveModifier(0, 3));
	AssertFalse(cStack.MoveModifier(-1, 0));
	AssertTrue(cStack.MoveModifier(1, 1));
	AssertSize(uiChanges, cStack.NumChanges());
	AssertInt(3, cStack.NumModifiers());

	pDouble = NULL;
	pAddOne = NULL;
	pAddTen = NULL;
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A modifier that's off is passed over: the output is the one the stack
// would make without it.  Its flag moves with it, and a modifier in two
// stacks is on or off in each as it's set there.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshModifierStackEnabled(void)
{
	CMeshModifierStack			cStack;
	CMeshModifierStack			cOther;
	Ptr<CMeshTestMoveModifier>	pDouble;
	Ptr<CMeshTestMoveModifier>	pAddOne;
	size						uiChanges;

	cStack.Init(TestMeshOneCorner(3));
	pDouble = cStack.AddModifier<CMeshTestMoveModifier>(2.0f, 0.0f);
	pAddOne = cStack.AddModifier<CMeshTestMoveModifier>(1.0f, 1.0f);
	AssertFloat(7, cStack.GetOutput()->GetPosition(0)->x, 3);

	uiChanges = cStack.NumChanges();
	cStack.SetEnabled(0, false);
	AssertFalse(cStack.IsEnabled(0));
	AssertTrue(cStack.IsEnabled(1));
	AssertSize(uiChanges + 1, cStack.NumChanges());
	AssertFloat(4, cStack.GetOutput()->GetPosition(0)->x, 3);
	cStack.SetEnabled(0, false);
	AssertSize(uiChanges + 1, cStack.NumChanges());

	AssertTrue(cStack.MoveModifier(0, 1));
	AssertTrue(cStack.IsEnabled(0));
	AssertFalse(cStack.IsEnabled(1));
	AssertFloat(4, cStack.GetOutput()->GetPosition(0)->x, 3);

	cStack.SetEnabled(1, true);
	AssertFloat(8, cStack.GetOutput()->GetPosition(0)->x, 3);
	cStack.SetEnabled(0, false);
	cStack.SetEnabled(1, false);
	AssertTrue(cStack.GetOutput() == cStack.GetSource());
	AssertFalse(cStack.IsEnabled(2));

	cOther.Init(TestMeshOneCorner(5));
	cOther.AddModifier(pDouble);
	AssertTrue(cOther.IsEnabled(0));
	AssertFloat(10, cOther.GetOutput()->GetPosition(0)->x, 3);
	pDouble->mfScale = 3;
	cOther.Touch();
	cStack.SetEnabled(1, true);
	AssertFloat(15, cOther.GetOutput()->GetPosition(0)->x, 3);
	AssertFloat(9, cStack.GetOutput()->GetPosition(0)->x, 3);

	pDouble = NULL;
	pAddOne = NULL;
	cOther.Kill();
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// SetShown makes the output of the first so many modifiers only, and of
// them all with MESH_MODIFIER_STACK_ALL; Flatten makes what's shown the
// source and shows everything again.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshModifierStackShown(void)
{
	CMeshModifierStack	cStack;
	size				uiChanges;

	cStack.Init(TestMeshOneCorner(3));
	cStack.AddModifier<CMeshTestMoveModifier>(2.0f, 0.0f);
	cStack.AddModifier<CMeshTestMoveModifier>(1.0f, 1.0f);
	cStack.AddModifier<CMeshTestMoveModifier>(1.0f, 10.0f);
	AssertInt(MESH_MODIFIER_STACK_ALL, cStack.GetShown());
	AssertFloat(17, cStack.GetOutput()->GetPosition(0)->x, 3);

	uiChanges = cStack.NumChanges();
	cStack.SetShown(0);
	AssertSize(uiChanges + 1, cStack.NumChanges());
	AssertTrue(cStack.GetOutput() == cStack.GetSource());
	cStack.SetShown(2);
	AssertFloat(7, cStack.GetOutput()->GetPosition(0)->x, 3);
	cStack.SetEnabled(0, false);
	AssertFloat(4, cStack.GetOutput()->GetPosition(0)->x, 3);
	cStack.SetEnabled(0, true);
	cStack.SetShown(2);
	AssertSize(uiChanges + 4, cStack.NumChanges());
	cStack.SetShown(9);
	AssertFloat(17, cStack.GetOutput()->GetPosition(0)->x, 3);
	cStack.SetShown(-5);
	AssertInt(MESH_MODIFIER_STACK_ALL, cStack.GetShown());

	cStack.SetShown(1);
	cStack.Flatten();
	AssertInt(0, cStack.NumModifiers());
	AssertInt(MESH_MODIFIER_STACK_ALL, cStack.GetShown());
	AssertFloat(6, cStack.GetOutput()->GetPosition(0)->x, 3);

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A modifier always shown runs though it's past the shown count, if it's
// on, and its flag goes with it when it's moved; one inserted isn't.
// Each change of the flag is a change of the stack.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshModifierStackAlwaysShown(void)
{
	CMeshModifierStack	cStack;
	size				uiChanges;

	cStack.Init(TestMeshOneCorner(3));
	cStack.AddModifier<CMeshTestMoveModifier>(2.0f, 0.0f);
	cStack.AddModifier<CMeshTestMoveModifier>(1.0f, 1.0f);
	cStack.AddModifier<CMeshTestMoveModifier>(1.0f, 10.0f);
	cStack.SetShown(1);
	AssertFloat(6, cStack.GetOutput()->GetPosition(0)->x, 3);

	uiChanges = cStack.NumChanges();
	cStack.SetAlwaysShown(2, true);
	AssertSize(uiChanges + 1, cStack.NumChanges());
	cStack.SetAlwaysShown(2, true);
	AssertSize(uiChanges + 1, cStack.NumChanges());
	AssertTrue(cStack.IsAlwaysShown(2));
	AssertFalse(cStack.IsAlwaysShown(1));
	AssertFalse(cStack.IsAlwaysShown(5));
	AssertTrue(cStack.IsEnabled(2));
	AssertFloat(16, cStack.GetOutput()->GetPosition(0)->x, 3);

	cStack.SetEnabled(2, false);
	AssertTrue(cStack.IsAlwaysShown(2));
	AssertFloat(6, cStack.GetOutput()->GetPosition(0)->x, 3);
	cStack.SetEnabled(2, true);
	AssertFloat(16, cStack.GetOutput()->GetPosition(0)->x, 3);

	AssertTrue(cStack.MoveModifier(2, 0));
	AssertTrue(cStack.IsAlwaysShown(0));
	AssertFalse(cStack.IsAlwaysShown(2));
	AssertFloat(13, cStack.GetOutput()->GetPosition(0)->x, 3);
	AssertTrue(cStack.InsertModifier(0, OPMalloc<CMeshTestMoveModifier>(1.0f, 100.0f)));
	AssertFalse(cStack.IsAlwaysShown(0));
	AssertTrue(cStack.IsEnabled(0));
	AssertFloat(113, cStack.GetOutput()->GetPosition(0)->x, 3);

	cStack.SetShown(MESH_MODIFIER_STACK_ALL);
	AssertFloat(227, cStack.GetOutput()->GetPosition(0)->x, 3);
	cStack.SetAlwaysShown(1, false);
	AssertFalse(cStack.IsAlwaysShown(1));

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An editor saved and read back has its modifiers' flags, always shown
// among them, and its shown count.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEditorSaveLoadFlags(void)
{
	char		szDirectory[] = "Output" _FS_ "TestMeshEditorFlags";
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	ObjectsInit();
	{
		CExternalObjectSerialiser	cSerialiser;
		CChunkFileObjectWriter		cWriter;
		Ptr<CMeshEditor>			pEditor;

		pEditor = gcObjects.Malloc<CMeshEditor>(LT_Persistent, "Flags");
		pEditor->Init(OPMalloc<CMesh>());
		pEditor->AddCorner(3, 0, 0);
		pEditor->AddModifier<CMeshTestMoveModifier>(2.0f, 0.0f);
		pEditor->AddModifier<CMeshTestMoveModifier>(1.0f, 1.0f);
		pEditor->AddModifier<CMeshTestMoveModifier>(1.0f, 10.0f);
		pEditor->mcModifiers.SetEnabled(1, false);
		pEditor->mcModifiers.SetShown(2);
		AssertFloat(6, pEditor->GetOutput()->GetPosition(0)->x, 3);
		pEditor->mcModifiers.SetAlwaysShown(2, true);
		AssertFloat(16, pEditor->GetOutput()->GetPosition(0)->x, 3);

		cWriter.Init(szDirectory, "", "Flags");
		cSerialiser.Init(&cWriter);
		AssertTrue(cSerialiser.Write(&pEditor));
		cSerialiser.Kill();
		cWriter.Kill();
	}
	ObjectsDiscard();
	ObjectsKill();

	ObjectsInit();
	{
		CExternalObjectDeserialiser		cDeserialiser;
		CChunkFileSystemObjectReader	cReader;
		Ptr<CMeshEditor>				pEditor;

		gcObjects.AddConstructor<CMeshEditor>();
		gcObjects.AddConstructor<CMesh>();
		gcObjects.AddConstructor<CMeshTestMoveModifier>();
		cReader.Init(szDirectory, "Flags");
		cDeserialiser.Init(&cReader, false, &gcObjects);
		pEditor = cDeserialiser.Read("Flags");
		cDeserialiser.Kill();
		cReader.Kill();

		AssertNotNull(&pEditor);
		if (pEditor.IsNotNull())
		{
			AssertInt(3, pEditor->mcModifiers.NumModifiers());
			AssertTrue(pEditor->mcModifiers.IsEnabled(0));
			AssertFalse(pEditor->mcModifiers.IsEnabled(1));
			AssertTrue(pEditor->mcModifiers.IsEnabled(2));
			AssertFalse(pEditor->mcModifiers.IsAlwaysShown(0));
			AssertTrue(pEditor->mcModifiers.IsAlwaysShown(2));
			AssertInt(2, pEditor->mcModifiers.GetShown());
			pEditor->ClearOutput();
			AssertFloat(16, pEditor->GetOutput()->GetPosition(0)->x, 3);
		}
		pEditor = NULL;
	}
	ObjectsDiscard();
	ObjectsKill();

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// A modifier with no settings to show has no parameters: none to get, and
// setting one does nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshModifierParametersNone(void)
{
	Ptr<CMeshWeldCorners>	pWeld;

	pWeld = OPMalloc<CMeshWeldCorners>();
	AssertInt(0, pWeld->NumParameters());
	AssertNull(pWeld->GetParameter(0));
	AssertNull(pWeld->GetParameter(-1));
	pWeld->SetParameterValue(0, 3);
	AssertDouble(0, pWeld->GetParameterValue(0), 6);
	pWeld = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Edge collapse's four parameters are its four settings, its error a
// distance whose default is a share of the size it's given; set through
// them and touched, the stack's output is made again with the new error.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshModifierParametersEdgeCollapse(void)
{
	Ptr<CMeshEditor>		pEditor;
	Ptr<CMeshEdgeCollapse>	pCollapse;
	SFloat32Vec3			sAxis;
	SFloat32Vec3			sCentre;
	int						iAllFaces;
	int						iFewerFaces;

	pCollapse = OPMalloc<CMeshEdgeCollapse>(0.0f, 0.0f, 0.0f, 0.0f);
	AssertInt(4, pCollapse->NumParameters());
	AssertString("Max error", pCollapse->GetParameter(0)->szName);
	AssertInt(MMPU_Distance, pCollapse->GetParameter(0)->eUnits);
	AssertString("Normal weight", pCollapse->GetParameter(3)->szName);
	AssertNull(pCollapse->GetParameter(4));

	pCollapse->SetParameterDefaults(2.0);
	AssertFloat(0.02f, pCollapse->GetMaxError(), 6);
	AssertFloat(1.0f, pCollapse->GetMaxWeightChange(), 6);
	AssertFloat(0.3f, pCollapse->GetUVWeight(), 6);
	AssertFloat(1.0f, pCollapse->GetNormalWeight(), 6);

	pCollapse->SetParameterValue(1, 0.5);
	pCollapse->SetParameterValue(2, 0.75);
	pCollapse->SetParameterValue(3, 2.5);
	AssertFloat(0.5f, pCollapse->GetMaxWeightChange(), 6);
	AssertFloat(0.75f, pCollapse->GetUVWeight(), 6);
	AssertFloat(2.5f, pCollapse->GetNormalWeight(), 6);
	AssertDouble(2.5, pCollapse->GetParameterValue(3), 6);

	sAxis.Init(0, 0, 1);
	sCentre.Init(0, 0, 0);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshSphereEditor>(&sAxis, &sCentre, 1.0f, 16, 8);
	pCollapse = pEditor->AddModifier<CMeshEdgeCollapse>(0.0f, 1.0f, 0.0f, 0.0f);
	iAllFaces = pEditor->GetOutput()->NumFaces();
	AssertTrue(iAllFaces > 100);

	pCollapse->SetParameterValue(0, 0.2);
	pEditor->mcModifiers.Touch();
	iFewerFaces = pEditor->GetOutput()->NumFaces();
	AssertTrue(iFewerFaces < iAllFaces / 2);
	AssertTrue(iFewerFaces >= 4);
	AssertDouble(0.2, pCollapse->GetParameterValue(0), 6);

	pCollapse = NULL;
	pEditor = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A whole number, a bool and a choice are rounded, and a bool and a choice
// kept to what they can be.  An angle is in degrees through its parameter
// whatever the modifier keeps.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshModifierParametersKinds(void)
{
	Ptr<CMeshSmoothGroups>	pSmoothing;
	Ptr<CMeshMergeNormals>	pMerge;
	Ptr<CMeshUnwrap>		pUnwrap;
	Ptr<CMeshCornerMerge>	pCornerMerge;

	pSmoothing = OPMalloc<CMeshSmoothGroups>(4);
	AssertInt(3, pSmoothing->NumParameters());
	AssertInt(MMPK_Choice, pSmoothing->GetParameter(0)->eKind);
	AssertInt(3, pSmoothing->GetParameter(0)->iNumChoices);
	AssertString("Angles", pSmoothing->GetParameter(0)->paszChoices[2]);
	AssertDouble(3, pSmoothing->GetParameterValue(2), 6);
	pSmoothing->SetParameterValue(0, 7);
	AssertInt(SGS_Angle, pSmoothing->meGenerationStyle);
	pSmoothing->SetParameterValue(0, -1);
	AssertInt(SGS_None, pSmoothing->meGenerationStyle);
	pSmoothing->SetParameterValue(0, 0.6);
	AssertInt(SGS_Name, pSmoothing->meGenerationStyle);
	pSmoothing->SetParameterValue(1, 40);
	AssertFloat(40.0f, pSmoothing->mfSharpAngle, 4);
	pSmoothing->SetParameterValue(2, 2.4);
	AssertInt(2, (int)pSmoothing->muiAddGroup);
	AssertDouble(2, pSmoothing->GetParameterValue(2), 6);
	pSmoothing->SetParameterValue(2, 0);
	AssertInt(0, (int)pSmoothing->muiAddGroup);
	AssertDouble(0, pSmoothing->GetParameterValue(2), 6);
	pSmoothing = NULL;

	pMerge = OPMalloc<CMeshMergeNormals>(N_PI / 2.0f);
	AssertInt(MMPU_Degrees, pMerge->GetParameter(0)->eUnits);
	AssertDouble(90, pMerge->GetParameterValue(0), 3);
	pMerge->SetParameterValue(0, 30);
	AssertDouble(30, pMerge->GetParameterValue(0), 3);
	pMerge = NULL;

	pUnwrap = OPMalloc<CMeshUnwrap>(16.0f);
	AssertInt(5, pUnwrap->NumParameters());
	AssertDouble(16, pUnwrap->GetParameterValue(0), 6);
	AssertDouble(MUC_Grown, pUnwrap->GetParameterValue(1), 6);
	AssertDouble(60, pUnwrap->GetParameterValue(3), 3);
	pUnwrap->SetParameterValue(2, 1.2);
	AssertInt(MUF_Conformal, pUnwrap->meFlatten);
	pUnwrap->SetParameterValue(3, 45);
	AssertFloat(N_PI / 4.0f, pUnwrap->mfChartAngle, 4);
	pUnwrap->SetParameterValue(4, 0.2);
	AssertFalse(pUnwrap->mbOnPages);
	AssertDouble(0, pUnwrap->GetParameterValue(4), 6);
	pUnwrap->SetParameterDefaults(1.0);
	AssertDouble(128, pUnwrap->GetParameterValue(0), 6);
	AssertInt(MUF_Rigid, pUnwrap->meFlatten);
	AssertTrue(pUnwrap->mbOnPages);
	pUnwrap = NULL;

	pCornerMerge = OPMalloc<CMeshCornerMerge>(1.0f);
	AssertInt(MMPU_Distance, pCornerMerge->GetParameter(0)->eUnits);
	pCornerMerge->SetParameterDefaults(10.0);
	AssertDouble(0.05, pCornerMerge->GetParameterValue(0), 6);
	pCornerMerge = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Quantise has a bool and an exponent for each kind of value: off is
// MESH_QUANTISE_NONE, its exponent showing its default and not kept;
// turned on it starts from that default.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshModifierParametersQuantise(void)
{
	Ptr<CMeshQuantise>	pQuantise;

	pQuantise = OPMalloc<CMeshQuantise>(-10, -14, MESH_QUANTISE_NONE);
	AssertInt(6, pQuantise->NumParameters());
	AssertDouble(1, pQuantise->GetParameterValue(0), 6);
	AssertDouble(-10, pQuantise->GetParameterValue(1), 6);
	AssertDouble(1, pQuantise->GetParameterValue(2), 6);
	AssertDouble(-14, pQuantise->GetParameterValue(3), 6);
	AssertDouble(0, pQuantise->GetParameterValue(4), 6);
	AssertDouble(-16, pQuantise->GetParameterValue(5), 6);

	pQuantise->SetParameterValue(5, -8);
	AssertInt(MESH_QUANTISE_NONE, pQuantise->GetNormalExponent());
	pQuantise->SetParameterValue(4, 1);
	AssertInt(-16, pQuantise->GetNormalExponent());
	pQuantise->SetParameterValue(5, -8.4);
	AssertInt(-8, pQuantise->GetNormalExponent());
	pQuantise->SetParameterValue(4, 1);
	AssertInt(-8, pQuantise->GetNormalExponent());

	pQuantise->SetParameterValue(2, 0);
	AssertInt(MESH_QUANTISE_NONE, pQuantise->GetPositionExponent());
	pQuantise->SetParameterValue(1, -1000);
	AssertInt(MESH_QUANTISE_MIN_EXPONENT, pQuantise->GetUVExponent());

	pQuantise->SetParameterDefaults(1.0);
	AssertInt(-12, pQuantise->GetUVExponent());
	AssertInt(MESH_QUANTISE_NONE, pQuantise->GetPositionExponent());
	AssertInt(MESH_QUANTISE_NONE, pQuantise->GetNormalExponent());
	pQuantise = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The list a panel adds modifiers from: in its names' order, each made of
// its class with its parameters at their defaults, a distance's a share of
// the size given; a modifier's name is its name in the list, or its
// class's.  A copy is another of its class with its parameters, and a
// modifier not in the list has none.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshModifierList(void)
{
	const SMeshModifierListItem*	psItem;
	const SMeshModifierListItem*	psLast;
	Ptr<CMeshModifier>				pModifier;
	Ptr<CMeshEdgeCollapse>			pCollapse;
	Ptr<CMeshTestSameModifier>		pSame;
	Ptr<CMeshModifier>				pCopy;
	int32							i;
	int32							j;
	int32							iNumListed;
	int32							iCollapse;

	iNumListed = NumListedMeshModifiers();
	AssertInt(11, iNumListed);
	AssertNull(GetListedMeshModifier(iNumListed));
	AssertNull(GetListedMeshModifier(-1));
	AssertNull(&MakeListedMeshModifier(LT_Persistent, iNumListed, 1.0));

	psLast = NULL;
	iCollapse = -1;
	for (i = 0; i < iNumListed; i++)
	{
		psItem = GetListedMeshModifier(i);
		if (psLast != NULL)
		{
			AssertTrue(StringCompare(psLast->szName, psItem->szName) < 0);
		}
		pModifier = MakeListedMeshModifier(LT_Persistent, i, 1.0);
		AssertNotNull(&pModifier);
		AssertString(psItem->szClassName, pModifier->ClassName());
		AssertString(psItem->szName, GetMeshModifierName(&pModifier));
		if (StringCompare(psItem->szClassName, "CMeshEdgeCollapse") == 0)
		{
			iCollapse = i;
		}
		psLast = psItem;
	}
	AssertString("Edge collapse", GetListedMeshModifier(iCollapse)->szName);

	pCollapse = MakeListedMeshModifier(LT_Persistent, iCollapse, 2.0);
	AssertFloat(0.02f, pCollapse->GetMaxError(), 6);
	AssertFloat(1.0f, pCollapse->GetMaxWeightChange(), 6);
	AssertFloat(0.3f, pCollapse->GetUVWeight(), 6);

	pSame = OPMalloc<CMeshTestSameModifier>();
	AssertString("CMeshTestSameModifier", GetMeshModifierName(&pSame));
	AssertNull(&CopyListedMeshModifier(LT_Persistent, &pSame));

	pCollapse->SetParameterValue(0, 0.07);
	pCollapse->SetParameterValue(3, 2.5);
	pCopy = CopyListedMeshModifier(LT_Persistent, &pCollapse);
	AssertString("CMeshEdgeCollapse", pCopy->ClassName());
	AssertFalse(pCopy == pCollapse);
	AssertInt(pCollapse->NumParameters(), pCopy->NumParameters());
	for (j = 0; j < pCopy->NumParameters(); j++)
	{
		AssertDouble(pCollapse->GetParameterValue(j), pCopy->GetParameterValue(j), 6);
	}
	for (i = 0; i < iNumListed; i++)
	{
		pModifier = MakeListedMeshModifier(LT_Persistent, i, 3.0);
		for (j = 0; j < pModifier->NumParameters(); j++)
		{
			pModifier->SetParameterValue(j, pModifier->GetParameter(j)->fMaximum);
		}
		pCopy = CopyListedMeshModifier(LT_Persistent, &pModifier);
		AssertString(pModifier->ClassName(), pCopy->ClassName());
		for (j = 0; j < pModifier->NumParameters(); j++)
		{
			AssertDouble(pModifier->GetParameterValue(j), pCopy->GetParameterValue(j), 6);
		}
	}

	pModifier = NULL;
	pCollapse = NULL;
	pSame = NULL;
	pCopy = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshModifierStack(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshModifierStackOutput();
	ObjectsFlush();
	TestMeshModifierStackKeepsOutput();
	ObjectsFlush();
	TestMeshModifierStackNothingToDo();
	ObjectsFlush();
	TestMeshModifierStackFlatten();
	ObjectsFlush();
	TestMeshEditorOutputIsMesh();
	ObjectsFlush();
	TestMeshEditorOutputChanges();
	ObjectsFlush();
	TestMeshEditorModifierChanges();
	ObjectsFlush();
	TestMeshEditorSetOutput();
	ObjectsFlush();
	TestMeshEditorScale();
	ObjectsFlush();
	TestMeshEditorScaleBeforeSource();
	ObjectsFlush();
	ObjectsKill(false);
	TestMeshEditorSaveLoad();
	ObjectsInit();
	TestMeshEditorModifiersAreObjects();
	ObjectsFlush();
	TestMeshModifierParametersNone();
	ObjectsFlush();
	TestMeshModifierParametersEdgeCollapse();
	ObjectsFlush();
	TestMeshModifierParametersKinds();
	ObjectsFlush();
	TestMeshModifierParametersQuantise();
	ObjectsFlush();
	TestMeshModifierStackInsertRemoveMove();
	ObjectsFlush();
	TestMeshModifierStackEnabled();
	ObjectsFlush();
	TestMeshModifierStackShown();
	ObjectsFlush();
	TestMeshModifierStackAlwaysShown();
	ObjectsFlush();
	TestMeshModifierList();
	ObjectsKill(false);
	TestMeshEditorSaveLoadFlags();
	ObjectsInit();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}
