#include "BaseLib/MemoryFile.h"
#include "BaseLib/TreeTemplate.h"
#include "BaseLib/TreeBlock.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "BaseLib/FileBasic.h"
#include "TestLib/Assert.h"


struct STestTreeTemplateItem
{
	int	mi1;
	int	mi2;

	void Init(int i1, int i2);
	bool IsOkay(int i1, int i2);
};


void STestTreeTemplateItem::Init(int i1, int i2)
{
	mi1 = i1;
	mi2 = i2;
}


bool STestTreeTemplateItem::IsOkay(int i1, int i2)
{
	return (mi1 == i1) && (mi2 == i2);
}



typedef CTreeTemplate<STestTreeTemplateItem> CTestTree;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTreeTemplateInsert(void)
{
	CTestTree				cTree;
	STestTreeTemplateItem*	pcNode0;
	STestTreeTemplateItem*	pcNode00;
	STestTreeTemplateItem*	pcNode01;
	STestTreeTemplateItem*	pcNode02;
	STestTreeTemplateItem*	pcNode000;
	STestTreeTemplateItem*	pcTest;

	cTree.Init();
	pcNode0 = cTree.InsertRoot();
	pcNode0->Init(672, 7645);

	pcNode00 = cTree.InsertOnRightOfChildren(pcNode0);
	pcNode00->Init(720, 6);

	pcNode000 = cTree.InsertOnRightOfChildren(pcNode00);
	pcNode000->Init(325, 28274);

	pcNode01 = cTree.InsertOnRightOfChildren(pcNode0);
	pcNode01->Init(8, 12);

	pcNode02 = cTree.InsertOnRightOfChildren(pcNode0);
	pcNode02->Init(99, 7);

	AssertSize(5, cTree.NumElements());
	pcTest = cTree.GetRoot();
	AssertPointer(pcNode0, pcTest);
	AssertTrue(pcTest->IsOkay(672, 7645));
	pcTest = cTree.GetUp(pcNode0);
	AssertPointer(pcNode00, pcTest);
	AssertTrue(pcTest->IsOkay(720, 6));
	pcTest = cTree.GetUp(pcNode00);
	AssertPointer(pcNode000, pcTest);
	pcTest = cTree.GetRight(pcNode00);
	AssertPointer(pcNode01, pcTest);
	pcTest = cTree.GetRight(pcNode01);
	AssertPointer(pcNode02, pcTest);
	pcTest = cTree.GetRight(pcNode02);
	AssertNull(pcTest);
	AssertNull(cTree.GetUp(pcNode01));
	AssertNull(cTree.GetUp(pcNode02));
	AssertPointer(pcNode0, cTree.GetDown(pcNode00));
	AssertPointer(pcNode0, cTree.GetDown(pcNode01));
	AssertPointer(pcNode0, cTree.GetDown(pcNode02));

	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ClearPath(size* paiPath, size uiSize)
{
	size	i;

	for (i = 0; i < uiSize; i++)
	{
		paiPath[i] = ARRAY_ELEMENT_NOT_FOUND;
	}
}
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTreeTemplateGetPathTo(void)
{
	CTestTree				cTree;
	STestTreeTemplateItem*	pcNode0;
	STestTreeTemplateItem*	pcNode00;
	STestTreeTemplateItem*	pcNode01;
	STestTreeTemplateItem*	pcNode02;
	STestTreeTemplateItem*	pcNode000;
	STestTreeTemplateItem*	pcNode010;
	size					uiNumElements;
	size					uiNumElementsByCount;
	size					aiPath[10];

	cTree.Init();
	pcNode0 = cTree.InsertRoot();
	pcNode0->Init(672, 7645);

	pcNode00 = cTree.InsertOnRightOfChildren(pcNode0);
	pcNode00->Init(720, 6);

	pcNode000 = cTree.InsertOnRightOfChildren(pcNode00);
	pcNode000->Init(325, 28274);

	pcNode01 = cTree.InsertOnRightOfChildren(pcNode0);
	pcNode01->Init(8, 12);

	pcNode010 = cTree.InsertOnRightOfChildren(pcNode01);
	pcNode010->Init(64, 12753);

	pcNode02 = cTree.InsertOnRightOfChildren(pcNode0);
	pcNode02->Init(99, 7);

	uiNumElements = cTree.NumElements();
	uiNumElementsByCount = cTree.CountElements();
	AssertSize(uiNumElements, uiNumElementsByCount);

	ClearPath(aiPath, 10);
	cTree.GetPathTo(aiPath, pcNode0);
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, aiPath[0]);

	ClearPath(aiPath, 10);
	cTree.GetPathTo(aiPath, pcNode01);
	AssertSize(1, aiPath[0]);
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, aiPath[1]);

	ClearPath(aiPath, 10);
	cTree.GetPathTo(aiPath, pcNode010);
	AssertSize(1, aiPath[0]);
	AssertSize(0, aiPath[1]);
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, aiPath[2]);

	ClearPath(aiPath, 10);
	cTree.GetPathTo(aiPath, pcNode00);
	AssertSize(0, aiPath[0]);
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, aiPath[1]);

	ClearPath(aiPath, 10);
	cTree.GetPathTo(aiPath, pcNode000);
	AssertSize(0, aiPath[0]);
	AssertSize(0, aiPath[1]);
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, aiPath[2]);

	ClearPath(aiPath, 10);
	cTree.GetPathTo(aiPath, pcNode02);
	AssertSize(2, aiPath[0]);
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, aiPath[1]);

	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTreeTemplateFileHelper(void)
{
	CTestTree				cTree;
	STestTreeTemplateItem*	psRoot;
	STestTreeTemplateItem*	psChild1;
	STestTreeTemplateItem*	psChild2;
	CMemoryFile*			pcMemoryFile;
	CFileBasic				cFileBasic;
	bool					bResult;

	cTree.Init();

	psRoot = cTree.InsertRoot();
	psRoot->mi1 = 5; psRoot->mi2 = 7;

	psChild1 = cTree.InsertOnRightOfChildren(psRoot);
	psChild1->mi1 = 1; psChild1->mi2 = 2;

	psChild2 = cTree.InsertOnRightOfChildren(psRoot);
	psChild2->mi1 = 3; psChild2->mi2 = 9;

	pcMemoryFile = MemoryFile();
	pcMemoryFile->mbBasicFileMustFree = false;

	cFileBasic.Init(pcMemoryFile);
	cFileBasic.Open(EFM_Write_Create);
	bResult = cTree.WriteTreeTemplate(&cFileBasic);
	AssertTrue(bResult);
	cFileBasic.Close();
	cFileBasic.Kill();

	cTree.Kill();

	cFileBasic.Init(pcMemoryFile);
	cFileBasic.Open(EFM_Read);
	bResult = cTree.ReadTreeTemplate(&cFileBasic);
	AssertTrue(bResult);
	cFileBasic.Close();
	cFileBasic.Kill();

	pcMemoryFile->Kill();
	free(pcMemoryFile);

	psRoot = cTree.GetRoot();
	AssertInt(5, psRoot->mi1);
	AssertInt(7, psRoot->mi2);

	psChild1 = cTree.GetUp(psRoot);
	AssertInt(1, psChild1->mi1);
	AssertInt(2, psChild1->mi2);

	psChild2 = cTree.GetRight(psChild1);
	AssertInt(3, psChild2->mi1);
	AssertInt(9, psChild2->mi2);

	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Taking the root out leaves the tree empty, or its only child as the root.
// A root with several children stays: a tree has one root.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeTemplateRemoveRoot(void)
{
	CTestTree				cTree;
	STestTreeTemplateItem*	psRoot;
	STestTreeTemplateItem*	psChild;

	cTree.Init();
	psRoot = cTree.InsertRoot();
	AssertTrue(cTree.RemoveLeaf(psRoot));
	AssertNull(cTree.GetRoot());
	AssertSize(0, cTree.NumElements());
	AssertFalse(cTree.RemoveLeaf(NULL));

	psRoot = cTree.InsertRoot();
	AssertTrue(cTree.Remove(psRoot));
	AssertNull(cTree.GetRoot());
	AssertSize(0, cTree.NumElements());

	psRoot = cTree.InsertRoot();
	psChild = cTree.InsertOnRightOfChildren(psRoot);
	psChild->Init(3, 4);
	cTree.InsertOnRightOfChildren(psChild)->Init(5, 6);
	AssertTrue(cTree.Remove(psRoot));
	AssertPointer(psChild, cTree.GetRoot());
	AssertNull(cTree.GetDown(psChild));
	AssertSize(2, cTree.NumElements());
	AssertSize(2, cTree.CountElements());

	cTree.InsertOnRightOfChildren(psChild)->Init(7, 8);
	AssertFalse(cTree.Remove(psChild));
	AssertPointer(psChild, cTree.GetRoot());
	AssertSize(3, cTree.NumElements());
	AssertFalse(cTree.Remove(NULL));

	AssertSize(3, cTree.RemoveBranch(psChild));
	AssertNull(cTree.GetRoot());
	AssertSize(0, cTree.NumElements());
	AssertSize(0, cTree.RemoveBranch(NULL));
	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// RemoveBranch frees a branch, and DetachTree moves one, the whole tree when
// it is given the root.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeTemplateRemoveBranch(void)
{
	CTestTree				cTree;
	CTestTree				cOther;
	STestTreeTemplateItem*	psRoot;
	STestTreeTemplateItem*	psLeft;
	STestTreeTemplateItem*	psRight;

	cTree.Init();
	psRoot = cTree.InsertRoot();
	psLeft = cTree.InsertOnRightOfChildren(psRoot);
	psRight = cTree.InsertOnRightOfChildren(psRoot);
	cTree.InsertOnRightOfChildren(psLeft)->Init(1, 2);
	cTree.InsertOnRightOfChildren(psLeft)->Init(3, 4);
	AssertSize(5, cTree.NumElements());

	AssertSize(3, cTree.RemoveBranch(psLeft));
	AssertSize(2, cTree.NumElements());
	AssertSize(2, cTree.CountElements());
	AssertPointer(psRight, cTree.GetUp(psRoot));

	cOther.Init();
	cTree.DetachTree(&cOther, psRoot);
	AssertNull(cTree.GetRoot());
	AssertSize(0, cTree.NumElements());
	AssertPointer(psRoot, cOther.GetRoot());
	AssertSize(2, cOther.NumElements());
	AssertSize(1, cOther.RemoveBranch(psRight));
	AssertSize(1, cOther.NumElements());
	cOther.Kill();
	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A walk of a branch visits only the branch, also when its root has no
// children.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeTemplateTraverseSubTree(void)
{
	CTestTree				cTree;
	STestTreeTemplateItem*	psRoot;
	STestTreeTemplateItem*	psLeft;
	STestTreeTemplateItem*	psRight;
	STestTreeTemplateItem*	psLeaf;
	STestTreeTemplateItem*	psNode;

	cTree.Init();
	psRoot = cTree.InsertRoot();
	psLeft = cTree.InsertOnRightOfChildren(psRoot);
	psRight = cTree.InsertOnRightOfChildren(psRoot);
	psLeaf = cTree.InsertOnRightOfChildren(psLeft);

	psNode = cTree.TraverseSubTreeFrom(psLeft, psLeft);
	AssertPointer(psLeaf, psNode);
	AssertNull(cTree.TraverseSubTreeFrom(psLeft, psLeaf));
	AssertNull(cTree.TraverseSubTreeFrom(psLeaf, psLeaf));
	AssertNull(cTree.TraverseSubTreeFrom(psRight, psRight));
	AssertPointer(psRight, cTree.TraverseFrom(psLeaf));
	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A block tree's removes free each node once, the root's too, by the tree's own
// mallocator.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeBlockRemove(void)
{
	CTreeBlock	cTree;
	void*		pvRoot;
	void*		pvLeft;
	void*		pvRight;

	cTree.Init(&gcMemoryAllocator);
	pvRoot = cTree.InsertRoot(4);
	AssertTrue(cTree.RemoveLeaf(pvRoot));
	AssertNull(cTree.GetRoot());
	AssertSize(0, cTree.NumElements());

	pvRoot = cTree.InsertRoot(4);
	pvLeft = cTree.InsertOnRightOfChildren(pvRoot, 5);
	pvRight = cTree.InsertOnRightOfChildren(pvRoot, 6);
	cTree.InsertOnRightOfChildren(pvLeft, 7);
	cTree.InsertOnRightOfChildren(pvLeft, 8);
	AssertFalse(cTree.RemoveLeaf(pvLeft));
	AssertSize(0, cTree.RemoveBranch(NULL));
	AssertSize(3, cTree.RemoveBranch(pvLeft));
	AssertSize(2, cTree.NumElements());
	AssertPointer(pvRight, cTree.GetUp(pvRoot));

	//The root's children can't all take its place, but an only child can.
	pvLeft = cTree.InsertOnLeftOfChildren(pvRoot, 9);
	AssertFalse(cTree.Remove(NULL));
	AssertFalse(cTree.Remove(pvRoot));
	AssertSize(3, cTree.NumElements());
	AssertTrue(cTree.Remove(pvLeft));
	AssertTrue(cTree.Remove(pvRoot));
	AssertPointer(pvRight, cTree.GetRoot());
	AssertNull(cTree.GetDown(pvRight));
	AssertSize(1, cTree.NumElements());

	cTree.InsertOnRightOfChildren(pvRight, 4);
	AssertSize(2, cTree.RemoveBranch(pvRight));
	AssertNull(cTree.GetRoot());
	AssertSize(0, cTree.NumElements());
	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTreeTemplate(void)
{
	BeginTests();

	MemoryInit();

	TestTreeTemplateInsert();
	TestTreeTemplateGetPathTo();
	TestTreeTemplateFileHelper();
	TestTreeTemplateRemoveRoot();
	TestTreeTemplateRemoveBranch();
	TestTreeTemplateTraverseSubTree();
	TestTreeBlockRemove();

	MemoryKill();

	TestStatistics();
}

