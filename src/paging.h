#ifndef PAGING_H
#define PAGING_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#include "limine.h"

#define PAGE_PRESENT (1ULL << 0)
#define PAGE_WRITABLE (1ULL << 1)
#define PAGE_USER (1ULL << 2)
#define PAGE_PWT (1ULL << 3)
#define PAGE_PCD (1ULL << 4)
#define PAGE_PS (1ULL << 7)

#define PAGE_SIZE 4096ULL

#define PAGE_ADDRESS_MASK 0x000FFFFFFFFFF000ULL

void paging_init(struct limine_memmap_response *memmap, uint64_t hhdm_offset);

bool paging_map_page(uintptr_t virtual_address, uintptr_t physical_address, uint64_t flags);

uintptr_t paging_alloc_page(void);
uintptr_t paging_alloc_pages(size_t count);

void *paging_phys_to_virt(uintptr_t physical);

void paging_free_page(uintptr_t physical);
void paging_free_pages(uintptr_t physical, size_t count);

bool paging_test(void);

#endif