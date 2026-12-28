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
#include "PersonWorld.h"


//////////////////////////////////////////////////////////////////////////
//
// The other side of a home that's bought, for which it's more than 0, or sold: a town says who that is.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::HomeTraded(uint16, int32) {}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a bank that would lend them so much for a home.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::IsLoanToBeHad(uint16, int32) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// Before they move there, whether it's bought or let.  What they have already is sold first, as that's part of what they pay with.  False
// if they can't pay for it, and then nothing's changed.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonWorld::BuyHome(uint16 uiHousehold, uint16 uiDwelling)
{
	SHousehold*	psHousehold;
	int32		iPrice;
	int32		iHas;
	int32		iLent;

	psHousehold = mpHouseholds->Get(uiHousehold);
	iPrice = mpHouseholds->GetDwelling(uiDwelling)->iPrice;
	iHas = psHousehold->iMoney + mpHouseholds->GetDwelling(psHousehold->uiDwelling)->iPrice - psHousehold->iLoan - (int32)mpHouseholds->GetDwelling(uiDwelling)->uiRent * PLENTY_RENTS;		//But for some that they keep.
	iLent = (iPrice > iHas) ? iPrice - iHas : 0;
	iLent = (iLent > iPrice - mpHouseholds->GetDeposit(uiDwelling)) ? iPrice - mpHouseholds->GetDeposit(uiDwelling) : iLent;
	if ((iPrice > 0) && ((psHousehold->iMoney + mpHouseholds->GetDwelling(psHousehold->uiDwelling)->iPrice - psHousehold->iLoan + iLent < iPrice) || ((iLent > 0) && !IsLoanToBeHad(uiHousehold, iLent))))
	{
		return false;
	}
	SellHome(uiHousehold);
	if (iPrice == 0)
	{
		return true;
	}
	if (iLent > 0)
	{
		mpHouseholds->Earn(uiHousehold, iLent);
		MoneyMoved(uiHousehold, BEHAVIOUR_NONE, iLent, MW_Bank);
		mpHouseholds->SetLoan(uiHousehold, iLent + iLent / 100 * HOME_INTEREST);
	}
	mpHouseholds->Spend(uiHousehold, iPrice);
	HomeTraded(uiDwelling, iPrice);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// If it's theirs.  The bank has what's still owed for it first.
//
//////////////////////////////////////////////////////////////////////////
void CPersonWorld::SellHome(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	int32		iPrice;
	int32		iPaid;

	psHousehold = mpHouseholds->Get(uiHousehold);
	iPrice = mpHouseholds->GetDwelling(psHousehold->uiDwelling)->iPrice;
	if (iPrice == 0)
	{
		return;
	}
	mpHouseholds->Earn(uiHousehold, iPrice);
	HomeTraded(psHousehold->uiDwelling, -iPrice);
	iPaid = (psHousehold->iLoan < psHousehold->iMoney) ? psHousehold->iLoan : psHousehold->iMoney;
	if ((iPaid > 0) && mpHouseholds->Spend(uiHousehold, iPaid))
	{
		MoneyMoved(uiHousehold, BEHAVIOUR_NONE, -iPaid, MW_Bank);
	}
	mpHouseholds->SetLoan(uiHousehold, 0);
}
