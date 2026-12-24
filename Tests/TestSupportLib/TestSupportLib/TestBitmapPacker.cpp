#include "BaseLib/StdRandom.h"
#include "SupportLib/BitmapPacker.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// Bits set and read, 32 of them from any bit (across two words), counted,
// grown (one bit is nine, a bit wider all round) and turned a quarter
// anticlockwise (an L's foot, along the bottom, goes up its right).
//
//////////////////////////////////////////////////////////////////////////
void TestBitmapPackerBitRows(void)
{
	CBitRows	cBits;
	CBitRows	cGrown;
	CBitRows	cTurned;
	int			x;

	cBits.Init(40, 3);
	AssertInt(2, cBits.miWords);
	for (x = 30; x < 36; x++)
	{
		cBits.Set(x, 1);
	}
	AssertTrue(cBits.Get(31, 1));
	AssertTrue(cBits.Get(32, 1));
	AssertFalse(cBits.Get(36, 1));
	AssertFalse(cBits.Get(31, 0));
	AssertFalse(cBits.Get(-1, 1));
	AssertInt((uint32)0xFC, cBits.GetWord(1, 28));
	AssertInt((uint32)0x0F, cBits.GetWord(1, 32));
	AssertInt((uint32)0, cBits.GetWord(0, 28));
	AssertInt(6, cBits.Count());
	AssertInt(6, cBits.LongestRun(1, true));
	AssertInt(30, cBits.LongestRun(1, false));
	AssertInt(0, cBits.LongestRun(0, true));
	AssertInt(cBits.miWidth, cBits.LongestRun(0, false));
	cBits.Kill();

	cBits.Init(3, 3);
	cBits.Set(1, 1);
	cBits.Grow(&cGrown);
	AssertInt(5, cGrown.miWidth);
	AssertInt(5, cGrown.miHeight);
	AssertInt(9, cGrown.Count());
	AssertTrue(cGrown.Get(1, 1));
	AssertTrue(cGrown.Get(3, 3));
	AssertFalse(cGrown.Get(0, 2));
	AssertFalse(cGrown.Get(4, 2));
	cGrown.Kill();
	cBits.Kill();

	cBits.Init(3, 2);
	cBits.Set(0, 0);
	cBits.Set(1, 0);
	cBits.Set(2, 0);
	cBits.Set(0, 1);
	cBits.Turn(&cTurned);
	AssertInt(2, cTurned.miWidth);
	AssertInt(3, cTurned.miHeight);
	AssertInt(4, cTurned.Count());
	AssertTrue(cTurned.Get(1, 0));
	AssertTrue(cTurned.Get(1, 1));
	AssertTrue(cTurned.Get(1, 2));
	AssertTrue(cTurned.Get(0, 0));
	cTurned.Kill();
	cBits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Into a space four wide: an L three by three in the corner, then a two
// by two square in the L's inside (where it first fits, lowest and then
// leftmost), then a row four wide above them both.  A shape five wide
// doesn't fit.
//
//////////////////////////////////////////////////////////////////////////
void TestBitmapPackerPack(void)
{
	CBitmapPacker	cPacker;
	CBitRows		cL;
	CBitRows		cSquare;
	CBitRows		cRow;
	CBitRows		cWide;
	int				x;
	int				y;

	cL.Init(3, 3);
	cL.Set(0, 0);
	cL.Set(1, 0);
	cL.Set(2, 0);
	cL.Set(0, 1);
	cL.Set(0, 2);
	cSquare.Init(2, 2);
	cSquare.Set(0, 0);
	cSquare.Set(1, 0);
	cSquare.Set(0, 1);
	cSquare.Set(1, 1);
	cRow.Init(4, 1);
	for (x = 0; x < 4; x++)
	{
		cRow.Set(x, 0);
	}
	cWide.Init(5, 1);

	cPacker.Init(4);
	AssertInt(0, cPacker.GetHeight());
	AssertTrue(cPacker.Find(&cL, &x, &y));
	AssertInt(0, x);
	AssertInt(0, y);
	cPacker.Add(&cL, x, y);
	AssertInt(3, cPacker.GetHeight());

	AssertTrue(cPacker.Find(&cSquare, &x, &y));
	AssertInt(1, x);
	AssertInt(1, y);
	AssertTrue(cPacker.Fits(&cSquare, 2, 1));
	AssertFalse(cPacker.Fits(&cSquare, 0, 1));
	AssertFalse(cPacker.Fits(&cSquare, 3, 1));
	cPacker.Add(&cSquare, x, y);
	AssertInt(3, cPacker.GetHeight());

	AssertTrue(cPacker.Find(&cRow, &x, &y));
	AssertInt(0, x);
	AssertInt(3, y);
	cPacker.Add(&cRow, x, y);
	AssertInt(4, cPacker.GetHeight());
	AssertInt(5 + 4 + 4, cPacker.mcSpace.Count());

	AssertFalse(cPacker.Find(&cWide, &x, &y));

	cPacker.Kill();
	cWide.Kill();
	cRow.Kill();
	cSquare.Kill();
	cL.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a shape first fits by asking at every place there is, for Find to
// be held to.  -1 for nowhere.
//
//////////////////////////////////////////////////////////////////////////
static void TestBitmapPackerFirst(CBitmapPacker* pcPacker, CBitRows* pcShape, int iMostY, int iStep, int iWithin, int* px, int* py)
{
	int		x;
	int		y;
	bool	bWithin;

	*px = -1;
	*py = -1;
	iMostY = ((iMostY < 0) || (iMostY > pcPacker->GetHeight())) ? pcPacker->GetHeight() : iMostY;
	for (y = 0; y <= iMostY; y += iStep)
	{
		for (x = 0; x + pcShape->miWidth <= pcPacker->mcSpace.miWidth; x += iStep)
		{
			bWithin = (iWithin == 0) || (((x % iWithin) + pcShape->miWidth <= iWithin) && ((y % iWithin) + pcShape->miHeight <= iWithin));
			if (bWithin && pcPacker->Fits(pcShape, x, y))
			{
				*px = x;
				*py = y;
				return;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Three hundred random shapes, ragged, thin and with holes, into a space
// three words wide: each is put where it first fits, whatever of the
// space Find doesn't look at.
//
//////////////////////////////////////////////////////////////////////////
void TestBitmapPackerFind(void)
{
	CBitmapPacker	cPacker;
	CBitRows		cShape;
	CRandom			cRandom;
	int				iMostY;
	int				iWithin;
	int				iStep;
	int				iFound;
	int				iWidth;
	int				iHeight;
	int				x;
	int				y;
	int				iFirstX;
	int				iFirstY;
	int				i;
	int				j;
	int				k;

	cRandom.Init(86);
	cPacker.Init(90);
	iFound = 0;
	x = 0;
	y = 0;
	for (i = 0; i < 300; i++)
	{
		iWidth = ((i % 3) == 0) ? cRandom.Next(1, 40) : cRandom.Next(1, 8);
		iHeight = ((i % 3) == 1) ? cRandom.Next(1, 30) : cRandom.Next(1, 6);
		cShape.Init(iWidth, iHeight);
		for (j = 0; j < iHeight; j++)
		{
			for (k = 0; k < iWidth; k++)
			{
				if (cRandom.Next(0, 9) < 8)
				{
					cShape.Set(k, j);
				}
			}
		}

		//Within blocks of eight; at multiples of four; no higher than half way; and last, as it's then added, anywhere.
		for (j = 3; j >= 0; j--)
		{
			iWithin = (j == 3) ? 8 : 0;
			iStep = (j == 2) ? 4 : 1;
			iMostY = (j == 1) ? (cPacker.GetHeight() / 2) : -1;
			TestBitmapPackerFirst(&cPacker, &cShape, iMostY, iStep, iWithin, &iFirstX, &iFirstY);
			AssertBool(iFirstX >= 0, cPacker.Find(&cShape, &x, &y, iMostY, iStep, iWithin));
			if (iFirstX >= 0)
			{
				AssertInt(iFirstX, x);
				AssertInt(iFirstY, y);
				iFound += (j > 0) ? 1 : 0;
			}
		}
		cPacker.Add(&cShape, x, y);
		cShape.Kill();
	}
	AssertTrue(iFound > 300);

	//What's kept of the rows is what's so of them.
	for (j = 0; j < cPacker.GetHeight(); j++)
	{
		AssertInt(90 - cPacker.mcSpace.CountRow(j), cPacker.maiClear.GetValue((lsize)j));
		AssertInt(cPacker.mcSpace.LongestRun(j, false), cPacker.maiClearRun.GetValue((lsize)j));
	}
	cPacker.Kill();
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBitmapPacker(void)
{
	BeginTests();

	TestBitmapPackerBitRows();
	TestBitmapPackerPack();
	TestBitmapPackerFind();

	TestStatistics();
}

