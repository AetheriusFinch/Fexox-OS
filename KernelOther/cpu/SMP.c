/* Fexox OS Project, EULA GPLv2 */
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "SMP.h"
#include "Scheduler.h"
#include "debug_out.h"

extern void    *kmalloc(uint64_t size);
extern void     kfree(void *p);
extern uint64_t pmm_alloc_frames(size_t count, size_t align);
extern void     pmm_free_frames(uint64_t pa, size_t count);
extern uint64_t vmm_kernel_pml4_phys(void);
extern uint64_t usb_tsc_per_ms(void);
extern uint32_t interrupt_get_apic_id(void);
extern void     apic_send_ipi(uint32_t apic_id, uint8_t vector);
extern void     apic_send_init(uint32_t apic_id);
extern void     apic_send_sipi(uint32_t apic_id, uint8_t page);
extern void     interrupt_ap_init(void);
extern const uint64_t smp_sysent_table[SMP_MAX_CPUS];     /* per-CPU SYSCALL entry points (asm below) */
extern int      acpi_get_cpu_apic_ids(uint8_t *ids, int max);
extern uint32_t sched_cpu_id(void);
extern uint32_t sched_nr_cpus(void);
extern uint64_t sched_cpu_active_pml4(uint32_t cpu);
extern bool     sched_cpu_is_online(uint32_t cpu);
extern uint64_t interrupt_get_ticks(void);

#define DIRECT_MAP_OFF 0xFFFF880000000000ULL

volatile int  g_smp_active;
smp_percpu_t  g_smp_percpu[SMP_MAX_CPUS] __attribute__((aligned(64)));

static inline uint64_t rdtsc_(void) { uint32_t lo, hi; __asm__ volatile ("rdtsc" : "=a"(lo), "=d"(hi)); return ((uint64_t)hi << 32) | lo; }
static inline uint64_t rdmsr_(uint32_t m) { uint32_t lo, hi; __asm__ volatile ("rdmsr" : "=a"(lo), "=d"(hi) : "c"(m)); return ((uint64_t)hi << 32) | lo; }
static inline void wrmsr_(uint32_t m, uint64_t v) { __asm__ volatile ("wrmsr" :: "c"(m), "a"((uint32_t)v), "d"((uint32_t)(v >> 32))); }

static void delay_us(uint32_t us) {
    uint64_t pm = usb_tsc_per_ms();
    if (!pm) pm = 2000000ULL;
    uint64_t end = rdtsc_() + (pm / 1000ULL) * us;
    while (rdtsc_() < end) __asm__ volatile ("pause");
}

/* =============================================================================================
 *  AP trampoline: real mode -> protected mode -> long mode, then jumps into smp_ap_entry().
 *  The code is copied to a free page below 1 MB (SIPI vector = page number).  It uses its own
 *  small GDT and a temporary PML4 that identity-maps the first 1 GB (the kernel PML4 may not).
 * ============================================================================================= */
__attribute__((used)) extern char smp_tramp_start[], smp_tramp_end[];
extern char smp_t_gdt[], smp_t_gdtdesc[], smp_t_ljmp32[], smp_t_ljmp64[], smp_t_cr3[], smp_t_efer[],
            smp_t_stack[], smp_t_entry[], smp_t_arg[], smp_t32[], smp_t64[];

