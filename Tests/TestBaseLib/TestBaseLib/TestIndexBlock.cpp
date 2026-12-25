#include "BaseLib/IndexBlock.h"
#include "BaseLib/IndexTemplate.h"
#include "BaseLib/IndexMapAccess.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/StdRandom.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/LogString.h"
#include "BaseLib/LocalMallocatorConstructors.h"
#include "BaseLib/DataOrderers.h"
#include "BaseLib/IndexPrimitiveTemplate.h"
#include "BaseLib/IndexPrimitiveBlock.h"
#include "BaseLib/IndexStringBlock.h"
#include "BaseLib/IndexMapIterator.h"
#include "BaseLib/MemoryAllocator.h"
#include "BaseLib/Logger.h"
#include "BaseLib/FileBasic.h"
#include "TestLib/Words.h"
#include "TestLib/Assert.h"
#include "WordKey.h"


char	gszIndexBlockCallbackData[64];


class CTestIndexBlockDataFree : public CDataFree
{
protected:
	CIndexBlock*	mpcIndexBlock;

public:
	void	Init(CIndexBlock* pcIndexBlock);
	void	FreeData(void* pvData) override;
	void	Clear(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestIndexBlockDataFree::Init(CIndexBlock* pcIndexBlock)
{
	mpcIndexBlock = pcIndexBlock;
	Clear();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestIndexBlockDataFree::FreeData(void* pvData)
{
	SIndexBlockNode* psValue;

	psValue = (SIndexBlockNode*)pvData;
	Clear();
	strcpy(gszIndexBlockCallbackData, (char*)psValue->pvData);

	mpcIndexBlock->FreeData(pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestIndexBlockDataFree::Clear(void)
{
	memset(gszIndexBlockCallbackData, 0, 64);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool AddToIndexBlock(CIndexBlock* pcIndexBlock, const char* szKey, int64 lliData)
{
	size				iStrLen;

	iStrLen = strlen(szKey) + 1;
	return pcIndexBlock->Put((uint8*)szKey, iStrLen, &lliData, sizeof(int64));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool GetFromIndexBlock(CIndexBlock* pcIndexBlock, const char* szKey, int64** pplli, size* piSize)
{
	size				iStrLen;

	iStrLen = strlen(szKey) + 1;
	return pcIndexBlock->Get((uint8*)szKey, iStrLen, (void**)pplli, piSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertIndexBlock(CIndexBlock* pcIndexBlock, const char* szKey, int64 lliData)
{
	int64*	plli;
	size				iStrLen;

	plli = NULL;
	iStrLen = strlen(szKey) + 1;
	pcIndexBlock->Get((uint8*)szKey, iStrLen, (void**)&plli, NULL);
	AssertLong(lliData, *plli);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockGet(void)
{
	CIndexBlock		cIndexBlock;
	int64			llia[64];
	size			i;
	int64			lli;
	int64*			plli;
	size			iSize;

	lli = 0x886c857864030e05;
	for (i = 0; i < 64; i++)
	{
		llia[i] = lli;
		lli = ((lli + 0x336b265cfdd8a7a6) / 2) * 3;
	}

	cIndexBlock.Init();
	AddToIndexBlock(&cIndexBlock, "cocker", llia[0]);
	AddToIndexBlock(&cIndexBlock, "cock", llia[1]);
	AddToIndexBlock(&cIndexBlock, "cockerel", llia[2]);

	AssertSize(3, cIndexBlock.NumElements());
	AssertTrue(GetFromIndexBlock(&cIndexBlock, "cocker", &plli, &iSize));
	AssertLong(llia[0], *plli);
	AssertSize(sizeof(int64), iSize);

	AssertTrue(GetFromIndexBlock(&cIndexBlock, "cock", &plli, &iSize));
	AssertLong(llia[1], *plli);
	AssertSize(sizeof(int64), iSize);

	AssertTrue(GetFromIndexBlock(&cIndexBlock, "cockerel", &plli, &iSize));
	AssertLong(llia[2], *plli);

	AddToIndexBlock(&cIndexBlock, "vizard", llia[3]);
	AddToIndexBlock(&cIndexBlock, "visard", llia[4]);
	AddToIndexBlock(&cIndexBlock, "wizard", llia[5]);
	AssertTrue(GetFromIndexBlock(&cIndexBlock, "vizard", &plli, &iSize));
	AssertLong(llia[3], *plli);
	AssertTrue(GetFromIndexBlock(&cIndexBlock, "visard", &plli, &iSize));
	AssertLong(llia[4], *plli);
	AssertTrue(GetFromIndexBlock(&cIndexBlock, "wizard", &plli, &iSize));
	AssertLong(llia[5], *plli);

	AddToIndexBlock(&cIndexBlock, "repletion", llia[6]);
	AddToIndexBlock(&cIndexBlock, "ponderous", llia[7]);
	AddToIndexBlock(&cIndexBlock, "quondam", llia[8]);
	AddToIndexBlock(&cIndexBlock, "inimical", llia[9]);
	AddToIndexBlock(&cIndexBlock, "ignominy", llia[10]);
	AssertTrue(GetFromIndexBlock(&cIndexBlock, "inimical", &plli, &iSize));
	AssertLong(llia[9], *plli);
	AssertSize(sizeof(int64), iSize);
	AssertTrue(GetFromIndexBlock(&cIndexBlock, "cocker", &plli, &iSize));
	AssertLong(llia[0], *plli);
	AssertSize(sizeof(int64), iSize);

	AddToIndexBlock(&cIndexBlock, "voluble", llia[11]);
	AddToIndexBlock(&cIndexBlock, "intransigent", llia[12]);
	AddToIndexBlock(&cIndexBlock, "potentate", llia[13]);
	AddToIndexBlock(&cIndexBlock, "sophist", llia[14]);
	AddToIndexBlock(&cIndexBlock, "solicitous", llia[15]);
	AssertSize(16, cIndexBlock.NumElements());
	AssertTrue(GetFromIndexBlock(&cIndexBlock, "solicitous", &plli, &iSize));
	AssertLong(llia[15], *plli);
	AssertSize(sizeof(int64), iSize);
	AssertTrue(GetFromIndexBlock(&cIndexBlock, "cock", &plli, &iSize));
	AssertLong(llia[1], *plli);
	AssertSize(sizeof(int64), iSize);

	AddToIndexBlock(&cIndexBlock, "resplendent", llia[16]);
	AssertSize(17, cIndexBlock.NumElements());

	AssertIndexBlock(&cIndexBlock, "cocker", llia[0]);
	AssertIndexBlock(&cIndexBlock, "cock", llia[1]);
	AssertIndexBlock(&cIndexBlock, "cockerel", llia[2]);
	AssertIndexBlock(&cIndexBlock, "vizard", llia[3]);
	AssertIndexBlock(&cIndexBlock, "visard", llia[4]);
	AssertIndexBlock(&cIndexBlock, "wizard", llia[5]);
	AssertIndexBlock(&cIndexBlock, "voluble", llia[11]);
	AssertIndexBlock(&cIndexBlock, "intransigent", llia[12]);
	AssertIndexBlock(&cIndexBlock, "potentate", llia[13]);
	AssertIndexBlock(&cIndexBlock, "sophist", llia[14]);
	AssertIndexBlock(&cIndexBlock, "solicitous", llia[15]);
	AssertIndexBlock(&cIndexBlock, "repletion", llia[6]);
	AssertIndexBlock(&cIndexBlock, "ponderous", llia[7]);
	AssertIndexBlock(&cIndexBlock, "quondam", llia[8]);
	AssertIndexBlock(&cIndexBlock, "inimical", llia[9]);
	AssertIndexBlock(&cIndexBlock, "ignominy", llia[10]);
	AssertIndexBlock(&cIndexBlock, "resplendent", llia[16]);

	cIndexBlock.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockAddDuplicate(void)
{
	CIndexBlock		cIndexBlock;
	size			ia = 'a';
	size			ib = 'a';
	bool			bResult;
	size			iWorldLen;
	size			iHelloLen;

	iWorldLen = strlen("World");
	iHelloLen = strlen("Hello");

	cIndexBlock.Init();
	bResult = cIndexBlock.Put((uint8*)&ia, sizeof(size), "Hello", iHelloLen + 1);
	AssertTrue(bResult);
	AssertSize(1, cIndexBlock.NumElements());
	AssertString("Hello", (char*)cIndexBlock.Get((uint8*)&ia, sizeof(size)));

	bResult = cIndexBlock.Put((uint8*)&ib, sizeof(size), "World", iWorldLen + 1);
	AssertTrue(bResult);
	AssertSize(1, cIndexBlock.NumElements());
	AssertString("World", (char*)cIndexBlock.Get((uint8*)&ia, sizeof(size)));

	cIndexBlock.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockRemove(void)
{
	CIndexBlock		cIndexBlock;
	size			ia = 'a';
	size			ib = 'b';
	size			ic = 'c';
	bool			bResult;
	char*			szData;

	cIndexBlock.Init();
	AssertTrue(cIndexBlock.Put((uint8*)&ia, sizeof(size), "Hello", strlen("Hello") + 1));
	AssertTrue(cIndexBlock.Put((uint8*)&ib, sizeof(size), "World", strlen("World") + 1));
	AssertTrue(cIndexBlock.Put((uint8*)&ic, sizeof(size), "Rogue", strlen("Rogue") + 1));
	AssertSize(3, cIndexBlock.NumElements());

	cIndexBlock.Remove((uint8*)&ib, sizeof(size));
	AssertSize(2, cIndexBlock.NumElements());
	bResult = cIndexBlock.Get((uint8*)&ia, sizeof(size), (void**)&szData, NULL);
	AssertTrue(bResult);
	AssertString(szData, "Hello");
	bResult = cIndexBlock.Get((uint8*)&ic, sizeof(size), (void**)&szData, NULL);
	AssertTrue(bResult);
	AssertString(szData, "Rogue");
	bResult = cIndexBlock.Get((uint8*)&ib, sizeof(size), (void**)&szData, NULL);
	AssertFalse(bResult);

	cIndexBlock.Remove((uint8*)&ia, sizeof(size));
	AssertSize(1, cIndexBlock.NumElements());
	bResult = cIndexBlock.Get((uint8*)&ia, sizeof(size), (void**)&szData, NULL);
	AssertFalse(bResult);
	bResult = cIndexBlock.Get((uint8*)&ic, sizeof(size), (void**)&szData, NULL);
	AssertTrue(bResult);
	AssertString(szData, "Rogue");
	bResult = cIndexBlock.Get((uint8*)&ib, sizeof(size), (void**)&szData, NULL);
	AssertFalse(bResult);

	cIndexBlock.Remove((uint8*)&ic, sizeof(size));
	AssertSize(0, cIndexBlock.NumElements());
	bResult = cIndexBlock.Get((uint8*)&ia, sizeof(size), (void**)&szData, NULL);
	AssertFalse(bResult);
	bResult = cIndexBlock.Get((uint8*)&ic, sizeof(size), (void**)&szData, NULL);
	AssertFalse(bResult);
	bResult = cIndexBlock.Get((uint8*)&ib, sizeof(size), (void**)&szData, NULL);
	AssertFalse(bResult);

	cIndexBlock.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockReadWrite(void)
{
	CIndexMapAccess		cAccess;
	CIndexBlock			cIndex;
	CFileBasic			cFile;
	CIndexBlock			cIndexIn;
	bool				bResult;

	cIndex.Init();
	cAccess.Init(&cIndex);

	cAccess.PutStringString("ABC", "XYZ");
	cAccess.PutStringString("Collision", "Detection");
	cAccess.PutStringString("Retro", "Evolved");
	cAccess.PutStringString("Blame", "Canada");

	AssertString("XYZ", cAccess.GetStringString("ABC"));
	AssertString("Detection", cAccess.GetStringString("Collision"));
	AssertString("Evolved", cAccess.GetStringString("Retro"));
	AssertString("Canada", cAccess.GetStringString("Blame"));

	cFile.Init(MemoryFile());
	cFile.Open(EFM_Write_Create);
	bResult = cIndex.Write(&cFile);
	AssertTrue(bResult);

	cAccess.Kill();
	cIndex.Kill();

	cFile.Close();
	cFile.Open(EFM_Read);

	bResult = cIndexIn.Read(&cFile);
	AssertTrue(bResult);
	cAccess.Init(&cIndexIn);

	AssertString("XYZ", cAccess.GetStringString("ABC"));
	AssertString("Detection", cAccess.GetStringString("Collision"));
	AssertString("Evolved", cAccess.GetStringString("Retro"));
	AssertString("Canada", cAccess.GetStringString("Blame"));

	cAccess.Kill();
	cIndexIn.Kill();
	cFile.Close();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockIterate(void)
{
	CIndexMapAccess					cAccess;
	CIndexBlock						cIndex;
	CFileBasic						cFile;
	CIndexBlock						cIndexIn;
	SIndexTreeMemoryUnsafeIterator	sIter;
	char* pvData;
	size							uiDataSize;
	char							szKey[MAX_KEY_SIZE];
	size							uiKeySize;
	bool							bExists;

	cIndex.Init();
	cAccess.Init(&cIndex);

	cAccess.PutStringString("ABC", "XYZ");
	cAccess.PutStringString("Collision", "Detection");
	cAccess.PutStringString("Retro", "Evolved");
	cAccess.PutStringString("Blame", "Canada");

	cFile.Init(MemoryFile());
	cFile.Open(EFM_Write_Create);
	AssertTrue(cIndex.Write(&cFile));

	bExists = cIndex.StartIteration(&sIter, (void**)&pvData, &uiDataSize, szKey, &uiKeySize, MAX_KEY_SIZE);
	AssertTrue(bExists);
	AssertString("ABC", szKey);
	AssertString("XYZ", pvData);
	AssertSize(3, uiKeySize);
	AssertSize(4, uiDataSize);
	bExists = cIndex.Iterate(&sIter, (void**)&pvData, &uiDataSize, szKey, &uiKeySize, MAX_KEY_SIZE);
	AssertTrue(bExists);
	AssertString("Blame", szKey);
	AssertString("Canada", pvData);
	AssertSize(5, uiKeySize);
	AssertSize(7, uiDataSize);
	bExists = cIndex.Iterate(&sIter, (void**)&pvData, &uiDataSize, szKey, &uiKeySize, MAX_KEY_SIZE);
	AssertTrue(bExists);
	AssertString("Collision", szKey);
	AssertString("Detection", pvData);
	AssertSize(9, uiKeySize);
	AssertSize(10, uiDataSize);
	bExists = cIndex.Iterate(&sIter, (void**)&pvData, &uiDataSize, szKey, &uiKeySize, MAX_KEY_SIZE);
	AssertTrue(bExists);
	AssertString("Retro", szKey);
	AssertString("Evolved", pvData);
	AssertSize(5, uiKeySize);
	AssertSize(8, uiDataSize);
	bExists = cIndex.Iterate(&sIter, (void**)&pvData, &uiDataSize, szKey, &uiKeySize, MAX_KEY_SIZE);
	AssertFalse(bExists);

	cAccess.Kill();
	cIndex.Kill();

	cFile.Close();
	cFile.Open(EFM_Read);

	AssertTrue(cIndexIn.Read(&cFile));
	cAccess.Init(&cIndexIn);

	AssertTrue(cIndexIn.ValidateIndexTree());

	bExists = cIndexIn.StartIteration(&sIter, (void**)&pvData, &uiDataSize, szKey, &uiKeySize, MAX_KEY_SIZE);
	AssertTrue(bExists);
	AssertString("ABC", szKey);
	AssertString("XYZ", pvData);
	AssertSize(3, uiKeySize);
	AssertSize(4, uiDataSize);
	bExists = cIndexIn.Iterate(&sIter, (void**)&pvData, &uiDataSize, szKey, &uiKeySize, MAX_KEY_SIZE);
	AssertTrue(bExists);
	AssertString("Blame", szKey);
	AssertString("Canada", pvData);
	AssertSize(5, uiKeySize);
	AssertSize(7, uiDataSize);
	bExists = cIndexIn.Iterate(&sIter, (void**)&pvData, &uiDataSize, szKey, &uiKeySize, MAX_KEY_SIZE);
	AssertTrue(bExists);
	AssertString("Collision", szKey);
	AssertString("Detection", pvData);
	AssertSize(9, uiKeySize);
	AssertSize(10, uiDataSize);
	bExists = cIndexIn.Iterate(&sIter, (void**)&pvData, &uiDataSize, szKey, &uiKeySize, MAX_KEY_SIZE);
	AssertTrue(bExists);
	AssertString("Retro", szKey);
	AssertString("Evolved", pvData);
	AssertSize(5, uiKeySize);
	AssertSize(8, uiDataSize);
	bExists = cIndexIn.Iterate(&sIter, (void**)&pvData, &uiDataSize, szKey, &uiKeySize, MAX_KEY_SIZE);
	AssertFalse(bExists);

	cAccess.Kill();
	cIndexIn.Kill();
	cFile.Close();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockDataMemoryUnchanged(void)
{
	CIndexBlock			cIndex;
	CIndexMapAccess		cAccess;
	size					i;
	CRandom				cRandom;
	CArrayChars			aszWords;
	CChars				sz;
	char*				szData;
	char*				aszData[2048];
	bool				bFailed;

	WordsInit();

	cIndex.Init();
	cAccess.Init(&cIndex);

	cRandom.Init(2367849);
	aszWords.Init();
	GetCommonWords(&aszWords);

	for (i = 0; i < 2048; i++)
	{
		MakeKey(&cRandom, &aszWords, &sz);

		szData = cAccess.PutStringString(sz.Text(), SizeToString(i));
		aszData[i] = szData;

		sz.Kill();
	}
	cRandom.Kill();

	cRandom.Init(2367849);

	bFailed = false;
	for (i = 0; i < 2048; i++)
	{
		MakeKey(&cRandom, &aszWords, &sz);

		szData = cAccess.GetStringString(sz.Text());
		if (aszData[i] != szData)
		{
			bFailed = true;
		}
		sz.Kill();
	}

	AssertFalse(bFailed);

	cRandom.Kill();
	cAccess.Kill();
	cIndex.Kill();

	aszWords.Kill();
	WordsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockRemoveHalf(void)
{
	CIndexBlock			cIndex;
	CIndexMapAccess		cAccess;
	size					i;
	CRandom				cRandom;
	CArrayChars			aszWords;
	CChars				sz;
	char*				szData;
	char*				aszData[2048];
	bool				bResult;
	bool				bFailed;

	WordsInit();

	cIndex.Init();
	cAccess.Init(&cIndex);

	cRandom.Init(2367849);
	aszWords.Init();
	GetCommonWords(&aszWords);

	for (i = 0; i < 2048; i++)
	{
		MakeKey(&cRandom, &aszWords, &sz);

		szData = cAccess.PutStringString(sz.Text(), SizeToString(i));
		aszData[i] = szData;

		sz.Kill();
	}
	cRandom.Kill();

	cRandom.Init(2367849);
	bResult = true;
	for (i = 0; i < 2048; i++)
	{
		MakeKey(&cRandom, &aszWords, &sz);
		if (i % 2 == 1)
		{
			bResult &= cAccess.DeleteString(sz.Text());
		}
		sz.Kill();
	}

	AssertTrue(bResult);
	AssertSize(1024, cIndex.NumElements());
	cRandom.Kill();

	bFailed = false;
	cRandom.Init(2367849);
	for (i = 0; i < 2048; i++)
	{
		MakeKey(&cRandom, &aszWords, &sz);
		szData = cAccess.GetStringString(sz.Text());
		if (i % 2 == 0)
		{
			if (aszData[i] != szData)
			{
				bFailed = true;
			}
		}
		else
		{
			if (szData != NULL)
			{
				bFailed = true;
			}
		}
		sz.Kill();
	}
	AssertFalse(bFailed);
	cRandom.Kill();

	cAccess.Kill();
	cIndex.Kill();

	aszWords.Kill();
	WordsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockDataFree(void)
{
	CIndexBlock					cIndex;
	CIndexMapAccess				cAccess;
	CTestIndexBlockDataFree		cDataFree;

	cIndex.Init();
	cDataFree.Init(&cIndex);
	cIndex.SetDataFreeCallback(&cDataFree);
	cAccess.Init(&cIndex);

	cAccess.PutIntString(7, "Jimmy!");
	AssertString("", gszIndexBlockCallbackData);
	cAccess.DeleteInt(7);
	AssertString("Jimmy!", gszIndexBlockCallbackData);

	cDataFree.Clear();
	cAccess.PutIntString(7, "Jimmy's not gone.");
	AssertString("", gszIndexBlockCallbackData);
	cAccess.PutIntString(7, "Oh, never mind.");
	AssertString("Jimmy's not gone.", gszIndexBlockCallbackData);

	cDataFree.Clear();
	cAccess.PutIntString(7, "Jimmy is Back!!");
	AssertString("Oh, never mind.", gszIndexBlockCallbackData);

	cAccess.Kill();
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// CIndexPrimitiveTemplate's Put(key), Get(key, ppsData), DataSize and
// HasKey didn't compile (the key's address wasn't cast to uint8*), its
// iterators copied no key (a maximum key size of 0), and
// CIndexBlock::DataSize gave the size of the index's node, not the data's.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockPrimitiveTemplate(void)
{
	CIndexPrimitiveTemplate<int64, int>		cIndex;
	int*									piData;
	int										iData;
	SIndexTreeMemoryUnsafeIterator			sIter;
	int64									lliKey;
	bool									bExists;
	int64									lliSum;

	cIndex.Init();
	piData = cIndex.Put(7LL);
	AssertNotNull(piData);
	*piData = 70;
	iData = 30;
	AssertTrue(cIndex.Put(3LL, &iData));
	AssertSize(2, cIndex.NumElements());

	AssertInt(70, *cIndex.Get(7LL));
	AssertTrue(cIndex.Get(3LL, &piData));
	AssertInt(30, *piData);
	AssertNull(cIndex.Get(5LL));
	AssertTrue(cIndex.HasKey(7LL));
	AssertSize(sizeof(int), cIndex.DataSize(7LL));

	lliSum = 0;
	bExists = cIndex.StartIteration(&sIter, &piData, &lliKey);
	while (bExists)
	{
		lliSum += lliKey * *piData;
		bExists = cIndex.Iterate(&sIter, &piData, &lliKey);
	}
	AssertLong(7 * 70 + 3 * 30, lliSum);

	AssertTrue(cIndex.Remove(7LL));
	AssertFalse(cIndex.HasKey(7LL));
	AssertSize(1, cIndex.NumElements());
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockPrimitiveBlock(void)
{
	CIndexPrimitiveBlock<int32>			cIndex;
	char*								szData;
	size								uiDataSize;
	SIndexTreeMemoryUnsafeIterator		sIter;
	int32								iKey;
	bool								bExists;
	int32								iKeySum;
	size								uiDataSizeSum;

	cIndex.Init();
	AssertSize(0, cIndex.NumElements());
	AssertNull(cIndex.Get(1));
	AssertFalse(cIndex.HasKey(1));

	//Each key's data has its own size.
	AssertTrue(cIndex.Put(1, (void*)"One", 4));
	AssertTrue(cIndex.Put(-20, (void*)"Minus twenty", 13));
	szData = (char*)cIndex.Put(300, 6);
	AssertNotNull(szData);
	memcpy(szData, "Three", 6);
	AssertSize(3, cIndex.NumElements());

	AssertString("One", (char*)cIndex.Get(1));
	AssertTrue(cIndex.Get(-20, (void**)&szData, &uiDataSize));
	AssertString("Minus twenty", szData);
	AssertSize(13, uiDataSize);
	AssertString("Three", (char*)cIndex.Get(300));
	AssertSize(6, cIndex.DataSize(300));
	AssertNull(cIndex.Get(2));
	AssertFalse(cIndex.Get(2, (void**)&szData, &uiDataSize));
	AssertTrue(cIndex.HasKey(-20));

	//A key put again takes the new data and its size.
	AssertTrue(cIndex.Put(1, (void*)"Uno, again", 11));
	AssertSize(3, cIndex.NumElements());
	AssertString("Uno, again", (char*)cIndex.Get(1));
	AssertSize(11, cIndex.DataSize(1));

	iKeySum = 0;
	uiDataSizeSum = 0;
	bExists = cIndex.StartIteration(&sIter, (void**)&szData, &uiDataSize, &iKey);
	while (bExists)
	{
		iKeySum += iKey;
		uiDataSizeSum += uiDataSize;
		AssertString((char*)cIndex.Get(iKey), szData);
		bExists = cIndex.Iterate(&sIter, (void**)&szData, &uiDataSize, &iKey);
	}
	AssertInt(1 - 20 + 300, iKeySum);
	AssertSize(11 + 13 + 6, uiDataSizeSum);

	AssertTrue(cIndex.Remove(-20));
	AssertFalse(cIndex.HasKey(-20));
	AssertFalse(cIndex.Remove(-20));
	AssertSize(2, cIndex.NumElements());
	AssertString("Three", (char*)cIndex.Get(300));

	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockStringBlock(void)
{
	CIndexStringBlock	cIndex;
	char*				szData;
	size				uiDataSize;
	char				szKey[] = "Interstellar";
	char				szLongKey[] = "Interstellar travel";

	cIndex.Init();
	AssertSize(0, cIndex.NumElements());
	AssertNull(cIndex.Get("Inter"));

	AssertTrue(cIndex.Put("Inter", (void*)"Between", 8));
	AssertTrue(cIndex.Put("Interstellar", (void*)"Between stars", 14));
	szData = (char*)cIndex.Put("Intra", 7);
	AssertNotNull(szData);
	memcpy(szData, "Within", 7);
	AssertSize(3, cIndex.NumElements());

	AssertString("Between", (char*)cIndex.Get("Inter"));
	AssertString("Between stars", (char*)cIndex.Get("Interstellar"));
	AssertTrue(cIndex.Get("Intra", (void**)&szData, &uiDataSize));
	AssertString("Within", szData);
	AssertSize(7, uiDataSize);
	AssertNull(cIndex.Get("Int"));
	AssertNull(cIndex.Get("Interstellar travel"));
	AssertTrue(cIndex.HasKey("Intra"));
	AssertFalse(cIndex.HasKey("Intr"));

	//The last character, inclusive, ends the key before the string's end.
	AssertString("Between", (char*)cIndex.Get(szKey, &szKey[4]));
	AssertTrue(cIndex.HasKey(szKey, &szKey[4]));
	AssertFalse(cIndex.HasKey(szKey, &szKey[5]));

	//The longest key that starts the text given.
	AssertString("Between stars", (char*)cIndex.GetLongestPartial(szLongKey));
	AssertString("Between", (char*)cIndex.GetLongestPartial("Interplanetary"));
	AssertTrue(cIndex.GetLongestPartial(szLongKey, (void**)&szData, &uiDataSize));
	AssertString("Between stars", szData);
	AssertSize(14, uiDataSize);
	AssertString("Between", (char*)cIndex.GetLongestPartial(szLongKey, &szLongKey[8]));
	AssertNull(cIndex.GetLongestPartial("Outer"));

	AssertTrue(cIndex.Remove(szKey, &szKey[4]));
	AssertFalse(cIndex.HasKey("Inter"));
	AssertString("Between stars", (char*)cIndex.Get("Interstellar"));
	AssertString("Between stars", (char*)cIndex.GetLongestPartial(szLongKey));
	AssertNull(cIndex.GetLongestPartial("Interplanetary"));
	AssertSize(2, cIndex.NumElements());

	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockMapIterator(void)
{
	CIndexBlock			cIndex;
	CIndexMapAccess		cAccess;
	CIndexMapIterator	cIter;
	CMapIterator*		pcIter;
	char*				szData;
	size				uiDataSize;
	size				uiKeySize;
	char				acKey[64];

	cIndex.Init();
	cAccess.Init(&cIndex);

	cIter.Init(&cIndex);
	AssertNull(cIter.Iterate());
	cIter.Kill();

	cAccess.PutStringString("Retro", "Evolved");
	cAccess.PutStringString("ABC", "XYZ");
	cAccess.PutStringString("Blame", "Canada");

	//The index's order, each key copied into the room given and its size returned.
	cIter.Init(&cIndex);
	memset(acKey, 0, 64);
	szData = (char*)cIter.Iterate(&uiDataSize, acKey, &uiKeySize, 64);
	AssertString("XYZ", szData);
	AssertSize(4, uiDataSize);
	AssertSize(3, uiKeySize);
	AssertString("ABC", acKey);
	memset(acKey, 0, 64);
	szData = (char*)cIter.Iterate(&uiDataSize, acKey, &uiKeySize, 64);
	AssertString("Canada", szData);
	AssertSize(5, uiKeySize);
	AssertString("Blame", acKey);
	memset(acKey, 0, 64);
	szData = (char*)cIter.Iterate(&uiDataSize, acKey, &uiKeySize, 64);
	AssertString("Evolved", szData);
	AssertString("Retro", acKey);
	AssertNull(cIter.Iterate());
	cIter.Kill();

	//Made by the index's access, and used as a CMapIterator.
	pcIter = cAccess.CreateIterator();
	AssertNotNull(pcIter);
	AssertString("XYZ", (char*)pcIter->Iterate());
	AssertString("Canada", (char*)pcIter->Iterate());
	AssertString("Evolved", (char*)pcIter->Iterate());
	AssertNull(pcIter->Iterate());
	cAccess.FreeIterator(pcIter);

	cAccess.Kill();
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A value's size isn't held to what a tree's node may hold: what is written is read back.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockReadWriteSizes(void)
{
	CIndexBlock		cIndex;
	CFileBasic		cFile;
	size			auiSizes[4] = { 0, 1, 8192, 8193 };
	uint8*			puiData;
	void*			pvData;
	size			uiDataSize;
	size			i;
	uint8			uiKey;

	puiData = (uint8*)malloc(8193);
	for (i = 0; i < 8193; i++)
	{
		puiData[i] = (uint8)(i * 7);
	}

	cIndex.Init();
	for (i = 0; i < 4; i++)
	{
		uiKey = (uint8)i;
		AssertTrue(cIndex.Put(&uiKey, 1, puiData, auiSizes[i]));
	}
	cFile.Init(MemoryFile());
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(cIndex.Write(&cFile));
	cIndex.Kill();

	AssertTrue(cFile.Seek(0, EFSO_SET));
	AssertTrue(cIndex.Read(&cFile));
	AssertSize(4, cIndex.NumElements());
	for (i = 0; i < 4; i++)
	{
		uiKey = (uint8)i;
		AssertTrue(cIndex.Get(&uiKey, 1, &pvData, &uiDataSize));
		AssertSize(auiSizes[i], uiDataSize);
		AssertMemory(puiData, pvData, auiSizes[i]);
	}
	cIndex.Kill();
	AssertTrue(cFile.Close());
	cFile.Kill();
	free(puiData);
}


//////////////////////////////////////////////////////////////////////////
//
// A key the tree can't have is refused, and its block freed.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockPutRefused(void)
{
	CMemoryAllocator	cAllocator;
	CIndexBlock			cIndex;
	SLogConfig			sLogConfig;
	uint8*				puiKey;

	cAllocator.Init();
	cIndex.Init(LifeLocal<CMallocator>(&cAllocator));
	puiKey = (uint8*)calloc(1, MAX_KEY_SIZE + 1);

	sLogConfig = gcLogger.SetSilent();
	AssertNull(cIndex.Put(puiKey, 0, 100));
	AssertNull(cIndex.Put(puiKey, MAX_KEY_SIZE + 1, 100));
	AssertFalse(cIndex.Put(puiKey, 0, "Data", 5));
	gcLogger.SetConfig(&sLogConfig);
	AssertSize(0, cIndex.NumElements());

	AssertTrue(cIndex.Put(puiKey, 1, "Data", 5));
	AssertSize(1, cIndex.NumElements());
	cIndex.Kill();
	AssertSize(0, (size)cAllocator.GetMemory()->NumElements());

	free(puiKey);
	cAllocator.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An index made without a config writes its values, and frees them.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockNullConfig(void)
{
	CIndexBlock		cIndex;
	CFileBasic		cFile;

	cIndex.Init((CIndexTreeConfig*)NULL);
	AssertTrue(AddToIndexBlock(&cIndex, "Key", 0x1122334455667788LL));
	cFile.Init(MemoryFile());
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(cIndex.Write(&cFile));
	cIndex.Kill();

	AssertTrue(cFile.Seek(0, EFSO_SET));
	AssertTrue(cIndex.Read(&cFile));
	AssertSize(sizeof(int64), cIndex.DataSize((uint8*)"Key", 4));
	AssertLong(0x1122334455667788LL, *((int64*)cIndex.Get((uint8*)"Key", 4)));
	cIndex.Kill();
	AssertTrue(cFile.Close());
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Both forms of Get find a value where it is in the index.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlockTemplateGet(void)
{
	CIndexTemplate<int32>	cIndex;
	int32					iValue;
	int32*					piValue;

	cIndex.Init();
	iValue = 77;
	AssertTrue(cIndex.Put((uint8*)"Key", 3, &iValue));
	AssertTrue(cIndex.Get((uint8*)"Key", 3, &piValue));
	AssertInt(77, *piValue);
	AssertPointer(cIndex.Get((uint8*)"Key", 3), piValue);
	AssertFalse(cIndex.Get((uint8*)"Kez", 3, &piValue));
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexBlock(void)
{
	BeginTests();
	MemoryInit();
	LocalMallocatorsInit(&gcConstructors, &gcMallocators);
	DataOrderersInit(&gcConstructors, &gcDataOrderers);

	TestIndexBlockGet();
	TestIndexBlockAddDuplicate();
	TestIndexBlockRemove();
	TestIndexBlockReadWrite();
	TestIndexBlockDataMemoryUnchanged();
	TestIndexBlockRemoveHalf();
	TestIndexBlockDataFree();
	TestIndexBlockIterate();
	TestIndexBlockPrimitiveTemplate();
	TestIndexBlockPrimitiveBlock();
	TestIndexBlockStringBlock();
	TestIndexBlockMapIterator();
	TestIndexBlockReadWriteSizes();
	TestIndexBlockPutRefused();
	TestIndexBlockNullConfig();
	TestIndexBlockTemplateGet();

	DataOrderersKill();
	MemoryKill();
	TestStatistics();
}

