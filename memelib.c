#include<stdio.h>
#include<stdlib.h>
#include"memelib.h"

#define MAX_HEAP (512 * (1 << 20))

static char* mem_heap;
static char* mem_brk;
static char* mem_max_addr;

void mem_init(void){
  mem_heap = (char *)malloc(MAX_HEAP);
  if(mem_heap == NULL){
    fprintf(stderr, "meminit failed : failed to initialize the heap :)\n");
  }
  mem_brk = mem_heap;
  mem_max_addr = mem_heap + MAX_HEAP;
}

void deinit(void){
  free(mem_heap);
}

void reset_brk(void){
  mem_brk = mem_heap;
}

void *meme_sbrk(size_t size){
  char *prev_ptr = mem_brk;

  if(mem_brk + size > mem_max_addr || mem_brk + size < mem_brk){
    fprintf(stderr, "either ur size is zero or heap mem excceded Check it out ->\n");
    return (void *)-1;
  }
  mem_brk += size;
  return prev_ptr;
}
 
void *heaplo(void)
{
  return (void *)(mem_heap);
}

void *current_brk(void)
{
  return (void *)mem_brk;
}

void *heaphi(void){
  return (void *)(mem_max_addr);
}

size_t proc_heap(void){
  return (mem_max_addr - mem_heap);
}


