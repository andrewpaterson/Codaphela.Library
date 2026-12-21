#ifndef __TEST_TEXT_AREA_BACKGROUNDS_H__
#define __TEST_TEXT_AREA_BACKGROUNDS_H__
#include "SupportLib/ImageCel.h"
#include "WindowLib/TextBackgrounds.h"


void			AssertTextAreaBackground(ETextAreaBackground eType, size uiStart, size uiEnd, STextAreaBackground* psBackground);
Ptr<CImageCel>	CreateTestBackgroundCel(int32 iWidth, int32 iHeight, int32 iInset);


#endif // __TEST_TEXT_AREA_BACKGROUNDS_H__
