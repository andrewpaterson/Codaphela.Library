#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "StandardLib/Objects.h"
#include "StandardLib/Root.h"
#include "SupportLib/FontFamily.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshSmoothFaces.h"
#include "SupportLib/MeshModifierList.h"
#include "SupportLib/ImageReader.h"
#include "SupportLib/ImageColourConverter.h"
#include "SupportLib/ImageDivider.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"


#define TRANSIENT_CHILDREN_FONT			"Input" _FS_ "Fonts" _FS_ "LiberationSans-Regular.ttf"
#define TRANSIENT_CHILDREN_DIRECTORY	"Output" _FS_ "TransientChildren"


//////////////////////////////////////////////////////////////////////////
//
// A font family makes its colours, their fonts and the fonts' images as
// it is itself: transient when it was made with OTMalloc, persistent with
// OPMalloc.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientChildrenFontFamily(ELifetime eLifetime)
{
	ObjectsInit();
	{
		Ptr<CFontFamily>	pFamily;
		Ptr<CFontColours>	pColours;
		Ptr<CFont>			pRed;
		bool				bTransient;

		bTransient = eLifetime == LT_Transient;
		pFamily = OLMalloc<CFontFamily>(eLifetime, "Liberation Sans", "AB", 16.0f, CCO_Unknown);
		AssertTrue(pFamily->SetFace(FS_Regular, TRANSIENT_CHILDREN_FONT));
		AssertBool(bTransient, pFamily->IsTransient());

		pColours = pFamily->GetColours(FS_Regular, 0.0f);
		AssertBool(bTransient, pColours->IsTransient());
		AssertBool(bTransient, pColours->GetWhite()->IsTransient());
		AssertBool(bTransient, pColours->GetWhite()->GetImage()->IsTransient());

		pRed = pColours->GetFont(Set32BitColour((uint8)0xFF, (uint8)0x00, (uint8)0x00));
		AssertBool(bTransient, pRed->IsTransient());
		AssertBool(bTransient, pRed->GetImage()->IsTransient());
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh editor's stack makes its modifiers, and they make its output,
// as the editor is.  The mesh it edits keeps the lifetime it was made
// with.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientChildrenModifierStack(ELifetime eLifetime)
{
	ObjectsInit();
	{
		Ptr<CMeshEditor>		pEditor;
		Ptr<CMeshSmoothFaces>	pModifier;
		Ptr<CMesh>				pOutput;
		bool					bTransient;

		bTransient = eLifetime == LT_Transient;
		pEditor = OLMalloc<CMeshEditor>(eLifetime, OPMalloc<CMesh>());
		AssertFalse(pEditor->mpMesh->IsTransient());

		pModifier = pEditor->AddModifier<CMeshSmoothFaces>();
		AssertBool(bTransient, pModifier->IsTransient());
		pOutput = pEditor->GetOutput();
		AssertFalse(pOutput.Object() == pEditor->mpMesh.Object());
		AssertBool(bTransient, pOutput->IsTransient());
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// None of a transient object's children is written: a transient editor
// of a saved mesh, its modifier and its output, given to the root, leave
// the database as it is.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientChildrenNotWritten(void)
{
	CFileUtil			cFileUtil;
	CCodabase*			pcDatabase;
	CSequence*			pcSequence;
	int64				iSaved;

	cFileUtil.RemoveDir(TRANSIENT_CHILDREN_DIRECTORY);
	AssertTrue(cFileUtil.TouchDir(TRANSIENT_CHILDREN_DIRECTORY));
	pcSequence = CSequenceFactory::Create(TRANSIENT_CHILDREN_DIRECTORY, DS_No);
	pcDatabase = CCodabaseFactory::Create(TRANSIENT_CHILDREN_DIRECTORY, IWT_No, DS_No);
	AssertTrue(pcDatabase->Open());

	ObjectsInit(pcDatabase, pcSequence);
	{
		Ptr<CRoot>			pRoot;
		Ptr<CMesh>			pMesh;
		Ptr<CMeshEditor>	pEditor;

		pRoot = ORoot();
		pMesh = OPNMalloc<CMesh>("Mesh");
		pRoot->Add(pMesh);
		AssertTrue(ObjectsFlush());
		iSaved = pcDatabase->NumIndices();
		AssertTrue(pcDatabase->Contains("Mesh"));

		pEditor = OTMalloc<CMeshEditor>(pMesh);
		pEditor->AddModifier<CMeshSmoothFaces>();
		AssertTrue(pEditor->GetOutput()->IsTransient());
		pRoot->Add(pEditor);
		AssertTrue(ObjectsFlush());
		AssertLong(iSaved, pcDatabase->NumIndices());
		AssertFalse(pEditor->IsStored());
		AssertTrue(pMesh->IsStored());
	}
	ObjectsKill(false);

	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	cFileUtil.RemoveDir(TRANSIENT_CHILDREN_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A helper makes what its caller tells it, whatever its source is: a
// reader, a converter and a divider.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientChildrenHelpers(void)
{
	ObjectsInit();
	ImageChannelDescriptorInit();
	{
		Ptr<CImage>				pPersistent;
		Ptr<CImage>				pTransient;
		CImageDivider			cDivider;
		CArrayInt32Rect			acRectangles;
		Ptr<CArrayImageCel>		pCels;

		pPersistent = ReadImage(LT_Persistent, "Input" _FS_ "Tiny.png");
		AssertTrue(pPersistent.IsNotNull());
		AssertFalse(pPersistent->IsTransient());
		pTransient = ReadImage(LT_Transient, "Input" _FS_ "Tiny.png");
		AssertTrue(pTransient->IsTransient());

		AssertTrue(CImageColourConverter::ConvertColour(LT_Transient, pPersistent, CCO_BGR)->IsTransient());
		AssertFalse(CImageColourConverter::ConvertColour(LT_Persistent, pTransient, CCO_BGR)->IsTransient());

		acRectangles.Init();
		acRectangles.Add()->Init(0, 0, 1, 1);
		cDivider.Init(LT_Transient, pPersistent, NULL, false, false);
		cDivider.GenerateFromRectangles(&acRectangles);
		acRectangles.Kill();
		pCels = OTMalloc<CArrayImageCel>();
		cDivider.CopyCellsTo(pCels);
		cDivider.Kill();
		AssertTrue(pCels->NumElements() > 0);
		AssertTrue(pCels->Get(0)->IsTransient());
	}
	ImageChannelDescriptorKill();
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
// A copy function makes the copy its caller asks for, not as its source
// is: a database object's modifier copied for a preview is transient.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientChildrenCopy(void)
{
	ObjectsInit();
	{
		Ptr<CMeshModifier>	pSource;
		Ptr<CMeshModifier>	pCopy;

		pSource = MakeListedMeshModifier(LT_Persistent, 0, 1.0);
		AssertFalse(pSource->IsTransient());
		pCopy = CopyListedMeshModifier(LT_Transient, &pSource);
		AssertTrue(pCopy->IsTransient());
		AssertString(pSource->ClassName(), pCopy->ClassName());
		AssertFalse(CopyListedMeshModifier(LT_Persistent, &pCopy)->IsTransient());
	}
	ObjectsFlush();
	ObjectsKill(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTransientChildren(void)
{
	BeginTests();
	DataIOInit();

	TestTransientChildrenFontFamily(LT_Transient);
	TestTransientChildrenFontFamily(LT_Persistent);
	TestTransientChildrenModifierStack(LT_Transient);
	TestTransientChildrenModifierStack(LT_Persistent);
	TestTransientChildrenNotWritten();
	TestTransientChildrenHelpers();
	TestTransientChildrenCopy();

	DataIOKill();

	TestStatistics();
}

