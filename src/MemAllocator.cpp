#include "../h/MemoryAllocator.hpp"

FreeMemStruct* MemoryAllocator::freeListHead = nullptr;

void MemoryAllocator::init() {
    freeListHead = (FreeMemStruct*)HEAP_START_ADDR;
    freeListHead->size = ((uint64)HEAP_END_ADDR - (uint64)HEAP_START_ADDR) / MEM_BLOCK_SIZE;
    freeListHead->prev = freeListHead->next = nullptr;
}

void* MemoryAllocator::mem_alloc(size_t size){
    // trazimo dovoljno prostora
    FreeMemStruct* node = freeListHead;
    while (node) {
        if (node->size > size) {  // ako moze da stane u ovaj slobodni segmenat
            FreeMemStruct* newNode = (FreeMemStruct*)(size * MEM_BLOCK_SIZE + (uint64)node);
            if (node == freeListHead) freeListHead = newNode;
            if (node->prev) node->prev->next = newNode;
            if (node->next) node->next->prev = newNode;
            newNode->prev = node->prev;
            newNode->next = node->next;
            newNode->size = node->size - size;
            break;
        }
        else if (node->size == size) {
            if (node == freeListHead) freeListHead = node->next;
            if (node->prev) node->prev->next = node->next;
            if (node->next) node->next->prev = node->prev;
            break;
        }
        node = node->next;
    }

    // ako nigde ne moze da stane
    if(!node) return nullptr;
    *(size_t*)node = size;                   // da bismo znali koliki je kad ga dealociramo
    return (void*)((uint64)node + size_offset);
}

int MemoryAllocator::mem_free(void* addr) {
    if (addr == nullptr) return 0;

    size_t* blockStartAddr = (size_t*)((uint64)addr - size_offset);
    FreeMemStruct* newNode = (FreeMemStruct*)blockStartAddr;
    newNode->size = *blockStartAddr;
    newNode->prev = newNode->next = nullptr;

    FreeMemStruct* curr;
    for (curr = freeListHead; curr != nullptr; curr = curr->next) {
        if ((uint64)curr > (uint64)newNode) {
            newNode->prev = curr->prev;
            newNode->next = curr;
            if (curr == freeListHead) freeListHead = newNode;
            if (curr->prev) curr->prev->next = newNode;
            curr->prev = newNode;
            // pokusavamo da spojimo sa segmentom iznad, ako postoji
            if (newNode->next) tryToJoin(newNode);
            // pokusavamo da spojimo sa segmentom ispod, ako postoji
            if (newNode->prev) tryToJoin(newNode->prev);
            break;
        }
    }
    return 0;
}

void MemoryAllocator::tryToJoin(FreeMemStruct* node){
    if ((uint64)(node->next) == ((uint64)node + node->size * MEM_BLOCK_SIZE)) {
        node->size += node->next->size;
        node->next = node->next->next;
        if (node->next) node->next->prev = node;
    }
}