__asm__ (
    ".pushsection .rodata.smp_tramp,\"a\"\n"
    ".balign 16\n"
    ".globl smp_tramp_start\n"
    "smp_tramp_start:\n"
    ".code16\n"
    "    cli\n"
    "    cld\n"
    "    movw %cs, %ax\n"
    "    movw %ax, %ds\n"
    "    movzwl %ax, %ebx\n"
    "    shll $4, %ebx\n"                                   /* ebx = physical base of this page */
    "    lgdtl (smp_t_gdtdesc - smp_tramp_start)\n"
    "    movl %cr0, %eax\n"
    "    orl $1, %eax\n"
    "    movl %eax, %cr0\n"
    "    ljmpl *(smp_t_ljmp32 - smp_tramp_start)\n"
    ".code32\n"
    ".globl smp_t32\n"
    "smp_t32:\n"
    "    movw $0x10, %ax\n"
    "    movw %ax, %ds\n"
    "    movw %ax, %es\n"
    "    movw %ax, %ss\n"
    "    movl %cr4, %eax\n"
    "    orl $0x20, %eax\n"                                 /* PAE */
    "    movl %eax, %cr4\n"
    "    movl (smp_t_cr3 - smp_tramp_start)(%ebx), %eax\n"
    "    movl %eax, %cr3\n"
    "    movl $0xC0000080, %ecx\n"
    "    movl (smp_t_efer - smp_tramp_start)(%ebx), %eax\n"
    "    movl (smp_t_efer - smp_tramp_start + 4)(%ebx), %edx\n"
    "    wrmsr\n"
    "    movl %cr0, %eax\n"
    "    orl $0x80000001, %eax\n"                           /* PG | PE */
    "    movl %eax, %cr0\n"
    "    ljmpl *(smp_t_ljmp64 - smp_tramp_start)(%ebx)\n"
    ".code64\n"
    ".globl smp_t64\n"
    "smp_t64:\n"
    "    movl %ebx, %ebx\n"
    "    movw $0x10, %ax\n"
    "    movw %ax, %ds\n"
    "    movw %ax, %es\n"
    "    movw %ax, %ss\n"
    "    xorl %eax, %eax\n"
    "    movw %ax, %fs\n"
    "    movw %ax, %gs\n"
    "    movq (smp_t_stack - smp_tramp_start)(%rbx), %rsp\n"
    "    movq (smp_t_arg - smp_tramp_start)(%rbx), %rdi\n"
    "    movq (smp_t_entry - smp_tramp_start)(%rbx), %rax\n"
    "    xorl %ebp, %ebp\n"
    "    callq *%rax\n"
    "1:  hlt\n"
    "    jmp 1b\n"
    ".balign 16\n"
    ".globl smp_t_gdt\n"
    "smp_t_gdt:\n"
    "    .quad 0\n"
    "    .quad 0x00CF9A000000FFFF\n"                        /* 0x08 code32 */
    "    .quad 0x00CF92000000FFFF\n"                        /* 0x10 data   */
    "    .quad 0x00AF9A000000FFFF\n"                        /* 0x18 code64 */
    ".globl smp_t_gdtdesc\n"
    "smp_t_gdtdesc:\n"
    "    .word 31\n"
    "    .long 0\n"                                         /* patched: physical address of smp_t_gdt */
    ".balign 8\n"
    ".globl smp_t_ljmp32\n"
    "smp_t_ljmp32:\n"
    "    .long 0\n    .word 0x08\n"                         /* patched: physical address of smp_t32 */
    ".balign 8\n"
    ".globl smp_t_ljmp64\n"
    "smp_t_ljmp64:\n"
    "    .long 0\n    .word 0x18\n"                         /* patched: physical address of smp_t64 */
    ".balign 8\n"
    ".globl smp_t_cr3\n"   "smp_t_cr3:\n"   "    .quad 0\n"
    ".globl smp_t_efer\n"  "smp_t_efer:\n"  "    .quad 0\n"
    ".globl smp_t_stack\n" "smp_t_stack:\n" "    .quad 0\n"
    ".globl smp_t_entry\n" "smp_t_entry:\n" "    .quad 0\n"
    ".globl smp_t_arg\n"   "smp_t_arg:\n"   "    .quad 0\n"
    ".globl smp_tramp_end\n"
    "smp_tramp_end:\n"
    ".code64\n"
    ".popsection\n"
);

#define TOFF(sym) ((uint64_t)((sym) - smp_tramp_start))

static uint64_t g_tramp_phys;         /* page below 1 MB, 0 = none */
static bool     g_tramp_from_pmm;
static uint64_t g_tmp_pt_phys;        /* 3 frames: temporary PML4 / PDPT / PD */

static inline void *p2v(uint64_t pa) { return (void *)(uintptr_t)(pa + DIRECT_MAP_OFF); }

/* Boot CPU, early: find a page below 1 MB that nobody else will use.
   BIOS boot: 0x8000 is dead stage-2 memory (the memory map keeps the first 16 MB away from the PMM).
   UEFI boot: take the lowest free frame from the PMM. */
