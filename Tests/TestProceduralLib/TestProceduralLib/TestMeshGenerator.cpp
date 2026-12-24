#include "BaseLib/Atomic.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "ProceduralLib/MeshGenerator.h"
#include "TestLib/Assert.h"


static const char* gaszTestGeneratorChoices[] = { "Posts", "Slabs" };


static const SMeshModifierParameter gasTestGeneratorParameters[] =
{
	{ "Posts",	MMPK_Whole,		MMPU_None,		0.0,	20.0,						4.0,	NULL,						0 },
	{ "Size",	MMPK_Float,		MMPU_Length,	0.1,	10.0,						1.0,	NULL,						0 },
	{ "Tops",	MMPK_Bool,		MMPU_None,		0.0,	1.0,						1.0,	NULL,						0 },
	{ "Kind",	MMPK_Choice,	MMPU_None,		0.0,	1.0,						0.0,	gaszTestGeneratorChoices,	2 },
	{ "Seed",	MMPK_Whole,		MMPU_Seed,		0.0,	MESH_GENERATOR_LAST_SEED,	3.0,	NULL,						0 },
};


//Triangles in a row, each of a height its seed gives, with a second on top of each of another slot.  It stops itself part way when
//it's told to.
class CTestGenerator : public CMeshGenerator
{
CONSTRUCTABLE(CTestGenerator);
public:
	int32	miStopAt;  //The post it sets its own stop at, as another thread would; -1 for none.

	void Init(void)
	{
		PreInit();
		CMeshGenerator::Init();
		miStopAt = -1;
		PostInit();
	}
	void Class(void) override
	{
		CMeshGenerator::Class();
		U_Int32(miStopAt);
	}
	int32 NumSlots(void) override { return 2; }
	const char* GetSlotName(int32 iSlot) override { return (iSlot == 0) ? "Post" : "Top"; }
	float32 Read(int32 iSetting) { return Setting(iSetting); }

	void Generate(CMeshEditor* pcMeshEditor) override
	{
		float32	fHeight;
		int		iCorner;
		int		iFace;
		int32	i;

		for (i = 0; i < WholeSetting(0); i++)
		{
			if (i == miStopAt)
			{
				AtomicStore(mpiStop, 1);
			}
			if (IsStopped())
			{
				return;
			}
			fHeight = Setting(1) * GeneratorRandomBetween(0.5f, 1.5f, (uint32)WholeSetting(4), 0, i);
			iCorner = pcMeshEditor->mpMesh->NumCorners();
			AddAt(pcMeshEditor, (float32)i, 0);
			AddAt(pcMeshEditor, i + 0.5f, 0);
			AddAt(pcMeshEditor, (float32)i, fHeight);
			AddAt(pcMeshEditor, i + 0.5f, fHeight);
			pcMeshEditor->AddFace(iCorner, iCorner + 1, iCorner + 2);
			if (WholeSetting(2) != 0)
			{
				iFace = pcMeshEditor->mpMesh->NumFaces();
				pcMeshEditor->AddFace(iCorner + 1, iCorner + 3, iCorner + 2);
				GiveSlot(pcMeshEditor, iFace, 1);
			}
		}
	}

protected:
	static void AddAt(CMeshEditor* pcMeshEditor, float32 x, float32 y)
	{
		SFloat32Vec3	sCorner;

		sCorner.Init(x, y, 0.0f);
		pcMeshEditor->AddCorner(&sCorner);
	}
	const SMeshModifierParameter* GetParameters(int32* piNumParameters) override
	{
		*piNumParameters = 5;
		return gasTestGeneratorParameters;
	}
};


