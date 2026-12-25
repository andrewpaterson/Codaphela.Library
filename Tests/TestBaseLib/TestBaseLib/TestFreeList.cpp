#include "BaseLib/FreeList.h"
#include "BaseLib/Logger.h"
#include "BaseLib/SlabAllocator.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertIteration(CFreeList* pcFreeList, void* pvFirst, ...)
{
	va_list				vaMarker;
	void*				pv;
	SFreeListIterator	sIter;
	void*				pvTest;

	pv = pvFirst;

	pvTest = pcFreeList->StartIteration(&sIter);

	va_start(vaMarker, pvFirst);
	while ((pv != NULL) || (pvTest != NULL))
	{
		if (pv != pvTest)
		{
			AssertPointer(pv, pvTest);
			return;
		}

		pvTest = pcFreeList->Iterate(&sIter);
		pv = va_arg(vaMarker, void*);
	}
	va_end(vaMarker);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFreeListSizeof(void)
{
#ifdef BUILD_64
	AssertSize(72, sizeof(CFreeList));
	AssertSize(40, sizeof(SFNode));
#elif defined(__W65C816__)
	AssertSize(34, sizeof(CFreeList));
	AssertSize(20, sizeof(SFNode));
#elif defined(SIZE_16)
	AssertSize(36, sizeof(CFreeList));
	AssertSize(24, sizeof(SFNode));
#else
	AssertSize(40, sizeof(CFreeList));
	AssertSize(24, sizeof(SFNode));
#endif // BUILD_64
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFreeListAllocation(void)
{
	CFreeList	cFreeList;
	void*		pv1;
	void*		pv2;
	void*		pv3;
	void*		pv4;
	void*		pv5;
	void*		pv6;
	void*		pv7;
	void*		pv8;
	void*		pv9;
	SFNode*		psNode0;
	SFNode*		psNode1;
	SFNode*		psNode2;

	cFreeList.Init(7, 1);
	AssertSize(0, cFreeList.GetNumAllocatedChunks());
	AssertSize(0, cFreeList.NumElements());

	pv1 = cFreeList.Add();
	AssertSize(1, cFreeList.GetNumAllocatedChunks());
	AssertSize(1, cFreeList.NumElements());

	pv2 = cFreeList.Add();
	pv3 = cFreeList.Add();
	pv4 = cFreeList.Add();
	pv5 = cFreeList.Add();
	AssertSize(1, cFreeList.GetNumAllocatedChunks());
	AssertSize(5, cFreeList.NumElements());
	AssertIteration(&cFreeList, pv1, pv2, pv3, pv4, pv5, NULL);

	cFreeList.Remove(pv2);
	AssertSize(1, cFreeList.GetNumAllocatedChunks());
	AssertSize(4, cFreeList.NumElements());
	psNode0 = cFreeList.GetNode(0);
	pv2 = cFreeList.GetElement(psNode0, 1);
	AssertNull(pv2);
	AssertIteration(&cFreeList, pv1, pv3, pv4, pv5, NULL);

	cFreeList.Remove(pv1);
	AssertSize(1, cFreeList.GetNumAllocatedChunks());
	AssertSize(3, cFreeList.NumElements());
	psNode1 = cFreeList.GetNode(0);
	AssertPointer(psNode1, psNode0);
	AssertIteration(&cFreeList, pv3, pv4, pv5, NULL);

	pv6 = cFreeList.Add();
	AssertSize(1, cFreeList.GetNumAllocatedChunks());
	AssertSize(4, cFreeList.NumElements());
	AssertIteration(&cFreeList, pv6, pv3, pv4, pv5, NULL);

	pv7 = cFreeList.Add();
	pv8 = cFreeList.Add();
	pv9 = cFreeList.Add();
	pv1 = cFreeList.Add();
	AssertSize(1, cFreeList.GetNumAllocatedChunks());
	AssertSize(8, cFreeList.NumElements());
	AssertIteration(&cFreeList, pv6, pv7, pv3, pv4, pv5, pv8, pv9, pv1, NULL);

	pv2 = cFreeList.Add();
	AssertSize(2, cFreeList.GetNumAllocatedChunks());
	AssertSize(9, cFreeList.NumElements());
	psNode1 = cFreeList.GetNode(1);
	AssertFalse(psNode0 == psNode1);  //Make sure the "freed" node is reused.
	AssertIteration(&cFreeList, pv6, pv7, pv3, pv4, pv5, pv8, pv9, pv1, pv2, NULL);

	cFreeList.Remove(pv2);
	AssertSize(1, cFreeList.GetNumAllocatedChunks());
	AssertSize(8, cFreeList.NumElements());
	AssertIteration(&cFreeList, pv6, pv7, pv3, pv4, pv5, pv8, pv9, pv1, NULL);

	pv2 = cFreeList.Add();
	AssertSize(2, cFreeList.GetNumAllocatedChunks());
	AssertSize(9, cFreeList.NumElements());
	psNode2 = cFreeList.GetNode(1);
	AssertPointer(psNode1, psNode2);  //Make sure the "freed" node is reused.
	AssertIteration(&cFreeList, pv6, pv7, pv3, pv4, pv5, pv8, pv9, pv1, pv2, NULL);

	cFreeList.Kill();
}


typedef CArrayTemplate<CFreeList>	CArrayFreeList;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFreeListAlignment(void)
{
	CArrayFreeList	cArray;
	char			iAlignment;
	CFreeList*		pcFreeList;
	void*			pv;
	size			k;
	CFreeList		cFreeList;
	SFNode*			psNode;
	size			i;

	cArray.Init();

	for (iAlignment = 2; iAlignment <= 48; iAlignment++)
	{
		pcFreeList = cArray.Add();
		pcFreeList->Init(iAlignment, iAlignment);
		AssertSize((size)iAlignment, pcFreeList->GetElementStride());
		AssertSize((size)iAlignment, pcFreeList->GetElementSize());

		for (k = 0; k < 9; k++)
		{
			pv = pcFreeList->Add();
			AssertInt((int32)0, (int32)((ptr)pv % iAlignment));
			psNode = pcFreeList->FindNode(pv, false);
			AssertTrue(psNode->iOffset < iAlignment);
		}
	}

	for (i = 0; i < cArray.NumElements(); i++)
	{
		pcFreeList = cArray.Get(i);
		pcFreeList->Kill();
	}

	cArray.Kill();

	cFreeList.Init(10, 16);
	AssertSize(16, cFreeList.GetElementStride());
	AssertSize(10, cFreeList.GetElementSize());
	cFreeList.Kill();

	cFreeList.Init(20, 16);
	AssertSize(32, cFreeList.GetElementStride());
	AssertSize(20, cFreeList.GetElementSize());
	cFreeList.Kill();

	cFreeList.Init(1, 4);
	AssertSize(4, cFreeList.GetElementStride());
	cFreeList.Kill();

	cFreeList.Init(2, 4);
	AssertSize(4, cFreeList.GetElementStride());
	cFreeList.Kill();

	cFreeList.Init(3, 4);
	AssertSize(4, cFreeList.GetElementStride());
	cFreeList.Kill();

	cFreeList.Init(4, 4);
	AssertSize(4, cFreeList.GetElementStride());
	cFreeList.Kill();

	cFreeList.Init(5, 4);
	AssertSize(8, cFreeList.GetElementStride());
	cFreeList.Kill();

	cFreeList.Init(6, 4);
	AssertSize(8, cFreeList.GetElementStride());
	cFreeList.Kill();

	cFreeList.Init(7, 4);
	AssertSize(8, cFreeList.GetElementStride());
	cFreeList.Kill();

	cFreeList.Init(8, 4);
	AssertSize(8, cFreeList.GetElementStride());
	cFreeList.Kill();
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFreeListOffsetAlignment(void)
{
	CArrayFreeList	cArray;
	uint16			iElementSize;
	char			iOffset;
	CFreeList*		pcFreeList;
	void*			pv;
	size			i;
	char			iAlignment;

	cArray.Init();

	for (iAlignment = 2; iAlignment <= 6; iAlignment++)
	{
		for (iElementSize = 2; iElementSize <= 8; iElementSize++)
		{
			for (iOffset = -1; iOffset <= 7; iOffset++)
			{
				pcFreeList = cArray.Add();
				pcFreeList->Init(iElementSize, iAlignment, iOffset);

				for (i = 0; i < 5; i++)
				{
					pv = pcFreeList->Add();
					if (iOffset >= 0)
					{
						AssertInt(iOffset % iAlignment, (int)((ptr)pv % iAlignment));
					}
					else
					{
						AssertInt(iAlignment - (-iOffset % iAlignment), (int)((ptr)pv % iAlignment));
					}
				}
			}
		}
	}

	for (i = 0; i < cArray.NumElements(); i++)
	{
		pcFreeList = cArray.Get(i);
		pcFreeList->Kill();
	}

	cArray.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFreeListIteration()
{
	CFreeList			cFreeList;
	int					*pi;
	size				ui;
	SFreeListIterator	sIter;

	cFreeList.Init(sizeof(int));
	
	for (ui = 0; ui < 10000; ui++)
	{
		pi = (int*)cFreeList.Add();
		*pi = (int)ui;
	}

	ui = 0;
	pi = (int*)cFreeList.StartIteration(&sIter);
	
	while (pi)
	{
		if (*pi != (int)ui)
		{
			AssertSize((size)*pi, ui);
			break;
		}
		ui++;

		pi = (int*)cFreeList.Iterate(&sIter);
	}
	AssertSize(10000, ui);

	AssertSize(10000, cFreeList.NumElements());
	AssertSize(46, cFreeList.NumNodes())

	cFreeList.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFreeListRemoveDuringIteration1()
{
	CFreeList			cFreeList;
	int*				pi;
	size				ui;
	SFreeListIterator	sIter;

	cFreeList.Init(sizeof(int));

	for (ui = 0; ui < 500; ui++)
	{
		pi = (int*)cFreeList.Add();
		*pi = (int)ui;
	}

	ui = 0;
	pi = (int*)cFreeList.StartIteration(&sIter);

	while (pi)
	{
		AssertSize(500 - ui, cFreeList.NumElements());
		cFreeList.RemoveDuringIteration(&sIter);
		ui++;

		pi = (int*)cFreeList.Iterate(&sIter);
	}
	AssertFalse(cFreeList.HasElements());

	cFreeList.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFreeListRemoveDuringIteration2()
{
	CFreeList			cFreeList;
	int*				pi;
	size				ui;
	SFreeListIterator	sIter;

	cFreeList.Init(sizeof(int));

	for (ui = 0; ui < 500; ui++)
	{
		pi = (int*)cFreeList.Add();
		*pi = (int)ui;
	}

	//All but the first are removed: stepping back from the start of a node goes on into the node before it.
	AssertInt(0, *(int*)cFreeList.StartIteration(&sIter));
	ui = 1;
	pi = (int*)cFreeList.Iterate(&sIter);

	while (pi)
	{
		AssertInt((int)ui, *pi);
		AssertSize(501 - ui, cFreeList.NumElements());
		cFreeList.RemoveDuringIteration(&sIter);
		ui++;

		pi = (int*)cFreeList.Iterate(&sIter);
	}
	AssertSize(500, ui);
	AssertSize(1, cFreeList.NumElements());

	pi = (int*)cFreeList.StartIteration(&sIter);
	AssertNotNull(pi);
	AssertInt(0, *pi);
	AssertNull(cFreeList.Iterate(&sIter));

	cFreeList.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFreeListRemoveDuringIteration3()
{
	CFreeList			cFreeList;
	int* pi;
	size				ui;
	SFreeListIterator	sIter;

	cFreeList.Init(sizeof(int));

	for (ui = 0; ui < 500; ui++)
	{
		pi = (int*)cFreeList.Add();
		*pi = (int)ui;
	}

	ui = 0;
	pi = (int*)cFreeList.StartIteration(&sIter);
	for (ui = 0; ui < 7; ui++)
	{
		pi = (int*)cFreeList.Iterate(&sIter);
	}

	while (pi)
	{
		AssertInt((int)ui, *pi);
		AssertSize(507 - ui, cFreeList.NumElements());
		cFreeList.RemoveDuringIteration(&sIter);
		ui++;

		pi = (int*)cFreeList.Iterate(&sIter);
	}
	AssertSize(500, ui);
	AssertSize(7, cFreeList.NumElements());

	ui = 0;
	pi = (int*)cFreeList.StartIteration(&sIter);
	while (pi)
	{
		AssertInt((int)ui, *pi);
		ui++;
		pi = (int*)cFreeList.Iterate(&sIter);
	}
	AssertSize(7, ui);

	cFreeList.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Elements big enough for a node of them to pass 64KB are each in their
// own place, and are found again.
//
//////////////////////////////////////////////////////////////////////////
void TestFreeListLargeNodes(void)
{
	CFreeList	cFreeList;
	uint16*		apuiElements[400];
	size		i;
	size		uiWrong;

	cFreeList.Init(600);
	for (i = 0; i < 400; i++)
	{
		apuiElements[i] = (uint16*)cFreeList.Add();
		memset(apuiElements[i], 0, 600);
		*apuiElements[i] = (uint16)i;
	}
	uiWrong = 0;
	for (i = 0; i < 400; i++)
	{
		uiWrong += (*apuiElements[i] != (uint16)i) ? 1 : 0;
	}
	AssertSize(0, uiWrong);
	for (i = 0; i < 400; i += 2)
	{
		uiWrong += cFreeList.Remove(apuiElements[i]) ? 0 : 1;
	}
	AssertSize(0, uiWrong);
	AssertSize(200, cFreeList.NumElements());
	cFreeList.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Elements and alignments too large for what a free list keeps them in.
//
//////////////////////////////////////////////////////////////////////////
void TestFreeListSizeLimits(void)
{
	CFreeList		cFreeList;
	SLogConfig		sLogConfig;
	void*			pv;

	sLogConfig = gcLogger.SetSilent();

	//An alignment kept in 8 bits: 256 was 0, and divided by.
	cFreeList.Init(8, 256);
	AssertNull(cFreeList.Add());
	AssertSize(0, cFreeList.NumElements());
	cFreeList.Kill();
	cFreeList.Init(8, 0);
	AssertNull(cFreeList.Add());
	cFreeList.Kill();

	//65533 bytes to a multiple of 4 is 65536: a stride kept in 16 bits as 0.
	cFreeList.Init(65533, 4);
	AssertNull(cFreeList.Add());
	cFreeList.Kill();
#ifndef SIZE_16
	cFreeList.Init((size)65536 + 10, 4);
	AssertNull(cFreeList.Add());
	cFreeList.Kill();
#endif
	gcLogger.SetConfig(&sLogConfig);

	//The largest alignment.
	cFreeList.Init(8, FREE_LIST_MAX_ALIGNMENT);
	pv = cFreeList.Add();
	AssertNotNull(pv);
	AssertInt(0, (int)((ptr)pv % FREE_LIST_MAX_ALIGNMENT));
	AssertTrue(cFreeList.Remove(pv));
	cFreeList.Kill();

	//An element larger than a slab has room for.
	cFreeList.Init(65532, 4, 0, true);
	AssertNull(cFreeList.Add());
	AssertSize(0, cFreeList.NumNodes());
	cFreeList.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFreeList(void)
{
	BeginTests();

	TestFreeListSizeof();
	TestFreeListAllocation();
	TestFreeListAlignment();
	TestFreeListOffsetAlignment();
	TestFreeListIteration();
	TestFreeListRemoveDuringIteration1();
	TestFreeListRemoveDuringIteration2();
	TestFreeListRemoveDuringIteration3();
	TestFreeListLargeNodes();
	TestFreeListSizeLimits();

	TestStatistics();
}
