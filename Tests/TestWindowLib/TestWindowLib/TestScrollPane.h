#ifndef __TEST_SCROLL_PANE_H__
#define __TEST_SCROLL_PANE_H__
#include "StandardLib/Pointer.h"


class CScrollBarImages;
class CWindowTheme;


Ptr<CScrollBarImages>	CreateScrollBarImages(void);
Ptr<CWindowTheme>		CreateScrollPaneTheme(Ptr<CScrollBarImages> pImages);


#endif // __TEST_SCROLL_PANE_H__
