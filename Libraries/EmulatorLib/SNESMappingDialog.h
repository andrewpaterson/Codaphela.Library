/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela EmulatorLib

Codaphela EmulatorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela EmulatorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela EmulatorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __SNES_MAPPING_DIALOG_H__
#define __SNES_MAPPING_DIALOG_H__
#include "StandardLib/Array.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/TextField.h"
#include "SNESKeys.h"
#include "SNESControllerDraw.h"
#include "SNESKeyField.h"


#define SNES_MAPPING_NEW			"New mapping"		//The mapping combo box's last item.
#define SNES_MAPPING_FRAME_MS		30					//Between looks at the keys held.
#define SNES_MAPPING_COLUMNS		4					//Buttons in each row of key fields.


//Makes or changes one of the emulator's SNES key mappings (CSNESKeys): which mapping (an existing one, or a new
//one), its name, and on top a key field (CSNESKeyField) for each of the controller's buttons, over a picture of the
//controller (CSNESControllerDraw).  Choosing a mapping fills in its name and keys.  The picture shows the button whose
//field has the focus, and lights up each button whose key is held, so a mapping can be tried before it is kept.  It
//only asks: GetMappingName and GetKey are what was chosen, for CSNESKeys::SetMapping.
//
//A dialog is an object: make it with OMalloc and keep it in the root, or an object that is, while it's shown.
class CSNESMappingDialog : public CObject
{
CONSTRUCTABLE(CSNESMappingDialog);
DESTRUCTABLE(CSNESMappingDialog);
protected:
	Ptr<CDialog>				mpDialog;
	Ptr<CComboBox>				mpMappings;
	Ptr<CTextField>				mpName;
	CArray<CSNESKeyField>		maFields;		//One for each button, in the order a controller sends them.
	Ptr<CCanvas>				mpCanvas;
	Ptr<CSNESControllerDraw>	mpController;
	CSNESKeys*					mpcKeys;

public:
	void		Init(Ptr<CWindow> pOwner, SDialogLook* psLook, Ptr<CWindowTheme> pTheme, CSNESKeys* pcKeys, size uiMapping);
	void		Class(void) override;
	void		Free(void) override;

	bool		Save(CObjectWriter* pcFile) override;
	bool		Load(CObjectReader* pcFile) override;

	bool		Show(void);
	const char*	GetMappingName(void);
	const char*	GetKey(int iButton);

	void		Tick(void);

protected:
	void		MappingChosen(void);
	void		Fill(size uiMapping);
	Ptr<CForm>	MakeFields(void);
};


#endif // __SNES_MAPPING_DIALOG_H__
