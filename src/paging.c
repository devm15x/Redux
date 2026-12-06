// please kill me
// ram sucks
// UPDATE: somehow it works. Wow i wrote a bitmap. Without help. Thats a surprise.

#include "paging.h"
#include "debug.h"
#include <stddef.h>
#include <stdint.h>

#define TEST_ADDRESS 0x0000000040000000ULL

static uint64_t g_hhdm_offset = 0;

static uintptr_t highest_address = 0;
static uint64_t page_count = 0;
static size_t bitmap_size = 0;

uint8_t *bitmap = NULL;
uintptr_t bitmap_physical = 0;
size_t bitmap_pages = 0;
size_t region_size = 0;

/* Bitmap helpers */

static void bitmap_clear_page(size_t page_index) {
  size_t byte_index = page_index / 8;
  size_t bit_index = page_index % 8;

  uint8_t mask = 1 << bit_index;
  bitmap[byte_index] = bitmap[byte_index] & ~mask;
}

static void bitmap_set_page(size_t page_index) {
  size_t byte_index = page_index / 8;
  size_t bit_index = page_index % 8;

  uint8_t mask = 1 << bit_index;
  bitmap[byte_index] = bitmap[byte_index] | mask;
}

static bool bitmap_test_page(size_t page_index) {
  size_t byte_index = page_index / 8;
  size_t bit_index = page_index % 8;

  uint8_t mask = 1 << bit_index;
  return (bitmap[byte_index] & mask) != 0;
}

/* Address translation */

void *paging_phys_to_virt(uintptr_t physical) {
  return (void *)(physical + g_hhdm_offset);
}

static uintptr_t read_cr3(void) {
  uintptr_t value;

  __asm__ volatile("mov %%cr3, %0" : "=r"(value));

  return value;
}

/* Physical memory allocation */

uintptr_t paging_alloc_page(void) {
  if (bitmap == NULL) {
    return 0;
  }

  uint8_t *virtual;

  for (size_t page_index = 1; page_index < page_count; page_index++) {
    if (!bitmap_test_page(page_index)) {
      bitmap_set_page(page_index);

      uintptr_t physical = page_index * PAGE_SIZE;
      virtual = paging_phys_to_virt(physical);

      for (size_t i = 0; i < PAGE_SIZE; i++) {
        virtual[i] = 0;
      }

      return physical;
    }
  }

  return 0;
}

uintptr_t paging_alloc_pages(size_t count) {
  if (bitmap == NULL || count == 0 || count > page_count) {
    return 0;
  }

  if (count > SIZE_MAX / PAGE_SIZE) {
    return 0;
  }

  size_t consecutive = 0;
  size_t start_page = 0;

  for (size_t page_index = 1; page_index < page_count; page_index++) {
    if (!bitmap_test_page(page_index)) {
      if (consecutive == 0) {
        start_page = page_index;
      }

      consecutive++;

      if (consecutive == count) {
        for (size_t i = 0; i < count; i++) {
          bitmap_set_page(start_page + i);
        }

        uintptr_t physical = start_page * PAGE_SIZE;
        uint8_t *virtual = paging_phys_to_virt(physical);
        size_t bytes_needed = count * PAGE_SIZE;

        for (size_t i = 0; i < bytes_needed; i++) {
          virtual[i] = 0;
        }

        return physical;
      }
    } else {
      consecutive = 0;
    }
  }

  return 0;
}

/* Physical memory freeing */

void paging_free_page(uintptr_t physical) {
  if (bitmap == NULL) {
    return;
  }

  if (physical == 0) {
    return;
  }

  if (physical % PAGE_SIZE != 0) {
    return;
  }

  size_t page_index = physical / PAGE_SIZE;

  if (page_index >= page_count) {
    return;
  }

  if (bitmap_test_page(page_index)) {
    bitmap_clear_page(page_index);
  }
}

void paging_free_pages(uintptr_t physical, size_t count) {
  if (bitmap == NULL || count == 0 || count > page_count) {
    return;
  }

  if (physical == 0) {
    return;
  }

  if (physical % PAGE_SIZE != 0) {
    return;
  }

  size_t start_page = physical / PAGE_SIZE;

  if (start_page >= page_count) {
    return;
  }

  if (count > page_count - start_page) {
    return;
  }

  for (size_t i = 0; i < count; i++) {
    paging_free_page(physical + i * PAGE_SIZE);
  }
}

/* Page table helpers */

static uintptr_t allocate_table_page(void) {
  return paging_alloc_page();
}

static uint64_t *get_next_table(uint64_t *table, size_t index,
                                uint64_t flags) {
  uint64_t entry = table[index];

  if (entry & PAGE_PRESENT) {
    if (entry & PAGE_PS) {
      return NULL;
    }

    if (flags & PAGE_USER) {
      table[index] |= PAGE_USER;
      entry = table[index];
    }

    uintptr_t physical = entry & PAGE_ADDRESS_MASK;

    return (uint64_t *)paging_phys_to_virt(physical);
  }

  uintptr_t new_table = allocate_table_page();

  if (new_table == 0) {
    return NULL;
  }

  uint64_t table_flags = PAGE_PRESENT | PAGE_WRITABLE;

  if (flags & PAGE_USER) {
    table_flags |= PAGE_USER;
  }

  table[index] = new_table | table_flags;

  return (uint64_t *)paging_phys_to_virt(new_table);
}

/* Bitmap initialization */

