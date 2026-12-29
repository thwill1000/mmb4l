/*-*****************************************************************************

MMBasic for Linux (MMB4L)

memory.c

Copyright 2021-2026 Geoff Graham, Peter Mather and Thomas Hugo Williams.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holders nor the names of its contributors
   may be used to endorse or promote products derived from this software
   without specific prior written permission.

4. The name MMBasic be used when referring to the interpreter in any
   documentation and promotional material and the original copyright message
   be displayed on the console at startup (additional copyright messages may
   be added).

5. All advertising materials mentioning features or use of this software must
   display the following acknowledgement: This product includes software
   developed by Geoff Graham, Peter Mather and Thomas Hugo Williams.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

*******************************************************************************/

// This module manages all memory allocation for MMBasic.

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#include <malloc.h>
#endif

#include "error.h"
#include "memory.h"

#define RAMEND (MMHeap + memory_heap_size)

bool memory_initialised = false;

// memory for the program
char ProgMemory[PROG_FLASH_SIZE];

static uint32_t *mmap;
static size_t memory_map_size;
static char *MMHeap;
static size_t memory_heap_size;

// The MMBasic heap is aligned on 64-bit boundary so that elements of MMBasic
// arrays of FLOAT and INTEGER will be likewise aligned.
#define MM_HEAP_ALIGNMENT 8

// arrays used to track temporary strings
char *StrTmp[MAXTEMPSTRINGS];           // used to track temporary string space on the heap
char StrTmpLocalIndex[MAXTEMPSTRINGS];  // used to track the LocalIndex for each temporary string space on the heap
bool TempMemoryIsChanged = false;       // used to prevent unnecessary scanning of strtmp[]

// Defined in "core/MMBasic.c"
extern int LocalIndex;
MMINTEGER getinteger(const char *p);

// Forward declarations
static unsigned int MBitsGet(void *addr);
static void MBitsSet(void *addr, int bits);
static int MemSize(void* addr);
static void *getheap(int size);
static void *GetSystemMemory(int size);

static void *memory_allocate_aligned(size_t size) {
#if defined(_WIN32)
    return _aligned_malloc(size, MM_HEAP_ALIGNMENT);
#else
    void *ptr = NULL;
    if (posix_memalign(&ptr, MM_HEAP_ALIGNMENT, size) != 0) {
        return NULL;
    }
    return ptr;
#endif
}

static void memory_free_aligned(void *ptr) {
#if defined(_WIN32)
    _aligned_free(ptr);
#else
    free(ptr);
#endif
}

static void memory_release(void) {
    memory_free_aligned(MMHeap);
    free(mmap);
    MMHeap = NULL;
    mmap = NULL;
    memory_heap_size = 0;
    memory_map_size = 0;
    memory_initialised = false;
}

/***********************************************************************************************************************
 Public memory management functions
************************************************************************************************************************/

MmResult memory_clear_heap(void) {
    if (!memory_initialised) {
        return INTERNAL_FAULT_EX("memory module not initialised");
    }
    memset(mmap, 0, memory_map_size * sizeof(*mmap));
    for (size_t i = 0; i < MAXTEMPSTRINGS; i++) StrTmp[i] = NULL;
    MBitsSet((char *) RAMEND, PUSED | PLAST);
    return kOk;
}

MmResult memory_init(size_t heap_size) {
    if (memory_initialised) {
        return INTERNAL_FAULT_EX("memory module already initialised");
    }

    if (heap_size == 0) {
        heap_size = MEMORY_DEFAULT_HEAP_SIZE;
    }

    if (heap_size > MEMORY_MAX_HEAP_SIZE || heap_size % PAGESIZE != 0) {
        return mmresult_ex(kInvalidArgument,
                           "heap size must be zero or a multiple of %d not exceeding %d bytes",
                           PAGESIZE, MEMORY_MAX_HEAP_SIZE);
    }

    memory_heap_size = heap_size;
    memory_map_size = ((heap_size / PAGESIZE) / PAGESPERWORD) + 1;
    MMHeap = memory_allocate_aligned(memory_heap_size);
    mmap = calloc(memory_map_size, sizeof(*mmap));

    if (MMHeap == NULL || mmap == NULL) {
        memory_release();
        return mmresult_ex(kOutOfSystemMemory, "failed to allocate %zu-byte heap", heap_size);
    }

    memory_initialised = true;
    MmResult result = memory_clear_heap();
    if (FAILED(result)) {
        memory_release();
    }
    return result;
}

MmResult memory_term(void) {
    if (!memory_initialised) {
        return INTERNAL_FAULT_EX("memory module not initialised");
    }
    ON_FAILURE_RETURN(memory_clear_heap());
    memory_release();
    return kOk;
}