int smp_reserve_trampoline(bool bios_boot) {
    uint64_t pa = pmm_alloc_frames(1, 1);
    if (pa != (uint64_t)-1 && pa >= 0x1000 && pa < 0xA0000) { g_tramp_phys = pa; g_tramp_from_pmm = true; return 0; }
    if (pa != (uint64_t)-1) pmm_free_frames(pa, 1);
    if (bios_boot) { g_tramp_phys = 0x8000; return 0; }
    g_tramp_phys = 0;
    return -1;
}

static int tramp_prepare(void) {
    if (!g_tramp_phys) return -1;
    uint64_t kpml4 = vmm_kernel_pml4_phys();
    if (!kpml4) return -1;

    uint64_t t = pmm_alloc_frames(3, 1);                      /* temporary tables must be below 4 GB */
    if (t == (uint64_t)-1 || t + 3 * 4096ULL > 0x100000000ULL) { if (t != (uint64_t)-1) pmm_free_frames(t, 3); return -2; }
    g_tmp_pt_phys = t;
    uint64_t *pml4 = (uint64_t *)p2v(t), *pdpt = (uint64_t *)p2v(t + 4096), *pd = (uint64_t *)p2v(t + 8192);
    const uint64_t *kp = (const uint64_t *)p2v(kpml4);
    for (int i = 0; i < 512; i++) { pml4[i] = (i >= 256) ? kp[i] : 0; pdpt[i] = 0; pd[i] = ((uint64_t)i << 21) | 0x83; }
    pml4[0] = (t + 4096) | 3;
    pdpt[0] = (t + 8192) | 3;

    uint8_t *dst = (uint8_t *)p2v(g_tramp_phys);
    uint64_t len = (uint64_t)(smp_tramp_end - smp_tramp_start);
    if (len > 4000) return -3;
    for (uint64_t i = 0; i < len; i++) dst[i] = (uint8_t)smp_tramp_start[i];

    uint64_t base = g_tramp_phys;
    *(uint32_t *)(dst + TOFF(smp_t_gdtdesc) + 2) = (uint32_t)(base + TOFF(smp_t_gdt));
    *(uint32_t *)(dst + TOFF(smp_t_ljmp32))      = (uint32_t)(base + TOFF(smp_t32));
    *(uint32_t *)(dst + TOFF(smp_t_ljmp64))      = (uint32_t)(base + TOFF(smp_t64));
    *(uint64_t *)(dst + TOFF(smp_t_cr3))         = t;
    *(uint64_t *)(dst + TOFF(smp_t_efer))        = rdmsr_(0xC0000080) & ~0x400ULL;     /* LME, NXE, SCE as on the boot CPU */
    return 0;
}


/* =============================================================================================
 *  Per-CPU SYSCALL entry stubs.  Every CPU programs its own MSR_LSTAR, and each stub addresses
 *  its own slot in g_smp_percpu RIP-relatively, so no GS / swapgs handling is needed anywhere.
 *  (The boot CPU keeps the original stub in main.c.)  Stack frame layout = the one of main.c.
 * ============================================================================================= */
__asm__ (
    ".text\n"
    ".macro SMP_SYSENT n\n"
    ".balign 16\n"
    ".globl smp_sysent_\\n\n"
    "smp_sysent_\\n:\n"
    "    mov %rsp, g_smp_percpu+(\\n*64)(%rip)\n"
    "    mov g_smp_percpu+(\\n*64)+8(%rip), %rsp\n"
    "    cld\n"
    "    push %r11\n"
    "    push %rcx\n"
    "    push g_smp_percpu+(\\n*64)(%rip)\n"
    "    jmp smp_sysent_common\n"
    ".endm\n"
    ".irp n,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\n"
    "    SMP_SYSENT \\n\n"
    ".endr\n"
    ".balign 16\n"
    "smp_sysent_common:\n"
    "    push %rbx\n    push %rbp\n    push %r12\n    push %r13\n    push %r14\n    push %r15\n"
    "    push %r10\n    push %r9\n    push %r8\n    push %rdx\n    push %rsi\n    push %rdi\n"
    "    push %r9\n"
    "    mov %r8, %r9\n    mov %r10, %r8\n    mov %rdx, %rcx\n    mov %rsi, %rdx\n    mov %rdi, %rsi\n    mov %rax, %rdi\n"
    "    call syscall_dispatch\n"
    "    add $8, %rsp\n"
    "    pop %rdi\n    pop %rsi\n    pop %rdx\n    pop %r8\n    pop %r9\n    pop %r10\n"
    "    pop %r15\n    pop %r14\n    pop %r13\n    pop %r12\n    pop %rbp\n    pop %rbx\n"
    "    mov 8(%rsp), %rcx\n"
    "    mov 16(%rsp), %r11\n"
    "    mov (%rsp), %rsp\n"
    "    sysretq\n"
    ".section .rodata\n"
    ".balign 8\n"
    ".globl smp_sysent_table\n"
    "smp_sysent_table:\n"
    ".irp n,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\n"
    "    .quad smp_sysent_\\n\n"
    ".endr\n"
    ".text\n"
);

