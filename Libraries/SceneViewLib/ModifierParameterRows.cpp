/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SceneViewLib

Codaphela SceneViewLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SceneViewLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SceneViewLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "ModifierParameterRows.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModifierParameterRows::Init(Ptr<CForm> pForm, CWindowTheme* pcTheme)
{
	PreInit();
	mpForm = pForm;
	mpcTheme = pcTheme;
	mapFields.Init();
	mapModifiers.Init();
	maiParameters.Init();
	mapSeedButtons.Init();
	maiSeedFields.Init();
	mbAdvanced = false;
	miAdvancedRow = -1;
	mpForm->GetSectionEvent()->Add(this, &CModifierParameterRows::SectionClicked);
	mpChanged = NULL;
	miChanged = -1;
	mfSize = 1;
	mcChanged.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: the fields described, as each class describes its own.
void CModifierParameterRows::Class(void)
{
	Transient();
	M_Pointer(mpForm);
	U_Pointer(mpcTheme);
	M_Embedded(mapFields);
	M_Embedded(mapModifiers);
	U_Unknown(CArrayInt, maiParameters);
	M_Embedded(mapSeedButtons);
	U_Unknown(CArrayInt, maiSeedFields);
	U_Bool(mbAdvanced);
	U_Int32(miAdvancedRow);
	M_Pointer(mpChanged);
	U_Int32(miChanged);
	U_Float64(mfSize);
	U_Unknown(CComponentEvent<CModifierParameterRows>, mcChanged);
}


void CModifierParameterRows::Free(void)
{
	if (mpForm.IsNotNull())
	{
		mpForm->GetSectionEvent()->Remove(this);
	}
	mcChanged.Kill();
	maiSeedFields.Kill();
	maiParameters.Kill();
}


void CModifierParameterRows::SetSize(float64 fSize) { mfSize = (fSize > 0) ? fSize : 1; }
float64 CModifierParameterRows::GetSize(void) const { return mfSize; }
size CModifierParameterRows::NumFields(void) { return mapFields.NumElements(); }
Ptr<CMeshModifier> CModifierParameterRows::GetChanged(void) const { return mpChanged; }
int32 CModifierParameterRows::GetChangedParameter(void) const { return miChanged; }
int32 CModifierParameterRows::GetAdvancedRow(void) const { return miAdvancedRow; }
void CModifierParameterRows::SectionClicked(CForm* pcForm) { mbAdvanced = (miAdvancedRow == -1) ? mbAdvanced : pcForm->IsSectionOpen(miAdvancedRow); }
CComponentEvent<CModifierParameterRows>* CModifierParameterRows::GetChangeEvent(void) { return &mcChanged; }


Ptr<CComponent> CModifierParameterRows::GetField(int32 iField)
{
	if ((iField < 0) || ((size)iField >= mapFields.NumElements()))
	{
		return NULL;
	}
	return mapFields.Get(iField);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CModifierParameterRows::HasDistances(void)
{
	size	i;

	for (i = 0; i < mapFields.NumElements(); i++)
	{
		if (mapModifiers.Get(i)->GetParameter(maiParameters.GetValue(i))->eUnits == MMPU_Distance)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The form has a row for each of pModifier's parameters, after what it
// has, showing its value: the advanced ones after the rest.  The fields
// are in the parameters' order whichever rows they're on.
//
//////////////////////////////////////////////////////////////////////////
void CModifierParameterRows::Add(Ptr<CMeshModifier> pModifier)
{
	size	uiFirst;
	int32	i;
	bool	bAnyAdvanced;

	uiFirst = mapFields.NumElements();
	bAnyAdvanced = false;
	for (i = 0; i < pModifier->NumParameters(); i++)
	{
		KeepField(pModifier, i);
		if (pModifier->GetParameter(i)->bAdvanced)
		{
			bAnyAdvanced = true;
		}
		else
		{
			PlaceField(uiFirst + i);
		}
	}
	if (!bAnyAdvanced)
	{
		return;
	}

	miAdvancedRow = mpForm->AddSection("Advanced", mbAdvanced);
	for (i = 0; i < pModifier->NumParameters(); i++)
	{
		if (pModifier->GetParameter(i)->bAdvanced)
		{
			PlaceField(uiFirst + i);
		}
	}
	mpForm->EndSection();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModifierParameterRows::AddParameter(Ptr<CMeshModifier> pModifier, int32 iParameter)
{
	KeepField(pModifier, iParameter);
	PlaceField(mapFields.NumElements() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A field for a parameter, showing its value, not yet on the form.
//
//////////////////////////////////////////////////////////////////////////
void CModifierParameterRows::KeepField(Ptr<CMeshModifier> pModifier, int32 iParameter)
{
	mapFields.Add(MakeField(pModifier->GetParameter(iParameter)));
	mapModifiers.Add(pModifier);
	maiParameters.Add(iParameter);
	ShowValue(mapFields.NumElements() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The form's next row is a field's.  Only a choice's name is a label: the
// others have theirs in them.
//
//////////////////////////////////////////////////////////////////////////
void CModifierParameterRows::PlaceField(size uiField)
{
	const SMeshModifierParameter*	psParameter;

	psParameter = mapModifiers.Get(uiField)->GetParameter(maiParameters.GetValue(uiField));
	if (psParameter->eUnits == MMPU_Seed)
	{
		mpForm->AddRow(NULL, MakeSeedRow(uiField));
		return;
	}
	mpForm->AddRow((psParameter->eKind == MMPK_Choice) ? psParameter->szName : NULL, mapFields.Get(uiField));
}


//////////////////////////////////////////////////////////////////////////
//
// The holder has taken the form's rows away.
//
//////////////////////////////////////////////////////////////////////////
void CModifierParameterRows::Forget(void)
{
	mapFields.RemoveAll();
	mapModifiers.RemoveAll();
	maiParameters.RemoveAll();
	mapSeedButtons.RemoveAll();
	maiSeedFields.RemoveAll();
	miAdvancedRow = -1;
	mpChanged = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModifierParameterRows::ShowValues(void)
{
	size	i;

	for (i = 0; i < mapFields.NumElements(); i++)
	{
		ShowValue(i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A field of the parameter's kind, its value yet to be shown.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CModifierParameterRows::MakeField(const SMeshModifierParameter* psParameter)
{
	Ptr<CNumberField>	pNumber;
	Ptr<CCheckBox>		pBox;
	Ptr<CComboBox>		pChoice;
	CChars				szName;
	int32				i;

	if (psParameter->eKind == MMPK_Bool)
	{
		pBox = OLMalloc<CCheckBox>(Lifetime(), mpForm->GetWindow(), mpcTheme, psParameter->szName, false);
		pBox->SetAlignment(CSH_Left, CSV_Center);
		pBox->GetChangeEvent()->Add(this, &CModifierParameterRows::BoxChanged);
		return pBox;
	}
	if (psParameter->eKind == MMPK_Choice)
	{
		pChoice = OLMalloc<CComboBox>(Lifetime(), mpForm->GetWindow(), mpcTheme);
		for (i = 0; i < psParameter->iNumChoices; i++)
		{
			pChoice->AddItem(psParameter->paszChoices[i]);
		}
		pChoice->SetAlignment(CSH_Stretch, CSV_Center);
		pChoice->GetSelectionEvent()->Add(this, &CModifierParameterRows::ChoiceChanged);
		return pChoice;
	}

	szName.Init(psParameter->szName);
	if (psParameter->eUnits == MMPU_Distance)
	{
		szName.Append(" (%)");
	}
	else if (psParameter->eUnits == MMPU_Degrees)
	{
		szName.Append(" (degrees)");
	}
	pNumber = OLMalloc<CNumberField>(Lifetime(), mpForm->GetWindow(), mpcTheme, szName.Text(), 0.0);
	szName.Kill();
	pNumber->SetWhole(psParameter->eKind == MMPK_Whole);
	if (psParameter->eUnits == MMPU_Distance)
	{
		pNumber->SetRange(psParameter->fMinimum * 100.0, psParameter->fMaximum * 100.0);
	}
	else if (psParameter->eUnits == MMPU_Length)
	{
		pNumber->SetMinimum(psParameter->fMinimum);
	}
	else
	{
		pNumber->SetRange(psParameter->fMinimum, psParameter->fMaximum);
	}
	pNumber->SetAlignment(CSH_Stretch, CSV_Center);
	pNumber->GetChangeEvent()->Add(this, &CModifierParameterRows::NumberChanged);
	return pNumber;
}


//////////////////////////////////////////////////////////////////////////
//
// A seed's number, and a button beside it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CModifierParameterRows::MakeSeedRow(size uiField)
{
	Ptr<CGridContainer>	pRow;
	Ptr<CButton>		pButton;

	pButton = OLMalloc<CButton>(Lifetime(), mpForm->GetWindow(), mpcTheme, "New");
	pButton->GetClickEvent()->Add(this, &CModifierParameterRows::NewSeedClicked);
	pRow = OLMalloc<CGridContainer>(Lifetime(), mpForm->GetWindow());
	pRow->SetAlignment(CSH_Stretch, CSV_Center);
	pRow->AddComponent(mapFields.Get(uiField), 0, 0, 1, 1, 1, 0);
	pRow->AddGap(1, 0, mpcTheme->GetMetric(TM_DialogRowGap), 1);
	pRow->AddComponent(pButton, 2, 0);
	mapSeedButtons.Add(pButton);
	maiSeedFields.Add((int)uiField);
	return pRow;
}


Ptr<CButton> CModifierParameterRows::GetSeedButton(int32 iField)
{
	size	i;

	i = maiSeedFields.Find(iField);
	return (i == ARRAY_ELEMENT_NOT_FOUND) ? Ptr<CButton>() : mapSeedButtons.Get(i);
}


//////////////////////////////////////////////////////////////////////////
//
// The number after this seed, or its least after its greatest: what a
// seed makes is nothing like what the one before it does.
//
//////////////////////////////////////////////////////////////////////////
void CModifierParameterRows::NewSeedClicked(CButton* pcButton)
{
	const SMeshModifierParameter*	psParameter;
	CComponent*						pcField;
	float64							fSeed;
	int32							iField;
	size							i;

	for (i = 0; i < mapSeedButtons.NumElements(); i++)
	{
		if (&mapSeedButtons.Get(i) == pcButton)
		{
			iField = maiSeedFields.GetValue(i);
			pcField = &mapFields.Get(iField);
			psParameter = mapModifiers.Get(iField)->GetParameter(maiParameters.GetValue(iField));
			fSeed = mapModifiers.Get(iField)->GetParameterValue(maiParameters.GetValue(iField)) + 1;
			fSeed = (fSeed > psParameter->fMaximum) ? psParameter->fMinimum : fSeed;
			static_cast<CNumberField*>(pcField)->SetValue(fSeed);
			Set(pcField, fSeed);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModifierParameterRows::ShowValue(size uiField)
{
	Ptr<CMeshModifier>				pModifier;
	const SMeshModifierParameter*	psParameter;
	CComponent*						pcField;
	float64							fValue;

	pModifier = mapModifiers.Get(uiField);
	psParameter = pModifier->GetParameter(maiParameters.GetValue(uiField));
	fValue = pModifier->GetParameterValue(maiParameters.GetValue(uiField));
	pcField = &mapFields.Get(uiField);
	if (psParameter->eKind == MMPK_Bool)
	{
		static_cast<CCheckBox*>(pcField)->SetTicked(fValue != 0);
	}
	else if (psParameter->eKind == MMPK_Choice)
	{
		static_cast<CComboBox*>(pcField)->Select((int32)fValue);
	}
	else
	{
		static_cast<CNumberField*>(pcField)->SetValue(fValue * ShownScale(psParameter));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A field shows fValue, in its parameter's shown units.
//
//////////////////////////////////////////////////////////////////////////
void CModifierParameterRows::Set(CComponent* pcField, float64 fValue)
{
	Ptr<CMeshModifier>	pModifier;
	int32				iField;
	int32				iParameter;

	iField = Find(pcField);
	if (iField < 0)
	{
		return;
	}
	pModifier = mapModifiers.Get(iField);
	iParameter = maiParameters.GetValue(iField);
	fValue /= ShownScale(pModifier->GetParameter(iParameter));
	if (pModifier->GetParameterValue(iParameter) == fValue)
	{
		return;  //ShowValues' own, where a field tells of being set.
	}
	pModifier->SetParameterValue(iParameter, fValue);
	mpChanged = pModifier;
	miChanged = iParameter;
	mcChanged.Call(this);
}


void CModifierParameterRows::NumberChanged(CNumberField* pcField) { Set(pcField, pcField->GetValue()); }
void CModifierParameterRows::BoxChanged(CCheckBox* pcBox) { Set(pcBox, pcBox->IsTicked() ? 1 : 0); }
void CModifierParameterRows::ChoiceChanged(CComboBox* pcChoice) { Set(pcChoice, pcChoice->GetSelected()); }


//////////////////////////////////////////////////////////////////////////
//
// The index of a field, -1 if it isn't one of the rows'.
//
//////////////////////////////////////////////////////////////////////////
int32 CModifierParameterRows::Find(CComponent* pcField)
{
	size	i;

	for (i = 0; i < mapFields.NumElements(); i++)
	{
		if (&mapFields.Get(i) == pcField)
		{
			return (int32)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// What a value is multiplied by to be shown: a distance is shown as a
// percentage of the size.
//
//////////////////////////////////////////////////////////////////////////
float64 CModifierParameterRows::ShownScale(const SMeshModifierParameter* psParameter)
{
	if ((psParameter != NULL) && (psParameter->eUnits == MMPU_Distance))
	{
		return 100.0 / mfSize;
	}
	return 1;
}

