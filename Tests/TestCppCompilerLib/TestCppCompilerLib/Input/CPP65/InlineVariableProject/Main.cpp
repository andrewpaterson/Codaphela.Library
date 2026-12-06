#include "Shared.h"

//giShared is the same object in A.cpp, B.cpp and here, and gsCount is constructed once.
int main(void)
{
	int r = (SharedA() == SharedB()) + (*SharedA() == 5) * 2 + (giConstructions == 1) * 4 + ((MadeA() == 1) && (MadeB() == 1)) * 8;

	*SharedA() = 9;
	return r + (*SharedB() == 9) * 16 + (giShared == 9) * 32;
}
