//An inline variable (C++17) is one object in every unit that defines it: each unit writes it in a COMDAT section and
//the linker keeps one, with its initialisation.
#ifndef __SHARED_H__
#define __SHARED_H__

inline int giConstructions = 0;
struct SCount { int iMade; SCount() { iMade = ++giConstructions; } };
inline int giShared = 5;
inline SCount gsCount;

int* SharedA(void);
int* SharedB(void);
int MadeA(void);
int MadeB(void);

#endif // __SHARED_H__
