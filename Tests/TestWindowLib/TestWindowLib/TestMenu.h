#ifndef __TEST_MENU_H__
#define __TEST_MENU_H__
#include "StandardLib/Pointer.h"
#include "BaseLib/Int32Vec2.h"


class CFont;
class CWindow;
class CMenuContainer;
class CComponent;


Ptr<CFont>	GenerateMenuFont(Ptr<CWindow> pWindow);
SInt32Vec2	MenuRowCentre(Ptr<CMenuContainer> pMenu, int32 iRow);
SInt32Vec2	ComponentCentre(Ptr<CComponent> pComponent);
void		MoveTo(Ptr<CWindow> pWindow, SInt32Vec2 sPosition);
void		Click(Ptr<CWindow> pWindow);


#endif // __TEST_MENU_H__
