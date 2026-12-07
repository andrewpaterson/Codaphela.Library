#ifndef __TEST_LABEL_H__
#define __TEST_LABEL_H__
#include "StandardLib/Pointer.h"


class CFont;
class CWindowTheme;


Ptr<CFont>			ReadLabelFont(void);
Ptr<CWindowTheme>	CreateTestTheme(Ptr<CFont> pFont);
void				ValidateLabelObjects(void);
void				AssertLabelObjectsRemoved(void);


#endif // __TEST_LABEL_H__
