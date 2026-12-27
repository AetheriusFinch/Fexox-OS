/* Fexox OS Project, EULA GPLv2 */
 

#include "Scheduler.h"
#include "SMP.h"
#include "debug_out.h"

 
#ifndef FEXOX_OS_SCHED_VERBOSE
#define FEXOX_OS_SCHED_VERBOSE 0
#endif

 




#define FEXOX_OS_KSTACK_SIZE (64u * 1024u)
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

 
extern void dbg_puts(const char *s);
extern void dbg_hex64(uint64_t v);

 

extern void  *kmalloc(uint64_t size);
extern void   kfree(void *ptr);
extern void   pmm_free_frames(uint64_t pa, uint64_t count);
extern uint64_t vmm_kernel_pml4_phys(void);
extern void   vmm_destroy_user_space(uint64_t pml4_phys);                                            
extern void   interrupt_set_scheduler_tick(uint64_t (*fn)(uint64_t frame_rsp));


                                                                               
#define SCHED_VM_MAX 128
static struct { uint64_t pml4; uint32_t refs; int home; } g_vm_refs[SCHED_VM_MAX];   /* home = CPU all threads of the process stay on */

static inline uint64_t sched_vm_irq_save(void) {
    uint64_t f; __asm__ volatile ("pushfq; popq %0; cli" : "=r"(f) :: "memory"); return f;
}
static inline void sched_vm_irq_restore(uint64_t f) {
    if (f & 0x200) __asm__ volatile ("sti" ::: "memory");
}
int sched_pml4_ref(uint64_t pml4) {
    if (!pml4) return -1;
    uint64_t fl = sched_vm_irq_save();
    int rc = -1, freei = -1;
    for (int i = 0; i < SCHED_VM_MAX; i++) {
        if (g_vm_refs[i].refs && g_vm_refs[i].pml4 == pml4) { g_vm_refs[i].refs++; rc = 0; break; }
        if (!g_vm_refs[i].refs && freei < 0) freei = i;
    }
    if (rc < 0 && freei >= 0) { g_vm_refs[freei].pml4 = pml4; g_vm_refs[freei].refs = 2; g_vm_refs[freei].home = (int)sched_cpu_id(); rc = 0; }
    sched_vm_irq_restore(fl);
    return rc;
}
                                                                         
static bool sched_pml4_put(uint64_t pml4) {
    uint64_t fl = sched_vm_irq_save();
    bool last = true;
    for (int i = 0; i < SCHED_VM_MAX; i++) {
        if (g_vm_refs[i].refs && g_vm_refs[i].pml4 == pml4) {
            if (--g_vm_refs[i].refs == 0) g_vm_refs[i].pml4 = 0; else last = false;
            break;
        }
    }
    sched_vm_irq_restore(fl);
    return last;
}



typedef volatile int spinlock_t;

static inline void spinlock_acquire(spinlock_t *l) {
     












    uint64_t flags;
    __asm__ volatile (
        "pushfq\n\t"
        "pop %0\n\t"
        "cli\n\t"
        : "=r"(flags)
        :
        : "memory"
    );
    *l = (int)flags;
}