static Ptr<CMeshEditor> TestMeshGeneratorEditor(Ptr<CTestGenerator> pGenerator)
{
	Ptr<CMeshEditor>	pEditor;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->mcModifiers.InsertModifier(0, pGenerator);
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// The settings start at the table's defaults and are kept to its ranges,
// a number that isn't one too.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshGeneratorSettings(void)
{
	Ptr<CTestGenerator>	pGenerator;
	float64				fNothing;

	pGenerator = OPMalloc<CTestGenerator>();
	AssertInt(5, pGenerator->NumParameters());
	AssertDouble(4, pGenerator->GetParameterValue(0), 6);
	AssertDouble(1, pGenerator->GetParameterValue(2), 6);
	AssertDouble(3, pGenerator->GetParameterValue(4), 6);
	pGenerator->SetParameterValue(0, 21);
	AssertDouble(20, pGenerator->GetParameterValue(0), 6);
	pGenerator->SetParameterValue(0, 6.7);
	AssertDouble(7, pGenerator->GetParameterValue(0), 6);
	pGenerator->SetParameterValue(1, 0);
	AssertDouble(0.1, pGenerator->GetParameterValue(1), 6);
	fNothing = 0;
	pGenerator->SetParameterValue(1, fNothing / fNothing);
	AssertDouble(0.1, pGenerator->GetParameterValue(1), 6);
	pGenerator->SetParameterValue(3, 5);
	AssertDouble(1, pGenerator->GetParameterValue(3), 6);
	pGenerator->SetParameterValue(4, 1234567);
	AssertDouble(MESH_GENERATOR_LAST_SEED, pGenerator->GetParameterValue(4), 6);
	pGenerator->SetParameterValue(1, 2.5);
	AssertFloat(2.5f, pGenerator->Read(1), 5);
	AssertTrue(pGenerator->MakeShape(LT_Persistent).IsNull());
	AssertFalse(pGenerator->IsCoarse());
	pGenerator->SetCoarse(true);
	AssertTrue(pGenerator->IsCoarse());
}


//////////////////////////////////////////////////////////////////////////
//
// Each face has its slot, and one given none is the first's.  One more
// post leaves the others as they were, and another seed doesn't.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshGeneratorMakes(void)
{
	Ptr<CTestGenerator>	pGenerator;
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMesh>			pMesh;
	Ptr<CMesh>			pMore;
	int					i;

	pGenerator = OPMalloc<CTestGenerator>();
	pEditor = TestMeshGeneratorEditor(pGenerator);
	pMesh = pEditor->GetOutput();
	AssertInt(8, pMesh->NumFaces());
	AssertInt(8, (int)pMesh->mcMaterials.mcFaces.NumElements());
	for (i = 0; i < 8; i++)
	{
		AssertInt(i & 1, pMesh->mcMaterials.mcFaces.GetValue(i));
	}

	pGenerator->SetParameterValue(0, 5);
	pEditor->mcModifiers.Touch();
	pMore = pEditor->GetOutput();
	AssertInt(20, pMore->NumCorners());
	for (i = 0; i < 16; i++)
	{
		AssertFloat(pMesh->GetPosition(i)->y, pMore->GetPosition(i)->y, 6);
	}

	pGenerator->SetParameterValue(4, 4);
	pEditor->mcModifiers.Touch();
	AssertFalse(pEditor->GetOutput()->GetPosition(2)->y == pMore->GetPosition(2)->y);

	pGenerator->SetParameterValue(2, 0);
	pEditor->mcModifiers.Touch();
	AssertInt(5, pEditor->GetOutput()->NumFaces());
	AssertFalse(pEditor->GetOutput()->mcMaterials.InUse());
}


//////////////////////////////////////////////////////////////////////////
//
// Stopped part way it has made what it had by then.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshGeneratorStop(void)
{
	Ptr<CTestGenerator>	pGenerator;
	Ptr<CMeshEditor>	pEditor;
	int32				iStop;

	pGenerator = OPMalloc<CTestGenerator>();
	AssertFalse(pGenerator->IsStopped());
	iStop = 0;
	pGenerator->SetStop(&iStop);
	pEditor = TestMeshGeneratorEditor(pGenerator);
	AssertFalse(pGenerator->IsStopped());
	AssertInt(8, pEditor->GetOutput()->NumFaces());
	pGenerator->miStopAt = 2;
	pEditor->mcModifiers.Touch();
	AssertInt(4, pEditor->GetOutput()->NumFaces());
	AssertTrue(pGenerator->IsStopped());
	pGenerator->SetStop(NULL);
	AssertFalse(pGenerator->IsStopped());
}


//////////////////////////////////////////////////////////////////////////
//
// The numbers a seed gives are from 0 to 1, evenly enough, and are its
// own: for each thing, each of them and each part.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshGeneratorRandom(void)
{
	float32	fSum;
	float32	fRandom;
	float32	fLeast;
	float32	fMost;
	int32	i;

	fSum = 0.0f;
	fLeast = 1.0f;
	fMost = 0.0f;
	for (i = 0; i < 1000; i++)
	{
		fRandom = GeneratorRandom(1, 0, i);
		fLeast = (fRandom < fLeast) ? fRandom : fLeast;
		fMost = (fRandom > fMost) ? fRandom : fMost;
		fSum += fRandom;
	}
	AssertTrue((fLeast >= 0.0f) && (fLeast < 0.01f));
	AssertTrue((fMost < 1.0f) && (fMost > 0.99f));
	AssertTrue((fSum > 460.0f) && (fSum < 540.0f));
	AssertFloat(0.884899f, GeneratorRandom(1, 2, 3, 4), 6);  //The same number on every machine.
	AssertFalse(GeneratorRandom(1, 2, 3, 4) == GeneratorRandom(2, 2, 3, 4));
	AssertFalse(GeneratorRandom(1, 2, 3, 4) == GeneratorRandom(1, 3, 3, 4));
	AssertFalse(GeneratorRandom(1, 2, 3, 4) == GeneratorRandom(1, 2, 4, 4));
	AssertFalse(GeneratorRandom(1, 2, 3, 4) == GeneratorRandom(1, 2, 3, 5));
	AssertFloat(-2.0f + 5.0f * GeneratorRandom(7, 1), GeneratorRandomBetween(-2.0f, 3.0f, 7, 1), 5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshGenerator(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestMeshGeneratorSettings();
	ObjectsFlush();
	TestMeshGeneratorMakes();
	ObjectsFlush();
	TestMeshGeneratorStop();
	ObjectsFlush();
	TestMeshGeneratorRandom();
	ObjectsKill();
	DataIOKill();

	TestStatistics();
}

