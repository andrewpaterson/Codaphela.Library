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
#ifndef __PERSON_PRISON_H__
#define __PERSON_PRISON_H__
#include "BaseLib/ArrayTemplate.h"
#include "BehaviourOffers.h"
#include "BehaviourTask.h"


//Somebody who's in prison, from when they've got there.
struct SPrisoner
{
	SPlace	sBunk;
	uint16	uiWho;
	uint16	uiFrom;			//The day they came, and
	uint16	uiOut;			//the day they're let go.
	uint16	uiVisitor;		//Who's to see them today, or BEHAVIOUR_NONE.
	uint16	uiVisited;		//The day that somebody last did, or that they came.
	uint16	uiVisitAt;		//The minute of the day that they're to talk from.
	uint8	uiKind;			//What they did, an ECaseKind.
	uint8	uiBooth;		//Which they talk at.
};

DATA_OF_FIXED_WIDTH(SPrisoner, 18);


//Somebody not grown who lives with others while there's nobody at home but who's in prison.
struct SLeftChild
{
	uint16	uiChild;
	uint16	uiHousehold;	//That they come back to.
};

DATA_OF_FIXED_WIDTH(SLeftChild, 4);


class CPersonWorld;
class CFileReader;
class CFileWriter;
struct SCase;


//Who's inside, from when they've got there until they're let go, who comes to see them, and who has their children meanwhile.
class CPersonPrison
{
protected:
	CPersonWorld*				mpcWorld;	//Who they are.  It has this.
	CArrayTemplate<SPrisoner>	masPrisoners;
	CArrayTemplate<SLeftChild>	masLeftChildren;

public:
	virtual void	Init(CPersonWorld* pcWorld);
	virtual void	Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	size			Num(void) const;
	SPrisoner*		Get(size uiPrisoner);
	bool			IsIn(uint16 uiWho);
	SPrisoner*		Find(uint16 uiWho);
	size			NumLeftChildren(void) const;
	bool			MayGo(uint16 uiWho);
	void			GoInside(SCase* psCase);
	uint16			GetTask(SPrisoner* psPrisoner);
	bool			IsEnough(uint16 uiWho);
	void			Pass(void);
	void			FindVisit(uint16 uiWho, SWant* psWant);
	bool			EndVisit(uint16 uiWho);
	void			Forget(uint16 uiWho);
	void			ForgetLeftHome(uint16 uiHousehold);

protected:
	SPrisoner*		FindVisited(uint16 uiWho);
	SLeftChild*		GetLeftChild(size uiChild);
	virtual uint8	NumBooths(void);
	bool			IsAtBooth(uint16 uiWho, uint16 uiTask);
	bool			LeavesChildren(uint16 uiWho);
	void			SendChildren(uint16 uiWho);
	void			TakeChildTo(uint16 uiChild, uint16 uiHousehold);
	void			SettleBoth(uint16 uiFrom, uint16 uiTo);
	void			FetchChildren(uint16 uiHousehold);
	void			LetOut(size uiPrisoner);
	uint16			FindVisitor(SPrisoner* psPrisoner);
	bool			FindBooth(SPrisoner* psPrisoner);
};


#endif // __PERSON_PRISON_H__

