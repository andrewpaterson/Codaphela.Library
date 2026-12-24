#include <string.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshModifierList.h"
#include "SupportLib/MeshModifierStack.h"
#include "TestLib/Assert.h"


#define TEST_MESH_MATERIAL_SEGMENTS	8


//A listed modifier's parameter as this test has it, in place of its default, so that it changes the mesh.
struct STestMeshMaterialModifier
{
	const char*	szClassName;
	int32		iParameter;
	float64		fValue;
};


static const STestMeshMaterialModifier gasTestMeshMaterialModifiers[] =
{
	{ "CMeshCornerMerge",	0,	0.05 },
	{ "CMeshEdgeCollapse",	0,	0.2 },
	{ "CMeshQuantise",		2,	1.0 },
	{ "CMeshQuantise",		3,	-3.0 },
	{ "CMeshTessellate",	0,	1.0 },
	{ "CMeshXForm",			1,	2.0 },
};


//////////////////////////////////////////////////////////////////////////
//
// A square from -1 to 1 each way, a little curved, its left half's faces
// of slot 0 and its right half's of slot 1.  What modifiers mend is in
// it: before them all a face of no area on the right, one face the wrong
// way round, and one with a corner of its own where others share one.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshMaterialMakePlane(void)
{
	Ptr<CMesh>		pMesh;
	SFloat32Vec3	sPosition;
	int				iSide;
	int				iFirst;
	int				iOwn;
	int				x;
	int				z;
	int				i;

	pMesh = OPMalloc<CMesh>();
	pMesh->mcNormals.mbInUse = true;
	pMesh->mcMaterials.mbInUse = true;
	pMesh->mcMaterials.mapMaterials.Add(OPMalloc<CMaterial>());
	pMesh->mcMaterials.mapMaterials.Add(OPMalloc<CMaterial>());
	iSide = TEST_MESH_MATERIAL_SEGMENTS + 1;
	for (z = 0; z < iSide; z++)
	{
		for (x = 0; x < iSide; x++)
		{
			sPosition.Init(x * 2.0f / TEST_MESH_MATERIAL_SEGMENTS - 1.0f, 0.0f, z * 2.0f / TEST_MESH_MATERIAL_SEGMENTS - 1.0f);
			sPosition.y = 0.1f * sPosition.z * sPosition.z;
			pMesh->AddCorner(&sPosition);
		}
	}
	for (i = 0; i < 3; i++)
	{
		pMesh->AddCorner(0.7f + i * 0.1f, 1.0f, 0.0f);
	}
	iOwn = pMesh->NumCorners();
	pMesh->AddCorner(pMesh->GetPosition(1));

	pMesh->AddFace(iOwn - 3, iOwn - 2, iOwn - 1);
	pMesh->mcMaterials.mcFaces.SetValue(0, 1);
	for (z = 0; z < TEST_MESH_MATERIAL_SEGMENTS; z++)
	{
		for (x = 0; x < TEST_MESH_MATERIAL_SEGMENTS; x++)
		{
			iFirst = z * iSide + x;
			if ((x == 2) && (z == 2))
			{
				pMesh->AddFace(iFirst, iFirst + 1, iFirst + iSide);
			}
			else
			{
				pMesh->AddFace(iFirst, iFirst + iSide, ((x == 0) && (z == 0)) ? iOwn : iFirst + 1);
			}
			pMesh->AddFace(iFirst + 1, iFirst + iSide, iFirst + iSide + 1);
			for (i = pMesh->NumFaces() - 2; i < pMesh->NumFaces(); i++)
			{
				pMesh->mcMaterials.mcFaces.SetValue(i, (x < TEST_MESH_MATERIAL_SEGMENTS / 2) ? 0 : 1);
			}
		}
	}
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of the faces well to one side or the other has that side's slot,
// and there are some of both.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshMaterialCheck(CMesh* pcMesh, const char* szClassName)
{
	int*	piCorners;
	float32	fMiddle;
	int		iWrong;
	int		aiFaces[2];
	int		iFace;

	aiFaces[0] = 0;
	aiFaces[1] = 0;
	iWrong = 0;
	AssertTrue(pcMesh->mcMaterials.InUse());
	AssertSize(2, pcMesh->mcMaterials.mapMaterials.NumElements());
	AssertInt(pcMesh->NumFaces(), (int)pcMesh->mcMaterials.mcFaces.NumElements());
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		piCorners = pcMesh->GetFaceCorners(iFace);
		fMiddle = (pcMesh->GetPosition(piCorners[0])->x + pcMesh->GetPosition(piCorners[1])->x + pcMesh->GetPosition(piCorners[2])->x) / 3.0f;
		if ((fMiddle < -0.3f) || (fMiddle > 0.3f))
		{
			aiFaces[(fMiddle > 0.0f) ? 1 : 0]++;
			iWrong += (pcMesh->mcMaterials.mcFaces.GetValue(iFace) == ((fMiddle > 0.0f) ? 1 : 0)) ? 0 : 1;
		}
	}
	if ((iWrong > 0) || (aiFaces[0] == 0) || (aiFaces[1] == 0))
	{
		printf("%s: %i faces of the wrong slot, of %i and %i.\n", szClassName, iWrong, aiFaces[0], aiFaces[1]);
	}
	AssertInt(0, iWrong);
	AssertTrue((aiFaces[0] > 0) && (aiFaces[1] > 0));
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh of two materials keeps each face's slot through every modifier a
// panel's list can add, whatever faces it takes away, cuts or turns.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshMaterialKeptByModifiers(void)
{
	CMeshModifierStack				cStack;
	Ptr<CMesh>						pSource;
	Ptr<CMeshModifier>				pModifier;
	const SMeshModifierListItem*	psItem;
	int32							i;
	size							j;

	pSource = TestMeshMaterialMakePlane();
	TestMeshMaterialCheck(&pSource, "The source");
	for (i = 0; i < NumListedMeshModifiers(); i++)
	{
		psItem = GetListedMeshModifier(i);
		pModifier = MakeListedMeshModifier(LT_Persistent, i, 1.0);
		for (j = 0; j < sizeof(gasTestMeshMaterialModifiers) / sizeof(gasTestMeshMaterialModifiers[0]); j++)
		{
			if (strcmp(gasTestMeshMaterialModifiers[j].szClassName, psItem->szClassName) == 0)
			{
				pModifier->SetParameterValue(gasTestMeshMaterialModifiers[j].iParameter, gasTestMeshMaterialModifiers[j].fValue);
			}
		}
		cStack.Init(pSource);
		cStack.InsertModifier(0, pModifier);
		TestMeshMaterialCheck(&cStack.GetOutput(), psItem->szClassName);
		cStack.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshMaterials(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshMaterialKeptByModifiers();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}