/* =============================================================================================
 *  Application processor side
 * ============================================================================================= */
static volatile uint32_t g_ap_alive;
static volatile uint32_t g_sync_go;
static volatile uint64_t g_sync_tsc;
static volatile int64_t  g_sync_off_ns[SMP_MAX_CPUS];
static uint64_t g_bsp_cr0, g_bsp_cr4;
static uint8_t  g_ap_tss[SMP_MAX_CPUS][112] __attribute__((aligned(16)));
static uint64_t g_ap_gdt[SMP_MAX_CPUS][8] __attribute__((aligned(16)));
static volatile uint32_t g_ap_go;       /* the boot CPU releases the APs into the scheduler */

#define MSR_EFER 0xC0000080
#define MSR_STAR 0xC0000081
#define MSR_LSTAR 0xC0000082
#define MSR_SFMASK 0xC0000084

static void ap_setup_gdt_tss(uint32_t cpu) {
    struct __attribute__((packed)) { uint16_t limit; uint64_t base; } g0;
    __asm__ volatile ("sgdt %0" : "=m"(g0));
    const uint64_t *src = (const uint64_t *)(uintptr_t)g0.base;      /* boot CPU's GDT: same segment layout */
    for (int i = 0; i < 8; i++) g_ap_gdt[cpu][i] = src[i];

    uint8_t *tss = g_ap_tss[cpu];
    for (int i = 0; i < 112; i++) tss[i] = 0;
    *(uint16_t *)(tss + 102) = 104;                                   /* iopb offset = size: no I/O bitmap */
    uint64_t base = (uint64_t)(uintptr_t)tss, limit = 103;
    uint64_t lo = (limit & 0xFFFF) | ((base & 0xFFFFFF) << 16) | ((uint64_t)0x89 << 40)
                | (((limit >> 16) & 0xF) << 48) | (((base >> 24) & 0xFF) << 56);
    g_ap_gdt[cpu][6] = lo;
    g_ap_gdt[cpu][7] = base >> 32;

    struct __attribute__((packed)) { uint16_t limit; uint64_t base; } g1 = { sizeof(g_ap_gdt[cpu]) - 1, (uint64_t)(uintptr_t)g_ap_gdt[cpu] };
    __asm__ volatile ("lgdt %0" :: "m"(g1) : "memory");
    __asm__ volatile ("pushq $0x08\n\t" "lea 1f(%%rip), %%rax\n\t" "pushq %%rax\n\t" "lretq\n\t" "1:\n\t" ::: "rax", "memory");
    __asm__ volatile ("mov $0x10, %%ax\n\t" "mov %%ax, %%ds\n\t" "mov %%ax, %%es\n\t" "mov %%ax, %%ss\n\t"
                      "xor %%ax, %%ax\n\t" "mov %%ax, %%fs\n\t" "mov %%ax, %%gs\n\t" ::: "ax", "memory");
    __asm__ volatile ("ltr %0" :: "r"((uint16_t)0x30));
}

