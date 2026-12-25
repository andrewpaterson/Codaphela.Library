#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MapIntInt.h"
#include "BaseLib/MapIntString.h"
#include "BaseLib/MapPrimitiveTemplate.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileBasic.h"
#include "TestLib/Assert.h"


class CTestMapIntInt : public CMapIntInt
{
public:
	void InsertHoldingIntoSorted(void)
	{
		return CMapIntInt::InsertHoldingIntoSorted();
	}


	bool GetInSorted(int iIndex, void** ppvKey, void** ppvData)
	{
		return CMapIntInt::GetInSorted(iIndex, ppvKey, ppvData);
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapIntTemplate(void)
{
	CMapIntTemplate<double>	cMap;

	double	d;
	double	e;
	int		i;

	cMap.Init(true);

	d = 1.0; cMap.Put((int)d, &d);
	d = 2.0; cMap.Put((int)d, &d);
	d = 3.0; cMap.Put((int)d, &d);
	d = 4.0; cMap.Put((int)d, &d);
	d = -1.0; cMap.Put((int)d, &d);
	d = -2.0; cMap.Put((int)d, &d);
	d = -3.0; cMap.Put((int)d, &d);
	d = -4.0; cMap.Put((int)d, &d);
	d = 0.0; cMap.Put((int)d, &d);
	AssertSize(9, cMap.NumElements());

	AssertNull(cMap.Get(-5));
	e = -4.0; d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	e = -3.0; d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	e = -2.0; d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	e = -1.0; d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	e = 0.0; d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	e = 1.0; d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	e = 2.0; d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	e = 3.0; d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	e = 4.0; d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	e = 1.0; d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	e = 1.0; d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	AssertNull(cMap.Get(5));

	i = -4;
	AssertTrue(cMap.Remove(i));
	AssertSize(8, cMap.NumElements());
	AssertNull(cMap.Get(i));
	e = -3.0; 
	d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	AssertFalse(cMap.Remove(i));

	i = -3;
	AssertTrue(cMap.Remove(i));
	AssertSize(7, cMap.NumElements());
	AssertNull(cMap.Get(i));
	e = -2.0; 
	d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	AssertFalse(cMap.Remove(i));

	i = 3;
	AssertTrue(cMap.Remove(i));
	AssertSize(6, cMap.NumElements());
	AssertNull(cMap.Get(i));
	e = 4.0; 
	d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	AssertFalse(cMap.Remove(i));

	i = 0;
	AssertTrue(cMap.Remove(i));
	AssertSize(5, cMap.NumElements());
	AssertNull(cMap.Get(i));
	e = 4.0; 
	d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	i = 0;
	AssertFalse(cMap.Remove(i));

	i = 1;
	AssertTrue(cMap.Remove(i));
	AssertSize(4, cMap.NumElements());
	AssertNull(cMap.Get(i));
	e = -2.0; 
	d = *cMap.Get((int)e);
	AssertDouble(e, d, 2);
	AssertFalse(cMap.Remove(i));

	AssertTrue(cMap.Remove(-2));
	AssertTrue(cMap.Remove(-1));
	AssertTrue(cMap.Remove(4));
	AssertSize(1, cMap.NumElements());
	AssertTrue(cMap.Remove(2));
	AssertSize(0, cMap.NumElements());
	AssertFalse(cMap.Remove(2));

	cMap.Kill();
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapIntInt(void)
{
	CTestMapIntInt	cMap;
	int				iResult;
	int*			piKey;
	int*			piValue;

	cMap.Init(true);

	cMap.Put(5, 15);
	cMap.Put(7, 17);

	iResult = *cMap.Get(5);
	AssertInt(15, iResult);

	cMap.Put(3, 13);
	AssertSize(3, cMap.NumElements());

	iResult = *cMap.Get(5);
	AssertInt(15, iResult);
	iResult = *cMap.Get(3);
	AssertInt(13, iResult);
	iResult = *cMap.Get(7);
	AssertInt(17, iResult);
	AssertNull(cMap.Get(1));

	AssertSize(0, cMap.GetArray()->GetSortedSize());
	AssertSize(3, cMap.GetArray()->GetHoldingSize());
	AssertSize(sizeof(int), (*(SMNode**)cMap.GetArray()->GetInHolding(0, 0))->iKeySize);

	cMap.InsertHoldingIntoSorted();
	cMap.GetInSorted(0, (void**)&piKey, (void**)&piValue);
	AssertInt(3, *piKey);
	AssertInt(13, *piValue);

	cMap.GetInSorted(1, (void**)&piKey, (void**)&piValue);
	AssertInt(5, *piKey);
	AssertInt(15, *piValue);

	cMap.GetInSorted(2, (void**)&piKey, (void**)&piValue);
	AssertInt(7, *piKey);
	AssertInt(17, *piValue);

	cMap.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapIntString(void)
{
	CMapIntString	cMap;

	cMap.Init();
	AssertSize(0, cMap.NumElements());
	AssertNull(cMap.Get(1));

	AssertTrue(cMap.Put(3, "Three"));
	AssertTrue(cMap.Put(-1, "Minus one"));
	AssertTrue(cMap.Put(7, ""));
	AssertSize(3, cMap.NumElements());
	AssertString("Three", cMap.Get(3));
	AssertString("Minus one", cMap.Get(-1));
	AssertString("", cMap.Get(7));
	AssertNull(cMap.Get(4));
	AssertTrue(cMap.HasKey(-1));
	AssertFalse(cMap.HasKey(4));

	//Overwriting replaces the text with a copy of the new one, longer or shorter.
	AssertTrue(cMap.Put(3, "Three, and a good deal longer than before"));
	AssertSize(3, cMap.NumElements());
	AssertString("Three, and a good deal longer than before", cMap.Get(3));
	AssertTrue(cMap.Put(3, "3"));
	AssertSize(3, cMap.NumElements());
	AssertString("3", cMap.Get(3));
	AssertString("Minus one", cMap.Get(-1));
	AssertString("", cMap.Get(7));

	AssertTrue(cMap.Remove(-1));
	AssertSize(2, cMap.NumElements());
	AssertNull(cMap.Get(-1));
	AssertFalse(cMap.Remove(-1));
	AssertString("3", cMap.Get(3));

	cMap.Kill();
}


struct STestMapPrimitiveValue
{
	int32	iA;
	int64	lliB;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapPrimitiveTemplate(void)
{
	CMapPrimitiveTemplate<uint16, STestMapPrimitiveValue>	cMap;
	STestMapPrimitiveValue									sValue;
	STestMapPrimitiveValue*									psValue;

	cMap.Init(true);
	AssertSize(0, cMap.NumElements());
	AssertNull(cMap.Get(10));
	AssertFalse(cMap.HasKey(10));

	sValue.iA = 1;
	sValue.lliB = 1000000000000LL;
	AssertTrue(cMap.Put(10, &sValue));

	psValue = cMap.Put(0xFFFF);
	AssertNotNull(psValue);
	psValue->iA = 2;
	psValue->lliB = -2;

	sValue.iA = 3;
	sValue.lliB = 3;
	AssertTrue(cMap.Put(0x0100, &sValue));
	AssertSize(3, cMap.NumElements());

	psValue = cMap.Get(10);
	AssertNotNull(psValue);
	AssertInt(1, psValue->iA);
	AssertLong(1000000000000LL, psValue->lliB);
	psValue = cMap.Get(0xFFFF);
	AssertNotNull(psValue);
	AssertInt(2, psValue->iA);
	AssertLong(-2, psValue->lliB);
	psValue = cMap.Get(0x0100);
	AssertNotNull(psValue);
	AssertInt(3, psValue->iA);
	AssertNull(cMap.Get(0x0001));
	AssertTrue(cMap.HasKey(0xFFFF));

	//The key is its value's bytes, so 0x0100 and 0x0001 are different keys.
	sValue.iA = 4;
	sValue.lliB = 4;
	AssertTrue(cMap.Put(0x0001, &sValue));
	AssertSize(4, cMap.NumElements());
	AssertInt(3, cMap.Get(0x0100)->iA);
	AssertInt(4, cMap.Get(0x0001)->iA);

	//Overwriting a key keeps one entry with the new value.
	sValue.iA = 5;
	AssertTrue(cMap.Put(10, &sValue));
	AssertSize(4, cMap.NumElements());
	AssertInt(5, cMap.Get(10)->iA);

	AssertTrue(cMap.Remove(0xFFFF));
	AssertFalse(cMap.HasKey(0xFFFF));
	AssertFalse(cMap.Remove(0xFFFF));
	AssertSize(3, cMap.NumElements());

	cMap.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A map written and read back finds its keys, and a key put after the
// read goes in its place: the map read compares its keys as it was made
// to.
//
//////////////////////////////////////////////////////////////////////////
void TestMapIntReadWrite(void)
{
	CMapIntTemplate<int>	cMap;
	CMapIntTemplate<int>	cMapIn;
	CFileBasic				cFile;
	int						i;
	int						iData;

	cMap.Init(true);
	for (i = -3; i <= 3; i++)
	{
		iData = i * 100 + 7;
		cMap.Put(i, &iData);
	}

	cFile.Init(MemoryFile());
	cFile.Open(EFM_Write_Create);
	AssertTrue(cMap.Write(&cFile));
	cMap.Kill();
	cFile.Close();

	cFile.Open(EFM_Read);
	AssertTrue(cMapIn.Read(&cFile));
	cFile.Close();
	cFile.Kill();

	AssertSize(7, cMapIn.NumElements());
	for (i = -3; i <= 3; i++)
	{
		AssertNotNull(cMapIn.Get(i));
		if (cMapIn.Get(i) != NULL)
		{
			AssertInt(i * 100 + 7, *cMapIn.Get(i));
		}
	}
	AssertNull(cMapIn.Get(4));
	iData = 1007;
	cMapIn.Put(10, &iData);
	AssertSize(8, cMapIn.NumElements());
	AssertInt(1007, *cMapIn.Get(10));
	AssertInt(307, *cMapIn.Get(3));
	cMapIn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The texts are read back, not where they were, and a text the map itself holds
// may be put again.
//
//////////////////////////////////////////////////////////////////////////
void TestMapIntStringReadWrite(void)
{
	CMapIntString	cMap;
	CMapIntString	cMapIn;
	CFileBasic		cFile;
	SLogConfig		sLogConfig;
	SMapIterator	sIter;
	int*			piKey;
	char*			szValue;

	cMap.Init(false);
	AssertTrue(cMap.Put(3, "Three"));
	AssertTrue(cMap.Put(-1, "Minus one"));
	AssertTrue(cMap.Put(7, ""));
	AssertFalse(cMap.Put(8, NULL));
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cMap.Put(3, "Another three"));
	gcLogger.SetConfig(&sLogConfig);
	AssertString("Three", cMap.Get(3));

	cFile.Init(MemoryFile());
	cFile.Open(EFM_Write_Create);
	AssertTrue(cMap.Write(&cFile));
	cFile.Close();
	cMap.Kill();

	cFile.Open(EFM_Read);
	AssertTrue(cMapIn.Read(&cFile));
	cFile.Close();
	cFile.Kill();
	AssertSize(3, cMapIn.NumElements());
	AssertString("Three", cMapIn.Get(3));
	AssertString("Minus one", cMapIn.Get(-1));
	AssertString("", cMapIn.Get(7));
	AssertTrue(cMapIn.StartIteration(&sIter, (void**)&piKey, NULL, (void**)&szValue, NULL));
	AssertInt(-1, *piKey);
	AssertString("Minus one", szValue);

	AssertTrue(cMapIn.Put(4, "Four"));
	AssertTrue(cMapIn.Put(-1, cMapIn.Get(-1)));
	AssertString("Minus one", cMapIn.Get(-1));
	AssertTrue(cMapIn.Put(-1, &cMapIn.Get(-1)[6]));
	AssertString("one", cMapIn.Get(-1));
	AssertSize(4, cMapIn.NumElements());
	cMapIn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMapInt(void)
{
	BeginTests();
	MemoryInit();

	TestMapIntTemplate();
	TestMapIntInt();
	TestMapIntString();
	TestMapIntStringReadWrite();
	TestMapPrimitiveTemplate();
	TestMapIntReadWrite();

	MemoryKill();
	TestStatistics();
}

