#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "StandardLib/Objects.h"
#include "StandardLib/Root.h"
#include "StandardLib/PointerContainer.h"
#include "StandardLib/String.h"
#include "TestLib/Assert.h"
#include "ObjectTestClasses.h"
#include "NamedObjectTestClasses.h"
#include "EmbeddedObjectTestClasses.h"


void AssertDistToRoot(void);  //TestDistToRootUpdate.cpp: every object's distance against a search from the root.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestClearDistToRootToValidDistComplex(void)
{
	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CPointerContainer>		p1;
		Ptr<CTestTriPointerObject>	pTri;
		Ptr<CPointerContainer>		p2a;
		Ptr<CPointerContainer>		p2b;
		Ptr<CPointerContainer>		p2c;
		Ptr<CTestObject>			pTest1a;
		Ptr<CTestObject>			pTest1b;
		Ptr<CTestObject>			pTest1c;
		Ptr<CTestObject>			pTest2d;
		Ptr<CTestObject>			pTest2e;
		Ptr<CPointerContainer>		p3a;
		Ptr<CPointerContainer>		p3b;
		Ptr<CPointerContainer>		p3c;

		Ptr<CPointerContainer>		p4a;
		Ptr<CPointerContainer>		p4c;
		Ptr<CPointerContainer>		p5a;
		Ptr<CPointerContainer>		p5c;
		Ptr<CPointerContainer>		p6a;
		Ptr<CPointerContainer>		p6c;
		Ptr<CPointerContainer>		p7c;
		Ptr<CPointerContainer>		p8c;
		Ptr<CPointerContainer>		p9c;

		CDistCalculator				cDistCalculator;

		pRoot = ORoot();
		p1 = OPNMalloc<CPointerContainer>("Fred's");
		pRoot->Add(p1);
		pTri = OPMalloc<CTestTriPointerObject>();
		p1->mp = pTri;
		p2a = OPMalloc<CPointerContainer>();
		p2b = OPMalloc<CPointerContainer>();
		p2c = OPMalloc<CPointerContainer>();
		pTri->mpObject1 = p2a;
		pTri->mpObject2 = p2b;
		pTri->mpObject3 = p2c;
		p3a = OPMalloc<CPointerContainer>();
		p3b = OPMalloc<CPointerContainer>();
		p3c = OPMalloc<CPointerContainer>();
		p2a->mp = p3a;
		p2b->mp = p3b;
		p2c->mp = p3c;

		pTest1b = OPMalloc<CTestObject>();
		p4a = OPMalloc<CPointerContainer>();
		p4c = OPMalloc<CPointerContainer>();
		p3a->mp = p4a;
		p3b->mp = pTest1b;
		p3c->mp = p4c;
		pTest2d = OPMalloc<CTestObject>();
		pTest2e = OPMalloc<CTestObject>();
		p5a = OPMalloc<CPointerContainer>();
		p5c = OPMalloc<CPointerContainer>();
		p4a->mp = p5a;
		pTest1b->mpObject = pTest2d;
		pTest1b->mpTest = pTest2e;
		p4c->mp = p5c;
		pTest2d->mpTest = pTest1b;
		pTest2e->mpTest = pTest1b;
		pTest1a = OPMalloc<CTestObject>();
		pTest1c = OPMalloc<CTestObject>();
		p6a = OPMalloc<CPointerContainer>();
		p6c = OPMalloc<CPointerContainer>();
		p5a->mp = p6a;
		pTest1a->mpTest = pTest2d;
		pTest1c->mpTest = pTest2e;
		pTest2d->mpObject = pTest1a;
		pTest2e->mpObject = pTest1c;
		p5c->mp = p6c;
		p6a->mp = pTest1a;
		p7c = OPMalloc<CPointerContainer>();
		p8c = OPMalloc<CPointerContainer>();
		p9c = OPMalloc<CPointerContainer>();
		p6c->mp = p7c;
		p7c->mp = p8c;
		p8c->mp = p9c;
		p9c->mp = pTest1c;

		//       pTest2d(7)  pTest2e(7)
		//       //   \\     //   \\
		//      //     \\   //     \\
		//     //       \\ //       \\
		// pTest1a(8)  pTest1b(6) pTest1c(8)
		//    |           |          |
		//    |           |         p9c(11)
		//    |           |          |
		//    |           |         p8c(10)
		//    |           |          |
		//    |           |         p7c(9)
		//    |           |          |
		//   p6a(8)       |         p6c(8)
		//    |           |          |
		//   p5a(7)       |         p5c(7)
		//    |           |          |
		//   p4a(6)       |         p4c(6)
		//     \          |          /
		//      \         |         /
		//      p3a(5)   p3b(5)   p3c(5)
		//        \       |       /
		//         \      |      /
		//         p2a   p2b   p2c
		//           \    |    /
		//            \   |   /
		//             \  |  /
		//              pTri(3)
		//               |
		//               p1(2)
		//               |
		//              ...
		//             Root(0)

		AssertInt(2, p1->GetDistToRoot());
		AssertInt(3, pTri->GetDistToRoot());
		AssertInt(4, p2a->GetDistToRoot());
		AssertInt(4, p2b->GetDistToRoot());
		AssertInt(4, p2c->GetDistToRoot());
		AssertInt(5, p3a->GetDistToRoot());
		AssertInt(5, p3b->GetDistToRoot());
		AssertInt(5, p3c->GetDistToRoot());
		AssertInt(6, p4a->GetDistToRoot());
		AssertInt(6, p4c->GetDistToRoot());
		AssertInt(6, pTest1b->GetDistToRoot());
		AssertInt(7, p5a->GetDistToRoot());
		AssertInt(7, p5c->GetDistToRoot());
		AssertInt(7, pTest2d->GetDistToRoot());
		AssertInt(7, pTest2e->GetDistToRoot());
		AssertInt(8, p6a->GetDistToRoot());
		AssertInt(8, p6c->GetDistToRoot());
		AssertInt(8, pTest1a->GetDistToRoot());
		AssertInt(8, pTest1c->GetDistToRoot());
		AssertInt(9, p7c->GetDistToRoot());
		AssertInt(10, p8c->GetDistToRoot());
		AssertInt(11, p9c->GetDistToRoot());

		AssertSize(3, pTest1b->NumHeapFroms());
		AssertInt(24, (int)gcObjects.NumMemoryIndexes());
		p3b->mp.UnsafeClearObject();
		pTest1b->TestRemoveHeapFrom(p3b.BaseObject());
		AssertInt(24, (int)gcObjects.NumMemoryIndexes());
		AssertSize(2, pTest1b->NumHeapFroms());

		//Recalculated as removing the from would, then every distance checked against a search from the root.
		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pTest1b.BaseObject());
		cDistCalculator.Kill();
		AssertDistToRoot();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestClearDistToRootToValidDistSimpleLeft(void)
{
	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CPointerContainer>		p1;
		Ptr<CTestObject>			pTest1;
		Ptr<CTestObject>			pTest2;
		Ptr<CTestObject>			pTest3;

		CDistCalculator				cDistCalculator;

		pRoot = ORoot();
		p1 = OPNMalloc<CPointerContainer>("Back");
		pRoot->Add(p1);
		pTest1 = OPMalloc<CTestObject>();
		p1->mp = pTest1;
		pTest2 = OPMalloc<CTestObject>();
		pTest3 = OPMalloc<CTestObject>();
		pTest1->mpTest = pTest2;
		pTest1->mpObject = pTest3;
		pTest2->mpTest = pTest3;

		//     pTest3(4)
		//       ^ ^
		//       |  \
		//       |   \
		//       |  pTest2(4)
		//       |   ^
		//       |  /
		//       | /
		//     pTest1(3)
		//        ^
		//        |
		//        |
		//       p1(2)
		//        |
		//       ...
		//      Root(0)

		AssertInt(2, p1->GetDistToRoot());
		AssertInt(3, pTest1->GetDistToRoot());
		AssertInt(4, pTest2->GetDistToRoot());
		AssertInt(4, pTest3->GetDistToRoot());

		AssertSize(1, pTest2->NumHeapFroms());
		pTest1->mpTest.UnsafeClearObject();
		pTest2->TestRemoveHeapFrom(pTest1.BaseObject());
		AssertSize(0, pTest2->NumHeapFroms());

		cDistCalculator.Init(&gcObjects);

		cDistCalculator.CalculateDistToRoot(&pTest2);

		AssertInt(UNATTACHED_DIST_TO_ROOT, pTest2->GetDistToRoot());
		AssertInt(4, pTest3->GetDistToRoot());

		cDistCalculator.Kill();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestClearDistToRootToValidDistSimpleRight(void)
{
	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CPointerContainer>		p1;
		Ptr<CTestObject>			pTest1;
		Ptr<CTestObject>			pTest2;
		Ptr<CTestObject>			pTest3;

		CDistCalculator				cDistCalculator;

		pRoot = ORoot();
		p1 = OPNMalloc<CPointerContainer>("III");
		pRoot->Add(p1);
		pTest1 = OPMalloc<CTestObject>();
		p1->mp = pTest1;
		pTest2 = OPMalloc<CTestObject>();
		pTest3 = OPMalloc<CTestObject>();
		pTest1->mpTest = pTest2;
		pTest1->mpObject = pTest3;
		pTest2->mpTest = pTest3;

		//     pTest3(4)
		//       | \
		//       |  \
		//       |   \
		//       |  pTest2(4)
		//       |   /
		//       |  /
		//       | /
		//     pTest1(3)
		//        |
		//        |
		//       p1(2)
		//        |
		//       ...
		//      Root(0)

		AssertInt(2, p1->GetDistToRoot());
		AssertInt(3, pTest1->GetDistToRoot());
		AssertInt(4, pTest2->GetDistToRoot());
		AssertInt(4, pTest3->GetDistToRoot());

		AssertSize(2, pTest3->NumHeapFroms());
		pTest1->mpObject.UnsafeClearObject();
		pTest3->TestRemoveHeapFrom(pTest1.BaseObject());
		AssertSize(1, pTest3->NumHeapFroms());

		//Recalculated as removing the from would, then every distance checked against a search from the root.
		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pTest3.BaseObject());
		cDistCalculator.Kill();
		AssertDistToRoot();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUpdateAttachedTosDistToRootComplex(void)
{
	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CPointerContainer>		p1;
		Ptr<CTestTriPointerObject>	pTri;
		Ptr<CPointerContainer>		p2a;
		Ptr<CPointerContainer>		p2b;
		Ptr<CPointerContainer>		p2c;
		Ptr<CTestObject>			pTest1a;
		Ptr<CTestObject>			pTest1b;
		Ptr<CTestObject>			pTest1c;
		Ptr<CTestObject>			pTest2d;
		Ptr<CTestObject>			pTest2e;
		Ptr<CPointerContainer>		p3a;
		Ptr<CPointerContainer>		p3b;
		Ptr<CPointerContainer>		p3c;

		Ptr<CPointerContainer>		p4a;
		Ptr<CPointerContainer>		p4c;
		Ptr<CPointerContainer>		p5a;
		Ptr<CPointerContainer>		p5c;
		Ptr<CPointerContainer>		p6a;
		Ptr<CPointerContainer>		p6c;
		Ptr<CPointerContainer>		p7c;
		Ptr<CPointerContainer>		p8c;
		Ptr<CPointerContainer>		p9c;

		CDistCalculator				cDistCalculator;

		pRoot = ORoot();
		p1 = OPNMalloc<CPointerContainer>("Fred's");
		pRoot->Add(p1);
		pTri = OPMalloc<CTestTriPointerObject>();
		p1->mp = pTri;
		p2a = OPMalloc<CPointerContainer>();
		p2b = OPMalloc<CPointerContainer>();
		p2c = OPMalloc<CPointerContainer>();
		pTri->mpObject1 = p2a;
		pTri->mpObject2 = p2b;
		pTri->mpObject3 = p2c;
		p3a = OPMalloc<CPointerContainer>();
		p3b = OPMalloc<CPointerContainer>();
		p3c = OPMalloc<CPointerContainer>();
		p2a->mp = p3a;
		p2b->mp = p3b;
		p2c->mp = p3c;

		pTest1b = OPMalloc<CTestObject>();
		p4a = OPMalloc<CPointerContainer>();
		p4c = OPMalloc<CPointerContainer>();
		p3a->mp = p4a;
		p3b->mp = pTest1b;
		p3c->mp = p4c;
		pTest2d = OPMalloc<CTestObject>();
		pTest2e = OPMalloc<CTestObject>();
		p5a = OPMalloc<CPointerContainer>();
		p5c = OPMalloc<CPointerContainer>();
		p4a->mp = p5a;
		pTest1b->mpObject = pTest2d;
		pTest1b->mpTest = pTest2e;
		p4c->mp = p5c;
		pTest2d->mpTest = pTest1b;
		pTest2e->mpTest = pTest1b;
		pTest1a = OPMalloc<CTestObject>();
		pTest1c = OPMalloc<CTestObject>();
		p6a = OPMalloc<CPointerContainer>();
		p6c = OPMalloc<CPointerContainer>();
		p5a->mp = p6a;
		pTest1a->mpTest = pTest2d;
		pTest1c->mpTest = pTest2e;
		pTest2d->mpObject = pTest1a;
		pTest2e->mpObject = pTest1c;
		p5c->mp = p6c;
		p6a->mp = pTest1a;
		p7c = OPMalloc<CPointerContainer>();
		p8c = OPMalloc<CPointerContainer>();
		p9c = OPMalloc<CPointerContainer>();
		p6c->mp = p7c;
		p7c->mp = p8c;
		p8c->mp = p9c;
		p9c->mp = pTest1c;

		p3b->mp.UnsafeClearObject();
		pTest1b->TestRemoveHeapFrom(p3b.BaseObject());

		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pTest1b.BaseObject());
		cDistCalculator.Kill();


		//
		//       pTest2d(10)  pTest2e(12)
		//       //   \\     //   \\
		//      //     \\   //     \\
		//     //       \\ //       \\
		// pTest1a(9)  pTest1b(11) pTest1c(12)
		//     |                      |
		//     |                      |
		//   p6a(8)                  p9c(11)
		//     |                      |
		//     .                      .
		//     .                      .
		//

		AssertInt(8, p6a->GetDistToRoot());
		AssertInt(11, p9c->GetDistToRoot());
		AssertInt(9, pTest1a->GetDistToRoot());
		AssertInt(11, pTest1b->GetDistToRoot());
		AssertInt(12, pTest1c->GetDistToRoot());
		AssertInt(10, pTest2d->GetDistToRoot());
		AssertInt(12, pTest2e->GetDistToRoot());

		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUpdateAttachedTosDistToRootSimpleLeft(void)
{
	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CPointerContainer>		p1;
		Ptr<CTestObject>			pTest1;
		Ptr<CTestObject>			pTest2;
		Ptr<CTestObject>			pTest3;

		CDistCalculator				cDistCalculator;

		pRoot = ORoot();
		p1 = OPNMalloc<CPointerContainer>("Back");
		pRoot->Add(p1);
		pTest1 = OPMalloc<CTestObject>();
		p1->mp = pTest1;
		pTest2 = OPMalloc<CTestObject>();
		pTest3 = OPMalloc<CTestObject>();
		pTest1->mpTest = pTest2;
		pTest1->mpObject = pTest3;
		pTest2->mpTest = pTest3;

		//
		// pTest3(4)<--pTest2(4)
		//      ^       ^
		//       \     /
		//        \   /
		//         \ /
		//       pTest1(3)
		//          ^
		//          |
		//         p1(2)
		//          ^
		//          |
		//         ...
		//        Root(0)
		//

		pTest1->mpTest.UnsafeClearObject();
		pTest2->TestRemoveHeapFrom(pTest1.BaseObject());

		//
		//   pTest3(4)
		//      | 
		//      |
		//      |
		//   pTest1(3)
		//      |
		//      |
		//     p1(2)
		//      |
		//      |
		//     ...
		//    Root(0)
		//

		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pTest2.BaseObject());
		cDistCalculator.Kill();

		AssertInt(3, pTest1->GetDistToRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pTest2->GetDistToRoot());
		AssertInt(4, pTest3->GetDistToRoot());


		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUpdateAttachedTosDistToRootSimpleRight(void)
{
	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CPointerContainer>		p1;
		Ptr<CTestObject>			pTest1;
		Ptr<CTestObject>			pTest2;
		Ptr<CTestObject>			pTest3;

		CDistCalculator				cDistCalculator;

		pRoot = ORoot();
		p1 = OPNMalloc<CPointerContainer>("III");
		pRoot->Add(p1);
		pTest1 = OPMalloc<CTestObject>();
		p1->mp = pTest1;
		pTest2 = OPMalloc<CTestObject>();
		pTest3 = OPMalloc<CTestObject>();
		pTest1->mpTest = pTest2;
		pTest1->mpObject = pTest3;
		pTest2->mpTest = pTest3;

		//
		// pTest3(4)<--pTest2(4)
		//      ^       ^
		//       \     /
		//        \   /
		//         \ /
		//       pTest1(3)
		//          ^
		//          |
		//         p1(2)
		//          ^
		//          |
		//          |
		//         ...
		//        Root(0)
		//

		AssertLong(4, pTest1->GetIndex());
		AssertLong(5, pTest2->GetIndex());
		AssertLong(6, pTest3->GetIndex());

		pTest2->mpTest.UnsafeClearObject();
		pTest3->TestRemoveHeapFrom(pTest2.BaseObject());

		//
		// pTest3(4)    pTest2(4)
		//      ^       ^
		//       \     /
		//        \   /
		//         \ /
		//       pTest1(3)
		//          ^
		//          |
		//          |
		//         p1(2)
		//          ^
		//          |
		//          |
		//         ...
		//        Root(0)
		//

		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pTest3.BaseObject());
		cDistCalculator.Kill();

		AssertInt(3, pTest1->GetDistToRoot());
		AssertInt(4, pTest2->GetDistToRoot());
		AssertInt(4, pTest3->GetDistToRoot());

		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUpdateAttachedTosDistToRootSimpleRightBroken(void)
{
	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CPointerContainer>		p1;
		Ptr<CTestObject>			pTest1;
		Ptr<CTestObject>			pTest2;
		Ptr<CTestObject>			pTest3;

		CDistCalculator				cDistCalculator;

		pRoot = ORoot();
		p1 = OPNMalloc<CPointerContainer>("III");
		pRoot->Add(p1);
		pTest1 = OPMalloc<CTestObject>();
		p1->mp = pTest1;
		pTest2 = OPMalloc<CTestObject>();
		pTest3 = OPMalloc<CTestObject>();
		pTest1->mpTest = pTest2;
		pTest1->mpObject = pTest3;
		pTest2->mpTest = pTest3;

		//
		// pTest3(4)<--pTest2(4)
		//      ^       ^
		//       \     /
		//        \   /
		//         \ /
		//       pTest1(3)
		//          ^
		//          |
		//         p1(2)
		//          ^
		//          |
		//         ...
		//        Root(0)
		//

		AssertLong(4, pTest1->GetIndex());
		AssertLong(5, pTest2->GetIndex());
		AssertLong(6, pTest3->GetIndex());

		pTest1->mpObject.UnsafeClearObject();
		pTest3->TestRemoveHeapFrom(pTest1.BaseObject());

		//
		// pTest3(5)<--pTest2(4)
		//              ^
		//             /
		//            /
		//           /
		//       pTest1(3)
		//          ^
		//          |
		//         p1(2)
		//          ^
		//          |
		//         ...
		//        Root(0)
		//


		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pTest3.BaseObject());

		AssertInt(3, pTest1->GetDistToRoot());
		AssertInt(4, pTest2->GetDistToRoot());
		AssertInt(5, pTest3->GetDistToRoot());

		cDistCalculator.Kill();

		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUpdateAttachedTosDistToRootChildTriangleKindaBalanced(void)
{
	ObjectsInit();
	{
		Ptr<CPointerContainer>		p1a;
		Ptr<CPointerContainer>		p1b;
		Ptr<CPointerContainer>		p2a;
		Ptr<CPointerContainer>		p2b;
		Ptr<CPointerContainer>		p3a;
		Ptr<CPointerContainer>		p3b;
		Ptr<CPointerContainer>		p4a;
		Ptr<CPointerContainer>		p4b;
		Ptr<CPointerContainer>		p5a;
		Ptr<CPointerContainer>		p5b;
		Ptr<CPointerContainer>		p6b;
		Ptr<CPointerContainer>		p1c;
		Ptr<CPointerContainer>		p6c;
		Ptr<CRoot>					pRoot;
		Ptr<CTestObject>			pTest1a;
		Ptr<CTestObject>			pTest1b;
		Ptr<CTestObject>			pTest1c;
		Ptr<CTestObject>			pTest2a;
		Ptr<CTestObject>			pTest2b;
		Ptr<CTestObject>			pTest3a;

		CDistCalculator				cDistCalculator;

		pRoot = ORoot();

		p6b = OPMalloc<CPointerContainer>();
		p6c = OPMalloc<CPointerContainer>();
		p5a = OPMalloc<CPointerContainer>();
		p5b = OPMalloc<CPointerContainer>(p6b);
		p4a = OPMalloc<CPointerContainer>(p5a);
		p4b = OPMalloc<CPointerContainer>(p5b);
		p3a = OPMalloc<CPointerContainer>(p4a);
		p3b = OPMalloc<CPointerContainer>(p4b);
		p2a = OPMalloc<CPointerContainer>(p3a);
		p2b = OPMalloc<CPointerContainer>(p3b);
		p1a = OPNMalloc<CPointerContainer>("R.", p2a);
		p1b = OPNMalloc<CPointerContainer>("E.", p2b);
		p1c = OPNMalloc<CPointerContainer>("B.", p6c);
		pRoot->Add(p1a);
		pRoot->Add(p1b);
		pRoot->Add(p1c);

		pTest1a = OPMalloc<CTestObject>();
		pTest1b = OPMalloc<CTestObject>();
		pTest1c = OPMalloc<CTestObject>();
		pTest2a = OPMalloc<CTestObject>();
		pTest2b = OPMalloc<CTestObject>();
		pTest3a = OPMalloc<CTestObject>();
		p5a->mp = pTest1a;
		p6b->mp = pTest1c;
		p6c->mp = pTest1b;
		pTest1a->mpTest = pTest1b;
		pTest1c->mpTest = pTest1b;
		pTest1a->mpObject = pTest2a;
		pTest1c->mpObject = pTest2b;
		pTest1b->mpObject = pTest2a;
		pTest1b->mpTest = pTest2b;
		pTest2a->mpTest = pTest3a;
		pTest2b->mpTest = pTest3a;
		pTest2a->mpObject = pTest2b;

		//                            
		//                 pTest3a(6)
		//                  /   \
		//                 /     \
		//                /       \
		//               /         \
		//              /           \
		//         pTest2a(5)-->pTest2b(5)
		//            |  \         /  |
		//            |   \       /   |
		//            |    \     /    |
		//            |     \   /     |
		//            |  pTest1b(4)   |
		//            |   /   |   \   |
		//            |  /    |    \  |
		//            | /     |     \ |
		//         pTest1a(7) |     pTest1c(8)
		//            |       |       |
		//            |       |       |
		//            |      p6c(3)  p6b(7)
		//            |       |       |
		//            |       |       |
		//           p5a(6)   |      p5b(6)
		//            |       |       |
		//            |       |       |
		//           p4a(5)   |      p4b(5)
		//            |       |       |
		//            |       |       |
		//           p3a(4)   |      p3b(4)
		//            |       |       |
		//            |       |       |
		//           p2a(3)   |      p2b(3)
		//            |       |       |
		//            |       |       |
		//           p1a(2)  p1c(2)  p1b(2)
		//             \      |      /           
		//              \     |     /           
		//               \    |    /           
		//                \   |   /             
		//                 \  |  /            
		//                  \ | /            
		//                   ...
		//                  Root(0)
		//                         

		AssertInt(2, p1a->GetDistToRoot());
		AssertInt(2, p1c->GetDistToRoot());
		AssertInt(2, p1b->GetDistToRoot());
		AssertInt(3, p2a->GetDistToRoot());
		AssertInt(3, p2b->GetDistToRoot());
		AssertInt(4, p3a->GetDistToRoot());
		AssertInt(4, p3b->GetDistToRoot());
		AssertInt(5, p4a->GetDistToRoot());
		AssertInt(5, p4b->GetDistToRoot());
		AssertInt(6, p5a->GetDistToRoot());
		AssertInt(6, p5b->GetDistToRoot());
		AssertInt(7, p6b->GetDistToRoot());
		AssertInt(3, p6c->GetDistToRoot());
		AssertInt(7, pTest1a->GetDistToRoot());
		AssertInt(4, pTest1b->GetDistToRoot());
		AssertInt(8, pTest1c->GetDistToRoot());
		AssertInt(5, pTest2a->GetDistToRoot());
		AssertInt(5, pTest2b->GetDistToRoot());
		AssertInt(6, pTest3a->GetDistToRoot());

		p6c->mp.UnsafeClearObject();
		pTest1b->TestRemoveHeapFrom(p6c.BaseObject());

		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pTest1b.BaseObject());
		cDistCalculator.Kill();

		//                            
		//                 pTest3a(9)
		//                  /   \
		//                 /     \
		//                /       \
		//               /         \
		//              /           \
		//         pTest2a(8)-->pTest2b(9)
		//            |  \         /  |
		//            |   \       /   |
		//            |    \     /    |
		//            |     \   /     |
		//            |  pTest1b(8)   |
		//            |   /       \   |
		//            |  /         \  |
		//            | /           \ |
		//         pTest1a(7)       pTest1c(8)
		//            |               |
		//            .               .
		//            .               .

		AssertInt(7, pTest1a->GetDistToRoot());
		AssertInt(8, pTest1b->GetDistToRoot());
		AssertInt(8, pTest1c->GetDistToRoot());
		AssertInt(8, pTest2a->GetDistToRoot());
		AssertInt(9, pTest2b->GetDistToRoot());
		AssertInt(9, pTest3a->GetDistToRoot());

		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUpdateAttachedTosDistToRootChildTriangleShortLeft(void)
{
	ObjectsInit();
	{
		Ptr<CPointerContainer>		p1a;
		Ptr<CPointerContainer>		p1b;
		Ptr<CPointerContainer>		p2a;
		Ptr<CPointerContainer>		p2b;
		Ptr<CPointerContainer>		p3a;
		Ptr<CPointerContainer>		p3b;
		Ptr<CPointerContainer>		p4b;
		Ptr<CPointerContainer>		p5b;
		Ptr<CPointerContainer>		p6b;
		Ptr<CPointerContainer>		p1c;
		Ptr<CPointerContainer>		p6c;
		Ptr<CRoot>					pRoot;
		Ptr<CTestObject>			pTest1a;
		Ptr<CTestObject>			pTest1b;
		Ptr<CTestObject>			pTest1c;
		Ptr<CTestObject>			pTest2a;
		Ptr<CTestObject>			pTest2b;
		Ptr<CTestObject>			pTest3a;

		CDistCalculator				cDistCalculator;

		pRoot = ORoot();

		p6b = OPMalloc<CPointerContainer>();
		p6c = OPMalloc<CPointerContainer>();
		p5b = OPMalloc<CPointerContainer>(p6b);
		p4b = OPMalloc<CPointerContainer>(p5b);
		p3a = OPMalloc<CPointerContainer>();
		p3b = OPMalloc<CPointerContainer>(p4b);
		p2a = OPMalloc<CPointerContainer>(p3a);
		p2b = OPMalloc<CPointerContainer>(p3b);
		p1a = OPNMalloc<CPointerContainer>("E.", p2a);
		p1b = OPNMalloc<CPointerContainer>("L.", p2b);
		p1c = OPNMalloc<CPointerContainer>("!!", p6c);
		pRoot->Add(p1a);
		pRoot->Add(p1b);
		pRoot->Add(p1c);

		pTest1a = OPMalloc<CTestObject>();
		pTest1b = OPMalloc<CTestObject>();
		pTest1c = OPMalloc<CTestObject>();
		pTest2a = OPMalloc<CTestObject>();
		pTest2b = OPMalloc<CTestObject>();
		pTest3a = OPMalloc<CTestObject>();
		p3a->mp = pTest1a;
		p6b->mp = pTest1c;
		p6c->mp = pTest1b;
		pTest1a->mpTest = pTest1b;
		pTest1c->mpTest = pTest1b;
		pTest1a->mpObject = pTest2a;
		pTest1c->mpObject = pTest2b;
		pTest1b->mpObject = pTest2a;
		pTest1b->mpTest = pTest2b;
		pTest2a->mpTest = pTest3a;
		pTest2b->mpTest = pTest3a;
		pTest2a->mpObject = pTest2b;

		AssertInt(2, p1a->GetDistToRoot());
		AssertInt(2, p1c->GetDistToRoot());
		AssertInt(2, p1b->GetDistToRoot());
		AssertInt(3, p2a->GetDistToRoot());
		AssertInt(3, p2b->GetDistToRoot());
		AssertInt(4, p3a->GetDistToRoot());
		AssertInt(4, p3b->GetDistToRoot());
		AssertInt(5, p4b->GetDistToRoot());
		AssertInt(6, p5b->GetDistToRoot());
		AssertInt(7, p6b->GetDistToRoot());
		AssertInt(3, p6c->GetDistToRoot());
		AssertInt(5, pTest1a->GetDistToRoot());
		AssertInt(4, pTest1b->GetDistToRoot());
		AssertInt(8, pTest1c->GetDistToRoot());
		AssertInt(5, pTest2a->GetDistToRoot());
		AssertInt(5, pTest2b->GetDistToRoot());
		AssertInt(6, pTest3a->GetDistToRoot());

		p6c->mp.UnsafeClearObject();
		pTest1b->TestRemoveHeapFrom(p6c.BaseObject());

		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pTest1b.BaseObject());
		cDistCalculator.Kill();

		//                            
		//                 pTest3a(7)
		//                  /   \
		//                 /     \
		//                /       \
		//               /         \
		//              /           \
		//         pTest2a(6)-->pTest2b(7)
		//            |  \         /  |
		//            |   \       /   |
		//            |    \     /    |
		//            |     \   /     |
		//            |  pTest1b(6)   |
		//            |   /       \   |
		//            |  /         \  |
		//            | /           \ |
		//         pTest1a(5)       pTest1c(8)
		//            |               |
		//            .               .
		//            .               .

		AssertInt(5, pTest1a->GetDistToRoot());
		AssertInt(6, pTest1b->GetDistToRoot());
		AssertInt(8, pTest1c->GetDistToRoot());
		AssertInt(6, pTest2a->GetDistToRoot());
		AssertInt(7, pTest2b->GetDistToRoot());
		AssertInt(7, pTest3a->GetDistToRoot());

		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUpdateEmbeddedObjectTosDetachedSetupDistance(void)
{
	ObjectsInit();
	{
		Ptr<CTestObject>	pTest1;
		Ptr<CTestObject>	pLTest2;
		Ptr<CTestObject>	pRTest2;
		Ptr<CTestObject>	pLTest3;
		Ptr<CTestObject>	pRTest3l;
		Ptr<CTestObject>	pRTest3r;
		Ptr<CTestObject>	pRTest4l;
		Ptr<CTestObject>	pRTest4r;
		Ptr<CTestObject>	pRTest5l;
		Ptr<CTestObject>	pRTest5r;
		Ptr<CTestObject>	pRTest6l;
		Ptr<CTestObject>	pRTest6r;
		Ptr<CTestObject>	pRTest7l;
		Ptr<CTestObject>	pRTest8;
		Ptr<CRoot>			pRoot;

		pRoot = ORoot();
		pTest1 = OPMalloc<CTestObject>();
		pLTest2 = OPMalloc<CTestObject>();
		pRTest2 = OPMalloc<CTestObject>();
		pLTest3 = OPMalloc<CTestObject>();
		pRTest3l = OPMalloc<CTestObject>();
		pRTest3r = OPMalloc<CTestObject>();
		pRTest4l = OPMalloc<CTestObject>();
		pRTest4r = OPMalloc<CTestObject>();
		pRTest5l = OPMalloc<CTestObject>();
		pRTest5r = OPMalloc<CTestObject>();
		pRTest6l = OPMalloc<CTestObject>();
		pRTest6r = OPMalloc<CTestObject>();
		pRTest7l = OPMalloc<CTestObject>();
		pRTest8 = OPMalloc<CTestObject>();

		pRoot->Add(pTest1);

		pTest1->mpObject = pLTest2;
		pLTest2->mpObject = pLTest3;

		pTest1->mpTest = pRTest2;
		pRTest2->mpObject = pRTest3l;
		pRTest3l->mpObject = pRTest4l;
		pRTest4l->mpObject = pRTest5l;
		pRTest5l->mpObject = pRTest6l;
		pRTest6l->mpObject = pRTest7l;

		pLTest3->mpObject = pRTest6l;

		pRTest2->mpTest = pRTest3r;
		pRTest3r->mpTest = pRTest4r;
		pRTest4r->mpTest = pRTest5r;
		pRTest5r->mpTest = pRTest6r;

		pRTest7l->mpObject = pRTest8;
		pRTest6r->mpTest = pRTest8;

		//                             
		//                          pRTest8(7)
		//                           /   \
		//                          /     \
		//                         /       \
		//                        /         \
		//                       /           \
		//                 pRTest7l(6)     pRTest6r(7)
		//                      |             |
		//                      |             |
		//                 pRTest6l(5)        |
		//                   /   |            |
		//                  /    |            |
		//                 /  pRTest5l(6)  pRTest5r(6)
		//                /      |            |
		//               /       |            |
		//              /     pRTest4l(5)  pRTest4r(5)
		//             /         |            |
		//            /          |            |
		//        pLTest3(4)  pRTest3l(4)  pRTest3r(4)
		//           |            \          /
		//           |             \        /
		//           |              \      /
		//           |               \    /
		//           |                \  /
		//        pLTest2(3)       pRTest2(3)
		//             \             /
		//              \           /
		//               \         /
		//                \       /
		//                 \     /
		//                  \   /
		//                 pTest1(2)
		//                   |
		//                  ...
		//                 Root(0)
		//                       

		AssertInt(2, pTest1->GetDistToRoot());
		AssertInt(3, pLTest2->GetDistToRoot());
		AssertInt(3, pRTest2->GetDistToRoot());
		AssertInt(4, pLTest3->GetDistToRoot());
		AssertInt(4, pRTest3l->GetDistToRoot());
		AssertInt(4, pRTest3r->GetDistToRoot());
		AssertInt(5, pRTest4l->GetDistToRoot());
		AssertInt(5, pRTest4r->GetDistToRoot());
		AssertInt(6, pRTest5l->GetDistToRoot());
		AssertInt(6, pRTest5r->GetDistToRoot());
		AssertInt(5, pRTest6l->GetDistToRoot());
		AssertInt(7, pRTest6r->GetDistToRoot());
		AssertInt(6, pRTest7l->GetDistToRoot());
		AssertInt(7, pRTest8->GetDistToRoot());
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUpdateEmbeddedObjectTosDetachedScenarioA(void)
{
	ObjectsInit();
	{
		Ptr<CTestObject>			pTest1;
		Ptr<CTestObject>			pLTest2;
		Ptr<CTestObject>			pRTest2;
		Ptr<CTestObject>			pLTest3;
		Ptr<CTestObject>			pRTest3l;
		Ptr<CTestObject>			pRTest3r;
		Ptr<CTestObject>			pRTest4l;
		Ptr<CTestObject>			pRTest4r;
		Ptr<CTestObject>			pRTest5l;
		Ptr<CTestObject>			pRTest5r;
		Ptr<CTestObject>			pRTest6l;
		Ptr<CTestObject>			pRTest6r;
		Ptr<CTestObject>			pRTest7l;
		Ptr<CTestObject>			pRTest8;
		Ptr<CRoot>					pRoot;

		CDistCalculator				cDistCalculator;

		pRoot = ORoot();
		pTest1 = OPMalloc<CTestObject>();
		pLTest2 = OPMalloc<CTestObject>();
		pRTest2 = OPMalloc<CTestObject>();
		pLTest3 = OPMalloc<CTestObject>();
		pRTest3l = OPMalloc<CTestObject>();
		pRTest3r = OPMalloc<CTestObject>();
		pRTest4l = OPMalloc<CTestObject>();
		pRTest4r = OPMalloc<CTestObject>();
		pRTest5l = OPMalloc<CTestObject>();
		pRTest5r = OPMalloc<CTestObject>();
		pRTest6l = OPMalloc<CTestObject>();
		pRTest6r = OPMalloc<CTestObject>();
		pRTest7l = OPMalloc<CTestObject>();
		pRTest8 = OPMalloc<CTestObject>();

		pRoot->Add(pTest1);

		pTest1->mpObject = pLTest2;
		pLTest2->mpObject = pLTest3;

		pTest1->mpTest = pRTest2;
		pRTest2->mpObject = pRTest3l;
		pRTest3l->mpObject = pRTest4l;
		pRTest4l->mpObject = pRTest5l;
		pRTest5l->mpObject = pRTest6l;
		pRTest6l->mpObject = pRTest7l;

		pLTest3->mpObject = pRTest6l;

		pRTest2->mpTest = pRTest3r;
		pRTest3r->mpTest = pRTest4r;
		pRTest4r->mpTest = pRTest5r;
		pRTest5r->mpTest = pRTest6r;

		pRTest7l->mpObject = pRTest8;
		pRTest6r->mpTest = pRTest8;

		pTest1->mpObject.UnsafeClearObject();
		pLTest2->TestRemoveHeapFrom(pTest1.BaseObject());


		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pLTest2.BaseObject());

		//                             
		//                          pRTest8(8)
		//                           /   \
		//                          /     \
		//                         /       \
		//                        /         \
		//                       /           \
		//                 pRTest7l(8)     pRTest6r(7)
		//                      |             |
		//                      |             |
		//                 pRTest6l(7)        |
		//                   .   |            |
		//                  .    |            |
		//                 .  pRTest5l(6)  pRTest5r(6)
		//                .      |            |
		//               .       |            |
		//              .     pRTest4l(5)  pRTest4r(5)
		//             .         |            |
		//            .          |            |
		//        pLTest3(X)  pRTest3l(4)  pRTest3r(4)
		//           .            \          /
		//           .             \        /
		//           .              \      /
		//           .               \    /
		//           .                \  /
		//        pLTest2(X)       pRTest2(3)
		//             .             /
		//              .           /
		//               .         /
		//                .       /
		//                 .     /
		//                  .   /
		//                 pTest1(2)
		//                    |
		//                   ...
		//                  Root(0)
		//                       

		AssertInt(UNATTACHED_DIST_TO_ROOT, pLTest2->GetDistToRoot());
		AssertFalse(pLTest2->CanFindRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pLTest3->GetDistToRoot());
		AssertFalse(pLTest3->CanFindRoot());
		AssertInt(7, pRTest6l->GetDistToRoot());
		AssertInt(8, pRTest7l->GetDistToRoot());
		AssertInt(8, pRTest8->GetDistToRoot());

		AssertSize(8, cDistCalculator.NumTouched());

		cDistCalculator.Kill();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUpdateEmbeddedObjectTosDetachedScenarioB(void)
{
	ObjectsInit();
	{
		Ptr<CTestObject>			pTest1;
		Ptr<CTestObject>			pLTest2;
		Ptr<CTestObject>			pRTest2;
		Ptr<CTestObject>			pLTest3;
		Ptr<CTestObject>			pRTest3l;
		Ptr<CTestObject>			pRTest3r;
		Ptr<CTestObject>			pRTest4l;
		Ptr<CTestObject>			pRTest4r;
		Ptr<CTestObject>			pRTest5l;
		Ptr<CTestObject>			pRTest5r;
		Ptr<CTestObject>			pRTest6l;
		Ptr<CTestObject>			pRTest6r;
		Ptr<CTestObject>			pRTest7l;
		Ptr<CTestObject>			pRTest8;
		Ptr<CRoot>					pRoot;

		CDistCalculator				cDistCalculator;

		pRoot = ORoot();
		pTest1 = OPMalloc<CTestObject>();
		pLTest2 = OPMalloc<CTestObject>();
		pRTest2 = OPMalloc<CTestObject>();
		pLTest3 = OPMalloc<CTestObject>();
		pRTest3l = OPMalloc<CTestObject>();
		pRTest3r = OPMalloc<CTestObject>();
		pRTest4l = OPMalloc<CTestObject>();
		pRTest4r = OPMalloc<CTestObject>();
		pRTest5l = OPMalloc<CTestObject>();
		pRTest5r = OPMalloc<CTestObject>();
		pRTest6l = OPMalloc<CTestObject>();
		pRTest6r = OPMalloc<CTestObject>();
		pRTest7l = OPMalloc<CTestObject>();
		pRTest8 = OPMalloc<CTestObject>();

		pRoot->Add(pTest1);

		pTest1->mpObject = pLTest2;
		pLTest2->mpObject = pLTest3;

		pTest1->mpTest = pRTest2;
		pRTest2->mpObject = pRTest3l;
		pRTest3l->mpObject = pRTest4l;
		pRTest4l->mpObject = pRTest5l;
		pRTest5l->mpObject = pRTest6l;
		pRTest6l->mpObject = pRTest7l;

		pLTest3->mpObject = pRTest6l;

		pRTest2->mpTest = pRTest3r;
		pRTest3r->mpTest = pRTest4r;
		pRTest4r->mpTest = pRTest5r;
		pRTest5r->mpTest = pRTest6r;

		pRTest7l->mpObject = pRTest8;
		pRTest6r->mpTest = pRTest8;

		pTest1->mpTest.UnsafeClearObject();
		pRTest2->TestRemoveHeapFrom(pTest1.BaseObject());


		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pRTest2.BaseObject());

		//                             
		//                          pRTest8(7)
		//                           /   .
		//                          /     .
		//                         /       .
		//                        /         .
		//                       /           .
		//                 pRTest7l(6)     pRTest6r(X)
		//                      |             .
		//                      |             .
		//                 pRTest6l(5)        .
		//                   /   .            .
		//                  /    .            .
		//                 /  pRTest5l(X)  pRTest5r(X)
		//                /      .            .
		//               /       .            .
		//              /     pRTest4l(X)  pRTest4r(X)
		//             /         .            .
		//            /          .            .
		//        pLTest3(4)  pRTest3l(X)  pRTest3r(x)
		//           |            .          .
		//           |             .        .
		//           |              .      .
		//           |               .    .
		//           |                .  .
		//        pLTest2(3)       pRTest2(X)
		//             \             .
		//              \           .
		//               \         .
		//                \       .
		//                 \     .
		//                  \   .
		//                 pTest1(2)
		//                    |
		//                   ...
		//                  Root(0)
		//                       

		AssertInt(UNATTACHED_DIST_TO_ROOT, pRTest2->GetDistToRoot());
		AssertFalse(pRTest2->CanFindRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pRTest3l->GetDistToRoot());
		AssertFalse(pRTest3l->CanFindRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pRTest3r->GetDistToRoot());
		AssertFalse(pRTest3r->CanFindRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pRTest4l->GetDistToRoot());
		AssertFalse(pRTest4l->CanFindRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pRTest4r->GetDistToRoot());
		AssertFalse(pRTest4r->CanFindRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pRTest5l->GetDistToRoot());
		AssertFalse(pRTest5l->CanFindRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pRTest5r->GetDistToRoot());
		AssertFalse(pRTest5r->CanFindRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pRTest6r->GetDistToRoot());
		AssertFalse(pRTest6r->CanFindRoot());

		AssertInt(6, pRTest7l->GetDistToRoot());
		AssertInt(7, pRTest8->GetDistToRoot());

		cDistCalculator.Kill();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUpdateEmbeddedObjectTosDetachedScenarioC(void)
{
	ObjectsInit();
	{
		Ptr<CTestObject>			pTest1;
		Ptr<CTestObject>			pLTest2;
		Ptr<CTestObject>			pRTest2;
		Ptr<CTestObject>			pLTest3;
		Ptr<CTestObject>			pRTest3l;
		Ptr<CTestObject>			pRTest3r;
		Ptr<CTestObject>			pRTest4l;
		Ptr<CTestObject>			pRTest4r;
		Ptr<CTestObject>			pRTest5l;
		Ptr<CTestObject>			pRTest5r;
		Ptr<CTestObject>			pRTest6l;
		Ptr<CTestObject>			pRTest6r;
		Ptr<CTestObject>			pRTest7l;
		Ptr<CTestObject>			pRTest8;
		Ptr<CRoot>					pRoot;

		CDistCalculator				cDistCalculator;

		pRoot = ORoot();
		pTest1 = OPMalloc<CTestObject>();
		pLTest2 = OPMalloc<CTestObject>();
		pRTest2 = OPMalloc<CTestObject>();
		pLTest3 = OPMalloc<CTestObject>();
		pRTest3l = OPMalloc<CTestObject>();
		pRTest3r = OPMalloc<CTestObject>();
		pRTest4l = OPMalloc<CTestObject>();
		pRTest4r = OPMalloc<CTestObject>();
		pRTest5l = OPMalloc<CTestObject>();
		pRTest5r = OPMalloc<CTestObject>();
		pRTest6l = OPMalloc<CTestObject>();
		pRTest6r = OPMalloc<CTestObject>();
		pRTest7l = OPMalloc<CTestObject>();
		pRTest8 = OPMalloc<CTestObject>();

		pRoot->Add(pTest1);

		pTest1->mpObject = pLTest2;
		pLTest2->mpObject = pLTest3;

		pTest1->mpTest = pRTest2;
		pRTest2->mpObject = pRTest3l;
		pRTest3l->mpObject = pRTest4l;
		pRTest4l->mpObject = pRTest5l;
		pRTest5l->mpObject = pRTest6l;
		pRTest6l->mpObject = pRTest7l;

		pLTest3->mpObject = pRTest6l;

		pRTest2->mpTest = pRTest3r;
		pRTest3r->mpTest = pRTest4r;
		pRTest4r->mpTest = pRTest5r;
		pRTest5r->mpTest = pRTest6r;

		pRTest7l->mpObject = pRTest8;
		pRTest6r->mpTest = pRTest8;

		pRTest2->mpObject.UnsafeClearObject();
		pRTest3l->TestRemoveHeapFrom(pRTest2.BaseObject());


		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pRTest3l.BaseObject());

		//                             
		//                          pRTest8(7)
		//                           /   \
		//                          /     \
		//                         /       \
		//                        /         \
		//                       /           \
		//                 pRTest7l(6)     pRTest6r(7)
		//                      |             |
		//                      |             |
		//                 pRTest6l(5)        |
		//                   /   .            |
		//                  /    .            |
		//                 /  pRTest5l(X)  pRTest5r(6)
		//                /      .            |
		//               /       .            |
		//              /     pRTest4l(X)  pRTest4r(5)
		//             /         .            |
		//            /          .            |
		//        pLTest3(4)  pRTest3l(X)  pRTest3r(4)
		//           |            .          /
		//           |             .        /
		//           |              .      /
		//           |               .    /
		//           |                .  /
		//        pLTest2(3)       pRTest2(3)
		//             \             /
		//              \           /
		//               \         /
		//                \       /
		//                 \     /
		//                  \   /
		//                 pTest1(2)
		//                    |
		//                   ...
		//                  Root(0)
		//                       

		AssertInt(UNATTACHED_DIST_TO_ROOT, pRTest3l->GetDistToRoot());
		AssertFalse(pRTest3l->CanFindRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pRTest4l->GetDistToRoot());
		AssertFalse(pRTest4l->CanFindRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pRTest5l->GetDistToRoot());
		AssertFalse(pRTest5l->CanFindRoot());

		AssertInt(5, pRTest6l->GetDistToRoot());
		AssertInt(4, pRTest3r->GetDistToRoot());

		cDistCalculator.Kill();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUpdateEmbeddedObjectTosDetachedScenarioD(void)
{
	ObjectsInit();
	{
		Ptr<CTestObject>			pTest1;
		Ptr<CTestObject>			pLTest2;
		Ptr<CTestObject>			pRTest2;
		Ptr<CTestObject>			pLTest3;
		Ptr<CTestObject>			pRTest3l;
		Ptr<CTestObject>			pRTest3r;
		Ptr<CTestObject>			pRTest4l;
		Ptr<CTestObject>			pRTest4r;
		Ptr<CTestObject>			pRTest5l;
		Ptr<CTestObject>			pRTest5r;
		Ptr<CTestObject>			pRTest6l;
		Ptr<CTestObject>			pRTest6r;
		Ptr<CTestObject>			pRTest7l;
		Ptr<CTestObject>			pRTest8;
		Ptr<CRoot>					pRoot;

		CDistCalculator				cDistCalculator;

		pRoot = ORoot();
		pTest1 = OPMalloc<CTestObject>();
		pLTest2 = OPMalloc<CTestObject>();
		pRTest2 = OPMalloc<CTestObject>();
		pLTest3 = OPMalloc<CTestObject>();
		pRTest3l = OPMalloc<CTestObject>();
		pRTest3r = OPMalloc<CTestObject>();
		pRTest4l = OPMalloc<CTestObject>();
		pRTest4r = OPMalloc<CTestObject>();
		pRTest5l = OPMalloc<CTestObject>();
		pRTest5r = OPMalloc<CTestObject>();
		pRTest6l = OPMalloc<CTestObject>();
		pRTest6r = OPMalloc<CTestObject>();
		pRTest7l = OPMalloc<CTestObject>();
		pRTest8 = OPMalloc<CTestObject>();

		pRoot->Add(pTest1);

		pTest1->mpObject = pLTest2;
		pLTest2->mpObject = pLTest3;

		pTest1->mpTest = pRTest2;
		pRTest2->mpObject = pRTest3l;
		pRTest3l->mpObject = pRTest4l;
		pRTest4l->mpObject = pRTest5l;
		pRTest5l->mpObject = pRTest6l;
		pRTest6l->mpObject = pRTest7l;

		pLTest3->mpObject = pRTest6l;

		pRTest2->mpTest = pRTest3r;
		pRTest3r->mpTest = pRTest4r;
		pRTest4r->mpTest = pRTest5r;
		pRTest5r->mpTest = pRTest6r;

		pRTest7l->mpObject = pRTest8;
		pRTest6r->mpTest = pRTest8;

		pRTest2->mpTest.UnsafeClearObject();
		pRTest3r->TestRemoveHeapFrom(pRTest2.BaseObject());


		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pRTest3r.BaseObject());

		//                             
		//                          pRTest8(7)
		//                           /   .
		//                          /     .
		//                         /       .
		//                        /         .
		//                       /           .
		//                 pRTest7l(6)     pRTest6r(X)
		//                      |             .
		//                      |             .
		//                 pRTest6l(5)        .
		//                   /   |            .
		//                  /    |            .
		//                 /  pRTest5l(6)  pRTest5r(X)
		//                /      |            .
		//               /       |            .
		//              /     pRTest4l(5)  pRTest4r(X)
		//             /         |            .
		//            /          |            .
		//        pLTest3(4)  pRTest3l(4)  pRTest3r(X)
		//           |            \          .
		//           |             \        .
		//           |              \      .
		//           |               \    .
		//           |                \  .
		//        pLTest2(3)       pRTest2(3)
		//             \             /
		//              \           /
		//               \         /
		//                \       /
		//                 \     /
		//                  \   /
		//                 pTest1(2)
		//                    |
		//                   ...
		//                  Root(0)
		//                       

		AssertInt(UNATTACHED_DIST_TO_ROOT, pRTest3r->GetDistToRoot());
		AssertFalse(pRTest3r->CanFindRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pRTest4r->GetDistToRoot());
		AssertFalse(pRTest4r->CanFindRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pRTest5r->GetDistToRoot());
		AssertFalse(pRTest5r->CanFindRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pRTest6r->GetDistToRoot());
		AssertFalse(pRTest6r->CanFindRoot());

		AssertInt(7, pRTest8->GetDistToRoot());
		AssertInt(4, pRTest3l->GetDistToRoot());

		cDistCalculator.Kill();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUpdateAttachedTosDistToRootBroken(void)
{
	ObjectsInit();
	{
		Ptr<CPointerContainer>		p6b;
		Ptr<CPointerContainer>		p6c;
		Ptr<CRoot>					pRoot;
		Ptr<CTestObject>			pTest1a;
		Ptr<CTestObject>			pTest1b;
		Ptr<CTestObject>			pTest2a;

		CDistCalculator				cDistCalculator;

		pRoot = ORoot();
		p6b = OPMalloc<CPointerContainer>();
		p6c = OPMalloc<CPointerContainer>();
		pRoot->Add(p6b);
		pRoot->Add(p6c);

		pTest1a = OPMalloc<CTestObject>();
		pTest1b = OPMalloc<CTestObject>();
		pTest2a = OPMalloc<CTestObject>();
		p6b->mp = pTest1a;
		p6c->mp = pTest1b;
		pTest1a->mpTest = pTest1b;
		pTest1a->mpObject = pTest2a;
		pTest1b->mpObject = pTest2a;

		//
		//         pTest2a[7](4)
		//            |  \   
		//            |   \  
		//            |    \ 
		//            |     \
		//            |  pTest1b[6](3)  
		//            |   /     |
		//            |  /      |
		//            | /       |
		//        pTest1a[5](3) |
		//            |         |
		//            |         |
		//           p6b[3](2) p6c[4](2)
		//             \       /
		//              \     /
		//               \   /
		//               ...
		//              Root(0)
		//                         

		AssertInt(2, p6b->GetDistToRoot());
		AssertInt(2, p6c->GetDistToRoot());
		AssertInt(3, pTest1a->GetDistToRoot());
		AssertInt(3, pTest1b->GetDistToRoot());
		AssertInt(4, pTest2a->GetDistToRoot());

		p6c->mp.UnsafeClearObject();
		pTest1b->TestRemoveHeapFrom(p6c.BaseObject());

		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pTest1b.BaseObject());
		cDistCalculator.Kill();

		//
		//         pTest2a(4)
		//            |  \   
		//            |   \  
		//            |    \ 
		//            |     \
		//            |  pTest1b(4)  
		//            |   /   
		//            |  /    
		//            | /     
		//         pTest1a(3) 
		//             |       
		//             |       
		//            p6b(2)  
		//             |  
		//             |
		//            ...
		//           Root(0)
		//                         

		AssertInt(3, pTest1a->GetDistToRoot());
		AssertInt(4, pTest1b->GetDistToRoot());
		AssertInt(4, pTest2a->GetDistToRoot());

		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestClearDistToRootToValidDistBroken(void)
{
	ObjectsInit();
	{
		Ptr<CPointerContainer>		p6b;
		Ptr<CPointerContainer>		p6c;
		Ptr<CRoot>					pRoot;
		Ptr<CTestObject>			pTest1a;
		Ptr<CTestObject>			pTest1b;
		Ptr<CTestObject>			pTest2a;
		Ptr<CTestObject>			pTest2b;
		Ptr<CTestObject>			pTest3a;


		CDistCalculator				cDistCalculator;

		pRoot = ORoot();
		p6b = OPMalloc<CPointerContainer>();
		p6c = OPMalloc<CPointerContainer>();
		pRoot->Add(p6b);
		pRoot->Add(p6c);

		pTest1a = OPMalloc<CTestObject>();
		pTest1b = OPMalloc<CTestObject>();
		pTest2a = OPMalloc<CTestObject>();
		pTest2b = OPMalloc<CTestObject>();
		pTest3a = OPMalloc<CTestObject>();
		p6b->mp = pTest1a;
		p6c->mp = pTest1b;
		pTest1a->mpTest = pTest1b;
		pTest1a->mpObject = pTest2a;
		pTest1b->mpObject = pTest2a;
		pTest2a->mpObject = pTest3a;
		pTest1b->mpTest = pTest2b;

		//
		//         pTest3a[9](5)
		//            |
		//            |
		//         pTest2a[7](4)  pTest2b[8](4)
		//            | \          /
		//            |  \        /
		//            |   \      /
		//            |  pTest1b[6](3)  
		//            |   /     |
		//            |  /      |
		//            | /       |
		//        pTest1a[5](3) |
		//            |         |
		//            |         |
		//           p6b[3](2) p6c[4](2)
		//             \       /
		//              \     /
		//               \   /
		//               ...
		//              Root(0)
		//                         

		AssertLong(3LL, p6b->GetIndex());
		AssertLong(4LL, p6c->GetIndex());
		AssertLong(5LL, pTest1a->GetIndex());
		AssertLong(6LL, pTest1b->GetIndex());
		AssertLong(7LL, pTest2a->GetIndex());
		AssertLong(8LL, pTest2b->GetIndex());
		AssertLong(9LL, pTest3a->GetIndex());

		AssertInt(2, p6b->GetDistToRoot());
		AssertInt(2, p6c->GetDistToRoot());
		AssertInt(3, pTest1a->GetDistToRoot());
		AssertInt(3, pTest1b->GetDistToRoot());
		AssertInt(4, pTest2a->GetDistToRoot());
		AssertInt(4, pTest2b->GetDistToRoot());
		AssertInt(5, pTest3a->GetDistToRoot());

		p6c->mp.UnsafeClearObject();
		pTest1b->TestRemoveHeapFrom(p6c.BaseObject());

		//Recalculated as removing the from would, then every distance checked against a search from the root.
		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pTest1b.BaseObject());
		cDistCalculator.Kill();
		AssertDistToRoot();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRootLinear(void)
{
	ObjectsInit();
	{
		CDistCalculator	cDistCalculator;

		Ptr<CPointerContainer>	p1 = OPNMalloc<CPointerContainer>("Pointer A");
		Ptr<CPointerContainer>	p2 = OPNMalloc<CPointerContainer>("Pointer B");
		p1->mp = p2;

		Ptr<CRoot> pRoot = ORoot();
		Ptr<CPointerContainer>	p0 = OPNMalloc<CPointerContainer>("Test Helper", p1);
		pRoot->Add(p0);

		//
		//               p2(4)
		//                |
		//                |
		//               p1(3)
		//                |
		//                |
		//               p0(2)
		//                |
		//                |
		//               ...
		//              Root(0)
		//                         

		AssertInt(2, p0->GetDistToRoot());
		AssertInt(3, p1->GetDistToRoot());
		AssertInt(4, p2->GetDistToRoot());

		p0->mp.UnsafeClearObject();
		p1->TestRemoveHeapFrom(p0.BaseObject());

		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(p1.BaseObject());

		AssertInt(2, p0->GetDistToRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, p1->GetDistToRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, p2->GetDistToRoot());

		AssertSize(2, cDistCalculator.NumTouched());

		cDistCalculator.Kill();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRootCyclic(void)
{
	ObjectsInit();
	{
		CDistCalculator	cDistCalculator;

		Ptr<CPointerContainer>	p1 = OPNMalloc<CPointerContainer>("Pointer A");
		Ptr<CPointerContainer>	p2 = OPNMalloc<CPointerContainer>("Pointer B");
		Ptr<CPointerContainer>	p3 = OPNMalloc<CPointerContainer>("Pointer C");
		p1->mp = p2;
		p2->mp = p3;
		p3->mp = p1;

		Ptr<CRoot> pRoot = ORoot();
		Ptr<CPointerContainer>	p0 = OPNMalloc<CPointerContainer>("Test Helper", p1);
		pRoot->Add(p0);

		//
		//           p3(5)<--p2(4)
		//             \     ^
		//              \   /
		//               v /
		//               p1(3)
		//                ^
		//                |
		//               p0(2)
		//                ^
		//                |
		//               ...
		//              Root(0)
		//                         

		AssertInt(2, p0->GetDistToRoot());
		AssertInt(3, p1->GetDistToRoot());
		AssertInt(4, p2->GetDistToRoot());
		AssertInt(5, p3->GetDistToRoot());

		p0->mp.UnsafeClearObject();
		p1->TestRemoveHeapFrom(p0.BaseObject());

		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(p1.BaseObject());

		AssertInt(UNATTACHED_DIST_TO_ROOT, p1->GetDistToRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, p2->GetDistToRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, p3->GetDistToRoot());

		gcObjects.ValidateObjectsConsistency();

		cDistCalculator.Kill();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRootWithStackPointers(void)
{
	ObjectsInit();
	{
		Ptr<CTestObject>			cNS1;
		Ptr<CTestObject>			cNS2;
		Ptr<CTestObject>			cNS3;
		Ptr<CString>				sz1;
		Ptr<CString>				sz2;

		cNS3 = OPMalloc<CTestObject>();
		cNS1 = OPMalloc<CTestObject>(sz1, cNS3);
		sz1 = OPMalloc<CString>("Back");
		cNS2 = OPMalloc<CTestObject>(sz2, cNS3);
		sz2 = OPMalloc<CString>("Down");

		AssertLong(1, cNS3.GetIndex());
		AssertLong(2, cNS1.GetIndex());
		AssertLong(3, sz1.GetIndex());
		AssertLong(4, cNS2.GetIndex());
		AssertLong(5, sz2.GetIndex());

		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRootLinearToStackScenarioA(void)
{
	ObjectsInit();
	{
		CDistCalculator	cDistCalculator;
		CPointerContainer* pc1;
		CPointerContainer* pc0;
		CPointerContainer* pc2;

		Ptr<CPointerContainer>	p1 = OPNMalloc<CPointerContainer>("Pointer A");
		Ptr<CPointerContainer>	p2 = OPNMalloc<CPointerContainer>("Pointer B");
		p1->mp = p2;

		Ptr<CRoot> pRoot = ORoot();
		Ptr<CPointerContainer>	p0 = OPNMalloc<CPointerContainer>("Test Helper", p1);
		pRoot->Add(p0);

		pc1 = &p1;
		pc2 = &p2;
		pc0 = &p0;

		p0 = NULL;
		p1 = NULL;

		//
		//               p2(4)
		//                ^  ^
		//                |   .
		//                |    .
		//               p1(3)
		//                ^
		//                |
		//                |
		//               p0(2)
		//                ^
		//                |
		//                |
		//               ...
		//              Root(0)
		//                         

		AssertInt(2, pc0->GetDistToRoot());
		AssertInt(3, pc1->GetDistToRoot());
		AssertInt(4, pc2->GetDistToRoot());

		pc0->mp.UnsafeClearObject();
		pc1->TestRemoveHeapFrom(pc0);

		cDistCalculator.Init(&gcObjects);

		cDistCalculator.CalculateDistToRoot(pc1);

		//
		//                    p2(-1)
		//                    ^  ^
		//                   /   .
		//              p1(-1)   .
		//                       .
		//                   
		//               p0(2)
		//                ^
		//                |
		//                |
		//               ...
		//              Root(0)
		//             
		// p1 is completely unattached but the DistCaclulator doesn't kill it.

		AssertInt(2, pc0->GetDistToRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pc1->GetDistToRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pc2->GetDistToRoot());
		AssertFalse(pc1->CanFindRoot());
		AssertFalse(pc2->CanFindRoot());

		cDistCalculator.Kill();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRootLinearToStackScenarioB(void)
{
	ObjectsInit();
	{
		CDistCalculator	cDistCalculator;
		CPointerContainer* pc1;
		CPointerContainer* pc0;
		CPointerContainer* pc2;

		Ptr<CPointerContainer>	p1 = OPNMalloc<CPointerContainer>("Pointer A");
		Ptr<CPointerContainer>	p2 = OPNMalloc<CPointerContainer>("Pointer B");
		p1->mp = p2;

		Ptr<CRoot> pRoot = ORoot();
		Ptr<CPointerContainer>	p0 = OPNMalloc<CPointerContainer>("Test Helper", p1);
		pRoot->Add(p0);

		pc1 = &p1;
		pc2 = &p2;
		pc0 = &p0;

		p0 = NULL;
		p2 = NULL;

		//
		//               p2(4)
		//                ^  
		//                |  
		//                |  
		//               p1(3)
		//                ^  ^
		//                |	  .
		//                |	   .
		//               p0(2)
		//                ^
		//                |
		//                |
		//               ...
		//              Root(0)
		//                         

		AssertInt(2, pc0->GetDistToRoot());
		AssertInt(3, pc1->GetDistToRoot());
		AssertInt(4, pc2->GetDistToRoot());

		pc0->mp.UnsafeClearObject();
		pc1->TestRemoveHeapFrom(pc0);

		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pc1);

		//
		//                      p2(-2)
		//                       ^  
		//                       |  
		//                       |  
		//                      p1(-1)
		//                       ^
		//                       .
		//                       .
		//               p0(2)
		//                ^
		//                |
		//                |
		//               ...
		//              Root(0)
		//     

		AssertInt(2, pc0->GetDistToRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pc1->GetDistToRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pc2->GetDistToRoot());
		AssertFalse(pc1->CanFindRoot());
		AssertFalse(pc2->CanFindRoot());

		cDistCalculator.Kill();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRootToUpdated(void)
{
	ObjectsInit();

	{
		CDistCalculator	cDistCalculator;

		CTestObject*		pcTest1;
		CTestObject*		pcTest2;
		CTestObject*		pcTest3;
		CSetObject*			pcSet;

		Ptr<CTestObject>	pTest1;
		Ptr<CTestObject>	pTest2;
		Ptr<CTestObject>	pTest3;
		Ptr<CRoot>			pRoot;

		pRoot = ORoot();
		pTest1 = OPMalloc<CTestObject>();
		pTest2 = OPMalloc<CTestObject>();
		pTest3 = OPMalloc<CTestObject>();

		AssertTrue(pRoot->IsAllocatedInObjects());
		AssertTrue(pTest1->IsAllocatedInObjects());
		AssertTrue(pTest2->IsAllocatedInObjects());
		AssertTrue(pTest3->IsAllocatedInObjects());

		pTest1->mpTest = pTest2;
		pTest2->mpTest = pTest3;
		pTest2->mpObject = pTest1;

		pRoot->Add(pTest1);
	
		AssertInt(2, pTest1->GetDistToRoot());
		AssertInt(3, pTest2->GetDistToRoot());
		AssertInt(4, pTest3->GetDistToRoot());

		pcTest1 = &pTest1;
		pcTest2	= &pTest2;
		pcTest3	= &pTest3;

		AssertTrue(pTest3->CanFindRoot());

		pTest2 = NULL;
		pTest3 = NULL;

		//
		//   pTest3[4](4)
		//       ^
		//       |      
		//       |      
		//   pTest2[3](3)
		//      |^
		//      ||
		//      v|
		//   pTest1[2](2)
		//   ^   ^
		//  .    |
		// .     |
		//   SetObject[1](1)
		//       ^
		//       |
		//       |
		//    pRoot[1,GraphRoot](0)
		//  

		pcSet = pRoot->TestGetSet();
		pcSet->UnsafeRemove(pcTest1);
		pcTest1->TestRemoveHeapFrom(pcSet);

		AssertSize(0, pcSet->NumElements());
		AssertSize(1, pcTest1->NumHeapFroms()); //pointed to from pTest2
		AssertSize(1, pcTest1->NumStackFroms());

		cDistCalculator.Init(&gcObjects);


		cDistCalculator.CalculateDistToRoot(pcTest1);
	
		AssertInt(UNATTACHED_DIST_TO_ROOT, pcTest1->GetDistToRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pcTest2->GetDistToRoot());
		AssertInt(UNATTACHED_DIST_TO_ROOT, pcTest3->GetDistToRoot());


		cDistCalculator.Kill();

		gcObjects.ValidateObjectsConsistency();
	}

	ObjectsFlush();
	ObjectsKill();
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRootSimpleDeallocation(void)
{
	ObjectsInit();

	{
		Ptr<CRoot>	pRoot;

		AssertSize(0, gcObjects.GetMemory()->NumIndexed());
		AssertSize(0, gcObjects.GetMemory()->NumNames());

		pRoot = ORoot();

		gcObjects.ValidateObjectsConsistency();
	}

	AssertSize(2, gcObjects.GetMemory()->NumIndexed());
	AssertSize(1, gcObjects.GetMemory()->NumNames());

	ObjectsFlush();
	ObjectsKill();
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRootComplexDeallocation(void)
{
	ObjectsInit();

	{
		Ptr<CTestObject>	pTest1;
		Ptr<CTestObject>	pTest2;
		Ptr<CTestObject>	pTest3;
		Ptr<CRoot>			pRoot;

		AssertSize(0, gcObjects.GetMemory()->NumIndexed());
		AssertSize(0, gcObjects.GetMemory()->NumNames());

		pRoot = ORoot();
		pTest1 = OPMalloc<CTestObject>();
		pTest2 = OPMalloc<CTestObject>();
		pTest3 = OPMalloc<CTestObject>();
		AssertSize(5, gcObjects.GetMemory()->NumIndexed());
		AssertSize(1, gcObjects.GetMemory()->NumNames());

		AssertTrue(pRoot->IsAllocatedInObjects());
		AssertTrue(pTest1->IsAllocatedInObjects());
		AssertTrue(pTest2->IsAllocatedInObjects());
		AssertTrue(pTest3->IsAllocatedInObjects());

		pTest1->mpTest = pTest2;
		pTest2->mpTest = pTest3;
		pTest2->mpObject = pTest1;

		AssertSize(0, pRoot->NumObjects());
		pRoot->Add(pTest1);
		AssertSize(1, pRoot->NumObjects());

		AssertInt(2, pTest1->GetDistToRoot());
		AssertInt(3, pTest2->GetDistToRoot());
		AssertInt(4, pTest3->GetDistToRoot());

		gcObjects.ValidateObjectsConsistency();
		AssertSize(5, gcObjects.GetMemory()->NumIndexed());
		AssertSize(1, gcObjects.GetMemory()->NumNames());

		pRoot->Remove(pTest1);
		AssertSize(0, pRoot->NumObjects());
		AssertSize(5, gcObjects.GetMemory()->NumIndexed());
		AssertSize(1, gcObjects.GetMemory()->NumNames());

		pTest1 = NULL;
		pTest2 = NULL;
		pTest3 = NULL;
		AssertSize(2, gcObjects.GetMemory()->NumIndexed());
		AssertSize(1, gcObjects.GetMemory()->NumNames());
	}

	ObjectsFlush();
	ObjectsKill();
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRootComplex(void)
{
	ObjectsInit();

	CDistCalculator	cDistCalculator;

	Ptr<CRoot> pRoot = ORoot();

	Ptr<CTestObject> pTest3  = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest4  = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest5  = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest6  = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest7  = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest8  = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest9  = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest10 = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest11 = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest12 = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest13 = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest14 = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest15 = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest16 = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest17 = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest18 = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest19 = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest20 = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest21 = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest22 = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest23 = OPMalloc<CTestObject>();
	Ptr<CTestObject> pTest24 = OPMalloc<CTestObject>();

	CTestObject* pcTest3  = &pTest3;
	CTestObject* pcTest4  = &pTest4;
	CTestObject* pcTest5  = &pTest5;
	CTestObject* pcTest6  = &pTest6;
	CTestObject* pcTest7  = &pTest7;
	CTestObject* pcTest8  = &pTest8;
	CTestObject* pcTest9  = &pTest9;
	CTestObject* pcTest10 = &pTest10;
	CTestObject* pcTest11 = &pTest11;
	CTestObject* pcTest12 = &pTest12;
	CTestObject* pcTest13 = &pTest13;
	CTestObject* pcTest14 = &pTest14;
	CTestObject* pcTest15 = &pTest15;
	CTestObject* pcTest16 = &pTest16;
	CTestObject* pcTest17 = &pTest17;
	CTestObject* pcTest18 = &pTest18;
	CTestObject* pcTest19 = &pTest19;
	CTestObject* pcTest20 = &pTest20;
	CTestObject* pcTest21 = &pTest21;
	CTestObject* pcTest22 = &pTest22;
	CTestObject* pcTest23 = &pTest23;
	CTestObject* pcTest24 = &pTest24;

	pRoot->Add(pTest3);
	pRoot->Add(pTest4);

	pTest4->mpTest = pTest5;
	pTest5->mpTest = pTest6;
	pTest6->mpTest = pTest7;
	pTest7->mpTest = pTest8;
	pTest8->mpTest = pTest9;
	pTest9->mpTest = pTest10;
	pTest10->mpTest = pTest11;
	pTest11->mpTest = pTest12;
	pTest12->mpTest = pTest14;
	
	pTest3->mpTest = pTest13;
	pTest3->mpObject = pTest14;

	pTest13->mpTest = pTest15;
	pTest14->mpTest = pTest15;
	pTest14->mpObject = pTest19;

	pTest15->mpTest = pTest16;
	pTest16->mpTest = pTest17;
	pTest17->mpTest = pTest18;

	pTest18->mpTest = pTest20;
	pTest18->mpObject = pTest21;

	pTest19->mpTest = pTest21;
	pTest19->mpObject = pTest22;

	pTest20->mpTest = pTest23;
	pTest20->mpObject = pTest18;
	pTest21->mpTest = pTest18;
	pTest21->mpObject = pTest19;
	pTest22->mpTest = pTest24;
	pTest22->mpObject = pTest19;

	AssertSize(3, pTest18->NumHeapFroms());
	AssertSize(3, pTest19->NumHeapFroms());

	pTest3 = NULL;
	pTest4  = NULL;
	pTest5  = NULL;
	pTest6  = NULL;
	pTest7  = NULL;
	pTest8  = NULL;
	pTest9  = NULL;
	pTest10 = NULL;
	pTest11 = NULL;
	pTest12 = NULL;
	pTest13 = NULL;
	pTest14 = NULL;
	pTest15 = NULL;
	pTest16 = NULL;
	pTest17 = NULL;
	pTest18 = NULL;
	pTest19 = NULL;
	pTest20 = NULL;
	pTest21 = NULL;
	pTest22 = NULL;
	pTest23 = NULL;
	pTest24 = NULL;

	AssertLong(24, gcObjects.NumMemoryIndexes());
	AssertInt( 2,  pcTest3->GetDistToRoot());
	AssertInt( 2,  pcTest4->GetDistToRoot());
	AssertInt( 3,  pcTest5->GetDistToRoot());
	AssertInt( 4,  pcTest6->GetDistToRoot());
	AssertInt( 5,  pcTest7->GetDistToRoot());
	AssertInt( 6,  pcTest8->GetDistToRoot());
	AssertInt( 7,  pcTest9->GetDistToRoot());
	AssertInt( 8, pcTest10->GetDistToRoot());
	AssertInt( 9, pcTest11->GetDistToRoot());
	AssertInt(10, pcTest12->GetDistToRoot());
	AssertInt( 3, pcTest13->GetDistToRoot());
	AssertInt( 3, pcTest14->GetDistToRoot());
	AssertInt( 4, pcTest15->GetDistToRoot());
	AssertInt( 5, pcTest16->GetDistToRoot());
	AssertInt( 6, pcTest17->GetDistToRoot());
	AssertInt( 6, pcTest18->GetDistToRoot());
	AssertInt( 4, pcTest19->GetDistToRoot());
	AssertInt( 7, pcTest20->GetDistToRoot());
	AssertInt( 5, pcTest21->GetDistToRoot());
	AssertInt( 5, pcTest22->GetDistToRoot());
	AssertInt( 8, pcTest23->GetDistToRoot());
	AssertInt( 6, pcTest24->GetDistToRoot());

	//                    
	//          pTest23(8)                 pTest24(6)
	//              ^                         ^
	//              |                         |
	//              |                         |
	//          pTest20(7)    pTest21(5)   pTest22(5)
	//               ^\       ^/   ^\       ^/
	//                \\     //     \\ 	  // 
	//                 \v   /v       \v   /v  
	//                pTest18(6)    pTest19(4)
	//                     ^             ^
	//                     |             |
	//                pTest17(6)         |
	//                     ^             |
	//                     |             |
	//                pTest16(5)         |
	//                     ^             |
	//                     |             |
	//                pTest15(4)         |
	//                   ^     ^         |
	//                   |      \       / 
	//                   |       \     /
	//                pTest13(3)  pTest14(3)
	//                   ^          ^   ^ 
	//                   |         /     \ 
	//                   |        /       \ 
	//                   |       /       pTest12(10)
	//                   |      |           ^
	//                   |      |           |
	//                   |      |        pTest11(9)
	// Break this one ---|----> X        pTest10(8) 
	//                    \     |        pTest9(7)
	//                     \    |        pTest8(6)
	//                      \   |        pTest7(5)
	//                       \  |        pTest6(4)
	//                        \ |        pTest5(3)
	//                      pTest3(2)    pTest4(2)
	//                           ^         ^
	//                            \       /  
	//                             \     /  
	//                              \   /  
	//                               ...
	//                              pRoot(0)
	//                    

	pcTest3->mpObject.UnsafeClearObject();
	pcTest14->TestRemoveHeapFrom(pcTest3);

	cDistCalculator.Init(&gcObjects);

	cDistCalculator.CalculateDistToRoot(pcTest14);

	//                    
	//          pTest23(9)                 pTest24(11)
	//              ^                         ^
	//              |                         |
	//              |                         |
	//          pTest20(8)    pTest21(8)   pTest22(10)
	//               ^\       ^/   ^\       ^/
	//                \\     //     \\ 	  // 
	//                 \v   /v       \v   /v  
	//                pTest18(7)    pTest19(9) <-- pTest19 changing to (9) and 
	//                     ^             ^         not (12) is important.
	//                     |             |
	//                pTest17(6)         |
	//                     ^             |
	//                     |             |
	//                pTest16(5)         |
	//                     ^             |
	//                     |             |
	//                pTest15(4)         |
	//                   ^     ^         |
	//                   |      \       / 
	//                   |       \     /
	//                pTest13(3)  pTest14(11)
	//                   ^              ^ 
	//                   |               \ 
	//                   |                \ 
	//                   |               pTest12(10)
	//                   |                  ^
	//                   |                  |
	//                   |               pTest11(9)
	//                   |               pTest10(8) 
	//                    \              pTest9(7)
	//                     \             pTest8(6)
	//                      \            pTest7(5)
	//                       \           pTest6(4)
	//                        \          pTest5(3)
	//                      pTest3(2)    pTest4(2)
	//                           ^         ^
	//                            \       /  
	//                             \     /  
	//                              \   /  
	//                               ...
	//                              pRoot(0)
	//                    

	AssertLong(24, gcObjects.NumMemoryIndexes());
	AssertInt( 2,  pcTest3->GetDistToRoot());
	AssertInt( 2,  pcTest4->GetDistToRoot());
	AssertInt( 3,  pcTest5->GetDistToRoot());
	AssertInt( 4,  pcTest6->GetDistToRoot());
	AssertInt( 5,  pcTest7->GetDistToRoot());
	AssertInt( 6,  pcTest8->GetDistToRoot());
	AssertInt( 7,  pcTest9->GetDistToRoot());
	AssertInt( 8, pcTest10->GetDistToRoot());
	AssertInt( 9, pcTest11->GetDistToRoot());
	AssertInt(10, pcTest12->GetDistToRoot());
	AssertInt( 3, pcTest13->GetDistToRoot());
	AssertInt(11, pcTest14->GetDistToRoot());
	AssertInt( 4, pcTest15->GetDistToRoot());
	AssertInt( 5, pcTest16->GetDistToRoot());
	AssertInt( 6, pcTest17->GetDistToRoot());
	AssertInt( 7, pcTest18->GetDistToRoot());
	AssertInt( 9, pcTest19->GetDistToRoot());
	AssertInt( 8, pcTest20->GetDistToRoot());
	AssertInt( 8, pcTest21->GetDistToRoot());
	AssertInt(10, pcTest22->GetDistToRoot());
	AssertInt( 9, pcTest23->GetDistToRoot());
	AssertInt(11, pcTest24->GetDistToRoot());

	cDistCalculator.Kill();

	gcObjects.ValidateObjectsConsistency();

	pRoot = NULL;

	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// pX is reached the long way, Root(0) ... Long A(2) -> Long B(3) ->
// Long C(4) -> X(5).
//
//////////////////////////////////////////////////////////////////////////
void AddLongWayToX(Ptr<CRoot> pRoot, CPointer pX)
{
	Ptr<CPointerContainer>	pLongC;
	Ptr<CPointerContainer>	pLongB;
	Ptr<CPointerContainer>	pLongA;

	pLongC = OPNMalloc<CPointerContainer>("Long C", pX);
	pLongB = OPNMalloc<CPointerContainer>("Long B", pLongC);
	pLongA = OPNMalloc<CPointerContainer>("Long A", pLongB);
	pRoot->Add(pLongA);
}


//////////////////////////////////////////////////////////////////////////
//
// An object with two pointers to the same object.  Removing one leaves the
// other, so the object pointed to is still one further from the root.
//
//      X(3 then 5)
//      ||      \
//      A(2)    Long C(4) <- Long B(3) <- Long A(2)
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRootTwoPointersFromOneObject(void)
{
	ObjectsInit();
	{
		Ptr<CRoot>			pRoot;
		Ptr<CTestObject>	pX;
		Ptr<CTestObject>	pA;

		pRoot = ORoot();
		pX = OPMalloc<CTestObject>();
		AddLongWayToX(pRoot, pX);
		AssertInt(5, pX->GetDistToRoot());

		pA = OPMalloc<CTestObject>();
		pRoot->Add(pA);
		pA->mpTest = pX;
		pA->mpObject = pX;
		AssertInt(2, pA->GetDistToRoot());
		AssertInt(3, pX->GetDistToRoot());
		AssertSize(3, pX.NumHeapFroms());

		pA->mpObject = NULL;
		AssertSize(2, pX.NumHeapFroms());
		AssertInt(3, pX->GetDistToRoot());

		pA->mpTest = NULL;
		AssertSize(1, pX.NumHeapFroms());
		AssertInt(5, pX->GetDistToRoot());
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// As TestDistToRootTwoPointersFromOneObject but the two pointers are in an
// object embedded in A (as a CWindow's CFocus points at its focussed and
// mouse over component).
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRootTwoPointersFromOneEmbeddedObject(void)
{
	ObjectsInit();
	{
		Ptr<CRoot>							pRoot;
		Ptr<CTestNamedObject>				pX;
		Ptr<CTestNamedObjectWithEmbedded>	pA;
		CPointer							pNull;
		Ptr<CTestNamedObjectSmall>			pNullSmall;

		pRoot = ORoot();
		pX = OPMalloc<CTestNamedObject>(3);
		AddLongWayToX(pRoot, pX);
		AssertInt(5, pX->GetDistToRoot());

		pA = OPMalloc<CTestNamedObjectWithEmbedded>(0, 0, 1, 2, pNull, pNullSmall);
		pRoot->Add(pA);
		pA->mNamedTest1.mpNamedTest1 = pX;
		pA->mNamedTest1.mpNamedTest2 = pX;
		AssertInt(2, pA->GetDistToRoot());
		AssertInt(3, pX->GetDistToRoot());

		pA->mNamedTest1.mpNamedTest2 = NULL;
		AssertInt(3, pX->GetDistToRoot());

		pA->mNamedTest1.mpNamedTest1 = NULL;
		AssertInt(5, pX->GetDistToRoot());
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// As TestDistToRootTwoPointersFromOneObject but each pointer is in a
// different object embedded in A.
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRootTwoPointersFromTwoEmbeddedObjects(void)
{
	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CTestObject>			pX;
		Ptr<CEmbeddedContainer>		pA;

		pRoot = ORoot();
		pX = OPMalloc<CTestObject>();
		AddLongWayToX(pRoot, pX);
		AssertInt(5, pX->GetDistToRoot());

		pA = OPMalloc<CEmbeddedContainer>();
		pRoot->Add(pA);
		pA->mcOne.mpTest = pX;
		pA->mcTwo.mpTest = pX;
		AssertInt(2, pA->GetDistToRoot());
		AssertInt(3, pX->GetDistToRoot());

		pA->mcTwo.mpTest = NULL;
		AssertInt(3, pX->GetDistToRoot());

		pA->mcOne.mpTest = NULL;
		AssertInt(5, pX->GetDistToRoot());
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// As a CWindow (W) points at its focussed component (P) and its mouse over
// component (Q), a child of P.  Q points back at its parent and its window.
// Clearing the mouse over makes Q one further from the root, which must not
// make W or P further.
//
//      Root(0) -> W(2) -> P(3) <-> Q(3 then 4)
//                 ^ \____________^ |
//                 |_________________|
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRootBackPointerToRootedObject(void)
{
	ObjectsInit();
	{
		Ptr<CRoot>				pRoot;
		Ptr<CTestNamedObject>	pW;
		Ptr<CTestNamedObject>	pP;
		Ptr<CTestNamedObject>	pQ;

		pRoot = ORoot();
		pW = OPMalloc<CTestNamedObject>(1);
		pRoot->Add(pW);
		pP = OPMalloc<CTestNamedObject>(2);
		pQ = OPMalloc<CTestNamedObject>(3);
		pP->mpNamedTest1 = pQ;
		pQ->mpNamedTest1 = pP;
		pQ->mpNamedTest2 = pW;
		pW->mpNamedTest1 = pP;
		pW->mpNamedTest2 = pQ;
		AssertInt(2, pW->GetDistToRoot());
		AssertInt(3, pP->GetDistToRoot());
		AssertInt(3, pQ->GetDistToRoot());

		pW->mpNamedTest2 = NULL;
		AssertInt(2, pW->GetDistToRoot());
		AssertInt(3, pP->GetDistToRoot());
		AssertInt(4, pQ->GetDistToRoot());
		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// CanFindRoot checks the distances.  Two objects pointing at each other
// that claim a distance to the root, with nothing else pointing at them,
// can't find it: the walk stops going around the cycle.
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRootCanFindRootStopsOnCycle(void)
{
	ObjectsInit();
	{
		Ptr<CRoot>					pRoot;
		Ptr<CPointerContainer>		pA;
		Ptr<CPointerContainer>		pB;

		pRoot = ORoot();
		pA = OPMalloc<CPointerContainer>();
		pB = OPMalloc<CPointerContainer>();
		pA->mp = pB;
		pB->mp = pA;

		pA.BaseObject()->SetDistToRoot(3);
		pB.BaseObject()->SetDistToRoot(3);
		AssertFalse(pA->CanFindRoot());
		AssertFalse(pB->CanFindRoot());
		pA.BaseObject()->SetDistToRoot(UNATTACHED_DIST_TO_ROOT);
		pB.BaseObject()->SetDistToRoot(UNATTACHED_DIST_TO_ROOT);

		pRoot->Add(pA);
		AssertTrue(pA->CanFindRoot());
		AssertTrue(pB->CanFindRoot());

		gcObjects.ValidateObjectsConsistency();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A container's closest from points to an object embedded in it.  Losing
// a farther from of the container itself changes nothing: HasCloserFrom
// finds the embedded object's from, so nothing is cleared and rechecked
// (skipping the embedded objects' froms would still end at the right
// distances, only after touching the container).
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRootCloserFromOnEmbeddedObject(void)
{
	ObjectsInit();
	gcObjects.AddConstructor<CEmbeddedTest>();
	gcObjects.AddConstructor<CEmbeddedContainer>();
	{
		CDistCalculator				cDistCalculator;
		Ptr<CRoot>					pRoot;
		Ptr<CEmbeddedContainer>		pContainer;
		Ptr<CPointerContainer>		pNear;
		Ptr<CPointerContainer>		pFar;
		Ptr<CArrayObject>			pArray;

		pRoot = ORoot();
		pContainer = OPMalloc<CEmbeddedContainer>();
		pNear = OPMalloc<CPointerContainer>();
		pFar = OPMalloc<CPointerContainer>();
		pArray = OPMalloc<CArrayObject>();
		pRoot->Add(pNear);
		pRoot->Add(pArray);
		pArray->Add(pFar);
		pNear->mp = &pContainer->mcOne;
		pFar->mp = pContainer;

		//
		//   pNear(2) --> mcOne    pFar(3)
		//                  \       /
		//                pContainer(3)
		//
		AssertInt(2, pNear->GetDistToRoot());
		AssertInt(3, pFar->GetDistToRoot());
		AssertInt(3, pContainer->GetDistToRoot());

		pFar->mp.UnsafeClearObject();
		pContainer->TestRemoveHeapFrom(pFar.BaseObject());

		cDistCalculator.Init(&gcObjects);
		cDistCalculator.CalculateDistToRoot(pContainer.BaseObject());
		AssertInt(3, pContainer->GetDistToRoot());
		AssertSize(0, cDistCalculator.NumTouched());
		cDistCalculator.Kill();
		AssertDistToRoot();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDistToRoot(void)
{
	BeginTests();
	MemoryInit();
	TypesInit();
	DataIOInit();

	TestDistToRootSimpleDeallocation();
	TestDistToRootComplexDeallocation();
	TestDistToRootToUpdated();
	TestClearDistToRootToValidDistBroken();
	TestClearDistToRootToValidDistComplex();
	TestClearDistToRootToValidDistSimpleLeft();
	TestClearDistToRootToValidDistSimpleRight();
	TestUpdateAttachedTosDistToRootBroken();
	TestUpdateAttachedTosDistToRootComplex();
	TestUpdateAttachedTosDistToRootSimpleRight();
	TestUpdateAttachedTosDistToRootSimpleRightBroken();
	TestUpdateAttachedTosDistToRootSimpleLeft();
	TestUpdateAttachedTosDistToRootChildTriangleKindaBalanced();
	TestUpdateAttachedTosDistToRootChildTriangleShortLeft();
	TestUpdateEmbeddedObjectTosDetachedSetupDistance();
	TestUpdateEmbeddedObjectTosDetachedScenarioA();
	TestUpdateEmbeddedObjectTosDetachedScenarioB();
	TestUpdateEmbeddedObjectTosDetachedScenarioC();
	TestUpdateEmbeddedObjectTosDetachedScenarioD();
	TestDistToRootLinear();
	TestDistToRootCyclic();
	TestDistToRootWithStackPointers();
	TestDistToRootLinearToStackScenarioA();
	TestDistToRootLinearToStackScenarioB();
	TestDistToRootComplex();
	TestDistToRootTwoPointersFromOneObject();
	TestDistToRootTwoPointersFromOneEmbeddedObject();
	TestDistToRootTwoPointersFromTwoEmbeddedObjects();
	TestDistToRootBackPointerToRootedObject();
	TestDistToRootCanFindRootStopsOnCycle();
	TestDistToRootCloserFromOnEmbeddedObject();

	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}