/* Called on the AP, interrupts off, running on the stack the boot CPU allocated. */
__attribute__((used)) void smp_ap_entry(uint64_t cpu64) {
    uint32_t cpu = (uint32_t)cpu64;

    uint64_t kpml4 = vmm_kernel_pml4_phys();                          /* leave the trampoline's temporary page tables */
    __asm__ volatile ("mov %0, %%cr3" :: "r"(kpml4) : "memory");
    __asm__ volatile ("mov %0, %%cr0" :: "r"(g_bsp_cr0) : "memory");
    __asm__ volatile ("mov %0, %%cr4" :: "r"(g_bsp_cr4) : "memory");
    __asm__ volatile ("fninit");
    uint32_t mxcsr = 0x1F80; __asm__ volatile ("ldmxcsr %0" :: "m"(mxcsr));

    ap_setup_gdt_tss(cpu);
    interrupt_ap_init();                                              /* IDT, local APIC, AP timer */

    g_smp_percpu[cpu].cpu = cpu;
    g_smp_percpu[cpu].apic_id = interrupt_get_apic_id();
    wrmsr_(MSR_EFER, rdmsr_(MSR_EFER) | 1ULL);
    wrmsr_(MSR_STAR, ((uint64_t)0x0008 << 32) | ((uint64_t)0x0018 << 48));
    wrmsr_(MSR_LSTAR, smp_sysent_table[cpu]);                         /* this CPU's own entry stub */
    wrmsr_(MSR_SFMASK, 1ULL << 9);

    g_ap_alive = cpu;                                                 /* the boot CPU may reuse the trampoline now */

    while (!g_sync_go) __asm__ volatile ("pause");                    /* TSC handshake */
    uint64_t t1 = rdtsc_();
    uint64_t pm = usb_tsc_per_ms(); if (!pm) pm = 2000000ULL;
    int64_t d = (int64_t)(g_sync_tsc - t1);
    g_sync_off_ns[cpu] = (d / (int64_t)pm) * 1000000LL + ((d % (int64_t)pm) * 1000000LL) / (int64_t)pm;
    __atomic_store_n(&g_ap_alive, 0x80000000u | cpu, __ATOMIC_RELEASE);

    while (!__atomic_load_n(&g_ap_go, __ATOMIC_ACQUIRE)) __asm__ volatile ("pause");
    sched_cpu_online(cpu, g_sync_off_ns[cpu]);
    for (;;) __asm__ volatile ("sti; hlt" ::: "memory");              /* idle: the timer / resched IPI take over */
}

/* =============================================================================================
 *  Boot CPU: bring the APs up
 * ============================================================================================= */
int smp_start(uint64_t rsdp_phys) {
    (void)rsdp_phys;
    if (g_smp_active) return 0;
    uint8_t ids[SMP_MAX_CPUS * 2];
    int n = acpi_get_cpu_apic_ids(ids, (int)sizeof(ids));
    if (n < 2) { DBG_MSG("SMP", "single CPU (or no MADT) - staying uniprocessor"); return 0; }
    int rc = tramp_prepare();
    if (rc != 0) { DBG_VAL("SMP", "no usable trampoline page, rc", (uint64_t)(int64_t)rc); return 0; }

    uint32_t bsp = interrupt_get_apic_id();
    __asm__ volatile ("mov %%cr0, %0" : "=r"(g_bsp_cr0));
    __asm__ volatile ("mov %%cr4, %0" : "=r"(g_bsp_cr4));
    g_smp_percpu[0].cpu = 0; g_smp_percpu[0].apic_id = bsp;

    uint8_t *dst = (uint8_t *)p2v(g_tramp_phys);
    uint8_t page = (uint8_t)(g_tramp_phys >> 12);
    int started = 0;

    for (int i = 0; i < n; i++) {
        uint32_t id = ids[i];
        if (id == bsp) continue;
        int cpu = sched_cpu_register(id);
        if (cpu < 0) { DBG_MSG("SMP", "sched_cpu_register failed"); break; }
        g_smp_percpu[cpu].cpu = (uint32_t)cpu; g_smp_percpu[cpu].apic_id = id;
        uint8_t *stk = (uint8_t *)kmalloc(32 * 1024);
        if (!stk) break;
        *(uint64_t *)(dst + TOFF(smp_t_stack)) = ((uint64_t)(uintptr_t)stk + 32 * 1024) & ~0xFULL;
        *(uint64_t *)(dst + TOFF(smp_t_entry)) = (uint64_t)(uintptr_t)smp_ap_entry;
        *(uint64_t *)(dst + TOFF(smp_t_arg))   = (uint64_t)cpu;
        g_ap_alive = 0; g_sync_go = 0;
        __asm__ volatile ("mfence" ::: "memory");

        apic_send_init(id);
        delay_us(10000);
        apic_send_sipi(id, page);
        delay_us(200);
        if (!__atomic_load_n(&g_ap_alive, __ATOMIC_ACQUIRE)) { apic_send_sipi(id, page); }
        uint32_t spins = 0;
        while (!__atomic_load_n(&g_ap_alive, __ATOMIC_ACQUIRE) && spins++ < 100000) delay_us(10);   /* ~1 s */
        if (!g_ap_alive) { DBG_VAL("SMP", "AP did not start, apic id", id); continue; }

        g_sync_tsc = rdtsc_();                                         /* TSC handshake */
        __atomic_store_n(&g_sync_go, 1, __ATOMIC_RELEASE);
        spins = 0;
        while (!(g_ap_alive & 0x80000000u) && spins++ < 100000) delay_us(10);
        started++;
        DBG_VAL("SMP", "AP up, cpu", (uint64_t)cpu);
    }

    if (started) {
        g_smp_active = 1;                                              /* from now on the BKL is real */
        __asm__ volatile ("mfence" ::: "memory");
        __atomic_store_n(&g_ap_go, 1, __ATOMIC_RELEASE);
    }
    if (g_tmp_pt_phys) { pmm_free_frames(g_tmp_pt_phys, 3); g_tmp_pt_phys = 0; }
    (void)g_tramp_from_pmm;
    DBG_VAL("SMP", "APs started", (uint64_t)started);
    return started;
}

