#ifndef __DATA_COMPARE_H__
#define __DATA_COMPARE_H__


typedef int	(*DataCompare)(const void* pvLeft, const void* pvRight);


//A compare that needs more than the two elements to order them (a table they index, a text they are offsets into):
//pvContext is the caller's, given to the sort and passed to each compare.
typedef int	(*DataCompareContext)(const void* pvLeft, const void* pvRight, void* pvContext);


#endif // __DATA_COMPARE_H__

