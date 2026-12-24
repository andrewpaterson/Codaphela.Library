#include <math.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshBoxEditor.h"
#include "SupportLib/MeshDisplace.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshModifierStack.h"
#include "SupportLib/MeshTessellate.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A height of mfHeight, and more by mfSlope for each unit along x, by
// mfCurve for each square unit of it, and by mfWidth of the width it's
// sampled over.
//
//////////////////////////////////////////////////////////////////////////
class CTestDisplaceHeight : public CSolidTexture
{
CONSTRUCTABLE(CTestDisplaceHeight);
DESTRUCTABLE(CTestDisplaceHeight);
public:
	float32	mfHeight;
	float32	mfSlope;
	float32	mfCurve;
	float32	mfWidth;

	void Init(float32 fHeight, float32 fSlope, float32 fCurve, float32 fWidth)
	{
		PreInit();
		CSolidTexture::Init();
		mfHeight = fHeight;
		mfSlope = fSlope;
		mfCurve = fCurve;
		mfWidth = fWidth;
		PostInit();
	}

	void Class(void) override
	{
		CSolidTexture::Class();
		U_Float32(mfHeight);
		U_Float32(mfSlope);
		U_Float32(mfCurve);
		U_Float32(mfWidth);
	}

protected:
	void TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample) override
	{
		psSample->fHeight = mfHeight + mfSlope * psPosition->x + mfCurve * psPosition->x * psPosition->x + mfWidth * fWidth;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A flat square facing up, iSegments each way of a unit, every corner of
// its faces with the one normal.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshDisplaceMakePlane(int iSegments)
{
	Ptr<CMesh>	pMesh;
	int			x;
	int			z;
	int			i;
	int			k;
	int			iFirst;

	pMesh = OPMalloc<CMesh>();
	pMesh->mcNormals.mbInUse = true;
	for (z = 0; z <= iSegments; z++)
	{
		for (x = 0; x <= iSegments; x++)
		{
			pMesh->AddCorner((float32)x, 0, (float32)z);
		}
	}
	for (z = 0; z < iSegments; z++)
	{
		for (x = 0; x < iSegments; x++)
		{
			iFirst = z * (iSegments + 1) + x;
			pMesh->AddFace(iFirst, iFirst + iSegments + 1, iFirst + 1);
			pMesh->AddFace(iFirst + 1, iFirst + iSegments + 1, iFirst + iSegments + 2);
		}
	}
	pMesh->AddNormal(0, 1, 0);
	for (i = 0; i < pMesh->NumFaces(); i++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			pMesh->mcNormals.mcFaces.Get(i)->aiCornerNormals[k] = pMesh->NumFaces();
		}
	}
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshDisplaceOutput(CMeshModifierStack* pcStack, Ptr<CMesh> pSource, Ptr<CSolidTexture> pTexture, float32 fAmount)
{
	Ptr<CMeshDisplace>	pDisplace;

	pcStack->Init(pSource);
	pDisplace = pcStack->AddModifier<CMeshDisplace>(pTexture, fAmount);
	return pcStack->GetOutput();
}


//////////////////////////////////////////////////////////////////////////
//
// A plane moved by a slope is a plane on that slope, corner for corner,
// and its normals lean back from it.  A height below 0 moves it down.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshDisplaceSlope(void)
{
	CMeshModifierStack			cStack;
	Ptr<CMesh>					pSource;
	Ptr<CMesh>					pOutput;
	Ptr<CTestDisplaceHeight>	pTexture;
	SFloat32Vec3				sExpected;
	SFloat32Vec3				sNormal;
	int							i;
	int							k;

	pSource = TestMeshDisplaceMakePlane(4);
	pTexture = OPMalloc<CTestDisplaceHeight>(-0.5f, 0.25f, 0.0f, 0.0f);
	pOutput = TestMeshDisplaceOutput(&cStack, pSource, pTexture, 2.0f);
	AssertInt(32, pOutput->NumFaces());
	AssertInt(25, pOutput->NumCorners());
	for (i = 0; i < 25; i++)
	{
		sExpected = *pSource->GetPosition(i);
		AssertFloat(0.0f, sExpected.y, 6);
		sExpected.y = -1.0f + 0.5f * sExpected.x;
		AssertFloat3(sExpected, pOutput->GetPosition(i), 5);
	}
	sNormal.Init(-0.5f, 1.0f, 0.0f);
	sNormal.Normalize();
	for (i = 0; i < 32; i++)
	{
		AssertFloat3(sNormal, pOutput->mcNormals.GetFaceNormal(i), 4);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			AssertFloat3(sNormal, pOutput->mcNormals.mcNormals.Get(pOutput->mcNormals.mcFaces.Get(i)->aiCornerNormals[k]), 4);
		}
	}
	AssertInt(32 + 25, (int)pOutput->mcNormals.mcNormals.NumElements());
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A plane of one square follows a curve only where it's divided first.  The
// normals follow it too, though the plane's corners all shared one.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshDisplaceDivided(void)
{
	CMeshModifierStack			cStack;
	Ptr<CMesh>					pSource;
	Ptr<CMesh>					pOutput;
	Ptr<CTestDisplaceHeight>	pTexture;
	SFloat32Vec3*				psPosition;
	SFloat32Vec3*				psNormal;
	SFloat32Vec3				sNormal;
	int							i;
	int							k;
	int							iInside;

	pSource = TestMeshDisplaceMakePlane(1);
	pTexture = OPMalloc<CTestDisplaceHeight>(0.0f, 0.0f, 1.0f, 0.0f);
	cStack.Init(pSource);
	cStack.AddModifier<CMeshTessellate>((int32)4);
	cStack.AddModifier<CMeshDisplace>(pTexture, 1.0f);
	pOutput = cStack.GetOutput();
	AssertInt(2 * 256, pOutput->NumFaces());
	AssertInt(17 * 17, pOutput->NumCorners());
	for (i = 0; i < pOutput->NumCorners(); i++)
	{
		psPosition = pOutput->GetPosition(i);
		AssertFloat(psPosition->x * psPosition->x, psPosition->y, 5);
	}

	iInside = 0;
	for (i = 0; i < pOutput->NumFaces(); i++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psPosition = pOutput->GetPosition(pOutput->GetFaceCorners(i)[k]);
			if ((psPosition->x > 0.01f) && (psPosition->x < 0.99f) && (psPosition->z > 0.01f) && (psPosition->z < 0.99f))
			{
				psNormal = pOutput->mcNormals.mcNormals.Get(pOutput->mcNormals.mcFaces.Get(i)->aiCornerNormals[k]);
				sNormal.Init(-2.0f * psPosition->x, 1.0f, 0.0f);
				sNormal.Normalize();
				AssertTrue(Float32Vec3Dot(&sNormal, psNormal) > 0.999f);
				iInside++;
			}
		}
	}
	AssertInt(15 * 15 * 6, iInside);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A box's corners move out between its three faces, so it stays closed,
// and its faces stay flat.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshDisplaceSharpEdges(void)
{
	CMeshModifierStack			cStack;
	Ptr<CMeshEditor>			pEditor;
	Ptr<CMesh>					pSource;
	Ptr<CMesh>					pOutput;
	Ptr<CTestDisplaceHeight>	pTexture;
	SFloat32Vec3				sX;
	SFloat32Vec3				sY;
	SFloat32Vec3				sZ;
	SFloat32Vec3				sStart;
	SFloat32Vec3				sExpected;
	float32						fMoved;
	int							i;

	sX.Init(2, 0, 0);
	sY.Init(0, 2, 0);
	sZ.Init(0, 0, 2);
	sStart.Init(-1, -1, -1);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 1, 1, 1);
	pSource = pEditor->GetOutput();
	pTexture = OPMalloc<CTestDisplaceHeight>(0.3f, 0.0f, 0.0f, 0.0f);
	pOutput = TestMeshDisplaceOutput(&cStack, pSource, pTexture, 1.0f);
	AssertInt(8, pOutput->NumCorners());
	AssertInt(12, pOutput->NumFaces());
	fMoved = 1.0f + 0.3f / sqrtf(3.0f);
	for (i = 0; i < 8; i++)
	{
		sExpected = *pSource->GetPosition(i) * fMoved;
		AssertFloat3(sExpected, pOutput->GetPosition(i), 4);
	}
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The texture is sampled over the shortest edge at the corner: a plane's
// squares are cut across, so its sides rather than the diagonal.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshDisplaceWidth(void)
{
	CMeshModifierStack			cStack;
	Ptr<CMesh>					pSource;
	Ptr<CMesh>					pOutput;
	Ptr<CTestDisplaceHeight>	pTexture;
	int							i;

	pSource = TestMeshDisplaceMakePlane(3);
	pTexture = OPMalloc<CTestDisplaceHeight>(0.0f, 0.0f, 0.0f, 1.0f);
	pOutput = TestMeshDisplaceOutput(&cStack, pSource, pTexture, 1.0f);
	for (i = 0; i < pOutput->NumCorners(); i++)
	{
		AssertFloat(1.0f, pOutput->GetPosition(i)->y, 5);
	}
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// No texture, an amount of 0 or no faces change nothing.  A mesh without
// normals is moved by its faces' and still has none, and a corner no face
// uses stays where it is.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshDisplaceLeavesMesh(void)
{
	CMeshModifierStack			cStack;
	Ptr<CMesh>					pSource;
	Ptr<CMesh>					pOutput;
	Ptr<CTestDisplaceHeight>	pTexture;
	Ptr<CMeshDisplace>			pDisplace;

	pSource = TestMeshDisplaceMakePlane(2);
	pTexture = OPMalloc<CTestDisplaceHeight>(1.0f, 0.0f, 0.0f, 0.0f);
	AssertTrue(TestMeshDisplaceOutput(&cStack, pSource, NULL, 1.0f) == pSource);
	cStack.Kill();
	AssertTrue(TestMeshDisplaceOutput(&cStack, pSource, pTexture, 0.0f) == pSource);
	cStack.Kill();

	pSource = OPMalloc<CMesh>();
	pSource->AddCorner(5, 5, 5);
	AssertTrue(TestMeshDisplaceOutput(&cStack, pSource, pTexture, 1.0f) == pSource);
	cStack.Kill();

	pSource->AddCorner(0, 0, 0);
	pSource->AddCorner(0, 0, 1);
	pSource->AddCorner(1, 0, 0);
	pSource->AddFace(1, 2, 3);
	cStack.Init(pSource);
	pDisplace = cStack.AddModifier<CMeshDisplace>(Ptr<CSolidTexture>(NULL), 2.0f);
	AssertTrue(cStack.GetOutput() == pSource);
	pDisplace->SetTexture(pTexture);
	cStack.Touch();
	pOutput = cStack.GetOutput();
	AssertFalse(pOutput->mcNormals.InUse());
	AssertFloat3(SFloat32Vec3(5, 5, 5), pOutput->GetPosition(0), 6);
	AssertFloat3(SFloat32Vec3(0, 2, 0), pOutput->GetPosition(1), 6);
	AssertFloat3(SFloat32Vec3(1, 2, 0), pOutput->GetPosition(3), 6);
	pDisplace = NULL;
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each slot's faces are moved by its own texture, one with none not at
// all, and corners two slots share by the lower's.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshDisplaceSlots(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	Ptr<CMeshDisplace>	pDisplace;
	float32				fExpected;
	int					i;

	pSource = TestMeshDisplaceMakePlane(4);
	pSource->mcMaterials.mbInUse = true;
	while ((int)pSource->mcMaterials.mcFaces.NumElements() < pSource->NumFaces())
	{
		pSource->mcMaterials.AddFace();
	}
	for (i = 8; i < pSource->NumFaces(); i++)
	{
		pSource->mcMaterials.mcFaces.SetValue(i, (i < 16) ? 1 : 2);  //The first row's have none, so they're the first slot's.
	}
	cStack.Init(pSource);
	pDisplace = cStack.AddModifier<CMeshDisplace>(Ptr<CSolidTexture>(NULL), 2.0f);
	pDisplace->AddSlotTexture(OPMalloc<CTestDisplaceHeight>(1.0f, 0.0f, 0.0f, 0.0f));
	pDisplace->AddSlotTexture(OPMalloc<CTestDisplaceHeight>(-0.5f, 0.0f, 0.0f, 0.0f));
	pOutput = cStack.GetOutput();
	AssertInt(25, pOutput->NumCorners());
	for (i = 0; i < 25; i++)
	{
		fExpected = (i < 10) ? 2.0f : ((i < 15) ? -1.0f : 0.0f);  //Rows of five: two of the first slot's, one of the second's alone.
		AssertFloat(fExpected, pOutput->GetPosition(i)->y, 6);
	}
	AssertInt(1, pOutput->mcMaterials.mcFaces.GetValue(8));
	pDisplace = NULL;
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshDisplace(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshDisplaceSlope();
	TestMeshDisplaceDivided();
	TestMeshDisplaceSharpEdges();
	TestMeshDisplaceWidth();
	TestMeshDisplaceLeavesMesh();
	TestMeshDisplaceSlots();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}
