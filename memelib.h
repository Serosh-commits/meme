#ifndef MEM_LIB_H

void mem_init(void);
void deinit(void);
void reset_brk(void);

void *meme_sbrk(size_t size);
void *heaplo(void);
void *heaphi(void);
size_t proc_heap_size(void);
#endif // !MEM_LIB_H

