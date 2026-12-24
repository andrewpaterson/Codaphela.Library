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
#ifndef __MODIFIER_PARAMETER_ROWS_H__
#define __MODIFIER_PARAMETER_ROWS_H__
#include "BaseLib/ArrayInt.h"
#include "StandardLib/Array.h"
#include "SupportLib/MeshModifier.h"
#include "WindowLib/Button.h"
#include "WindowLib/CheckBox.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/ComponentEvent.h"
#include "WindowLib/Form.h"
#include "WindowLib/NumberField.h"


//The rows of a form that show modifiers' parameters (CMeshModifier::GetParameter) and set them: a number field for a float or a
//whole number, its name saying its units, a check box for a bool and a combo box for a choice.  A distance is shown as a
//percentage of the size it's given (SetSize), a length as it is, with no greatest value to drag to, and an angle in degrees.
//A seed has a New button beside its number, which takes the next.
//
//Add gives the form a row for each parameter of a modifier, and AddParameter a row for one of them.  A field changed sets its
//parameter and calls the change event, for its holder to touch the stack the modifier is in (GetChanged is the modifier).
//ShowValues shows the parameters as they are now, when something else set them, in the fields there are.  The form's rows are
//its holder's to take away
//(CForm::RemoveAllRows), with Forget.
class CModifierParameterRows : public CObject
{
CONSTRUCTABLE(CModifierParameterRows);
DESTRUCTABLE(CModifierParameterRows);
protected:
	Ptr<CForm>									mpForm;
	CWindowTheme*								mpcTheme;  //Not held.
	CArray<CComponent>							mapFields;
	CArray<CMeshModifier>						mapModifiers;  //The modifier each field is of,
	CArrayInt									maiParameters;  //and which of its parameters.
	CArray<CButton>								mapSeedButtons;  //The New button of each seed,
	CArrayInt									maiSeedFields;  //and which field is its number's.
	Ptr<CMeshModifier>							mpChanged;  //The modifier last changed,
	int32										miChanged;  //and which of its parameters.
	float64										mfSize;  //What a distance is a share of.
	CComponentEvent<CModifierParameterRows>		mcChanged;

public:
	void										Init(Ptr<CForm> pForm, CWindowTheme* pcTheme);
	void										Class(void) override;
	void										Free(void) override;

	void										SetSize(float64 fSize);  //For the rows added next.
	float64										GetSize(void) const;
	void										Add(Ptr<CMeshModifier> pModifier);
	void										AddParameter(Ptr<CMeshModifier> pModifier, int32 iParameter);
	void										Forget(void);
	void										ShowValues(void);
	size										NumFields(void);
	bool										HasDistances(void);  //Some field shows a share of the size.
	Ptr<CComponent>								GetField(int32 iField);  //NULL past the last.
	Ptr<CButton>								GetSeedButton(int32 iField);  //NULL for a field that isn't a seed's.
	Ptr<CMeshModifier>							GetChanged(void) const;
	int32										GetChangedParameter(void) const;
	CComponentEvent<CModifierParameterRows>*	GetChangeEvent(void);

	void										NumberChanged(CNumberField* pcField);
	void										BoxChanged(CCheckBox* pcBox);
	void										ChoiceChanged(CComboBox* pcChoice);
	void										NewSeedClicked(CButton* pcButton);

protected:
	Ptr<CComponent>								AddField(const SMeshModifierParameter* psParameter);
	void										AddSeedRow(Ptr<CNumberField> pNumber);
	void										ShowValue(size uiField);
	void										Set(CComponent* pcField, float64 fValue);
	int32										Find(CComponent* pcField);
	float64										ShownScale(const SMeshModifierParameter* psParameter);
};


#endif // __MODIFIER_PARAMETER_ROWS_H__

