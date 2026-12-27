/* Fexox OS Project, EULA GPLv2 */
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>


 
#define SCHED_MAX_TASKS     1024

/* maximum number of CPUs (one run queue each) */
#define SCHED_MAX_CPUS      32

 
#define SCHED_KSTACK_SIZE   (16 * 1024)

 
#define SCHED_TIMESLICE_NS  6000000ULL      /* default rr_interval (MuQSS), see sched_set_rr_interval_ms() */

 
#define NICE_0_WEIGHT       1024

 
#define SCHED_PRIO_MIN   -20
#define SCHED_PRIO_MAX    19
#define SCHED_PRIO_NORMAL  0

 


typedef enum {
    TASK_RUNNING   = 0,   
    TASK_RUNNABLE  = 1,   
    TASK_SLEEPING  = 2,   
    TASK_ZOMBIE    = 3,   
    TASK_DEAD      = 4,   
} task_state_t;

 





typedef struct {
    uint64_t rsp;    
    uint64_t cr3;    
     
    uint64_t rbx;
    uint64_t rbp;
    uint64_t r12;
    uint64_t r13;
    uint64_t r14;
    uint64_t r15;
    uint64_t rflags;
} task_context_t;

 


typedef struct task {
     
    uint32_t        tid;             
    char            name[32];        

     
    task_state_t    state;

     
    uint64_t        vruntime;        
    uint64_t        start_time;      
    int             priority;        
    uint32_t        weight;          

     
    void           *kstack_base;     
    uint64_t        kstack_size;     
    uint64_t        kstack_top;      

     
    task_context_t  ctx;

     
    uint64_t        pml4_phys;       

     
    struct task    *next_all;
    struct task    *prev_all;

     
    int             heap_idx;

     
    uint64_t        total_runtime;   
    uint64_t        switches;        

                                                               
                                                                           
                                                                                  
                                                                                  
    uint64_t        fs_base;
    uint8_t         fpu_valid;
    uint8_t         fpu_raw[528];

                                                                                     
                                                                                       
    uint64_t        wake_tsc;

                                                                  /* MuQSS / SMP (appended: older fields keep their offsets) */
    uint64_t        deadline;        /* virtual deadline (ns): the earliest one runs first */
    uint64_t        slice_ns;        /* time left in the current slice */
    uint32_t        seq;             /* FIFO order among equal deadlines */
    uint32_t        affinity;        /* CPU mask, 0 = any CPU */
    int             cpu;             /* CPU it last ran / was queued on */
    volatile uint8_t on_cpu;         /* running, or switched out and not yet processed by its CPU */
    volatile uint8_t bkl_held;       /* SMP: this task owns the big kernel lock (see SMP.h) */
    uint16_t        bkl_depth;       /* recursion count of the BKL */
} task_t;

 



 
int  sched_init(void);

 





int  sched_create_kthread(void (*fn)(void *), void *arg,
                          const char *name, int prio);

 
void sched_exit(void);

 
void sched_yield(void);

 
void sched_sleep_ns(uint64_t ns);

 
void sched_wake(uint32_t tid);

 
task_t *sched_current(void);

 
task_t *sched_find(uint32_t tid);

 
uint64_t sched_tick(uint64_t frame_rsp);

 
uint32_t sched_task_count(void);

                                      
                                                                                   
int sched_kill(uint32_t tid);

                                              
bool sched_task_alive(uint32_t tid);

                                                                          
                                                                                  
void sched_arch_fork_state(task_t *child);

                                                                                     
                                                                                    
                                                                                       
int sched_pml4_ref(uint64_t pml4_phys);

/* ---- priority / affinity / tuning ---- */
int      sched_set_priority(uint32_t tid, int nice);          /* -20 .. 19 */
int      sched_set_affinity(uint32_t tid, uint32_t cpu_mask); /* 0 = any */
void     sched_set_rr_interval_ms(uint32_t ms);               /* time slice, 1..100 ms (default 6) */
uint32_t sched_nr_cpus(void);
uint32_t sched_cpu_id(void);                                  /* index of the calling CPU */
int64_t  sched_cpu_tsc_offset(void);                          /* boot CPU TSC - this CPU TSC, in ticks (0 on one CPU) */
int64_t  sched_cpu_clock_offset_ns(void);                     /* the same in ns */

/* ---- SMP start-up interface (used by the AP bring-up code, see Scheduler.c) ---- */
int      sched_cpu_register(uint32_t apic_id);                /* boot CPU: prepare run queue + idle task, returns cpu index */
void     sched_cpu_online(uint32_t cpu, int64_t tsc_offset_ns);/* on the AP, when its timer/IDT/TSS are ready */
uint64_t sched_ipi(uint64_t frame_rsp);                       /* resched IPI handler (returns the new frame rsp) */
/* weak hooks the SMP code overrides: */
void     sched_arch_kick_cpu(uint32_t cpu);                   /* send the resched IPI */
uint32_t sched_arch_apic_id(void);                            /* APIC id of the calling CPU */
void     sched_arch_set_kstack(uint32_t cpu, uint64_t top);   /* per-CPU TSS.rsp0 / syscall stack */

#endif  
