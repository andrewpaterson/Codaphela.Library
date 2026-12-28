/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2009 Andrew Paterson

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
#ifndef __FLOW_CONTAINER_H__
#define __FLOW_CONTAINER_H__
#include "ContainerStyle.h"
#include "Container.h"


//Its components one after another along a line, wrapping onto new lines.
//
//Unless it grows (SetGrows) it asks for the room of a single line.  One that grows asks for as many lines as its components
//wrapped onto in the length that it was last laid out in, as a word wrapped text area does: the window's laid out again where that
//isn't what it asked for.
class CFlowContainer : public CContainer
{
CONSTRUCTABLE(CFlowContainer);
DESTRUCTABLE(CFlowContainer);
protected:
	EContainerStyleWrap			meWrap;
	EContainerStyleDirection	meDirection;
	EContainerStyleHorizontal	meHorizontal;  //Where the block of wrapped lines sits when the flow goes up or down.
	EContainerStyleVertical		meVertical;    //Where the block of wrapped lines sits when the flow goes left or right.  Each component's own alignment places it within its line.
	bool						mbGrows;
	int32						miLineLength;  //What its lines had the last time that it was laid out, -1 before then.

public:
	void		Init(Ptr<CWindow> pWindow);
	void		Class(void) override;

	void		SetRequiredSize(void) override;
	void		Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize) override;

	void		SetFlowStyle(EContainerStyleDirection eD, EContainerStyleWrap eW, EContainerStyleHorizontal eA);
	void		SetFlowStyle(EContainerStyleDirection eD, EContainerStyleWrap eW, EContainerStyleVertical eA);
	void		SetGrows(bool bGrows);
	bool		IsGrowing(void) const;

protected:
	void		Grow(SInt32Vec2* psArea);
	bool		IsHorizontal(void) const;
	bool		IsReversed(void) const;
	int			AlignCross(int iComponentSize, int iAvailableSize);

	void		LayoutLine(SInt32Vec2 sPosition, SInt32Vec2 sLineSize, size iStart, size iEnd);
	void		LayoutWrap(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize);
	SInt32Vec2	CalculateWrappedArea(int iMainLength);
	size		FindLineEnd(size iFirst, int iMainLength, int* piLineLength, int* piLineThickness);
	SInt32Vec2	GetLineSize(Ptr<CComponent> pComponent);
};


#endif // __FLOW_CONTAINER_H__

