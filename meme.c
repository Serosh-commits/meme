#include<stdio.h>

#include "meme.h"
#include<unistd.h>
#include "memelib.h"
#include<stdbool.h>
#include<stddef.h>
#include<stdint.h>
#include<string.h>
#include<assert.h>

typedef struct metadata {
  size_t size;
  void *heap_ptr_start;
  bool isFree;
}mmd;

static void coalesce(void)
{
    char *current = heaplo();
    char *end = heaphi();

    while (current < end)
    {
        mmd *meta = (mmd *)current;

        if (meta->isFree)
        {
            char *next_addr =
                current + sizeof(mmd) + meta->size;

            while (next_addr < end)
            {
                mmd *next_meta = (mmd *)next_addr;

                if (!next_meta->isFree)
                    break;

                // merge the next free block into the current block.
                meta->size += sizeof(mmd) + next_meta->size;

                next_addr =
                    current + sizeof(mmd) + meta->size;
            }
        }

        current += sizeof(mmd) + meta->size;
    }
}


static mmd *find_free_block(size_t size)
{
  char *current = heaplo();
  char *end = heaphi();
    
  while (current < end) {

    mmd *meta = (mmd *)current;

    if(meta->isFree && meta->size >= size)
    {
        size_t remaining = meta->size - size;

        if(remaining >= sizeof(mmd) + 8){
            mmd *new_meta = (mmd*)((char *)current + sizeof(mmd) + size);
            
            //here we have to create two meta headers here for block splliting feat
            new_meta->size = remaining - sizeof(mmd);
            new_meta->isFree = true;
            new_meta->heap_ptr_start = (char *)new_meta + sizeof(mmd);
            meta->size = size;
        }

        meta->isFree = false;
        return meta;
    } 

    current += sizeof(mmd) + meta->size;
 }

  return NULL;
}

static inline size_t align(size_t size) {
    return (size + 7) & ~7;
}

bool heap_validate(){
        
    char *heap_start = heaplo();
    char *heap_end = heaphi();

    while(heap_start < heap_end){
        
        size_t remaining = (size_t)(heap_end - heap_start);

        if(remaining < sizeof(mmd)){
            return false;
        }

        mmd *meta = (mmd *)heap_start;

        if(meta->size == 0){
            return false;
        }

        if((meta->size) % 8 != 0){
            return false;
        }

        //for the payload
        remaining -= sizeof(mmd);
        if(meta->size > remaining){
            return false;
        }

        heap_start += meta->size + sizeof(mmd);
    }
}

void mem_page_show(mmd *meta){
  printf("pointer addr : %p , pointer size : %zu\n",meta->heap_ptr_start, meta->size);
}


void *meme_alloc(size_t size){
      if(size == 0){
        return NULL;
      }
       
      if (size > SIZE_MAX - 7) {
        return NULL;
      }
      size_t aligned_size = align(size);

      mmd *meta = find_free_block(aligned_size);
        
      if(meta != NULL)
      {
        meta->isFree = false;

        assert(heap_validate());
        return meta->heap_ptr_start;
      }
      
      if(aligned_size > SIZE_MAX - sizeof(mmd) ) {
        return NULL;
      }
     
      size_t total_size = aligned_size + sizeof(mmd);
      void *new_ptr = meme_sbrk(total_size);
      if(new_ptr == (void *)-1){
      printf("the genreated pointer failed :)\n");
      return NULL;
  }
    meta = (mmd *)new_ptr;
   void *payload = (char *)new_ptr + sizeof(mmd);

  meta->size = aligned_size;
  meta->isFree = false;
  meta->heap_ptr_start = payload;

  assert(heap_validate());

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
    coalesce();
    
    assert(heap_validate());
}


void *meme_calloc(size_t size,size_t n){
  if(size == 0 || n == 0){
    return NULL;
  }
  
  if(n != 0 && size >SIZE_MAX / n){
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
  
  
  void *b = meme_alloc(100);
  void *c = meme_alloc(200);

  printf("b = %p\n",b);
  printf("c = %p\n", c);

  meme_free(b);

  void *h = meme_alloc(80);

  printf("h = %p\n", h);

  if (h == b) {
      printf("SUCCESS: memory was reused\n");
  } else {
      printf("FAIL: new memory was allocated\n");
  }

  printf("block splliting test \n");

  void *a = meme_alloc(128);
  meme_free(a);

  void *b1 = meme_alloc(32);
  void *b2 = meme_alloc(32);

  printf("original block: %p\n", a);
  printf("first  allocation: %p\n", b1);
  printf("second allocation: %p\n", b2);

  printf("first reuse: %s\n",
       (a == b1) ? "PASS" : "FAIL");

  printf("second  reuse: %s\n",
       (b2 != NULL && b2 != b1) ? "pass" : "fail :)");
  deinit();
  return 0;
 }
