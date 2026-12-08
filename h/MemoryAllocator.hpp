#ifndef _memory_allocator
#define _memory_allocator

#include "../lib/hw.h"

struct FreeMemStruct {
    size_t size;    //64bit  //ovde cuvamo velicinu slobodnog prostora u !blokovima! ukljucujuci i velicinu FreeMemStruct
    FreeMemStruct* prev, *next;  // 2x32bit
};

class MemoryAllocator {
private:
    static FreeMemStruct* freeListHead;
    static void tryToJoin(FreeMemStruct* node);

public:
    static void init();
    static void* mem_alloc(size_t size); // size oznacava velicinu prostora u blokovima, a ne u bajtovima
                                         // velicina jednog bloka je MEM_BLOCK_SIZE = 64
    static int mem_free(void*);
    // prvih 64bit-a svakog alociranog segmenta ce sadrzati velicinu tog alociranog segmenta u blokovima
    // medjutim to moramo da uracunamo kada pretvaramo velicinu trazenu u bajtovima u velicinu u blokovima
    static const size_t size_offset = 8; //8B - prostor na pocetku svakog alociranog segmenta, koji sluzi samo da cuva njegovu velicinu
};
#endif 