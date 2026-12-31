/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __CREATURE_TIES_H__
#define __CREATURE_TIES_H__
#include "BaseLib/ArrayTemplate.h"
#include "StandardLib/Object.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "BehaviourPlace.h"


enum ECreatureTie
{
	CTI_None,
	CTI_Family,
	CTI_Partner,
	CTI_Own = 8,	//The first of those that a layer adds.
};


//Why they feel as they do.
enum ETieReason
{
	CTR_None,
	CTR_TimeTogether,
	CTR_Quarrel,
	CTR_Fight,
	CTR_Parting,
	CTR_Own = 16,
};


#define TIES_EACH		8
#define TIE_MOST		100		//A feeling is from less than none of this to all of it.
#define TIE_LIKED		20		//One who's sought out, and
#define TIE_AVOIDED		-40		//one who's kept away from.


//What someone feels for another, who may not feel the same.
struct SCreatureTie
{
	uint16	uiWho;		//BEHAVIOUR_NONE for a tie there isn't.
	uint8	uiKind;		//ECreatureTie, or a layer's own.
	int8	iFeeling;
	uint8	uiReason;	//ETieReason, or a layer's own.
	uint8	uiMet;		//The day they last met, as much of it as fits.

	void	Init(void);
};

DATA_OF_FIXED_WIDTH(SCreatureTie, 6);


//Everyone's ties, TIES_EACH for each.  Family and a partner are kept, and the weakest of the others makes room for a new one.
//Design page: Docs/libraries/procedurallib/behaviour.md
class CTieTable : public CObject
{
CONSTRUCTABLE(CTieTable);
DESTRUCTABLE(CTieTable);
protected:
	CArrayTemplate<SCreatureTie>	masTies;

public:
	void			Init(uint16 uiWhos);
	void			Class(void) override;
	void			Free(void) override;

	bool			Save(CObjectWriter* pcFile) override;
	bool			Load(CObjectReader* pcFile) override;

	SCreatureTie*	Get(uint16 uiWho, uint8 uiTie);
	SCreatureTie*	GetFirst(uint16 uiWho);
	SCreatureTie*	GetNext(uint16 uiWho, SCreatureTie* psTie);
	SCreatureTie*	Find(uint16 uiWho, uint16 uiOther);
	int8			GetFeeling(uint16 uiWho, uint16 uiOther);
	bool			Add(uint16 uiWho, uint16 uiOther, uint8 uiKind, int8 iFeeling, uint8 uiReason, uint16 uiDay);
	void			Remove(uint16 uiWho, uint16 uiOther);
	int8			Change(uint16 uiWho, uint16 uiOther, int8 iBy, uint8 uiReason, uint16 uiDay);

protected:
	bool			IsKept(const SCreatureTie* psTie) const;
};


#endif // __CREATURE_TIES_H__