static inline void spinlock_release(spinlock_t *l) {
     



    if (*l & 0x200) {
        __asm__ volatile ("sti" ::: "memory");
    }
}

 
static inline uint64_t rdtsc(void) {
    uint32_t lo, hi;
    __asm__ volatile ("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}

 
static uint64_t g_tsc_per_ns = 3;  

static inline uint64_t tsc_to_ns(uint64_t tsc) {
    return tsc / g_tsc_per_ns;
}

 




static const uint32_t prio_to_weight[40] = {
       88761, 71755, 56483, 46273, 36291,
       29154, 23254, 18705, 14949, 11916,
        9548,  7620,  6100,  4904,  3906,
        3121,  2501,  1991,  1586,  1277,
        1024,   820,   655,   526,   423,
         335,   272,   215,   172,   137,
         110,    87,    70,    56,    45,
          36,    29,    23,    18,    15,
};

static inline uint32_t prio_to_w(int prio) {
    if (prio < SCHED_PRIO_MIN) prio = SCHED_PRIO_MIN;
    if (prio > SCHED_PRIO_MAX) prio = SCHED_PRIO_MAX;
    return prio_to_weight[prio + 20];
}

 



static void kmemset_s(void *dst, uint8_t val, uint64_t n) {
    uint8_t *p = (uint8_t *)dst;
    while (n--) *p++ = val;
}

static void kstrncpy(char *dst, const char *src, int n) {
    int i = 0;
    while (i < n - 1 && src[i]) { dst[i] = src[i]; i++; }
    dst[i] = 0;
}

static void idle_fn(void *arg) {
    (void)arg;
    while (1)
        __asm__ volatile ("hlt");
}

 


static task_t *alloc_task(void) {
    task_t *t = (task_t *)kmalloc(sizeof(task_t));
    if (!t) return NULL;
    kmemset_s(t, 0, sizeof(task_t));
    t->heap_idx = -1;
    return t;
}

 
















 
typedef struct __attribute__((packed)) {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rdi, rsi, rbp, rdx, rcx, rbx, rax;
    uint64_t error_code;
    uint64_t rip, cs, rflags, rsp, ss;
} sched_frame_t;

 
static void task_wrapper(void (*fn)(void *), void *arg) {
     







    dbg_putc('W');    

     




    DBG_MSG("SC", "task_wrapper: entered");
    bkl_lock();                                       /* kernel code runs under the big kernel lock (no-op on one CPU) */
    fn(arg);
    sched_exit();
}

static int setup_kstack(task_t *t, void (*fn)(void *), void *arg) {
    DBG_VAL("SC", "setup_kstack: request size", t->kstack_size);
    uint8_t *stack = (uint8_t *)kmalloc(t->kstack_size);
    DBG_VAL("SC", "setup_kstack: kmalloc result", (uint64_t)(uintptr_t)stack);
    if (!stack) {
        DBG_MSG("SC", "setup_kstack: FAILED - kmalloc returned NULL");
        return -1;
    }
    DBG_VAL("SC", "setup_kstack: zeroing stack", (uint64_t)(uintptr_t)stack);
    kmemset_s(stack, 0, t->kstack_size);
    t->kstack_base = stack;

     





    uint8_t *stack_top = stack + t->kstack_size;
    stack_top = (uint8_t *)((uint64_t)stack_top & ~0xFULL);

     










    uint8_t *top = stack_top - sizeof(sched_frame_t);
    sched_frame_t *frame = (sched_frame_t *)top;
    kmemset_s(frame, 0, sizeof(sched_frame_t));

     
    frame->rip    = (uint64_t)(uintptr_t)task_wrapper;
    frame->cs     = 0x08;                   
    frame->rflags = 0x202;                  
    frame->rsp    = (uint64_t)(uintptr_t)stack_top;
    frame->ss     = 0x10;                   

     

    frame->rdi = (uint64_t)(uintptr_t)fn;
    frame->rsi = (uint64_t)(uintptr_t)arg;

    t->ctx.rsp = (uint64_t)(uintptr_t)top;          
    t->ctx.cr3 = 0;  
    t->kstack_top = (uint64_t)(uintptr_t)stack_top;  
    return 0;
}

 


#define SCHED_MSR_FS_BASE 0xC0000100u

static uint8_t g_fpu_default[512] __attribute__((aligned(16))) = {
    [0] = 0x7F, [1] = 0x03,                                    
    [24] = 0x80, [25] = 0x1F,                                   
};

static inline uint8_t *task_fpu(task_t *t) {
    return (uint8_t *)(((uintptr_t)t->fpu_raw + 15u) & ~(uintptr_t)15u);
}
static inline uint64_t sched_rdfsbase(void) {
    uint32_t lo, hi;
    __asm__ volatile ("rdmsr" : "=a"(lo), "=d"(hi) : "c"(SCHED_MSR_FS_BASE));
    return ((uint64_t)hi << 32) | lo;
}
static inline void sched_wrfsbase(uint64_t v) {
    __asm__ volatile ("wrmsr" :: "c"(SCHED_MSR_FS_BASE),
                      "a"((uint32_t)v), "d"((uint32_t)(v >> 32)) : "memory");
}
static void arch_state_save(task_t *t) {
    if (t->pml4_phys) t->fs_base = sched_rdfsbase();
    __asm__ volatile ("fxsave (%0)" :: "r"(task_fpu(t)) : "memory");
    t->fpu_valid = 1;
}
static void arch_state_restore(task_t *t) {
    if (t->pml4_phys) sched_wrfsbase(t->fs_base);
    __asm__ volatile ("fxrstor (%0)" :: "r"(t->fpu_valid ? task_fpu(t) : g_fpu_default) : "memory");
}
void sched_arch_fork_state(task_t *child) {
    if (!child) return;
    __asm__ volatile ("fxsave (%0)" :: "r"(task_fpu(child)) : "memory");
    child->fpu_valid = 1;
    child->fs_base   = sched_rdfsbase();
}


/* ==========================================================================================
 *  MuQSS-style scheduler core (earliest effective virtual deadline first)
 *
 *  - every runnable task owns a virtual deadline  = now + (prio_ratio[nice] / 128) * rr_interval
 *    (nice -20: 1x rr_interval, nice 0: ~6.7x, nice 19: ~41x, capped by SCHED_MAX_DL_OFFSET_NS)
 *  - the run queue of a CPU is ordered by deadline (binary heap); the earliest deadline runs
 *  - a task that used up its time slice gets a NEW deadline (later), a task that was preempted
 *    keeps its deadline and the rest of its slice, a task that wakes up gets a FRESH deadline
 *    (interactive tasks therefore come first, and nobody can starve: deadlines are bounded)
 *  - one run queue per CPU, each with its own lock.  Only CPU 0 exists until the AP start-up code
 *    calls sched_cpu_register()/sched_cpu_online(); with one CPU there is no cross-CPU traffic and
 *    no APIC access (works on old machines without a usable local APIC).
 *  - an idle CPU (and a CPU whose slice ends) pulls the earliest-deadline task of the other CPUs
 *    (trylock only, so no lock-order problems), a waking task is placed on an idle / least loaded
 *    CPU that is in its affinity mask.
 * ========================================================================================== */

#define SCHED_RR_INTERVAL_NS      6000000ULL      /* MuQSS default rr_interval = 6 ms            */
#define SCHED_MAX_DL_OFFSET_NS  200000000ULL      /* nobody waits longer than this for a slice   */
#define SCHED_NO_DEADLINE       0xFFFFFFFFFFFFFFFFULL

extern uint64_t usb_tsc_per_ms(void);
extern void tss_set_rsp0(uint64_t rsp0);
extern void syscall_set_kstack(uint64_t rsp0);

/* Hooks for the SMP start-up code.  The weak defaults keep a single-CPU kernel working. */
__attribute__((weak)) void sched_arch_kick_cpu(uint32_t cpu) { (void)cpu; }        /* resched IPI */
__attribute__((weak)) uint32_t sched_arch_apic_id(void) { return 0; }              /* this CPU's APIC id */
__attribute__((weak)) void sched_arch_set_kstack(uint32_t cpu, uint64_t top) {     /* per-CPU TSS.rsp0 */
    if (cpu == 0) { tss_set_rsp0(top); syscall_set_kstack(top); }
}

typedef struct cpu_rq {
    volatile int   lock;
    task_t       **heap;
    int            size, cap;
    task_t        *current;
    task_t        *idle;
    task_t        *pending;          /* task switched out at the last switch, still "on_cpu" (see below) */
    uint64_t       slice_start_ns;
    int64_t        clock_off;        /* per-CPU TSC offset in ns (SMP start-up fills it in)               */
    int64_t        tsc_off;          /* the same offset in TSC ticks: boot CPU TSC - this CPU TSC          */
    uint64_t       active_pml4;
    volatile bool  resched;
    volatile bool  online;
    uint32_t       cpu;
    uint32_t       apic_id;
    uint64_t       switches;
} cpu_rq_t;

static cpu_rq_t        g_rq[SCHED_MAX_CPUS];
static uint32_t        g_nr_cpus = 1;                 /* registered CPUs (indices 0 .. g_nr_cpus-1) */
static uint8_t         g_apic2cpu[256];
static uint64_t        g_prio_ratio[40];
static uint64_t        g_rr_ns = SCHED_RR_INTERVAL_NS;
static uint64_t        g_per_ms;                      /* calibrated TSC ticks per ms */

static struct {
    volatile int   lock;                              /* protects the task list, tid counter */
    task_t        *all_head;
    task_t        *idle0;
    uint32_t       task_count;
    uint32_t       next_tid;
    volatile uint32_t seq;
    volatile uint32_t nr_timed;                       /* sleepers with a wake-up time */
    bool           ready;
} g_sched;

/* ---------------------------------- locks (real, SMP-safe) ---------------------------------- */
static inline uint64_t irq_save(void) {
    uint64_t f; __asm__ volatile ("pushfq; popq %0; cli" : "=r"(f) :: "memory"); return f;
}
static inline void irq_restore(uint64_t f) {
    if (f & 0x200u) __asm__ volatile ("sti" ::: "memory");
}
static inline void lk_acquire(volatile int *l) {
    while (__atomic_exchange_n(l, 1, __ATOMIC_ACQUIRE))
        while (__atomic_load_n(l, __ATOMIC_RELAXED)) __asm__ volatile ("pause");
}
static inline bool lk_try(volatile int *l) {
    return !__atomic_load_n(l, __ATOMIC_RELAXED) && !__atomic_exchange_n(l, 1, __ATOMIC_ACQUIRE);
}
static inline void lk_release(volatile int *l) { __atomic_store_n(l, 0, __ATOMIC_RELEASE); }

static inline uint64_t rq_lock(cpu_rq_t *q)               { uint64_t f = irq_save(); lk_acquire(&q->lock); return f; }
static inline void     rq_unlock(cpu_rq_t *q, uint64_t f) { lk_release(&q->lock); irq_restore(f); }
static inline uint64_t tl_lock(void)                      { uint64_t f = irq_save(); lk_acquire(&g_sched.lock); return f; }
static inline void     tl_unlock(uint64_t f)              { lk_release(&g_sched.lock); irq_restore(f); }

/* ------------------------------------ CPU / clock ------------------------------------------ */
static inline uint32_t this_cpu(void) {
    if (g_nr_cpus == 1) return 0;                          /* no APIC access on a uniprocessor */
    return g_apic2cpu[sched_arch_apic_id() & 0xFFu];
}
static inline cpu_rq_t *this_rq(void) { return &g_rq[this_cpu()]; }
uint32_t sched_cpu_id(void) { return this_cpu(); }
/* Offsets that turn this CPU's TSC / time into the boot CPU's (0 on a uniprocessor and on the boot CPU) */
int64_t sched_cpu_tsc_offset(void)      { return g_nr_cpus == 1 ? 0 : g_rq[this_cpu()].tsc_off; }
int64_t sched_cpu_clock_offset_ns(void) { return g_nr_cpus == 1 ? 0 : g_rq[this_cpu()].clock_off; }
uint64_t sched_cpu_active_pml4(uint32_t cpu) { return cpu < SCHED_MAX_CPUS ? g_rq[cpu].active_pml4 : 0; }
bool     sched_cpu_is_online(uint32_t cpu)   { return cpu < SCHED_MAX_CPUS && g_rq[cpu].online; }

/* Threads of one process may run on different CPUs now: address-space changes are broadcast with a TLB shootdown
   (SMP.c, called from MemoryControl.c).  Set to 1 to pin every process to one CPU again. */
#define SCHED_PIN_PROCESS_TO_CPU 0

/* CPU a shared address space (threads) is pinned to, or -1.  Threads of one process never run on
   two CPUs at once, so a changed mapping never has to be flushed from another CPU's TLB. */
static int pml4_home(uint64_t pml4) {
    if (!pml4) return -1;
    for (int i = 0; i < SCHED_VM_MAX; i++)
        if (g_vm_refs[i].refs && g_vm_refs[i].pml4 == pml4) return g_vm_refs[i].home;
    return -1;
}

/* Monotonic ns, derived from the calibrated TSC rate (the old code assumed 3 GHz, which skewed
   time slices on slower CPUs).  A single place to change when the TSC is not usable. */
static inline uint64_t sched_now_ns(uint32_t cpu) {
    uint64_t pm = g_per_ms;
    if (!pm) { pm = usb_tsc_per_ms(); if (pm) g_per_ms = pm; else pm = 2000000ULL; }
    uint64_t t = rdtsc();
    return (t / pm) * 1000000ULL + ((t % pm) * 1000000ULL) / pm + (uint64_t)g_rq[cpu].clock_off;
}

/* --------------------------------- deadlines ----------------------------------------------- */
static void sched_init_ratios(void) {
    uint64_t r = 128;
    for (int i = 0; i < 40; i++) { g_prio_ratio[i] = r; r = r * 11 / 10 + 1; }   /* ~ x1.1 per nice level */
}
static inline int clamp_nice(int n) { return n < SCHED_PRIO_MIN ? SCHED_PRIO_MIN : n > SCHED_PRIO_MAX ? SCHED_PRIO_MAX : n; }

static inline void task_new_deadline(task_t *t, uint64_t now) {
    uint64_t off = g_prio_ratio[clamp_nice(t->priority) + 20] * g_rr_ns / 128u;
    if (off > SCHED_MAX_DL_OFFSET_NS) off = SCHED_MAX_DL_OFFSET_NS;
    t->deadline = now + off;
    t->slice_ns = g_rr_ns;
}

static inline bool t_before(const task_t *a, const task_t *b) {
    return a->deadline < b->deadline || (a->deadline == b->deadline && a->seq < b->seq);
}

/* ------------------------------- per-CPU run queue (heap by deadline) ---------------------- */
static inline void hswap(cpu_rq_t *q, int a, int b) {
    task_t *t = q->heap[a]; q->heap[a] = q->heap[b]; q->heap[b] = t;
    q->heap[a]->heap_idx = a; q->heap[b]->heap_idx = b;
}
static void h_up(cpu_rq_t *q, int i) {
    while (i > 0) {
        int p = (i - 1) / 2;
        if (!t_before(q->heap[i], q->heap[p])) break;
        hswap(q, i, p); i = p;
    }
}
static void h_down(cpu_rq_t *q, int i) {
    for (;;) {
        int l = 2 * i + 1, r = l + 1, m = i;
        if (l < q->size && t_before(q->heap[l], q->heap[m])) m = l;
        if (r < q->size && t_before(q->heap[r], q->heap[m])) m = r;
        if (m == i) break;
        hswap(q, i, m); i = m;
    }
}
static void rq_push(cpu_rq_t *q, task_t *t, uint64_t now) {
    if (q->size >= q->cap) { DBG_MSG("SC", "run queue full - task dropped!"); return; }
    if (t->deadline > now + SCHED_MAX_DL_OFFSET_NS) t->deadline = now + SCHED_MAX_DL_OFFSET_NS;   /* clock jumps */
    t->seq = __atomic_add_fetch(&g_sched.seq, 1, __ATOMIC_RELAXED);
    t->cpu = q->cpu;
    t->heap_idx = q->size;
    q->heap[q->size++] = t;
    h_up(q, t->heap_idx);
}
static void rq_remove(cpu_rq_t *q, task_t *t) {
    int i = t->heap_idx;
    if (i < 0 || i >= q->size || q->heap[i] != t) return;
    q->size--;
    t->heap_idx = -1;
    if (i != q->size) {
        q->heap[i] = q->heap[q->size];
        q->heap[i]->heap_idx = i;
        h_down(q, i); h_up(q, i);
    }
}
static task_t *rq_pop(cpu_rq_t *q) {
    if (q->size == 0) return NULL;
    task_t *t = q->heap[0];
    rq_remove(q, t);
    return t;
}
static inline bool task_allowed(const task_t *t, uint32_t cpu) {
    if (SCHED_PIN_PROCESS_TO_CPU && g_smp_active && t->pml4_phys) { int h = pml4_home(t->pml4_phys); if (h >= 0) return (uint32_t)h == cpu; }
    return t->affinity == 0 || ((t->affinity >> cpu) & 1u);
}

/* Best CPU for a task that becomes runnable: its last CPU if idle, else an idle one, else the
   least loaded one inside its affinity mask. */
static cpu_rq_t *select_rq(const task_t *t) {
    if (g_nr_cpus == 1) return &g_rq[0];
    if (SCHED_PIN_PROCESS_TO_CPU && t->pml4_phys) { int h = pml4_home(t->pml4_phys); if (h >= 0 && (uint32_t)h < g_nr_cpus && g_rq[h].online) return &g_rq[h]; }
    cpu_rq_t *best = NULL; int bscore = 0x7FFFFFFF;
    for (uint32_t i = 0; i < g_nr_cpus; i++) {
        cpu_rq_t *q = &g_rq[i];
        if (!q->online || !task_allowed(t, i)) continue;
        int load  = q->size + (q->current != q->idle ? 1 : 0);
        int score = load * 2 + ((int)i == t->cpu ? 0 : 1);
        if (score < bscore) { bscore = score; best = q; }
    }
    return best ? best : &g_rq[0];
}

/* Pull the earliest-deadline task of the other CPUs if it beats `limit` (MuQSS-style balancing).
   Called with q->lock held and interrupts off; other queues are only try-locked. */
static void pull_earlier(cpu_rq_t *q, uint64_t limit, uint64_t now) {
    for (uint32_t i = 0; i < g_nr_cpus; i++) {
        cpu_rq_t *o = &g_rq[i];
        if (o == q || !o->online || o->size == 0) continue;
        if (!lk_try(&o->lock)) continue;
        task_t *c = o->size ? o->heap[0] : NULL;
        if (c && c->deadline < limit && task_allowed(c, q->cpu)) {
            rq_remove(o, c);
            limit = c->deadline;
            rq_push(q, c, now);
        }
        lk_release(&o->lock);
    }
}

/* --------------------------------------- zombies ------------------------------------------- */
static void reap_task(task_t *t) {
    if (t->kstack_base) { kfree(t->kstack_base); t->kstack_base = NULL; }
    if (t->pml4_phys) {
        if (sched_pml4_put(t->pml4_phys)) vmm_destroy_user_space(t->pml4_phys);
        t->pml4_phys = 0;
    }
    kfree(t);
}

static task_t *g_zomb_head;
static volatile int g_zomb_lock;
static void zombie_push(task_t *t) {
    lk_acquire(&g_zomb_lock);
    t->next_all = g_zomb_head; g_zomb_head = t;
    lk_release(&g_zomb_lock);
}
static void reap_zombies(void) {                 /* boot CPU tick, big kernel lock held: kfree / VMM are not SMP safe otherwise */
    if (!g_zomb_head) return;
    lk_acquire(&g_zomb_lock);
    task_t *l = g_zomb_head; g_zomb_head = NULL;
    lk_release(&g_zomb_lock);
    while (l) { task_t *n = l->next_all; l->next_all = NULL; reap_task(l); l = n; }
}

/* A task that was switched out is NOT touched by anybody else until the owning CPU's next
   scheduler pass: its kernel stack is still in use during the interrupt return, so it must not
   be queued (another CPU could resume it), freed, or woken in between.  (also fixes the old
   "free the stack we are running on" case.)  Called with q->lock held. */
static void rq_process_pending(cpu_rq_t *q, uint64_t now) {
    task_t *p = q->pending;
    if (!p) return;
    q->pending = NULL;
    p->on_cpu = 0;
    if (p->state == TASK_ZOMBIE) { if (g_smp_active) zombie_push(p); else reap_task(p); return; }
    if (p->state != TASK_RUNNABLE) return;                  /* sleeping: sched_wake() queues it later */
    if (p->slice_ns == 0) task_new_deadline(p, now);
    if (g_nr_cpus > 1 && !task_allowed(p, q->cpu)) {        /* affinity changed while it was running */
        cpu_rq_t *d = select_rq(p);
        if (d != q && lk_try(&d->lock)) { rq_push(d, p, now); d->resched = true; lk_release(&d->lock); sched_arch_kick_cpu(d->cpu); return; }
    }
    rq_push(q, p, now);
}

/* --------------------------------------- context switch ------------------------------------ */
/* Called from the timer interrupt (or the resched IPI) with q->lock held, interrupts off. */
static uint64_t context_switch(cpu_rq_t *q, uint64_t frame_rsp, uint64_t now) {
    task_t *prev = q->current;
    prev->ctx.rsp = frame_rsp;
    if (prev->state == TASK_ZOMBIE && prev->bkl_held) bkl_force_release(prev);
    bool prev_dead = (prev->state == TASK_ZOMBIE);

    if (prev->state != TASK_ZOMBIE) arch_state_save(prev);
    if (prev != q->idle) {
        if (prev->state == TASK_RUNNING) prev->state = TASK_RUNNABLE;
        q->pending = prev;                                  /* stays on_cpu until the next pass */
    } else {
        prev->state = TASK_RUNNABLE;
    }

    task_t *next = rq_pop(q);
    if (!next) next = q->idle;
    next->state  = TASK_RUNNING;
    next->on_cpu = 1;
    next->cpu    = q->cpu;
    next->switches++;
    q->current        = next;
    q->slice_start_ns = now;
    q->resched        = false;
    q->switches++;

    uint64_t want = next->pml4_phys ? next->pml4_phys : vmm_kernel_pml4_phys();
    bool reload = (want != q->active_pml4) || prev_dead;      /* a freed PML4 can be reused at the same address: never trust the old TLB */
    q->active_pml4 = want;                                    /* published BEFORE the load: a TLB shootdown that samples it now also reaches us */
    if (reload) __asm__ volatile ("mov %0, %%cr3" :: "r"(want) : "memory");
    sched_arch_set_kstack(q->cpu, next->kstack_top);
    arch_state_restore(next);
    return next->ctx.rsp;
}

/* One scheduler pass on this CPU (timer tick or resched IPI). */
static uint64_t sched_schedule(uint32_t cpu, uint64_t frame_rsp) {
    cpu_rq_t *q = &g_rq[cpu];
    uint64_t fl = rq_lock(q);
    uint64_t now = sched_now_ns(cpu);

    rq_process_pending(q, now);

    task_t *cur = q->current;
    if (cur != q->idle) {                                   /* charge the time just used */
        uint64_t ran = now - q->slice_start_ns;
        cur->total_runtime += ran;
        cur->slice_ns = (ran >= cur->slice_ns) ? 0 : cur->slice_ns - ran;
        q->slice_start_ns = now;
        if (cur->state == TASK_RUNNING && cur->slice_ns == 0)
            task_new_deadline(cur, now);                    /* slice used up: later deadline, new slice */
    }

    if (g_nr_cpus > 1) {                                    /* idle or finishing a slice: look at the others */
        uint64_t limit = (cur != q->idle && cur->state == TASK_RUNNING) ? cur->deadline : SCHED_NO_DEADLINE;
        if (q->size && q->heap[0]->deadline < limit) limit = q->heap[0]->deadline;
        pull_earlier(q, limit, now);
    }

    if (g_smp_active && cur->bkl_held) {
        const uint64_t *fr = (const uint64_t *)(uintptr_t)frame_rsp;
        if ((fr[17] & 3u) == 3u) bkl_force_release(cur);        /* interrupted in user mode: it cannot own the kernel lock */
    }
    bool need = q->resched || cur->state != TASK_RUNNING;
    if (!need && q->size > 0)
        need = (cur == q->idle) || t_before(q->heap[0], cur);   /* an earlier deadline is waiting */
    if (need && g_smp_active && cur->bkl_held && cur->state == TASK_RUNNING)
        need = false;                                           /* never preempt kernel code that holds the BKL */

    uint64_t rsp = frame_rsp;
    if (need) rsp = context_switch(q, frame_rsp, now);
    rq_unlock(q, fl);
    return rsp;
}

/* ------------------------------------- wake-up / sleep -------------------------------------- */
static uint64_t ns_to_tsc(uint64_t ns) {
    uint64_t per_ms = g_per_ms ? g_per_ms : usb_tsc_per_ms();
    if (!per_ms) per_ms = 2000000ULL;
    return (ns / 1000000ULL) * per_ms + ((ns % 1000000ULL) * per_ms) / 1000000ULL;
}

/* Makes a SLEEPING task runnable.  Callers hold the task-list lock (all wake-ups are serialized
   by it); the CAS makes a double wake-up harmless. */
static void sched_wake_task(task_t *t) {
    if (!__sync_bool_compare_and_swap((int *)&t->state, TASK_SLEEPING, TASK_RUNNABLE)) return;
    if (t->wake_tsc) { t->wake_tsc = 0; __sync_fetch_and_sub(&g_sched.nr_timed, 1u); }

    cpu_rq_t *q = &g_rq[t->cpu];
    uint64_t f = rq_lock(q);
    uint64_t now = sched_now_ns(q->cpu);
    if (q->current == t) {                                  /* woken before it was switched out: cancel the sleep */
        t->state = TASK_RUNNING;
        rq_unlock(q, f);
        return;
    }
    task_new_deadline(t, now);                              /* a waking task gets a fresh deadline ... */
    {   uint64_t off = t->deadline - now;                   /* ... and a sleeper is favoured: half the distance */
        off /= 2; if (off < g_rr_ns) off = g_rr_ns;
        t->deadline = now + off; }
    if (t->on_cpu) { rq_unlock(q, f); return; }             /* switched out, its CPU queues it at the next pass */

    cpu_rq_t *d = select_rq(t);
    if (d != q) { rq_unlock(q, f); f = rq_lock(d); }
    rq_push(d, t, now);
    if (d->current == d->idle || t_before(t, d->current)) d->resched = true;
    bool remote = d->cpu != this_cpu();
    rq_unlock(d, f);
    if (remote) sched_arch_kick_cpu(d->cpu);
}

static void sched_wake_expired(void) {
    if (!g_sched.nr_timed) return;
    uint64_t now = rdtsc();
    uint64_t f = tl_lock();
    for (task_t *t = g_sched.all_head; t; t = t->next_all)
        if (t->state == TASK_SLEEPING && t->wake_tsc && now >= t->wake_tsc)
            sched_wake_task(t);
    tl_unlock(f);
}

/* ------------------------------------------ the tick --------------------------------------- */
uint64_t sched_tick(uint64_t frame_rsp) {
    if (!g_sched.ready) return frame_rsp;
    uint32_t cpu = this_cpu();

    if (cpu == 0) {                                         /* global periodic work: boot CPU only */
        int bk = bkl_try_isr();                             /* SMP: skipped for this tick if another CPU is in the kernel */
        if (bk) {
        extern void ui_tick(void);
        ui_tick();
        extern void ui_ghost_poll(void);
        ui_ghost_poll();                                /* repaint what interrupted apps left on the desktop */
        extern void ui_exit_watchdog(void);
        ui_exit_watchdog();
        extern void ps2_kbd_poll(void);
        ps2_kbd_poll();
        {
            static uint32_t s_diag_tick = 0, s_diag_n = 0;
            if ((++s_diag_tick % 100) == 0 && s_diag_n < 12) {
                s_diag_n++;
                for (task_t *dt = g_sched.all_head; dt; dt = dt->next_all) {
                    if (dt->tid == 0) continue;
                    DBG_VAL("SCD", "task tid", dt->tid);
                    DBG_VAL("SCD", "  state (0=run 1=rdy 2=sleep)", (uint64_t)dt->state);
                    DBG_VAL("SCD", "  total_runtime_ns", dt->total_runtime);
                    DBG_VAL("SCD", "  switches", dt->switches);
                }
            }
        }
        extern void fexox_os_isr_heartbeat(void);
        fexox_os_isr_heartbeat();
        extern void usb_hid_poll_all(void);
        static uint32_t s_usb_hid_tick = 0;
        if ((s_usb_hid_tick++ % 3) == 0) {
            uint64_t t0 = rdtsc();
            usb_hid_poll_all();
            uint64_t ns = tsc_to_ns(rdtsc() - t0);
            if (ns >= 20000000ULL)
                DBG_VAL("SC", "usb_hid_poll_all SLOW, ns", ns);
        }
        reap_zombies();
        bkl_unlock_isr(bk);
        }
        sched_wake_expired();
    }
    return sched_schedule(cpu, frame_rsp);
}

/* Resched IPI handler for the SMP start-up code: just a scheduler pass. */
uint64_t sched_ipi(uint64_t frame_rsp) {
    if (!g_sched.ready) return frame_rsp;
    return sched_schedule(this_cpu(), frame_rsp);
}

/* ------------------------------------ yield / exit / sleep ---------------------------------- */
extern void apic_send_self_ipi(uint8_t vector);
void sched_yield(void) {
    int bk = bkl_save();
    uint64_t f = irq_save();                                 /* cli: the IPI stays pending until the "sti; hlt" pair */
    this_rq()->resched = true;
    apic_send_self_ipi(VEC_RESCHED);                         /* switch now instead of at the next 10 ms tick */
    (void)f;                                                 /* interrupts stay off until the pair below: "sti; hlt" cannot miss the IPI */
    __asm__ volatile ("sti; hlt" ::: "memory");
    bkl_restore(bk);
}

void sched_exit(void) {
    bkl_release_all();
    uint64_t f = tl_lock();
    cpu_rq_t *q = this_rq();
    task_t *cur = q->current;
    if (cur->prev_all) cur->prev_all->next_all = cur->next_all;
    else               g_sched.all_head = cur->next_all;
    if (cur->next_all) cur->next_all->prev_all = cur->prev_all;
    cur->next_all = cur->prev_all = NULL;
    g_sched.task_count--;
    cur->state = TASK_ZOMBIE;
    q->resched = true;
    tl_unlock(f);
    for (;;) __asm__ volatile ("sti; hlt" ::: "memory");
}

void sched_sleep_ns(uint64_t ns) {
    if (ns == 0) { sched_yield(); return; }
    int bk = bkl_save();                                    /* sleeping tasks must not hold the kernel lock */
    uint64_t f = irq_save();                                /* no migration while we look at "current" */
    cpu_rq_t *q = this_rq();
    task_t *t = q->current;
    t->wake_tsc = rdtsc() + (uint64_t)q->tsc_off + ns_to_tsc(ns);       /* boot CPU's TSC domain: that CPU wakes sleepers */
    __sync_fetch_and_add(&g_sched.nr_timed, 1u);
    __atomic_store_n((int *)&t->state, TASK_SLEEPING, __ATOMIC_SEQ_CST);
    q->resched = true;
    irq_restore(f);
    while (__atomic_load_n((int *)&t->state, __ATOMIC_ACQUIRE) == TASK_SLEEPING)
        __asm__ volatile ("sti; hlt" ::: "memory");
    bkl_restore(bk);
}

void sched_wake(uint32_t tid) {
    uint64_t f = tl_lock();
    task_t *t = g_sched.all_head;
    while (t && t->tid != tid) t = t->next_all;
    if (t && t->state == TASK_SLEEPING) sched_wake_task(t);
    tl_unlock(f);
}

/* ------------------------------------------- queries --------------------------------------- */
task_t *sched_current(void) {
    if (g_nr_cpus == 1) return g_rq[0].current;
    uint64_t f = irq_save();
    task_t *t = this_rq()->current;
    irq_restore(f);
    return t;
}

uint64_t sched_current_pml4_phys(void) {
    task_t *t = sched_current();
    return t ? t->pml4_phys : 0;
}

task_t *sched_find(uint32_t tid) {
    task_t *t = g_sched.all_head;
    while (t) {
        if (t->tid == tid) return t;
        t = t->next_all;
    }
    return NULL;
}

bool sched_task_alive(uint32_t tid) {
    task_t *t = sched_find(tid);
    return t && t->state != TASK_ZOMBIE;
}

uint32_t sched_task_count(void) { return g_sched.task_count; }

/* DEBUG helper used by the timer ISR frame check */
uint32_t sched_current_tid_dbg(void) { task_t *t = g_rq[0].current; return t ? t->tid : 0xFFFFFFFFu; }

/* ------------------------------------------ kill ------------------------------------------- */
int sched_kill(uint32_t tid) {
    uint64_t f = tl_lock();
    task_t *t = g_sched.all_head;
    while (t && t->tid != tid) t = t->next_all;
    if (!t || t->state == TASK_ZOMBIE) { tl_unlock(f); return 0; }
    if (t->tid == 0) { tl_unlock(f); return -1; }           /* never kill the idle task */

    if (t->prev_all) t->prev_all->next_all = t->next_all;
    else             g_sched.all_head = t->next_all;
    if (t->next_all) t->next_all->prev_all = t->prev_all;
    t->next_all = t->prev_all = NULL;
    g_sched.task_count--;
    if (t->wake_tsc) { t->wake_tsc = 0; __sync_fetch_and_sub(&g_sched.nr_timed, 1u); }

    cpu_rq_t *q = &g_rq[t->cpu];
    uint64_t rf = rq_lock(q);
    if (t->heap_idx >= 0) rq_remove(q, t);
    bool in_use = t->on_cpu;                                /* running now, or switched out but not yet processed */
    t->state = TASK_ZOMBIE;
    if (in_use) q->resched = true;
    rq_unlock(q, rf);
    tl_unlock(f);

    if (in_use) {                                           /* its CPU frees it at the next pass */
        if (q->cpu != this_cpu()) sched_arch_kick_cpu(q->cpu);
        return 1;
    }
    reap_task(t);
    return 0;
}

/* ------------------------------------------ create ----------------------------------------- */
int sched_create_kthread(void (*fn)(void *), void *arg,
                         const char *name, int prio) {
    if (!fn) return -1;
    task_t *t = alloc_task();
    if (!t) return -1;

    uint64_t f = tl_lock();
    if (g_sched.task_count >= SCHED_MAX_TASKS - 1u) { tl_unlock(f); kfree(t); return -1; }
    t->tid       = g_sched.next_tid++;
    t->state     = TASK_RUNNABLE;
    t->priority  = clamp_nice(prio);
    t->weight    = prio_to_w(t->priority);
    t->kstack_size = FEXOX_OS_KSTACK_SIZE;
    kstrncpy(t->name, name ? name : "kthread", sizeof(t->name));
    if (setup_kstack(t, fn, arg) != 0) {
        tl_unlock(f);
        kfree(t);
        return -1;
    }
    t->next_all = g_sched.all_head;
    if (g_sched.all_head) g_sched.all_head->prev_all = t;
    g_sched.all_head = t;
    g_sched.task_count++;

    cpu_rq_t *d = select_rq(t);
    uint64_t rf = rq_lock(d);
    uint64_t now = sched_now_ns(d->cpu);
    task_new_deadline(t, now);
    rq_push(d, t, now);
    if (d->current == d->idle || t_before(t, d->current)) d->resched = true;
    bool remote = d->cpu != this_cpu();
    rq_unlock(d, rf);
    uint32_t tid = t->tid;
    tl_unlock(f);
    if (remote) sched_arch_kick_cpu(d->cpu);
    DBG_VAL("SC", "created tid", tid);
    return (int)tid;
}

/* ------------------------------------------ settings --------------------------------------- */
int sched_set_priority(uint32_t tid, int nice) {
    uint64_t f = tl_lock();
    task_t *t = sched_find(tid);
    if (!t) { tl_unlock(f); return -1; }
    t->priority = clamp_nice(nice);
    t->weight   = prio_to_w(t->priority);                   /* takes effect at its next deadline */
    tl_unlock(f);
    return 0;
}

int sched_set_affinity(uint32_t tid, uint32_t mask) {
    uint64_t f = tl_lock();
    task_t *t = sched_find(tid);
    if (!t) { tl_unlock(f); return -1; }
    t->affinity = mask;                                     /* 0 = any CPU */
    if (t->on_cpu) g_rq[t->cpu].resched = true;             /* re-placed when it is switched out */
    tl_unlock(f);
    return 0;
}

void sched_set_rr_interval_ms(uint32_t ms) {
    if (ms < 1) ms = 1;
    if (ms > 100) ms = 100;
    g_rr_ns = (uint64_t)ms * 1000000ULL;
}

uint32_t sched_nr_cpus(void) { return g_nr_cpus; }

/* ------------------------------------------ init / SMP ------------------------------------- */
static int rq_setup(cpu_rq_t *q, uint32_t cpu, uint32_t apic_id) {
    kmemset_s(q, 0, sizeof(*q));
    q->heap = (task_t **)kmalloc((uint64_t)SCHED_MAX_TASKS * sizeof(task_t *));
    if (!q->heap) return -1;
    q->cap = SCHED_MAX_TASKS;
    q->cpu = cpu;
    q->apic_id = apic_id;
    return 0;
}

int sched_init(void) {
    dbg_puts("[SC] sched_init: START\n");
    kmemset_s(&g_sched, 0, sizeof(g_sched));
    g_sched.next_tid = 1;
    sched_init_ratios();

    if (rq_setup(&g_rq[0], 0, 0) != 0) return -1;
    task_t *idle = alloc_task();
    if (!idle) return -1;
    idle->tid      = 0;
    idle->state    = TASK_RUNNING;
    idle->priority = SCHED_PRIO_MAX;
    idle->weight   = prio_to_w(SCHED_PRIO_MAX);
    idle->kstack_size = FEXOX_OS_KSTACK_SIZE;
    kstrncpy(idle->name, "idle", sizeof(idle->name));
    if (setup_kstack(idle, idle_fn, NULL) != 0) { kfree(idle); return -1; }
    idle->on_cpu = 1;
    idle->cpu    = 0;

    g_rq[0].idle    = idle;
    g_rq[0].current = idle;
    g_rq[0].online  = true;
    g_sched.idle0   = idle;
    g_sched.all_head = idle;
    g_sched.task_count = 1;
    g_nr_cpus = 1;
    interrupt_set_scheduler_tick(sched_tick);
    g_sched.ready = true;
    return 0;
}

/* SMP start-up, step 1 (boot CPU, before the AP is released): allocate its run queue and idle task.
   Returns the CPU index, or <0. */
int sched_cpu_register(uint32_t apic_id) {
    if (g_nr_cpus >= SCHED_MAX_CPUS || apic_id > 255) return -1;
    uint32_t cpu = g_nr_cpus;
    cpu_rq_t *q = &g_rq[cpu];
    if (rq_setup(q, cpu, apic_id) != 0) return -1;
    task_t *idle = alloc_task();
    if (!idle) { kfree(q->heap); q->heap = NULL; return -1; }
    idle->tid = 0;
    idle->state = TASK_RUNNABLE;
    idle->priority = SCHED_PRIO_MAX;
    idle->weight = prio_to_w(SCHED_PRIO_MAX);
    idle->cpu = cpu;
    kstrncpy(idle->name, "idle/ap", sizeof(idle->name));
    q->idle = q->current = idle;                            /* the AP's boot stack acts as the idle stack */
    g_apic2cpu[apic_id] = (uint8_t)cpu;
    __atomic_store_n(&g_nr_cpus, cpu + 1, __ATOMIC_RELEASE);
    return (int)cpu;
}

/* SMP start-up, step 2 (on the AP, once its GDT/TSS/IDT/LAPIC timer work): start scheduling.
   tsc_offset_ns = (boot CPU clock) - (this CPU clock), measured by the start-up code. */
void sched_cpu_online(uint32_t cpu, int64_t tsc_offset_ns) {
    cpu_rq_t *q = &g_rq[cpu];
    q->clock_off = tsc_offset_ns;
    {   uint64_t a = tsc_offset_ns < 0 ? (uint64_t)(-tsc_offset_ns) : (uint64_t)tsc_offset_ns;
        int64_t ticks = (int64_t)ns_to_tsc(a);
        q->tsc_off = tsc_offset_ns < 0 ? -ticks : ticks; }
    q->idle->state = TASK_RUNNING;
    q->idle->on_cpu = 1;
    q->slice_start_ns = sched_now_ns(cpu);
    q->active_pml4 = 0;
    __atomic_store_n(&q->online, true, __ATOMIC_RELEASE);
}
