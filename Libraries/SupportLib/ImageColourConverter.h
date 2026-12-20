#ifndef __IMAGE_COLOUR_FORMAT_CONVERTER_H__
#define __IMAGE_COLOUR_FORMAT_CONVERTER_H__
#include "Image.h"


class CImageColourConverter
{
public:
	//noinspection UnusedLibraryFunction: library API: tests and other programs call it, which the analysed solutions don't build.
	static Ptr<CImage>	ConvertFormat(ELifetime eLifetime, Ptr<CImage> pImage, CColourFormatHelper* pcHelper);
	static Ptr<CImage>	ConvertColour(ELifetime eLifetime, Ptr<CImage> pImage, EColourOrder eOrder);
};


#endif // __IMAGE_COLOUR_FORMAT_CONVERTER_H__

