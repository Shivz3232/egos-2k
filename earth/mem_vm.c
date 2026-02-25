/* Author: CS6640 23fall staff
 * Description: virtual memory management
 * Updated by CS6640 26spring staff
 */

#include "egos.h"
#include "string.h"

/* from grass/process.h */
#define MAX_NPROCESS 16
#define USER_PID_START 5

/* Page Table Translation
 *
 * The code below creates an identity mapping using RISC-V Sv32;
 * Read section4.3 of RISC-V privileged spec manual.
 */

#define FLAG_NEXT_LEVEL 0x1

#define PTE_V 0x1
#define PTE_R 0x1 << 1
#define PTE_W 0x1 << 2
#define PTE_X 0x1 << 3
#define PTE_U 0x1 << 4
#define PTE_G 0x1 << 5
#define PTE_A 0x1 << 6
#define PTE_D 0x1 << 7

/* Interface to allocate/free a physical page (from mem_alloc.c) */
void* pmalloc(int clear_page);
void  pfree(void *paddr);
int   num_free_pages();

// Helper Functions
static uint generate_flag();

/* a mapping from pid to page table root */
// Root node size is equal to PAGE_SIZE, i.e., 4 KB
// Root node contains PTE
// Each PTE is 4 B (32-bits)
// Thus Root contains 4 KB / 4 B = 1024 PTE
// Root[x] given x'th PTE
static uint* pid_to_pagetable_base[MAX_NPROCESS+1];

void fence() {
    asm("sfence.vma zero,zero");
}


/* Helper function: establish an identity mapping
 * from virtual addresses to the same physical addresses.
 *
 * Configure virtual memory mappings for process `pid` by mapping
 *      VA [addr, addr + npages * PAGE_SIZE)
 * to
 *      PA [addr, addr + npages * PAGE_SIZE)
 * with permission bits specified by `flag`.
 */
//  Here addr is a Physical address.
// add[31:10] - 22 bits - Represent the 34-bit Physical page number
// add[9:0] - 10 bits - Represent the Offset
void setup_identity_region(int pid, uint addr, int npages, uint flag) {
    ASSERT(npages <= 1024, "npages is larger than 1024");
    ASSERT((addr & 0xFFF) == 0, "addr is not 4K aligned");

    uint* root = pid_to_pagetable_base[pid];
    ASSERT(root != NULL, "pagetable root is NULL");

    /* Setup the entry in the root page table */
    int l1_idx = addr >> 22;

    if (addr == APPS_ENTRY) {
        printf("SIR: root: 0x%x\n", root);
        printf("SIR: va: 0x%x\n", addr);

        printf("SIR: l1_idx: %d\n", l1_idx);
        printf("SIR: &root[l1_idx]: 0x%x\n", &root[l1_idx]);
        printf("SIR: root[l1_idx]: 0x%x\n", root[l1_idx]);

        // printf("l2_pte addr: 0x%x\n", l2_pte);
        // printf("l2_pte value: 0x%x\n", *l2_pte);

        // printf("ppn: 0x%x, offset: 0x%x, pa_base: 0x%x\n", ppn, offset, pa_base);
    }

    uint* l2_pa = 0;
    if (root[l1_idx] == 0) { // if L1 PTE doesn't exist
        /* Allocate the L2 page table page */
        l2_pa = pmalloc(1);
        uint ppn = ((uint)l2_pa >> 12);
        root[l1_idx] =  (ppn << 10) | FLAG_NEXT_LEVEL;
    } else {  // if L1 PTE exists
        ASSERT(root[l1_idx] & FLAG_NEXT_LEVEL, "invalide l1 PTE");
        uint ppn = root[l1_idx] >> 10;
        l2_pa = (uint*)(ppn << 12);
    }

    /* Setup the PTE in the L2 page table page */
    uint l2_idx = (addr >> 12) & 0x3FF;
    for (uint i = 0; i < npages; i++) {
        ASSERT(l2_pa[l2_idx + i] == 0, "identity region: non-empty l2 PTE");

        uint pa = addr + i * PAGE_SIZE;
        uint ppn = pa >> 12;

        if (addr == APPS_ENTRY && i == 0) {
            printf("SIR: l2_pte addr: 0x%x\n", &l2_pa[l2_idx + i]);
            printf("SIR: l2_pte value: 0x%x\n", l2_pa[l2_idx + i]);
            printf("SIR: ppn: 0x%x, offset: 0x%x, pa_base: 0x%x\n", ppn, 0, pa);
        }

        l2_pa[l2_idx + i] = (ppn << 10) | flag;
    }
}

