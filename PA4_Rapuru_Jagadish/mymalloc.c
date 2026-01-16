#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

#define MBLOCK_HEADER_SZ offsetof(mblock_t, payload)
#define MIN_ALLOC_SIZE 1024
#define ALIGNMENT 8
#define MIN_BLOCK_SIZE (sizeof(mblock_t) + ALIGNMENT)
#define SSIZE_MAX ((size_t)-1 / 2)


#define ALIGN(size) (((size) + (ALIGNMENT-1)) & ~(ALIGNMENT-1))

typedef struct _mblock_t {
    struct _mblock_t *prev;
    struct _mblock_t *next;
    size_t size;
    int status;  
    void *payload;
} mblock_t;

typedef struct _mlist_t {
    mblock_t *head;
} mlist_t;

mlist_t mlist = {NULL};  

void *mymalloc(size_t size);
void myfree(void *ptr);
mblock_t *findLastMemlistBlock(void);
mblock_t *findFreeBlockOfSize(size_t size);
void splitBlockAtSize(mblock_t *block, size_t newSize);
void coalesceBlockPrev(mblock_t *freedBlock);
void coalesceBlockNext(mblock_t *freedBlock);
mblock_t *growHeapBySize(size_t size);
void printMemList(const mblock_t *headptr);


void *mymalloc(size_t size) {
    if (size == 0 || size > SSIZE_MAX) {
        errno = EINVAL;
        return NULL;
    }

    size_t aligned_size = ALIGN(size);
    
    mblock_t *block = findFreeBlockOfSize(aligned_size);
    if (block) {
        splitBlockAtSize(block, aligned_size);
        block->status = 1;
        return &(block->payload);
    }

    block = growHeapBySize(aligned_size);
    if (!block) {
        errno = ENOMEM;
        return NULL;
    }
    return &(block->payload);
}

void myfree(void *ptr) {
    if (!ptr) return;

    mblock_t *block = (mblock_t *)((char *)ptr - MBLOCK_HEADER_SZ);
    
    void *heap_end = sbrk(0);
    if ((void *)block < (void *)mlist.head || (void *)block >= heap_end) {
        fprintf(stderr, "Invalid free address\n");
        return;
    }

    block->status = 0;
    coalesceBlockPrev(block);
    coalesceBlockNext(block);
}


mblock_t *findLastMemlistBlock(void) {
    mblock_t *current = mlist.head;
    while (current && current->next) {
        current = current->next;
    }
    return current;
}

mblock_t *findFreeBlockOfSize(size_t size) {
    mblock_t *current = mlist.head;
    while (current) {
        if (current->status == 0 && current->size >= size) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

void splitBlockAtSize(mblock_t *block, size_t newSize) {
    size_t total_block_size = block->size + MBLOCK_HEADER_SZ;
    size_t remaining_size = total_block_size - (newSize + MBLOCK_HEADER_SZ);

    if (remaining_size >= MIN_BLOCK_SIZE) {
        mblock_t *remainingBlock = (mblock_t *)((char *)block + MBLOCK_HEADER_SZ + newSize);
        remainingBlock->size = remaining_size - MBLOCK_HEADER_SZ;
        remainingBlock->status = 0;
        remainingBlock->next = block->next;
        remainingBlock->prev = block;

        if (block->next) {
            block->next->prev = remainingBlock;
        }

        block->size = newSize;
        block->next = remainingBlock;
    }
}

void coalesceBlockPrev(mblock_t *freedBlock) {
    if (freedBlock->prev && freedBlock->prev->status == 0) {
        mblock_t *prev = freedBlock->prev;
        prev->size += MBLOCK_HEADER_SZ + freedBlock->size;
        prev->next = freedBlock->next;
        
        if (freedBlock->next) {
            freedBlock->next->prev = prev;
        }
    }
}

void coalesceBlockNext(mblock_t *freedBlock) {
    
    while (freedBlock->next && freedBlock->next->status == 0) {
        freedBlock->size += MBLOCK_HEADER_SZ + freedBlock->next->size;
        freedBlock->next = freedBlock->next->next;
        
        if (freedBlock->next) {
            freedBlock->next->prev = freedBlock;
        }
    }
}

mblock_t *growHeapBySize(size_t size) {
    size_t total_size = ALIGN(size + MBLOCK_HEADER_SZ);
    if (total_size < MIN_ALLOC_SIZE) {
        total_size = MIN_ALLOC_SIZE;
    }

    mblock_t *new_block = sbrk(total_size);
    if (new_block == (void *)-1) {
        return NULL;
    }

    new_block->size = total_size - MBLOCK_HEADER_SZ;
    new_block->status = 0;
    new_block->prev = NULL;
    new_block->next = NULL;

    mblock_t *last = findLastMemlistBlock();
    if (last) {
        last->next = new_block;
        new_block->prev = last;

       
        if (last->status == 0) {
            coalesceBlockNext(last);
            return last;  
        }
    } else {
        mlist.head = new_block;
    }

    splitBlockAtSize(new_block, size);
    return new_block;
}

void printMemList(const mblock_t *head) {
    const mblock_t *p = head;
    size_t i = 0;
    
    while (p != NULL) {
        printf("[%ld] p: %p\n", i, (void *)p);
        printf("[%ld] p->size: %ld\n", i, p->size);
        printf("[%ld] p->status: %s\n", i, p->status > 0 ? "allocated" : "free");
        printf("[%ld] p->prev: %p\n", i, (void *)p->prev);
        printf("[%ld] p->next: %p\n", i, (void *)p->next);
        printf("___________________________\n");
        ++i;
        p = p->next;
    }
    printf("===========================\n");
}

int main(int argc, char *argv[]) {
    
    void *p1 = mymalloc(10);
    void *p2 = mymalloc(100);
    void *p3 = mymalloc(200);
    void *p4 = mymalloc(500);

    printf("Memory List after initial allocations:\n");
    printMemList(mlist.head);

    myfree(p3); p3 = NULL;
    myfree(p2); p2 = NULL;

    printf("\nMemory List after freeing p2 and p3:\n");
    printMemList(mlist.head);

    void *p5 = mymalloc(150);
    void *p6 = mymalloc(500);

    printf("\nMemory List after additional allocations:\n");
    printMemList(mlist.head);

    myfree(p4); p4 = NULL;
    myfree(p5); p5 = NULL;
    myfree(p6); p6 = NULL;
    myfree(p1); p1 = NULL;

    printf("\nMemory List after freeing all blocks:\n");
    printMemList(mlist.head);

    return 0;
}