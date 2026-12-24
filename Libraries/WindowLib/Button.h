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
#ifndef __BUTTON_H__
#define __BUTTON_H__
#include "SupportLib/Font.h"
#include "ImageBorderContainer.h"
#include "WindowTheme.h"
#include "Label.h"
#include "Command.h"
#include "IconComponent.h"
#include "ButtonImages.h"
#include "ComponentEvent.h"


//A button is a face inside a border of image pieces, see CImageBorderContainer.  The face is filled with the face
//colour under a centred caption.  The face needs the caption's size plus the padding and
//stretches with the button.
//
//The button is hit as a whole so it, not its parts, has the pointer over it and takes focus.  A click is a press and
//release with the pointer over the button both times, or space or enter while it has focus.
//
//A window's default button is also clicked by enter when the focussed component doesn't want it.  It is drawn with
//its default images, if it has them, while it is the default.
//
//A button that can't be used (SetEnabled) has a dim caption, isn't clicked by anything and can't have focus, as
//IntelliJ's Commit is until there is something to commit.
class CButton : public CImageBorderContainer
{
CONSTRUCTABLE(CButton);
DESTRUCTABLE(CButton);
protected:
	Ptr<CButtonImages>			mpNormalImages;
	Ptr<CButtonImages>			mpDefaultImages;  //Optional.
	Ptr<CGridContainer>			mpContent;  //The icon and the caption, side by side, on the face.
	Ptr<CIconComponent>			mpIcon;  //Shows nothing without a cel.
	Ptr<CLabel>					mpCaption;
	int32						miIconGap;  //Between the icon and the caption.
	CComponentEvent<CButton>	mcClicked;
	Ptr<CCommand>				mpCommand;  //Run when the button is clicked, NULL for none.
	EButtonState				meState;
	bool						mbPressed;  //Pressed on and not yet released.
	bool						mbDefault;
	bool						mbShowsPushed;  //False keeps the mouse over look while pressed.
	bool						mbHighlighted;  //Has the mouse over look wherever the pointer is.
	bool						mbEnabled;
	Ptr<CFont>					mpFont;  //The caption's.
	Ptr<CFont>					mpDimFont;  //The caption's while it can't be used: the theme's menus', NULL for the same.

public:
	void				Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, const char* szCaption);
	void				Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CImageCel> pIcon, const char* szCaption);
	void				Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, EButtonLook eLook, Ptr<CImageCel> pIcon, const char* szCaption);
	void				Class(void) override;
	void				Free(void) override;

	void				SetCaption(const char* szCaption);
	const char*			GetCaption(void);
	void				SetIcon(Ptr<CImageCel> pIcon);
	Ptr<CImageCel>		GetIcon(void);
	void				SetIconGap(int32 iIconGap);
	Ptr<CIconComponent>	GetIconComponent(void) const;
	Ptr<CLabel>			GetCaptionLabel(void) const;

	CComponentEvent<CButton>*	GetClickEvent(void);
	void						Click(void);
	void						SetCommand(Ptr<CCommand> pCommand);
	Ptr<CCommand>				GetCommand(void) const;
	bool						GetToolTip(CChars* pszDest) override;

	EButtonState		GetState(void) const;
	bool				IsPressed(void) const;
	void				SetDefault(bool bDefault);
	bool				IsDefault(void) const;
	void				SetShowsPushed(bool bShowsPushed);
	void				SetHighlighted(bool bHighlighted);
	bool				IsHighlighted(void) const;
	void				SetEnabled(bool bEnabled);
	bool				IsEnabled(void) const;

	bool				WantsEnter(void) override;

	void				FocusOrMouseOverChanged(void) override;
	virtual void		ActivateComponent(int x, int y);
	virtual void		ExecuteComponent(int x, int y);
	virtual void		KeyClick(void);

protected:
	void				Init(Ptr<CWindow> pWindow, Ptr<CButtonImages> pImages, Ptr<CButtonImages> pDefaultImages, Ptr<CImageCel> pIcon, Ptr<CFont> pFont, const char* szCaption);
	void				UpdateState(void);
	void				UpdateLook(void);
	SInt32Vec2			GetContentSize(void) override;
	void				UpdateContent(void);
	bool				HasCaption(void);
};


#endif // __BUTTON_H__