void memory_log(void) {
    LOG_DEBUG("MMHeap           = %p", (void *) MMHeap);
    LOG_DEBUG("ProgMemory       = %p", (void *) ProgMemory);
    LOG_DEBUG("memory_heap_size = %zu bytes", memory_heap_size);
    LOG_DEBUG("PAGESIZE         = %d bytes", PAGESIZE);
    LOG_DEBUG("PAGESPERWORD     = %zu", (size_t) PAGESPERWORD);
    LOG_DEBUG("RAMEND           = %p", (void *) RAMEND);
    LOG_DEBUG("memory_map_size  = %zu", memory_map_size);
}

size_t memory_get_heap_size(void) {
    return memory_heap_size;
}

// get some memory from the heap
void *GetMemory(size_t msize) {
    assert(memory_initialised);
    return getheap(msize);                                          // allocate space
}

// Get a temporary buffer of any size, returns a pointer to the buffer
// The space only lasts for the length of the command or in the case of a sub/fun until it has exited.
// A pointer to the space is also saved in strtmp[] so that the memory can be automatically freed at the end of the command
// StrTmpLocalIndex[] is used to track the sub/fun nesting level at which it was created
void *GetTempMemory(int NbrBytes) {
    assert(memory_initialised);
    int i;
    for(i = 0; i < MAXTEMPSTRINGS; i++) {
        if(StrTmp[i] == NULL) {
            StrTmpLocalIndex[i] = LocalIndex;
            StrTmp[i] = GetSystemMemory(NbrBytes);
            TempMemoryIsChanged = true;
            return StrTmp[i];
        }
    }
    ON_FAILURE_ERROR_EX(kOutOfTemporaryBuffers, NULL);
    return NULL;
}

// get a temporary string buffer
// this is used by many BASIC string functions.  The space only lasts for the length of the command.
void *GetTempStrMemory(void) {
    assert(memory_initialised);
    return GetTempMemory(STRINGSIZE);
}

// clear any temporary string spaces (these last for just the life of a command) and return the memory to the heap
// this will not clear memory allocated with a local index less than LocalIndex, sub/funs will increment LocalIndex
// and this prevents the automatic use of ClearTempMemory from clearing memory allocated before calling the sub/fun
void ClearTempMemory(void) {
    assert(memory_initialised);
    int i;
//dp("ClearTempMemory");
    for(i = 0; i < MAXTEMPSTRINGS; i++) {
        if(StrTmpLocalIndex[i] >= LocalIndex && StrTmp[i] != NULL) {
            FreeMemory(StrTmp[i]);
            StrTmp[i] = NULL;
        }
    }
    TempMemoryIsChanged = false;
}

void ClearSpecificTempMemory(void *addr) {
    assert(memory_initialised);
    if (!addr) return;
    int i;
//dpIGClearSpecificTempMemory(%p)", addr);
    for(i = 0; i < MAXTEMPSTRINGS; i++) {
        if(StrTmp[i] == addr) {
            FreeMemory(addr);
            StrTmp[i] = NULL;
            return;
        }
    }
}

void FreeMemory(void *addr) {
    assert(memory_initialised);
    int bits;
    // dp("FreeMemory(%p)", addr);
    do {
        if (addr < (void *) MMHeap || addr >= (void *) RAMEND) return;
        bits = MBitsGet(addr);
        if (!(bits & PUSED)) return; // Address not allocated - nothing to free
        MBitsSet(addr, 0);
        addr = (char *)addr + PAGESIZE;
    } while (bits != (PUSED | PLAST));
}

/** Counts the unused pages of heap and returns the result multiplied by PAGESIZE. */
int FreeSpaceOnHeap(void) {
    assert(memory_initialised);
    unsigned int nbr;
    char *addr;
    nbr = 0;
    for(addr = (char *) RAMEND -  PAGESIZE; addr > MMHeap; addr -= PAGESIZE)
        if(!(MBitsGet(addr) & PUSED)) nbr++;
    return nbr * PAGESIZE;
}

/** Counts the used pages of heap and returns the result multiplied by PAGESIZE. */
unsigned int UsedHeap(void) {
    assert(memory_initialised);
    unsigned int nbr;
    char *addr;
    nbr = 0;
    for(addr = (char *) RAMEND -  PAGESIZE; addr > MMHeap; addr -= PAGESIZE)
        if(MBitsGet(addr) & PUSED) nbr++;
    return nbr * PAGESIZE;
}

void* ReAllocMemory(void* addr, size_t msize) {
    assert(memory_initialised);
    int size = MemSize(addr);
    if (msize <= (size_t)size)return addr;
    void* newaddr = GetMemory(msize);
    if (addr != NULL && size != 0) {
        memcpy(newaddr, addr, MemSize(addr));
        FreeMemory((unsigned char *)addr);
        addr = NULL;

    }
    return newaddr;
}

/***********************************************************************************************************************
 Private memory management functions
************************************************************************************************************************/

static unsigned int MBitsGet(void *addr) {
    unsigned int i, *p;
    // addr -= (int)MMHeap;
    uintptr_t addrx = (uintptr_t)addr - (uintptr_t)MMHeap;
    p = &mmap[(addrx / PAGESIZE) / PAGESPERWORD];  // point to the word in the memory map
    i = (((addrx / PAGESIZE)) & (PAGESPERWORD - 1)) * PAGEBITS;  // get the position of the bits in the word
    return (*p >> i) & ((1 << PAGEBITS) - 1);
}