/* [lab5-ex2]
 * Walk the page table rooted at `root` to translate virtual address `va`,
 * and return the address of the L2 PTE corresponding to `va`.
 *
 * If `alloc` is 1 (i.e., non-zero):
 *   allocate intermediate page table pages when they are missing.
 * If `alloc` is 0:
 *   trigger FATAL if the required mapping does not exist.
 *
 * Hints:
 *  - The return value is a pointer to the L2 page table page PTE.
 *    With this pointer, you can directly modify the PTE permission bits.
 *  - Use pmalloc() to allocate new page table pages when necessary.
 */
uint* walk(uint* root, uint va, int alloc) {
    ASSERT(root != NULL, "root is null");

    uint l1_idx = va >> 22;
    uint *l2_pa = 0;

    if (root[l1_idx] == 0) {
        if (!alloc) FATAL("walk: intermediate page table doesn't exist and alloc is zero");

        l2_pa = pmalloc(1); // 34-bit address

        uint ppn = ((uint)l2_pa >> 12); // 22 bits
        root[l1_idx] = (ppn << 10) | PTE_V;
    } else {
        ASSERT(root[l1_idx] & PTE_V, "invalid l1 PTE");
        // root[l1_idx] |= PTE_A; THIS WAS THE ISSUE!!!!!!!!!!!!!!!!!!!!!!!

        uint l1_pte = root[l1_idx];

        uint ppn = l1_pte >> 10;
        l2_pa = (uint*)(ppn << 12);
    }

    uint l2_idx = (va >> 12) & 0x3FF;
    return &l2_pa[l2_idx];
}

/* mapping a physical page to a virtual page for pid */
void page_table_map(int pid, uint vpage_no, uint ppage_id) {
    ASSERT(pid > 0 && pid <= MAX_NPROCESS, "pid is illegal");
    // calculate the virtual address and physical address
    uint va = vpage_no * PAGE_SIZE;
    uint pa = ppage_id * PAGE_SIZE + APPS_PAGES_BASE;

    uint *root = pid_to_pagetable_base[pid];

    /* [lab5-ex2]
     * Establish a mapping from virtual address `va` to physical address `pa`
     * for process `pid`.
     *
     * Implement virtual-to-physical address translation as follows:
     * (1) If the page table for `pid` does not exist, allocate and initialize it.
     *     (1.a) If `pid` corresponds to a system process (pid < USER_PID_START),
     *           map the predefined kernel memory regions into the process
     *           address space using identity mapping.
     *           The predefined regions include:
     *
     *     | Start Address   | # Pages | Size  | Explanation                              |
     *     +-----------------+---------+-------+------------------------------------------+
     *     | RAM_START       | 512     | 2 MB  | EGOS region (code+data+heap+stack)       |
     *     | APPS_PAGES_BASE | 1024    | 4 MB  | free memory for physical page allocation |
     *     | CLINT_BASE      | 16      | 64 KB | Memory-mapped registers for timer        |
     *     | UART_BASE       | 1       | 4 KB  | Memory-mapped registers for TTY          |
     *     | SDHCI_BASE      | 1       | 4 KB  | Memory-mapped registers for SD           |
     *     | FLASH_ROM_BASE  | 1024    | 4 MB  | Flash storage for kernel image           |
     *     | SHELL_WORK_DIR  | 1       | 4 KB  | Work dir (see apps/app.h)                |
     *
     *     Hint: you should use "setup_identity_region()"
     *
     *     (1.b) If the process is a user process (pid >= USER_PID_START),
     *       you need only to map:
     *
     *     | Start Address   | # Pages | Size  | Explanation                              |
     *     +-----------------+---------+-------+------------------------------------------+
     *     | SHELL_WORK_DIR  | 1       | 4 KB  | Work dir (see apps/app.h)                |
     *
     *     (Why? Try without this mapping)
     *
     * (2) If the page table already exists,
     *     invoke `walk()` to obtain the pointer to the target PTE,
     *     and update the PTE accordingly.
     *
     *     Note:
     *     Both system processes and user processes execute in user mode.
     *     Set the PTE permission bits to reflect the corresponding privilege level.
     */

    /* TODO: your code here */
    if (root == NULL) {
        root = pmalloc(1);
        pid_to_pagetable_base[pid] = root;

        if (pid < USER_PID_START) {
            setup_identity_region(pid, RAM_START,       512, generate_flag(0, 0, 1, 1, 1, 1, 1, 1));
            setup_identity_region(pid, APPS_ENTRY,      512, generate_flag(0, 0, 1, 1, 1, 1, 1, 1));
            setup_identity_region(pid, APPS_PAGES_BASE, 1024, generate_flag(0, 0, 1, 1, 1, 1, 1, 1));
            setup_identity_region(pid, CLINT_BASE,      16, generate_flag(0, 0, 1, 1, 1, 1, 1, 1));
            setup_identity_region(pid, UART_BASE,       1, generate_flag(0, 0, 1, 1, 1, 1, 1, 1));
            setup_identity_region(pid, SDHCI_BASE,      1, generate_flag(0, 0, 1, 1, 1, 1, 1, 1));
            setup_identity_region(pid, FLASH_ROM_BASE,  1024, generate_flag(0, 0, 1, 1, 1, 1, 1, 1));
            // setup_identity_region(pid, SHELL_WORK_DIR,  1, generate_flag(0, 0, 1, 1, 1, 1, 1, 1));
        } else {
            setup_identity_region(pid, SHELL_WORK_DIR,  1, generate_flag(0, 0, 1, 1, 1, 1, 1, 1));
        }
    }

    uint *l2_pte = walk(root, va, 1);
    *l2_pte = ((pa >> 12) << 10) | generate_flag(0, 0, 0, 1, 1, 1, 1, 1);
}


