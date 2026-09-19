#ifndef MEM_H
#include "memelib.h"
void *meme_alloc(size_t size);
void meme_free(void *ptr);
void *meme_realloc(void *ptr , size_t size);
void *meme_calloc(size_t size,size_t n);

#endif // !MEM.H