static void MBitsSet(void *addr, int bits) {
    unsigned int i, *p;
    // addr -= (int)MMHeap;
    uintptr_t addrx = (uintptr_t)addr - (uintptr_t)MMHeap;
    p = &mmap[(addrx / PAGESIZE) / PAGESPERWORD];  // point to the word in the memory map
    i = (((addrx / PAGESIZE)) & (PAGESPERWORD - 1)) * PAGEBITS;  // get the position of the bits in the word
    *p = (bits << i) | (*p & (~(((1 << PAGEBITS) - 1) << i)));
}

static void *getheap(int size) {
    unsigned int j, n;
    char *addr;
    j = n = (size + PAGESIZE - 1)/PAGESIZE;                         // nbr of pages rounded up
    for(addr = (char *) RAMEND -  PAGESIZE; addr > MMHeap; addr -= PAGESIZE) {
        if(!(MBitsGet(addr) & PUSED)) {
            if(--n == 0) {                                          // found a free slot
                j--;
                MBitsSet(addr + (j * PAGESIZE), PUSED | PLAST);     // show that this is used and the last in the chain of pages
                while(j--) MBitsSet(addr + (j * PAGESIZE), PUSED);  // set the other pages to show that they are used
                memset(addr, 0, size);                              // zero the memory
//dp("alloc = %p", addr);
                return (void *)addr;
            }
        } else
            n = j;                                                  // not enough space here so reset our count
    }
    // out of memory
    LocalIndex = 0;
    ClearTempMemory();                                              // hopefully this will give us enough to print the prompt
    LOG_INFO("request for %d bytes failed", size);
    ERROR_OUT_OF_MEMORY;
    return NULL;                                                    // keep the compiler happy
}

// fixed in PicoMite c655589
// Get memory from the bottom of the heap up, as GetSystemMemory() on the PicoMite does
// for temporary memory: variables and arrays come from the top down, so the search
// for a temporary buffer does not have to pass them. The bottom page stays unused,
// as in getheap().
static void *GetSystemMemory(int size) {
    unsigned int n = 0, k;
    char *addr;
    k = (size + PAGESIZE - 1)/PAGESIZE;                             // nbr of pages rounded up
    for(addr = MMHeap + PAGESIZE; addr < (char *) RAMEND; addr += PAGESIZE) {
        if(!(MBitsGet(addr) & PUSED)) {
            if(++n == k) {                                          // found a free slot
                k--;
                MBitsSet(addr, PUSED | PLAST);                      // show that this is used and the last in the chain of pages
                while(k--) {
                    addr -= PAGESIZE;
                    MBitsSet(addr, PUSED);
                }
                memset(addr, 0, size);                              // zero the memory
                return (void *)addr;
            }
        } else
            n = 0;                                                  // not enough space here so reset our count
    }
    // out of memory
    LocalIndex = 0;
    ClearTempMemory();                                              // hopefully this will give us enough to print the prompt
    ERROR_OUT_OF_MEMORY;
    return NULL;                                                    // keep the compiler happy
}

#ifdef __xDEBUG
void heapstats(char *m1) {
    int blk, siz, fre, hol;
    char *addr;
    blk = siz = fre = hol = 0;
    for(addr = (char *) RAMEND - PAGESIZE; addr >= MMHeap; addr -= PAGESIZE) {
        if(MBitsGet((void *)addr) & PUSED)
            {siz++; hol = fre;}
        else
            fre++;
        if(MBitsGet((void *)addr) & PLAST)
            blk++;
    }
    dp("%s allocations = %d (using %dKB)  holes = %dKB   free = %dKB", m1, blk, siz/4, hol/4, (fre - hol)/4);
}
#endif

// TODO: should validate the returned address is POKEable.
uintptr_t get_poke_addr(const char *p) {
    return (uintptr_t) getinteger(p);

    // if ((i > (unsigned int)DOS_vartbl &&
    //      i < (unsigned int)DOS_vartbl + sizeof(struct s_vartbl) * MAXVARS) ||
    //     (i > (unsigned int)MMHeap && i < (unsigned int)MMHeap + HEAP_SIZE))
    //     return i;
    // else
    //     ERROR_INVALID_ADDRESS;
    // return 0;
}

uintptr_t get_peek_addr(const char *p) {
    return (uintptr_t) getinteger(p);
}

static int MemSize(void* addr) { //returns the amount of heap memory allocated to an address
    int i = 0;
    int bits;
    if (addr >= (void*)MMHeap && addr < (void*)(MMHeap + memory_heap_size)) {
        do {
            bits = MBitsGet((unsigned char*)addr);
            addr = (unsigned char*)addr + PAGESIZE;
            i += PAGESIZE;
        } while (bits != (PUSED | PLAST));
    }
    return i;
}
