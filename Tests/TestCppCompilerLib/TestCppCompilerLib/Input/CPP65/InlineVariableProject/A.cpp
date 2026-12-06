#include "Shared.h"

int* SharedA(void) { return &giShared; }
int MadeA(void) { return gsCount.iMade; }