void paging_init(struct limine_memmap_response *memmap,
                 uint64_t hhdm_offset) {
  bitmap = NULL;
  highest_address = 0;
  g_hhdm_offset = hhdm_offset;

  if (memmap == NULL) {
    return;
  }

  /* Find the highest usable physical address. */

  for (uint64_t i = 0; i < memmap->entry_count; i++) {
    struct limine_memmap_entry *entry = memmap->entries[i];

    if (entry->type != LIMINE_MEMMAP_USABLE) {
      continue;
    }

    uintptr_t start = (entry->base + 4095) & ~((uintptr_t)4095);
    uintptr_t end = (entry->base + entry->length) & ~((uintptr_t)4095);

    if (end > start) {
      if (end > highest_address) {
        highest_address = end;
      }
    }
  }

  page_count = highest_address / PAGE_SIZE;
  bitmap_size = (page_count + 7) / 8;
  bitmap_pages = (bitmap_size + (PAGE_SIZE - 1)) / PAGE_SIZE;

  if (bitmap_size == 0) {
    return;
  }

  /* Find storage for the bitmap. */

  for (uint64_t i = 0; i < memmap->entry_count; i++) {
    struct limine_memmap_entry *entry = memmap->entries[i];

    if (entry->type != LIMINE_MEMMAP_USABLE) {
      continue;
    }

    uintptr_t start = (entry->base + 4095) & ~((uintptr_t)4095);
    uintptr_t end = (entry->base + entry->length) & ~((uintptr_t)4095);

    if (end > start) {
      region_size = end - start;

      if (region_size >= (bitmap_pages * PAGE_SIZE)) {
        bitmap_physical = start;
        bitmap = paging_phys_to_virt(start);
        break;
      }
    }
  }

  if (bitmap == NULL) {
    return;
  }

  /* Initially mark every page occupied. */

  for (size_t i = 0; i < bitmap_size; i++) {
    bitmap[i] = 0xFF;
  }

  /* Mark usable physical pages free. */

  for (uint64_t i = 0; i < memmap->entry_count; i++) {
    struct limine_memmap_entry *entry = memmap->entries[i];

    if (entry->type != LIMINE_MEMMAP_USABLE) {
      continue;
    }

    uintptr_t start = (entry->base + 4095) & ~((uintptr_t)4095);
    uintptr_t end = (entry->base + entry->length) & ~((uintptr_t)4095);

    for (uintptr_t address = start; address < end; address += PAGE_SIZE) {
      size_t page_index = address / PAGE_SIZE;
      bitmap_clear_page(page_index);
    }
  }

  /* Reserve the bitmap's own physical pages. */

  size_t first_page = bitmap_physical / PAGE_SIZE;

  for (size_t i = 0; i < bitmap_pages; i++) {
    bitmap_set_page(first_page + i);
  }

  /* Physical address zero indicates allocation failure. */

  bitmap_set_page(0);
}

/* Virtual memory mapping */

bool paging_map_page(uintptr_t virtual_address,
                     uintptr_t physical_address,
                     uint64_t flags) {
  virtual_address &= ~(PAGE_SIZE - 1);
  physical_address &= ~(PAGE_SIZE - 1);

  uintptr_t cr3 = read_cr3();
  uintptr_t pml4_physical = cr3 & PAGE_ADDRESS_MASK;

  uint64_t *pml4 = (uint64_t *)paging_phys_to_virt(pml4_physical);

  size_t pml4_index = (virtual_address >> 39) & 0x1FF;
  size_t pdpt_index = (virtual_address >> 30) & 0x1FF;
  size_t pd_index = (virtual_address >> 21) & 0x1FF;
  size_t pt_index = (virtual_address >> 12) & 0x1FF;

  uint64_t intermediate_flags = 0;

  if (flags & PAGE_USER) {
    intermediate_flags |= PAGE_USER;
  }

  uint64_t *pdpt = get_next_table(pml4, pml4_index, intermediate_flags);

  if (pdpt == NULL) {
    return false;
  }

  uint64_t *pd = get_next_table(pdpt, pdpt_index, intermediate_flags);

  if (pd == NULL) {
    return false;
  }

  uint64_t *pt = get_next_table(pd, pd_index, intermediate_flags);

  if (pt == NULL) {
    return false;
  }

  pt[pt_index] = (physical_address & PAGE_ADDRESS_MASK) | flags | PAGE_PRESENT;

  __asm__ volatile("invlpg (%0)" : : "r"(virtual_address) : "memory");

  return true;
}

/* Paging test */

bool paging_test(void) {
  qemu_debug_print("[PAGING] Starting USER page test...\n");

  uintptr_t physical = paging_alloc_page();

  if (physical == 0) {
    qemu_debug_print("[PAGING] FAIL: allocation failed\n");
    return false;
  }

  if (!paging_map_page(TEST_ADDRESS, physical, PAGE_USER | PAGE_WRITABLE)) {
    qemu_debug_print("[PAGING] FAIL: user mapping failed\n");
    return false;
  }

  qemu_debug_print("[PAGING] User page mapped\n");

  volatile uint64_t *test = (volatile uint64_t *)TEST_ADDRESS;

  const uint64_t test_value = 0xCAFEBABEDEADBEEFULL;

  *test = test_value;

  if (*test != test_value) {
    qemu_debug_print("[PAGING] FAIL: virtual readback mismatch\n");
    return false;
  }

  volatile uint64_t *physical_view =
      (volatile uint64_t *)paging_phys_to_virt(physical);

  if (*physical_view != test_value) {
    qemu_debug_print("[PAGING] FAIL: physical readback mismatch\n");
    return false;
  }

  qemu_debug_print("[PAGING] USER PAGE SUCCESS!\n");

  return true;
}
