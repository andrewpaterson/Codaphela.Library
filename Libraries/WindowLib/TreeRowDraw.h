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
#ifndef __TREE_ROW_DRAW_H__
#define __TREE_ROW_DRAW_H__
#include "SupportLib/ImageDraw.h"
#include "CanvasDraw.h"


//What a tree's owner draws in its rows, in a space of their own before each node's icon and name (CTreeContainer::
//SetRowDraw): a log's lines from commit to commit, say.  The space is the row's height, so what goes off the bottom of
//one row meets what comes in at the top of the next.
class CTreeRowDraw : public CObject
{
CONSTRUCTABLE(CTreeRowDraw);
DESTRUCTABLE(CTreeRowDraw);
public:
	void			Init(void);
	void			Class(void) override;
	void			Free(void) override;

	virtual int32	GetRowDrawWidth(int32 iNode) =0;	//0 for no space.
	virtual void	DrawRow(int32 iNode, CImageDraw* pcDraw, SInt32Vec2 sOrigin, int32 iHeight) =0;	//sOrigin: where the space's top left is; what is drawn past the space's edges is cut off.
};


//A row's space being drawn: cleared, then given to the owner to draw on.
class CTreeRowCanvasDraw : public CCanvasDraw
{
CONSTRUCTABLE(CTreeRowCanvasDraw);
DESTRUCTABLE(CTreeRowCanvasDraw);
protected:
	Ptr<CTreeRowDraw>	mpRowDraw;
	int32				miNode;

public:
	void	Init(void);
	void	Class(void) override;

	void	SetNode(Ptr<CTreeRowDraw> pRowDraw, int32 iNode);
	bool	Draw(Ptr<CCanvas> pCanvas) override;
};


#endif // __TREE_ROW_DRAW_H__

