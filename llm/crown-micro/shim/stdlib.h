#pragma once
#include <stddef.h>
extern "C" {
void* malloc(size_t);
void* calloc(size_t,size_t);
void* realloc(void*,size_t);
void free(void*);
void qsort(void*,size_t,size_t,int(*)(const void*,const void*));
}
inline int abs(int x){return x<0?-x:x;}
