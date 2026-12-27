/* Fexox OS Project, EULA GPLv2 */
/*
 * SMP support, stage 1: "big kernel lock" design.
 *
 *   - all CPUs run user-mode code in parallel;
 *   - ALL kernel-mode code (syscalls, page faults, kernel threads, periodic UI/USB work) runs under
 *     one lock, the BKL, so kmalloc / VMM / VFS / FHFS / drivers need no locking of their own yet;
 *   - the BKL is dropped whenever a task blocks (sched_yield / sched_sleep_ns / exit), a task that
 *     holds it is never preempted, and user mode never owns it;
 *   - every thread of one process runs on the same CPU (so no TLB shootdown is needed);
 *   - device interrupts are routed to the boot CPU and run WITHOUT the BKL (as on a uniprocessor);
 *   - with one CPU every function below is a no-op.  SMP is ON by default; a file /SMP.CFG whose first
 *     character is '0' switches it off (main.c writes that file itself if a previous start hung).
 */
#ifndef SMP_H
#define SMP_H

#include <stdint.h>
#include <stdbool.h>

#define SMP_MAX_CPUS   32

#define VEC_AP_TIMER   0xF0      /* LAPIC timer of the application processors */
#define VEC_RESCHED    0xF1      /* reschedule IPI (also used as a fast "self yield") */
#define VEC_TLB        0xF2      /* TLB shootdown IPI */

extern volatile int g_smp_active;                 /* >0 once at least one AP is scheduling */

/* per-CPU data addressed through GS (syscall entry): offsets 0 and 8 are used by the asm stub */
typedef struct {
    uint64_t user_rsp_scratch;
    uint64_t kernel_rsp;
    uint32_t cpu;
    uint32_t apic_id;
    uint64_t pad[5];
} smp_percpu_t;
extern smp_percpu_t g_smp_percpu[SMP_MAX_CPUS];

int  smp_reserve_trampoline(bool bios_boot);      /* early (after the physical allocator), boot CPU */
int  smp_start(uint64_t rsdp_phys);               /* returns the number of APs brought up (0 = uniprocessor) */

/* ---- TLB shootdown: after changing or removing a translation, the other CPUs that may have cached it must forget it.
        pml4_phys = address space (0 = kernel mapping, every CPU), va = page (0 = flush everything of that space) ---- */
void smp_tlb_shootdown(uint64_t pml4_phys, uint64_t va);
void smp_tlb_ipi_handler(void);                   /* runs on the target CPU, from the VEC_TLB interrupt */

/* ---- big kernel lock ---- */
void bkl_lock(void);                              /* task context, recursive */
void bkl_unlock(void);
void bkl_release_all(void);                       /* the task is leaving kernel mode / exiting */
int  bkl_save(void);                              /* drop it completely before blocking; returns the depth */
void bkl_restore(int depth);
int  bkl_try_isr(void);                           /* periodic ISR work: 0 = busy, 1 = taken, 2 = already ours */
void bkl_unlock_isr(int token);

struct task;
void bkl_force_release(struct task *t);           /* scheduler, with the run-queue lock held */

#endif
