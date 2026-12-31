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
#ifndef __PERSON_STEALING_H__
#define __PERSON_STEALING_H__
#include "BaseLib/ArrayTemplate.h"
#include "PersonCrimes.h"


//Something that was, by whoever took it last.
struct SStolenThing
{
	uint32	uiItem;
	uint16	uiBy;			//BEHAVIOUR_NONE once they're gone.
	uint16	uiFrom;			//Whose it was, or BEHAVIOUR_NONE
	uint16	uiShop;			//if it was a shop's, by the town's number for that.
	uint16	uiDay;
};

DATA_OF_FIXED_WIDTH(SStolenThing, 12);


class CPersonWorld;
class CFileReader;
class CFileWriter;


//What's been stolen and by whom: taking it from a shop, who runs after them, and what becomes of it.  The things are the item store's.
class CPersonStealing
{
protected:
	CPersonWorld*					mpcWorld;	//Who they are.  It has this.
	CArrayTemplate<SStolenThing>	masStolen;

public:
	void			Init(CPersonWorld* pcWorld);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	bool			IsRunAfter(uint16 uiWho);
	size			Num(void) const;
	SStolenThing*	Get(size uiStolen);
	SStolenThing*	Find(uint32 uiItem);
	void			Add(uint32 uiItem, uint16 uiBy, uint16 uiFrom, uint16 uiShop);
	void			Drop(uint32 uiItem);
	uint32			FindLoot(uint16 uiWho);
	void			RunAfter(uint16 uiWho);
	void			GiveBack(uint16 uiBy, bool bOnThem);
	void			Pass(void);
	bool			TakeUnpaid(SCrime* psCrime);
	bool			IsToSell(SStolenThing* psStolen);
	bool			Sell(uint16 uiWho);
	void			Forget(uint16 uiWho);
	bool			IsAtHomeOf(uint32 uiItem, uint16 uiWho);
	bool			IsForSale(uint32 uiItem);
	uint16			FindWhoStoleFrom(uint16 uiHousehold, uint16 uiDay);

protected:
	uint32			FindUnderCoat(uint32 uiShelf);
	void			GiveUpOn(uint16 uiWho);
	void			TakeBack(uint16 uiWho, uint16 uiFrom);
	void			PutBack(SStolenThing* psStolen, uint16 uiBy);
};


#endif // __PERSON_STEALING_H__