/* =============================================================================================
 *  Scheduler hooks (override the weak defaults)
 * ============================================================================================= */
extern void tss_set_rsp0(uint64_t rsp0);
extern void syscall_set_kstack(uint64_t rsp0);

void sched_arch_set_kstack(uint32_t cpu, uint64_t top) {
    if (cpu == 0) { tss_set_rsp0(top); syscall_set_kstack(top); return; }
    *(uint64_t *)(g_ap_tss[cpu] + 4) = top;                            /* TSS.rsp0 */
    g_smp_percpu[cpu].kernel_rsp = top;
}
uint32_t sched_arch_apic_id(void) { return interrupt_get_apic_id(); }
void sched_arch_kick_cpu(uint32_t cpu) {
    if (cpu < SMP_MAX_CPUS && g_smp_active) apic_send_ipi(g_smp_percpu[cpu].apic_id, VEC_RESCHED);
}


/* =============================================================================================
 *  TLB shootdown.  Only one runs at a time (the callers hold the big kernel lock).
 * ============================================================================================= */
static volatile int      g_tlb_lock;
static volatile uint64_t g_tlb_va;
static volatile uint32_t g_tlb_ack;

void smp_tlb_ipi_handler(void) {                                      /* interrupts are off */
    uint64_t va = g_tlb_va;
    if (va) __asm__ volatile ("invlpg (%0)" :: "r"(va) : "memory");
    else { uint64_t cr3; __asm__ volatile ("mov %%cr3, %0\n\tmov %0, %%cr3" : "=r"(cr3) :: "memory"); }
    __atomic_add_fetch(&g_tlb_ack, 1u, __ATOMIC_RELEASE);
}

void smp_tlb_shootdown(uint64_t pml4_phys, uint64_t va) {
    if (!g_smp_active) return;
    pml4_phys &= ~0xFFFULL;
    uint64_t f;
    __asm__ volatile ("pushfq; popq %0; cli" : "=r"(f) :: "memory");
    uint32_t self = sched_cpu_id(), n = sched_nr_cpus();

    uint32_t targets[SMP_MAX_CPUS]; uint32_t cnt = 0;
    for (uint32_t c = 0; c < n && c < SMP_MAX_CPUS; c++) {
        if (c == self || !sched_cpu_is_online(c)) continue;
        if (pml4_phys && (sched_cpu_active_pml4(c) & ~0xFFFULL) != pml4_phys) continue;   /* does not run this address space */
        targets[cnt++] = c;
    }
    if (cnt) {
        /* another shootdown in flight?  Let interrupts in while we wait, or its ack would never come */
        while (__atomic_exchange_n(&g_tlb_lock, 1, __ATOMIC_ACQUIRE))
            __asm__ volatile ("sti\n\tpause\n\tpause\n\tcli" ::: "memory");
        g_tlb_va = va;
        __atomic_store_n(&g_tlb_ack, 0u, __ATOMIC_RELEASE);
        __asm__ volatile ("mfence" ::: "memory");
        for (uint32_t i = 0; i < cnt; i++) apic_send_ipi(g_smp_percpu[targets[i]].apic_id, VEC_TLB);
        uint64_t pm = usb_tsc_per_ms(); if (!pm) pm = 2000000ULL;
        uint64_t limit = rdtsc_() + pm * 200ULL;                      /* 200 ms: a CPU that does not answer is broken */
        while (__atomic_load_n(&g_tlb_ack, __ATOMIC_ACQUIRE) < cnt) {
            if (rdtsc_() > limit) { DBG_VAL("SMP", "TLB shootdown timeout, acks", g_tlb_ack); break; }
            __asm__ volatile ("pause");
        }
        __atomic_store_n(&g_tlb_lock, 0, __ATOMIC_RELEASE);
    }
    if (f & 0x200u) __asm__ volatile ("sti" ::: "memory");
}

