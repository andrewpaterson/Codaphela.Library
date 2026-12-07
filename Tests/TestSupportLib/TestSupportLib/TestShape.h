#ifndef __TEST_SHAPE_H__
#define __TEST_SHAPE_H__
#include "BaseLib/Float32Vec3.h"


class CShape;
class CBaseObject;


float32			TestShapeRandom(uint32* puiState);
void			AssertShapeGradient(CShape* pcShape, SFloat32Vec3* psPosition, float32 fX, float32 fY, float32 fZ);
bool			TestShapeWrite(char* szDirectory, CShape* pcShape);
CBaseObject*	TestShapeRead(char* szDirectory, const char* szName);


#endif // __TEST_SHAPE_H__
