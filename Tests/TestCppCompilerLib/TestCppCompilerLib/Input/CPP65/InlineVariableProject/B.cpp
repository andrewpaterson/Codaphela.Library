#include "Shared.h"

int* SharedB(void) { return &giShared; }
int MadeB(void) { return gsCount.iMade; }