/* =============================================================================================
 *  Big kernel lock
 * ============================================================================================= */
static volatile int g_bkl;
static volatile int g_bkl_owner = -1;

static inline bool bkl_try_raw(void) {
    return !__atomic_load_n(&g_bkl, __ATOMIC_RELAXED) && !__atomic_exchange_n(&g_bkl, 1, __ATOMIC_ACQUIRE);
}
static inline void bkl_drop_raw(void) { g_bkl_owner = -1; __atomic_store_n(&g_bkl, 0, __ATOMIC_RELEASE); }

/* Waits for the lock WITH interrupts enabled between the attempts (the holder may be waiting for an
   interrupt that this CPU has to service, and a timer tick may preempt the waiter: it owns nothing yet).
   The lock and the task's bookkeeping change atomically (interrupts off), the caller's IF is restored. */
static void bkl_acquire_slow(task_t *t, int depth) {
    uint64_t f;
    __asm__ volatile ("pushfq; popq %0; cli" : "=r"(f) :: "memory");
    for (;;) {
        if (bkl_try_raw()) break;
        __asm__ volatile ("sti\n\tpause\n\tpause\n\tcli" ::: "memory");
    }
    g_bkl_owner = (int)sched_cpu_id();
    t->bkl_held = 1;
    t->bkl_depth = (uint16_t)depth;
    if (f & 0x200u) __asm__ volatile ("sti" ::: "memory");
}

void bkl_lock(void) {
    if (!g_smp_active) return;
    task_t *t = sched_current();
    if (!t) return;
    if (t->bkl_held) { t->bkl_depth++; return; }
    bkl_acquire_slow(t, 1);
}

void bkl_unlock(void) {
    if (!g_smp_active) return;
    task_t *t = sched_current();
    if (!t || !t->bkl_held) return;
    if (--t->bkl_depth == 0) { t->bkl_held = 0; bkl_drop_raw(); }
}

void bkl_release_all(void) {
    if (!g_smp_active) return;
    task_t *t = sched_current();
    if (t && t->bkl_held) { t->bkl_depth = 0; t->bkl_held = 0; bkl_drop_raw(); }
}

int bkl_save(void) {
    if (!g_smp_active) return 0;
    task_t *t = sched_current();
    if (!t || !t->bkl_held) return 0;
    int d = t->bkl_depth;
    t->bkl_depth = 0; t->bkl_held = 0; bkl_drop_raw();
    return d;
}

void bkl_restore(int depth) {
    if (!g_smp_active) return;
    task_t *t = sched_current();
    if (!t) return;
    /* a kernel thread (no address space) always runs its kernel code under the BKL, even if it
       was started before SMP was switched on */
    if (depth <= 0 && !(t->pml4_phys == 0 && t->tid != 0)) return;
    if (t->bkl_held) return;
    bkl_acquire_slow(t, depth > 0 ? depth : 1);
}

void bkl_force_release(struct task *tt) {                              /* scheduler: task switched out dead / in user mode */
    task_t *t = (task_t *)tt;
    if (t->bkl_held) { t->bkl_held = 0; t->bkl_depth = 0; bkl_drop_raw(); }
}

int bkl_try_isr(void) {
    if (!g_smp_active) return 1;
    if (g_bkl_owner == (int)sched_cpu_id()) return 2;                  /* interrupted a holder on this CPU */
    if (!bkl_try_raw()) return 0;
    g_bkl_owner = (int)sched_cpu_id();
    return 1;
}
void bkl_unlock_isr(int token) {
    if (g_smp_active && token == 1) bkl_drop_raw();
}