/* [lab5-ex3]
 * Switch the active address space to process `pid`.
 *
 * Hints: * Use assembly (`asm`) to update the `satp` CSR.
 */
void page_table_switch(int pid) {
    ASSERT(pid > 0 && pid <= MAX_NPROCESS, "pid is invalid");

    /* ensure all updates to page table are settled */
    fence();

    uint ppn = ((uint)pid_to_pagetable_base[pid]) >> 12;

    uint satp = (1U << 31) | ppn;
    asm volatile("csrw satp, %0" :: "r"(satp));

    /* wait flushing TLB entries */
    fence();
}

/* [lab5-ex4]
 * Translate the virtual address `va` to its corresponding physical address
 * and return the resulting physical address.
 */
uint page_table_translate(int pid, uint va) {
    uint *root = pid_to_pagetable_base[pid];

    printf("root: 0x%x\n", root);
    printf("va: 0x%x\n", va);

    uint l1_idx = va >> 22;
    printf("l1_idx: %d\n", l1_idx);
    printf("&root[l1_idx]: 0x%x\n", &root[l1_idx]);
    printf("root[l1_idx]: 0x%x\n", root[l1_idx]);

    uint *l2_pte = walk(root, va, 0);
    printf("l2_pte addr: 0x%x\n", l2_pte);
    printf("l2_pte value: 0x%x\n", *l2_pte);

    uint ppn = *l2_pte >> 10;
    uint offset = va & 0xFFF;
    uint pa_base = ppn << 12;

    printf("ppn: 0x%x, offset: 0x%x, pa_base: 0x%x\n", ppn, offset, pa_base);

    return pa_base | offset;
}



/* [lab5-ex5]
 * Release the page table and free all associated pages.
 */
void page_table_free(int pid) {
    ASSERT(pid > 0 && pid <= MAX_NPROCESS, "pid is invalid");

     /* To release the page table:
     * (1) Free all pages reachable from the page table root
     *     using pfree():
     *       (a) iterate over each L1 PTE;
     *           (b) for each valid L2 page table, iterate over its PTEs;
     *               (c) free each mapped data page;
     *           (b) free the L2 page table page;
     *       (a) free the L1 page table page referenced by the root.
     *
     * (2) Reset pid_to_pagetable_base[pid] to 0.
     *
     * Note:
     * - Use pfree() to release pages.
     * - Do not free shared pages that were not allocated by your implementation.
     * - Use num_free_pages() to see number of free pages, which is helpful to
     *   check memory leakage
     */

    /* TODO: your code here */
    FATAL("page_table_free is not implemented.");
}


void vm_init() {
    // essentially disable PMP checking
    // FIXME: Can we do better on PMP protection for egos?
    asm("csrw pmpaddr0,%0" :: "r" (~0UL));
    asm("csrw pmpcfg0,%0" :: "r"(0x1 << 3 /*A*/ | 0x7 /*R/W/X*/ ));

    earth->mmu_map = page_table_map;
    earth->mmu_free = page_table_free;
    earth->mmu_switch = page_table_switch;
    earth->mmu_translate = page_table_translate;
}

static uint generate_flag(uint d, uint a, uint g, uint u,
                            uint x, uint w, uint r, uint v) {
    uint flag = 0;

    if (v) flag |= PTE_V;
    if (r) flag |= PTE_R;
    if (w) flag |= PTE_W;
    if (x) flag |= PTE_X;
    if (u) flag |= PTE_U;
    if (g) flag |= PTE_G;
    if (a) flag |= PTE_A;
    if (d) flag |= PTE_D;

    return flag;
}
