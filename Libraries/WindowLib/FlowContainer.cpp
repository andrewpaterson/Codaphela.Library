/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela WindowLib

Codaphela WindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela WindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela WindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Int32Vec2.h"
#include "Window.h"
#include "FlowContainer.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowContainer::Init(Ptr<CWindow> pWindow)
{
	CContainer::Init(pWindow);
	meWrap = CSW_Wrap;
	meDirection = CSD_Right;
	meHorizontal = CSH_Left;
	meVertical = CSV_Top;
	mbGrows = false;
	miLineLength = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowContainer::Class(void)
{
	CContainer::Class();
	U_Enum(meWrap);
	U_Enum(meDirection);
	U_Enum(meHorizontal);
	U_Enum(meVertical);
	U_Bool(mbGrows);
	U_Int32(miLineLength);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it asks for the room of all of its lines, and not of one.
//
//////////////////////////////////////////////////////////////////////////
void CFlowContainer::SetGrows(bool bGrows)
{
	if (mbGrows != bGrows)
	{
		mbGrows = bGrows;
		InvalidateLayout();
	}
}


bool CFlowContainer::IsGrowing(void) const { return mbGrows; }


//////////////////////////////////////////////////////////////////////////
//
// psArea is what its lines have.  If they don't take what they did when it was last asked, the window's laid out again.
//
//////////////////////////////////////////////////////////////////////////
void CFlowContainer::Grow(SInt32Vec2* psArea)
{
	SInt32Vec2	sAsked;
	int32		iLength;

	iLength = ContainerStyleMainAxis(psArea, IsHorizontal());
	if (!mbGrows || (meWrap != CSW_Wrap) || (iLength == miLineLength))
	{
		return;
	}
	SetRequiredSize();
	sAsked = msRequiredSize;
	miLineLength = iLength;
	SetRequiredSize();
	if (msRequiredSize != sAsked)
	{
		mpWindow->LayoutAgain();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowContainer::SetRequiredSize(void)
{
	size				uiSize;
	size				i;
	SInt32Vec2			sSize;
	SInt32Vec2			sTotalSize;
	bool				bHorizontal;
	int32				iMainTotal;
	int32				iCrossTotal;
	int32				iCrossSize;

	//This works out how much space the components need on a single unwrapped line, not where they need that space.
	//Components without a desired size (-1) don't add to the required size.

	bHorizontal = IsHorizontal();
	sTotalSize.Init(0, 0);
	if (mbGrows && (meWrap == CSW_Wrap) && (miLineLength >= 0))
	{
		sTotalSize = CalculateWrappedArea(miLineLength);
		AddInsets(&sTotalSize);
		msRequiredSize = sTotalSize;
		return;
	}

	uiSize = maChildren.NumElements();
	for (i = 0; i < uiSize; i++)
	{
		sSize = GetLineSize(maChildren.Get(i));

		//Along the line the components' sizes add up.
		iMainTotal = ContainerStyleMainAxis(&sTotalSize, bHorizontal);
		iMainTotal += ContainerStyleMainAxis(&sSize, bHorizontal);
		ContainerStyleSetMainAxis(&sTotalSize, bHorizontal, iMainTotal);

		//Across it the thickest decides.
		iCrossTotal = ContainerStyleCrossAxis(&sTotalSize, bHorizontal);
		iCrossSize = ContainerStyleCrossAxis(&sSize, bHorizontal);
		if (iCrossTotal < iCrossSize)
		{
			ContainerStyleSetCrossAxis(&sTotalSize, bHorizontal, iCrossSize);
		}
	}
	AddInsets(&sTotalSize);
	msRequiredSize = sTotalSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowContainer::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	SInt32Vec2	sOrigin;
	SInt32Vec2	sArea;

	sOrigin = sPosition;
	sArea = sAreaSize;
	InsetArea(&sOrigin, &sArea);

	SetContainerBounds(sOrigin, sArea);

	if (meDirection != CSD_Unknown)
	{
		Grow(&sArea);
		if (meWrap == CSW_Wrap)
		{
			LayoutWrap(sOrigin, sArea);
		}
		else
		{
			LayoutLine(sOrigin, sArea, 0, maChildren.NumElements());
		}
	}

	SetActualBounds(sPosition, sAreaSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFlowContainer::IsHorizontal(void) const
{
	return (meDirection == CSD_Right) || (meDirection == CSD_Left);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFlowContainer::IsReversed(void) const
{
	return (meDirection == CSD_Left) || (meDirection == CSD_Up);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CFlowContainer::AlignCross(int iComponentSize, int iAvailableSize)
{
	if (IsHorizontal())
	{
		return AlignComponentVertical(meVertical, iComponentSize, iAvailableSize);
	}
	else
	{
		return AlignComponentHorizontal(meHorizontal, iComponentSize, iAvailableSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowContainer::LayoutLine(SInt32Vec2 sPosition, SInt32Vec2 sLineSize, size iStart, size iEnd)
{
	Ptr<CComponent>		pComponent;
	size				i;
	SInt32Vec2			sSize;
	SInt32Vec2			sAreaPosition;
	SInt32Vec2			sArea;
	int					iMainPos;
	int					iMainSize;
	int					iMainOffset;
	bool				bHorizontal;
	bool				bReversed;

	//Each component gets an area as long as its desired main axis size and as thick as the line.  Its own alignment
	//places it across the line, or stretches it to the line's thickness.
	bHorizontal = IsHorizontal();
	bReversed = IsReversed();
	iMainPos = 0;

	for (i = iStart; i < iEnd; i++)
	{
		pComponent = maChildren.Get(i);
		sSize = GetLineSize(pComponent);
		iMainSize = ContainerStyleMainAxis(&sSize, bHorizontal);

		//A reversed flow places the components from the line's far end.
		if (bReversed)
		{
			iMainOffset = ContainerStyleMainAxis(&sLineSize, bHorizontal) - iMainPos - iMainSize;
		}
		else
		{
			iMainOffset = iMainPos;
		}

		if (bHorizontal)
		{
			sAreaPosition.Init(sPosition.x + iMainOffset, sPosition.y);
			sArea.Init(iMainSize, sLineSize.y);
		}
		else
		{
			sAreaPosition.Init(sPosition.x, sPosition.y + iMainOffset);
			sArea.Init(sLineSize.x, iMainSize);
		}

		iMainPos += iMainSize;

		LayoutComponentInArea(pComponent, sAreaPosition, sArea);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CFlowContainer::FindLineEnd(size iFirst, int iMainLength, int* piLineLength, int* piLineThickness)
{
	size				uiSize;
	size				i;
	SInt32Vec2			sSize;
	int					iLineLength;
	int					iLineThickness;
	bool				bHorizontal;

	//A line takes components until the next would make it longer than iMainLength, but always takes at least one.
	//Returns the index of the first component on the next line.
	bHorizontal = IsHorizontal();
	iLineLength = 0;
	iLineThickness = 0;
	uiSize = maChildren.NumElements();

	for (i = iFirst; i < uiSize; i++)
	{
		sSize = GetLineSize(maChildren.Get(i));

		if (((iLineLength + ContainerStyleMainAxis(&sSize, bHorizontal)) > iMainLength) && (i > iFirst))
		{
			break;
		}

		if (iLineThickness < ContainerStyleCrossAxis(&sSize, bHorizontal))
		{
			iLineThickness = ContainerStyleCrossAxis(&sSize, bHorizontal);
		}

		iLineLength += ContainerStyleMainAxis(&sSize, bHorizontal);
	}

	*piLineLength = iLineLength;
	*piLineThickness = iLineThickness;
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// The size pComponent takes on a line: its desired size or, for a
// container without one, what its own components need (see
// CContainer::GetMeasuredSize), with nothing (0) on an axis it has
// neither.  The required size, line breaks and line layout all measure it
// this way.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CFlowContainer::GetLineSize(Ptr<CComponent> pComponent)
{
	SInt32Vec2	sSize;

	sSize = CContainer::GetMeasuredSize(pComponent);
	if (sSize.x < 0)
	{
		sSize.x = 0;
	}
	if (sSize.y < 0)
	{
		sSize.y = 0;
	}
	return sSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CFlowContainer::CalculateWrappedArea(int iMainLength)
{
	size		uiSize;
	size		iFirst;
	SInt32Vec2	sArea;
	int			iLineLength;
	int			iLineThickness;
	int			iLongestLine;
	int			iCrossPos;
	bool		bHorizontal;

	bHorizontal = IsHorizontal();
	iLongestLine = 0;
	iCrossPos = 0;
	uiSize = maChildren.NumElements();
	iFirst = 0;

	while (iFirst < uiSize)
	{
		iFirst = FindLineEnd(iFirst, iMainLength, &iLineLength, &iLineThickness);
		if (iLineLength > iLongestLine)
		{
			iLongestLine = iLineLength;
		}
		iCrossPos += iLineThickness;
	}

	ContainerStyleSetMainAxis(&sArea, bHorizontal, iLongestLine);
	ContainerStyleSetCrossAxis(&sArea, bHorizontal, iCrossPos);

	return sArea;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowContainer::LayoutWrap(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	size		uiSize;
	size		iFirst;
	size		iEnd;
	SInt32Vec2	sLinePosition;
	SInt32Vec2	sLineSize;
	SInt32Vec2	sRequiredArea;
	int			iLineLength;
	int			iLineThickness;
	bool		bHorizontal;
	int32		iCrossPos;
	int32		iMainLen;

	bHorizontal = IsHorizontal();

	//The block of wrapped lines is placed across the area as a whole.
	sRequiredArea = CalculateWrappedArea(ContainerStyleMainAxis(&sAreaSize, bHorizontal));

	sLinePosition = sPosition;

	iCrossPos = ContainerStyleCrossAxis(&sLinePosition, bHorizontal) + AlignCross(ContainerStyleCrossAxis(&sRequiredArea, bHorizontal), ContainerStyleCrossAxis(&sAreaSize, bHorizontal));
	ContainerStyleSetCrossAxis(&sLinePosition, bHorizontal, iCrossPos);

	iMainLen = ContainerStyleMainAxis(&sAreaSize, bHorizontal);
	ContainerStyleSetMainAxis(&sLineSize, bHorizontal, iMainLen);

	uiSize = maChildren.NumElements();
	iFirst = 0;

	while (iFirst < uiSize)
	{
		iEnd = FindLineEnd(iFirst, ContainerStyleMainAxis(&sAreaSize, bHorizontal), &iLineLength, &iLineThickness);

		//Each line is as thick as its thickest component, and the next starts after it.
		ContainerStyleSetCrossAxis(&sLineSize, bHorizontal, iLineThickness);

		LayoutLine(sLinePosition, sLineSize, iFirst, iEnd);

		iCrossPos = ContainerStyleCrossAxis(&sLinePosition, bHorizontal) + iLineThickness;
		ContainerStyleSetCrossAxis(&sLinePosition, bHorizontal, iCrossPos);

		iFirst = iEnd;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowContainer::SetFlowStyle(EContainerStyleDirection eD, EContainerStyleWrap eW, EContainerStyleHorizontal eA)
{
	meWrap = eW;
	meDirection = eD;
	meHorizontal = eA;

	//What it is laid out from has changed.
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFlowContainer::SetFlowStyle(EContainerStyleDirection eD, EContainerStyleWrap eW, EContainerStyleVertical eA)
{
	meWrap = eW;
	meDirection = eD;
	meVertical = eA;

	//What it is laid out from has changed.
	LayoutChanged();
}


