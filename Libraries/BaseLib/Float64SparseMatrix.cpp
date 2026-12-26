/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "Float64SparseMatrix.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFloat64SparseMatrix::Init(int iNumRows, int iNumColumns)
{
	maiRows.Init();
	maiColumns.Init();
	mafValues.Init();
	miNumRows = iNumRows;
	miNumColumns = iNumColumns;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFloat64SparseMatrix::Kill(void)
{
	mafValues.Kill();
	maiColumns.Kill();
	maiRows.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFloat64SparseMatrix::Add(int iRow, int iColumn, float64 fValue)
{
	lsize	uiNumEntries;

	uiNumEntries = NumEntries();
	if (maiRows.Add(iRow) && maiColumns.Add(iColumn) && mafValues.Add(fValue))
	{
		return true;
	}

	//The three stay the same length.
	maiRows.Resize(uiNumEntries);
	maiColumns.Resize(uiNumEntries);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CFloat64SparseMatrix::NumRows(void) const
{
	return miNumRows;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CFloat64SparseMatrix::NumColumns(void) const
{
	return miNumColumns;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CFloat64SparseMatrix::NumEntries(void) const
{
	return mafValues.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CFloat64SparseMatrix::Get(int iRow, int iColumn)
{
	lsize	i;
	lsize	uiNumEntries;
	float64	fValue;

	fValue = 0.0;
	uiNumEntries = NumEntries();
	for (i = 0; i < uiNumEntries; i++)
	{
		if ((maiRows.GetValue(i) == iRow) && (maiColumns.GetValue(i) == iColumn))
		{
			fValue += mafValues.GetValue(i);
		}
	}
	return fValue;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFloat64SparseMatrix::Multiply(float64* pafDest, float64* pafVector)
{
	int*		paiRows;
	int*		paiColumns;
	float64*	pafValues;
	lsize		i;
	lsize		uiNumEntries;
	int			iRow;

	for (iRow = 0; iRow < miNumRows; iRow++)
	{
		pafDest[iRow] = 0.0;
	}
	paiRows = maiRows.GetData();
	paiColumns = maiColumns.GetData();
	pafValues = mafValues.GetData();
	uiNumEntries = NumEntries();
	for (i = 0; i < uiNumEntries; i++)
	{
		pafDest[paiRows[i]] += pafValues[i] * pafVector[paiColumns[i]];
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFloat64SparseMatrix::MultiplyTranspose(float64* pafDest, float64* pafVector)
{
	int*		paiRows;
	int*		paiColumns;
	float64*	pafValues;
	lsize		i;
	lsize		uiNumEntries;
	int			iColumn;

	for (iColumn = 0; iColumn < miNumColumns; iColumn++)
	{
		pafDest[iColumn] = 0.0;
	}
	paiRows = maiRows.GetData();
	paiColumns = maiColumns.GetData();
	pafValues = mafValues.GetData();
	uiNumEntries = NumEntries();
	for (i = 0; i < uiNumEntries; i++)
	{
		pafDest[paiColumns[i]] += pafValues[i] * pafVector[paiRows[i]];
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 Float64SparseDot(float64* pafA, float64* pafB, int iLength)
{
	float64	fSum;
	int		i;

	fSum = 0.0;
	for (i = 0; i < iLength; i++)
	{
		fSum += pafA[i] * pafB[i];
	}
	return fSum;
}


//////////////////////////////////////////////////////////////////////////
//
// Dest += fScale * Vector.
//
//////////////////////////////////////////////////////////////////////////
static void Float64SparseAddScaled(float64* pafDest, float64 fScale, float64* pafVector, int iLength)
{
	int		i;

	for (i = 0; i < iLength; i++)
	{
		pafDest[i] += fScale * pafVector[i];
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The next search direction: Direction = Residual + fScale * Direction.
//
//////////////////////////////////////////////////////////////////////////
static void Float64SparseNextDirection(float64* pafDirection, float64* pafResidual, float64 fScale, int iLength)
{
	int		i;

	for (i = 0; i < iLength; i++)
	{
		pafDirection[i] = pafResidual[i] + (fScale * pafDirection[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// paArray with uiLength elements.  False if there's no memory for them.
//
//////////////////////////////////////////////////////////////////////////
template<class ARRAY>
static bool Float64SparseResize(ARRAY* paArray, lsize uiLength)
{
	paArray->Resize(uiLength);
	return paArray->NumElements() == uiLength;
}


//////////////////////////////////////////////////////////////////////////
//
// The arrays a solve works in, each iLength numbers, returned in turn.
//
//////////////////////////////////////////////////////////////////////////
static float64* Float64SparseVector(CArrayLargeFloat64* pafVectors, int iLength, int iVector)
{
	return &pafVectors->GetData()[(lsize)iLength * (lsize)iVector];
}


//////////////////////////////////////////////////////////////////////////
//
// r = b - A x, then x moves along directions each conjugate to (A
// orthogonal to) those before: x += alpha p, r -= alpha A p, p = r + beta
// p.
//
//////////////////////////////////////////////////////////////////////////
int Float64SparseSolve(CFloat64SparseMatrix* pcA, float64* pafX, float64* pafB, float64 fTolerance, int iMaxIterations)
{
	CArrayLargeFloat64	afVectors;
	float64*			pafResidual;
	float64*			pafDirection;
	float64*			pafProduct;
	float64				fResidual;
	float64				fLimit;
	float64				fCurve;
	float64				fAlpha;
	float64				fLast;
	int					iLength;
	int					iIteration;
	int					i;

	iLength = pcA->NumColumns();
	if (pcA->NumRows() != iLength)
	{
		return -1;
	}

	afVectors.Init();
	if (!Float64SparseResize(&afVectors, (lsize)iLength * 3))
	{
		afVectors.Kill();
		return -1;
	}
	pafResidual = Float64SparseVector(&afVectors, iLength, 0);
	pafDirection = Float64SparseVector(&afVectors, iLength, 1);
	pafProduct = Float64SparseVector(&afVectors, iLength, 2);

	pcA->Multiply(pafResidual, pafX);
	for (i = 0; i < iLength; i++)
	{
		pafResidual[i] = pafB[i] - pafResidual[i];
		pafDirection[i] = pafResidual[i];
	}
	fResidual = Float64SparseDot(pafResidual, pafResidual, iLength);
	fLimit = fTolerance * fTolerance * Float64SparseDot(pafB, pafB, iLength);

	for (iIteration = 0; iIteration <= iMaxIterations; iIteration++)
	{
		if (fResidual <= fLimit)
		{
			afVectors.Kill();
			return iIteration;
		}
		if (iIteration == iMaxIterations)
		{
			break;
		}

		pcA->Multiply(pafProduct, pafDirection);
		fCurve = Float64SparseDot(pafDirection, pafProduct, iLength);
		if (fCurve <= 0.0)
		{
			break;
		}
		fAlpha = fResidual / fCurve;
		Float64SparseAddScaled(pafX, fAlpha, pafDirection, iLength);
		Float64SparseAddScaled(pafResidual, -fAlpha, pafProduct, iLength);

		fLast = fResidual;
		fResidual = Float64SparseDot(pafResidual, pafResidual, iLength);
		Float64SparseNextDirection(pafDirection, pafResidual, fResidual / fLast, iLength);
	}
	afVectors.Kill();
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// As Float64SparseSolve on A'A x = A'b, keeping r = b - A x (a row's
// length) and s = A' r (a column's): x += alpha p, r -= alpha A p,
// s = A' r, p = s + beta p.
//
//////////////////////////////////////////////////////////////////////////
int Float64SparseLeastSquares(CFloat64SparseMatrix* pcA, float64* pafX, float64* pafB, float64 fTolerance, int iMaxIterations)
{
	CArrayLargeFloat64	afColumns;
	CArrayLargeFloat64	afRows;
	float64*			pafNormal;
	float64*			pafDirection;
	float64*			pafResidual;
	float64*			pafProduct;
	float64				fNormal;
	float64				fLimit;
	float64				fCurve;
	float64				fAlpha;
	float64				fLast;
	int					iNumColumns;
	int					iNumRows;
	int					iIteration;
	int					i;

	iNumColumns = pcA->NumColumns();
	iNumRows = pcA->NumRows();
	afColumns.Init();
	afRows.Init();
	if (!Float64SparseResize(&afColumns, (lsize)iNumColumns * 2) || !Float64SparseResize(&afRows, (lsize)iNumRows * 2))
	{
		afRows.Kill();
		afColumns.Kill();
		return -1;
	}
	pafNormal = Float64SparseVector(&afColumns, iNumColumns, 0);
	pafDirection = Float64SparseVector(&afColumns, iNumColumns, 1);
	pafResidual = Float64SparseVector(&afRows, iNumRows, 0);
	pafProduct = Float64SparseVector(&afRows, iNumRows, 1);

	pcA->MultiplyTranspose(pafNormal, pafB);
	fLimit = fTolerance * fTolerance * Float64SparseDot(pafNormal, pafNormal, iNumColumns);

	pcA->Multiply(pafResidual, pafX);
	for (i = 0; i < iNumRows; i++)
	{
		pafResidual[i] = pafB[i] - pafResidual[i];
	}
	pcA->MultiplyTranspose(pafNormal, pafResidual);
	for (i = 0; i < iNumColumns; i++)
	{
		pafDirection[i] = pafNormal[i];
	}
	fNormal = Float64SparseDot(pafNormal, pafNormal, iNumColumns);

	for (iIteration = 0; iIteration <= iMaxIterations; iIteration++)
	{
		if (fNormal <= fLimit)
		{
			afRows.Kill();
			afColumns.Kill();
			return iIteration;
		}
		if (iIteration == iMaxIterations)
		{
			break;
		}

		pcA->Multiply(pafProduct, pafDirection);
		fCurve = Float64SparseDot(pafProduct, pafProduct, iNumRows);
		if (fCurve <= 0.0)
		{
			break;
		}
		fAlpha = fNormal / fCurve;
		Float64SparseAddScaled(pafX, fAlpha, pafDirection, iNumColumns);
		Float64SparseAddScaled(pafResidual, -fAlpha, pafProduct, iNumRows);
		pcA->MultiplyTranspose(pafNormal, pafResidual);

		fLast = fNormal;
		fNormal = Float64SparseDot(pafNormal, pafNormal, iNumColumns);
		Float64SparseNextDirection(pafDirection, pafNormal, fNormal / fLast, iNumColumns);
	}
	afRows.Kill();
	afColumns.Kill();
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The entries row by row: paiStarts[r] to paiStarts[r + 1] in paiEntries
// are row r's.  False if there's no memory for them.
//
//////////////////////////////////////////////////////////////////////////
static bool Float64SparseRows(CFloat64SparseMatrix* pcA, CArrayLargeInt* paiStarts, CArrayLargeInt* paiEntries)
{
	CArrayLargeInt	aiFilled;
	lsize			uiEntry;
	int				iRow;

	aiFilled.Init();
	if (!Float64SparseResize(paiStarts, (lsize)pcA->NumRows() + 1) || !Float64SparseResize(paiEntries, pcA->NumEntries()) || !Float64SparseResize(&aiFilled, (lsize)pcA->NumRows()))
	{
		aiFilled.Kill();
		return false;
	}

	paiStarts->SetArrayValues(0);
	for (uiEntry = 0; uiEntry < pcA->NumEntries(); uiEntry++)
	{
		iRow = pcA->maiRows.GetValue(uiEntry);
		paiStarts->SetValue((lsize)iRow + 1, paiStarts->GetValue((lsize)iRow + 1) + 1);
	}
	for (iRow = 0; iRow < pcA->NumRows(); iRow++)
	{
		paiStarts->SetValue((lsize)iRow + 1, paiStarts->GetValue((lsize)iRow + 1) + paiStarts->GetValue((lsize)iRow));
	}
	aiFilled.SetArrayValues(0);
	for (uiEntry = 0; uiEntry < pcA->NumEntries(); uiEntry++)
	{
		iRow = pcA->maiRows.GetValue(uiEntry);
		paiEntries->SetValue((lsize)(paiStarts->GetValue((lsize)iRow) + aiFilled.GetValue((lsize)iRow)), (int)uiEntry);
		aiFilled.SetValue((lsize)iRow, aiFilled.GetValue((lsize)iRow) + 1);
	}
	aiFilled.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each two different columns that share a row, a column then its
// neighbour, both ways round and as often as they do.  False if there's no
// memory for them.
//
//////////////////////////////////////////////////////////////////////////
static bool Float64SparsePairs(CFloat64SparseMatrix* pcA, CArrayLargeInt* paiPairs)
{
	CArrayLargeInt	aiRowStarts;
	CArrayLargeInt	aiEntries;
	int				iRow;
	int				iColumn;
	int				iOther;
	int				i;
	int				j;
	bool			bResult;

	aiRowStarts.Init();
	aiEntries.Init();
	bResult = Float64SparseRows(pcA, &aiRowStarts, &aiEntries);
	for (iRow = 0; bResult && (iRow < pcA->NumRows()); iRow++)
	{
		for (i = aiRowStarts.GetValue((lsize)iRow); i < aiRowStarts.GetValue((lsize)iRow + 1); i++)
		{
			iColumn = pcA->maiColumns.GetValue((lsize)aiEntries.GetValue((lsize)i));
			for (j = aiRowStarts.GetValue((lsize)iRow); j < aiRowStarts.GetValue((lsize)iRow + 1); j++)
			{
				iOther = pcA->maiColumns.GetValue((lsize)aiEntries.GetValue((lsize)j));
				if (iOther != iColumn)
				{
					bResult &= paiPairs->Add(iColumn);
					bResult &= paiPairs->Add(iOther);
				}
			}
		}
	}
	aiEntries.Kill();
	aiRowStarts.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Each column's neighbours (the other columns in its rows), each once:
// paiStarts[c] to paiStarts[c + 1] in paiNeighbours.  False if there's no
// memory for them.
//
//////////////////////////////////////////////////////////////////////////
static bool Float64SparseNeighbours(CFloat64SparseMatrix* pcA, CArrayLargeInt* paiStarts, CArrayLargeInt* paiNeighbours)
{
	CArrayLargeInt	aiPairs;  //Column, neighbour.
	CArrayLargeInt	aiMark;
	CArrayLargeInt	aiPlaces;  //Where each column's next neighbour goes; once filled, where the next column's start.
	CArrayLargeInt	aiAll;
	lsize			uiNumColumns;
	int				iColumn;
	int				iOther;
	int				i;
	lsize			uiPair;
	bool			bResult;

	uiNumColumns = (lsize)pcA->NumColumns();
	aiPairs.Init();
	aiPlaces.Init();
	aiAll.Init();
	aiMark.Init();
	bResult = Float64SparsePairs(pcA, &aiPairs);
	bResult = bResult && Float64SparseResize(&aiPlaces, uiNumColumns + 1) && Float64SparseResize(&aiAll, aiPairs.NumElements() / 2);
	bResult = bResult && Float64SparseResize(&aiMark, uiNumColumns) && Float64SparseResize(paiStarts, uiNumColumns + 1);
	if (bResult)
	{
		//Counted into place, then each column's repeats taken out by marking the neighbours it has.
		aiPlaces.SetArrayValues(0);
		for (uiPair = 0; uiPair < aiPairs.NumElements(); uiPair += 2)
		{
			iColumn = aiPairs.GetValue(uiPair);
			aiPlaces.SetValue((lsize)iColumn + 1, aiPlaces.GetValue((lsize)iColumn + 1) + 1);
		}
		for (iColumn = 0; iColumn < pcA->NumColumns(); iColumn++)
		{
			aiPlaces.SetValue((lsize)iColumn + 1, aiPlaces.GetValue((lsize)iColumn + 1) + aiPlaces.GetValue((lsize)iColumn));
		}
		for (uiPair = 0; uiPair < aiPairs.NumElements(); uiPair += 2)
		{
			iColumn = aiPairs.GetValue(uiPair);
			aiAll.SetValue((lsize)aiPlaces.GetValue((lsize)iColumn), aiPairs.GetValue(uiPair + 1));
			aiPlaces.SetValue((lsize)iColumn, aiPlaces.GetValue((lsize)iColumn) + 1);
		}

		paiNeighbours->ReInit();
		aiMark.SetArrayValues(-1);
		i = 0;
		for (iColumn = 0; iColumn < pcA->NumColumns(); iColumn++)
		{
			paiStarts->SetValue((lsize)iColumn, (int)paiNeighbours->NumElements());
			for (; i < aiPlaces.GetValue((lsize)iColumn); i++)
			{
				iOther = aiAll.GetValue((lsize)i);
				if (aiMark.GetValue((lsize)iOther) != iColumn)
				{
					aiMark.SetValue((lsize)iOther, iColumn);
					bResult &= paiNeighbours->Add(iOther);
				}
			}
		}
		paiStarts->SetValue(uiNumColumns, (int)paiNeighbours->NumElements());
	}
	aiMark.Kill();
	aiAll.Kill();
	aiPlaces.Kill();
	aiPairs.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A column's number of neighbours.
//
//////////////////////////////////////////////////////////////////////////
static int Float64SparseDegree(CArrayLargeInt* paiStarts, int iColumn)
{
	return paiStarts->GetValue((lsize)iColumn + 1) - paiStarts->GetValue((lsize)iColumn);
}


//////////////////////////////////////////////////////////////////////////
//
// Breadth first from iStart, each column marked iMark in paiReached as
// it's added to the piNumOrdered in paiOrder, which has room for every
// column; a column's new neighbours are added fewest neighbours first.
// Returns the last column reached, at the far side.
//
//////////////////////////////////////////////////////////////////////////
static int Float64SparseBreadthFirst(CArrayLargeInt* paiOrder, int* piNumOrdered, CArrayLargeInt* paiReached, int iMark, int iStart, CArrayLargeInt* paiStarts, CArrayLargeInt* paiNeighbours)
{
	int		iHead;
	int		iAdded;
	int		iColumn;
	int		iNeighbour;
	int		iEarlier;
	int		i;
	int		j;

	iHead = *piNumOrdered;
	paiOrder->SetValue((lsize)iHead, iStart);
	*piNumOrdered = iHead + 1;
	paiReached->SetValue((lsize)iStart, iMark);
	iColumn = iStart;
	for (; iHead < *piNumOrdered; iHead++)
	{
		iColumn = paiOrder->GetValue((lsize)iHead);
		iAdded = *piNumOrdered;
		for (i = paiStarts->GetValue((lsize)iColumn); i < paiStarts->GetValue((lsize)iColumn + 1); i++)
		{
			iNeighbour = paiNeighbours->GetValue((lsize)i);
			if (paiReached->GetValue((lsize)iNeighbour) != iMark)
			{
				paiReached->SetValue((lsize)iNeighbour, iMark);
				for (j = *piNumOrdered; j > iAdded; j--)
				{
					iEarlier = paiOrder->GetValue((lsize)j - 1);
					if (Float64SparseDegree(paiStarts, iEarlier) <= Float64SparseDegree(paiStarts, iNeighbour))
					{
						break;
					}
					paiOrder->SetValue((lsize)j, iEarlier);
				}
				paiOrder->SetValue((lsize)j, iNeighbour);
				(*piNumOrdered)++;
			}
		}
	}
	return iColumn;
}


//////////////////////////////////////////////////////////////////////////
//
// For each connected group: from its column of fewest neighbours, a
// breadth first walk finds a column at its far side, the walk from there
// is the group's order (Cuthill-McKee); all reversed at the end.
//
//////////////////////////////////////////////////////////////////////////
bool Float64SparseColumnOrder(CArrayLargeInt* paiPlaces, CFloat64SparseMatrix* pcA)
{
	CArrayLargeInt	aiStarts;
	CArrayLargeInt	aiNeighbours;
	CArrayLargeInt	aiOrder;
	CArrayLargeInt	aiReached;  //1 once a trial walk reaches a column, 2 once it's placed.
	int				iNumColumns;
	int				iNumOrdered;
	int				iTrial;
	int				iColumn;
	int				iStart;
	int				iDegree;
	int				iLeast;
	bool			bResult;

	iNumColumns = pcA->NumColumns();
	aiStarts.Init();
	aiNeighbours.Init();
	aiOrder.Init();
	aiReached.Init();
	bResult = Float64SparseNeighbours(pcA, &aiStarts, &aiNeighbours);
	bResult = bResult && Float64SparseResize(&aiOrder, (lsize)iNumColumns) && Float64SparseResize(&aiReached, (lsize)iNumColumns) && Float64SparseResize(paiPlaces, (lsize)iNumColumns);
	if (bResult)
	{
		aiReached.SetArrayValues(0);
		iNumOrdered = 0;
		while (iNumOrdered < iNumColumns)
		{
			iStart = -1;
			iLeast = 0;
			for (iColumn = 0; iColumn < iNumColumns; iColumn++)
			{
				iDegree = Float64SparseDegree(&aiStarts, iColumn);
				if ((aiReached.GetValue((lsize)iColumn) != 2) && ((iStart < 0) || (iDegree < iLeast)))
				{
					iStart = iColumn;
					iLeast = iDegree;
				}
			}

			//A trial walk to the far side, which isn't counted; marks made by it are 1, so they don't stop the real walk (2).
			iTrial = iNumOrdered;
			iStart = Float64SparseBreadthFirst(&aiOrder, &iTrial, &aiReached, 1, iStart, &aiStarts, &aiNeighbours);
			Float64SparseBreadthFirst(&aiOrder, &iNumOrdered, &aiReached, 2, iStart, &aiStarts, &aiNeighbours);
		}
		for (iColumn = 0; iColumn < iNumColumns; iColumn++)
		{
			paiPlaces->SetValue((lsize)aiOrder.GetValue((lsize)iColumn), iNumColumns - 1 - iColumn);
		}
	}
	aiReached.Kill();
	aiOrder.Kill();
	aiNeighbours.Kill();
	aiStarts.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Each place's first: the least place in any row it's in.  False if
// there's no memory for them.
//
//////////////////////////////////////////////////////////////////////////
static bool Float64SparseFirsts(CFloat64SparseMatrix* pcA, CArrayLargeInt* paiPlaces, CArrayLargeInt* paiRowStarts, CArrayLargeInt* paiEntries, CArrayLargeInt* paiFirsts)
{
	int		iNumColumns;
	int		iRow;
	int		iPlace;
	int		iLeast;
	int		i;

	iNumColumns = pcA->NumColumns();
	if (!Float64SparseResize(paiFirsts, (lsize)iNumColumns))
	{
		return false;
	}
	for (i = 0; i < iNumColumns; i++)
	{
		paiFirsts->SetValue((lsize)i, i);
	}
	for (iRow = 0; iRow < pcA->NumRows(); iRow++)
	{
		iLeast = iNumColumns;
		for (i = paiRowStarts->GetValue((lsize)iRow); i < paiRowStarts->GetValue((lsize)iRow + 1); i++)
		{
			iPlace = paiPlaces->GetValue((lsize)pcA->maiColumns.GetValue((lsize)paiEntries->GetValue((lsize)i)));
			iLeast = (iPlace < iLeast) ? iPlace : iLeast;
		}
		for (i = paiRowStarts->GetValue((lsize)iRow); i < paiRowStarts->GetValue((lsize)iRow + 1); i++)
		{
			iPlace = paiPlaces->GetValue((lsize)pcA->maiColumns.GetValue((lsize)paiEntries->GetValue((lsize)i)));
			if (iLeast < paiFirsts->GetValue((lsize)iPlace))
			{
				paiFirsts->SetValue((lsize)iPlace, iLeast);
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A'A into pcNormal, all zero before.  It is the sum over A's rows of each
// row's outer product with itself, each row's entries merged first, so a
// column given twice in it adds.  False if there's no memory for a row's.
//
//////////////////////////////////////////////////////////////////////////
static bool Float64SparseNormal(CFloat64SkylineMatrix* pcNormal, CFloat64SparseMatrix* pcA, CArrayLargeInt* paiPlaces, CArrayLargeInt* paiRowStarts, CArrayLargeInt* paiEntries)
{
	CArrayLargeInt		aiRowPlaces;
	CArrayLargeFloat64	afRowValues;
	lsize				uiEntry;
	int					iRow;
	int					iPlace;
	int					i;
	int					j;
	bool				bResult;

	aiRowPlaces.Init();
	afRowValues.Init();
	bResult = true;
	for (iRow = 0; bResult && (iRow < pcA->NumRows()); iRow++)
	{
		aiRowPlaces.ReInit();
		afRowValues.ReInit();
		for (i = paiRowStarts->GetValue((lsize)iRow); i < paiRowStarts->GetValue((lsize)iRow + 1); i++)
		{
			uiEntry = (lsize)paiEntries->GetValue((lsize)i);
			iPlace = paiPlaces->GetValue((lsize)pcA->maiColumns.GetValue(uiEntry));
			for (j = 0; (j < (int)aiRowPlaces.NumElements()) && (aiRowPlaces.GetValue((lsize)j) != iPlace); j++)
			{
			}
			if ((j == (int)aiRowPlaces.NumElements()) && !(aiRowPlaces.Add(iPlace) && afRowValues.Add(0.0)))
			{
				bResult = false;
				break;
			}
			afRowValues.SetValue((lsize)j, afRowValues.GetValue((lsize)j) + pcA->mafValues.GetValue(uiEntry));
		}
		for (i = 0; bResult && (i < (int)aiRowPlaces.NumElements()); i++)
		{
			iPlace = aiRowPlaces.GetValue((lsize)i);
			for (j = 0; j < (int)aiRowPlaces.NumElements(); j++)
			{
				if (aiRowPlaces.GetValue((lsize)j) <= iPlace)
				{
					pcNormal->Add(iPlace, aiRowPlaces.GetValue((lsize)j), afRowValues.GetValue((lsize)i) * afRowValues.GetValue((lsize)j));
				}
			}
		}
	}
	afRowValues.Kill();
	aiRowPlaces.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A'A, in the order that keeps its envelope narrow, factored.
//
//////////////////////////////////////////////////////////////////////////
bool CFloat64SparseLeastSquares::Init(CFloat64SparseMatrix* pcA)
{
	CArrayLargeInt	aiRowStarts;
	CArrayLargeInt	aiEntries;
	CArrayLargeInt	aiFirsts;
	int				iNumColumns;
	bool			bResult;

	mpcA = pcA;
	iNumColumns = pcA->NumColumns();
	maiPlaces.Init();
	mafRight.Init();
	aiRowStarts.Init();
	aiEntries.Init();
	aiFirsts.Init();
	bResult = Float64SparseResize(&mafRight, (lsize)iNumColumns) && Float64SparseColumnOrder(&maiPlaces, pcA);
	bResult = bResult && Float64SparseRows(pcA, &aiRowStarts, &aiEntries) && Float64SparseFirsts(pcA, &maiPlaces, &aiRowStarts, &aiEntries, &aiFirsts);

	//Kill frees it, so it's initialised whatever happened: with no rows if there's nothing to make it of.
	bResult &= mcNormal.Init(aiFirsts.GetData(), bResult ? iNumColumns : 0);
	bResult = bResult && Float64SparseNormal(&mcNormal, pcA, &maiPlaces, &aiRowStarts, &aiEntries);
	aiFirsts.Kill();
	aiEntries.Kill();
	aiRowStarts.Kill();

	mbFactored = bResult && mcNormal.Factor();
	return mbFactored;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFloat64SparseLeastSquares::Kill(void)
{
	mafRight.Kill();
	mcNormal.Kill();
	maiPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A'b, put in the factored order, solved, and put back.
//
//////////////////////////////////////////////////////////////////////////
void CFloat64SparseLeastSquares::Solve(float64* pafX, float64* pafB)
{
	float64*	pafRight;
	int			i;

	mpcA->MultiplyTranspose(pafX, pafB);
	pafRight = mafRight.GetData();
	for (i = 0; i < mpcA->NumColumns(); i++)
	{
		pafRight[maiPlaces.GetValue((lsize)i)] = pafX[i];
	}
	mcNormal.Solve(pafRight, pafRight);
	for (i = 0; i < mpcA->NumColumns(); i++)
	{
		pafX[i] = pafRight[maiPlaces.GetValue((lsize)i)];
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool Float64SparseLeastSquaresDirect(CFloat64SparseMatrix* pcA, float64* pafX, float64* pafB)
{
	CFloat64SparseLeastSquares	cSolver;
	bool						bSolved;

	bSolved = cSolver.Init(pcA);
	if (bSolved)
	{
		cSolver.Solve(pafX, pafB);
	}
	cSolver.Kill();
	return bSolved;
}

