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
#ifndef __PERSON_GANGS_H__
#define __PERSON_GANGS_H__
#include "BaseLib/ArrayTemplate.h"
#include "PersonTopic.h"


#define GANG_NONE		0xff


enum EGangKind
{
	GK_Free,		//Its own.
	GK_Owned,		//Of a family that pays it.
	GK_Family,		//Those who run one.  They've no streets and no colour.

	GK_Num,
};


//Who's in it is in CPersonGangs::GetOf.
struct SGang
{
	int32	iMoney;		//Of all of them together.
	uint16	uiLeader;	//BEHAVIOUR_NONE while there's nobody.
	uint16	uiFrom;		//The town's number for where it's from.
	uint8	uiKind;		//EGangKind.
	uint8	uiColour;	//The town's number.
	uint8	uiMost;		//How many it'd have.
	uint8	uiPays;		//The number of the family that a free one pays to be left alone, from 1, or 0.
};

DATA_OF_FIXED_WIDTH(SGang, 12);


//The gangs there are, who's in them and who leads.
class CPersonGangs : public CPersonTopic
{
protected:
	CArrayTemplate<SGang>	masGangs;
	CArrayTemplate<uint8>	mauiGangs;	//By person, which they're in, or GANG_NONE.

public:
	void			Init(CPersonWorld* pcWorld) override;
	void			Kill(void) override;
	bool			Write(CFileWriter* pcFile) override;
	bool			Read(CFileReader* pcFile) override;
	void			Forget(uint16 uiWho) override;

	size			Num(void) const;
	SGang*			Get(size uiGang);
	uint8			GetOf(uint16 uiWho);
	bool			IsLeader(uint16 uiWho);
	uint8			Add(uint8 uiKind, uint8 uiColour, uint8 uiMost, uint16 uiFrom);
	int32			Count(uint8 uiGang);
	bool			Join(uint16 uiWho, uint8 uiGang);
	void			Leave(uint16 uiWho);
	void			ChooseLeader(uint8 uiGang);
	uint32			GetStanding(uint16 uiWho);
	uint16			FindRecruit(uint8 uiGang);
	virtual bool	MayJoin(uint16 uiWho, uint8 uiGang);
	virtual bool	MayStay(uint16 uiWho, uint8 uiGang);
	void			HasMoved(uint16 uiHousehold);
	int32			GetWage(uint8 uiGang);
	void			PutIn(uint16 uiWho, uint8 uiGang);
	void			Pass(void);

protected:
	virtual void	Fund(uint8 uiGang);
	virtual int32	GetFarFrom(uint16 uiWho, uint8 uiGang);
	void			Pay(uint8 uiGang);
};


#endif // __PERSON_GANGS_H__

