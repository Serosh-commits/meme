#include<stdio.h>
#include "meme.h"
#include<unistd.h>
#include "memelib.h"
#include<stdbool.h>
#include<stddef.h>
#include<stdint.h>
#include<string.h>
typedef struct metadata {
  size_t size;
  void *heap_ptr_start;
  bool isFree;
}mmd;

static inline size_t align(size_t size) {
    return (size + 7) & ~7;
}

void mem_page_show(mmd *meta){
  printf("pointer addr : %p , pointer size : %zu\n",meta->heap_ptr_start, meta->size);
}


void *meme_alloc(size_t size){
      if(size == 0){
        return NULL;
      }

      size_t aligned_size = align(size);

      if(aligned_size > SIZE_MAX - sizeof(mmd) ) {
        return NULL;
      }
      
      size_t total_size = aligned_size + size;
      void *new_ptr = meme_sbrk(total_size);
      if(new_ptr == (void *)-1){
      printf("the genreated pointer failed :)\n");
      return NULL;
  }
   mmd *meta = (mmd *)new_ptr;
   void *payload = (char *)new_ptr + sizeof(mmd);

  meta->size = aligned_size;
  meta->isFree = false;
  meta->heap_ptr_start = payload;
  mem_page_show(meta);
  return payload;
}

void meme_free(void *ptr)
{
    if (ptr == NULL)
        return;

    mmd *meta = (mmd *)((char *)ptr - sizeof(mmd));

    if (meta->isFree) {
        printf("warning: pointer already freed\n");
        return;
    }

    meta->isFree = true;
}


void *meme_calloc(size_t size,size_t n){
  if(size == 0 || n == 0){
    return NULL;
  }
  
  if(size * n > SIZE_MAX){
    fprintf(stderr, "integer overflow detected\n");
    return NULL;
  }

  size_t total_bytes = size*n;

  void *ptr = meme_alloc(total_bytes);
  if(ptr == NULL){
    return NULL;
  }
   
  memset(ptr , 0, total_bytes);
  return ptr;
}

void *meme_realloc(void *ptr, size_t size) {
    if (ptr == NULL) return meme_alloc(size);
    if (size == 0) {
        meme_free(ptr);
        return NULL;
    }

    mmd *meta = (mmd *)((char *)ptr - sizeof(mmd));
    
    if (meta->isFree) return NULL;

    if (size <= meta->size) return ptr;

    void *new_ptr = meme_alloc(size);
    if (new_ptr == NULL) return NULL;

    size_t copy_size = meta->size < size ? meta->size : size;
    memcpy(new_ptr, ptr, copy_size);
    
    meme_free(ptr);
    return new_ptr;
}

int main(){ 

  mem_init();
  printf("malloc test\n");
  char *p = meme_alloc(23);
  char *r = meme_alloc(12);
  char *y = meme_alloc(12);
  printf("pointer : %p",p);
  for(int i = 0; i < 24 ; ++i){
  p[i] = i + 'a';
  printf("pointer number %d : %p \n", i, (void *)&p[i]);
}
   printf("calloc tests \n");
  char *cal1 = meme_calloc(10,5);
  for(int i = 0; i < 2;++i){
    printf("pointer addr: %p\n",&cal1);
  }
  printf("realloc test\n");
  char *reall1 = meme_realloc(p,34);
  printf("realloc pointer : %p", &reall1);
  deinit();
  return 0;
}
