/* Fexox OS Project, EULA GPLv2 */
 


#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "debug_out.h"
#include "UsbDiag.h"
#include "Scheduler.h"
#include "SMP.h"
#include "VFS.h"
#include "ELF64.h"
#include "Syscall.h"
#include "Framebuffer.h"
#include "ui_extra.h"
#include "Storage.h"
#include "BootSplash.h"
#include "PS2Mouse.h"
#include "USB.h"           
#include "Network/net.h"   
extern void ehci_diag_dump(void (*out)(const char *));    

 


static inline uint32_t pci_read32(uint8_t bus, uint8_t dev, uint8_t fn, uint8_t reg) {
    uint32_t a = 0x80000000U | ((uint32_t)bus << 16) | ((uint32_t)dev << 11) | ((uint32_t)fn << 8) | (reg & 0xFC);
    __asm__ volatile ("outl %0,%1" :: "a"(a), "Nd"((uint16_t)0xCF8));
    uint32_t v; __asm__ volatile ("inl %1,%0" : "=a"(v) : "Nd"((uint16_t)0xCFC)); return v;
}

 




volatile uint64_t fexox_os_klog_head = 0;
char              fexox_os_klog_buf[FEXOX_OS_KLOG_SIZE];

 

static void fexox_os_klog_putc(char c) {
    if (c == '\r') return;
    uint64_t i = __atomic_fetch_add(&fexox_os_klog_head, 1, __ATOMIC_RELAXED);
    fexox_os_klog_buf[i & (FEXOX_OS_KLOG_SIZE - 1u)] = c;
}

 




long fexox_os_klog_read(uint64_t *pos_io, char *ubuf, uint64_t max) {
    uint64_t head = __atomic_load_n(&fexox_os_klog_head, __ATOMIC_RELAXED);
    uint64_t pos  = *pos_io;
    if (pos > head) pos = head;
    if (head - pos > FEXOX_OS_KLOG_SIZE) pos = head - FEXOX_OS_KLOG_SIZE;
    uint64_t n = head - pos;
    if (n > max) n = max;
    for (uint64_t i = 0; i < n; i++)
        ubuf[i] = fexox_os_klog_buf[(pos + i) & (FEXOX_OS_KLOG_SIZE - 1u)];
    *pos_io = pos + n;
    return (long)n;
}

 


extern int       ide_init(void);
extern blkdev_t *ide_find_drive(const char *name);

extern int       ahci_init(void);
extern blkdev_t *ahci_find_drive(const char *name);

extern int       nvme_init(void);
extern blkdev_t *nvme_find_drive(const char *name);

 






extern void usb_init(void);
extern void usb_hotplug_poll(void);

typedef struct __attribute__((packed)) {
    uint64_t magic;
    void    *mem_map;
    uint64_t mem_map_size;
    uint64_t desc_size;
    uint32_t desc_version;
    uint64_t kernel_entry;
    uint64_t pml4_phys;
    void    *gdt_ptr;
    void    *idt_ptr;
    fb_info_t fb;
    uint64_t rsdp_phys;    
} BOOT_INFO;

#define BOOT_INFO_MAGIC 0x4B45524E454C424FULL

extern int  mem_control_init(const void *efi_map, uint64_t map_size, uint64_t desc_size,
                             uint64_t fb_phys, uint32_t fb_w, uint32_t fb_h,
                             uint32_t fb_pitch, uint8_t fb_mode);
extern int  interrupt_init(uint64_t ioapic_phys_addr, uint32_t timer_freq_hz);
extern int  acpi_init(uint64_t rsdp_phys);
extern void *kmalloc(uint64_t size);
extern void  kfree(void *ptr);

 


#define VGA_PHYS  ((uint16_t *)0xB8000ULL)
#define VGA_VIRT  ((uint16_t *)(0xFFFF880000000000ULL + 0xB8000ULL))

static uint16_t *vga = VGA_PHYS;
static int vga_row;
static int vga_col;

static void kprint(const char *str) {
    dbg_puts(str);
    if (splash_enabled()) splash_log(str);          /* keep it for the error log screen */
    while (*str) {
        if (*str == '\n') {
            vga_row++;
            vga_col = 0;
        } else {
            vga[vga_row * 80 + vga_col] = (uint16_t)(0x0700 | (uint8_t)*str);
            vga_col++;
            if (vga_col >= 80) { vga_col = 0; vga_row++; }
        }
        if (vga_row >= 25) {
            for (int i = 0; i < 24 * 80; i++) vga[i] = vga[i + 80];
            for (int i = 24 * 80; i < 25 * 80; i++) vga[i] = 0x0720;
            vga_row = 24;
        }
        str++;
    }
}

static void kprint_err(const char *msg, int code) {
    kprint(msg);
    dbg_puts(" code=");
    if (code < 0) { dbg_putc('-'); dbg_dec64((uint64_t)(-(int64_t)code)); }
    else           { dbg_dec64((uint64_t)code); }
    dbg_puts("\n");
}

 







static bool g_ui_desktop_shown = false;

static void kout(const char *str) {
    if (g_ui_desktop_shown) { dbg_puts(str); return; }
    if (splash_enabled()) { splash_log(str); return; }       /* boot splash: text is collected, shown on error */
    if (fb_get_mode() == FB_MODE_LINEAR)
        fbcon_puts(str);
    else
        kprint(str);
}

 
static void kout_dec(const char *label, uint64_t v) {
    char t[24]; int n = 0;
    if (v == 0) t[n++] = '0';
    while (v > 0 && n < 22) { t[n++] = (char)('0' + (v % 10)); v /= 10; }
    char out[24]; int o = 0;
    while (n > 0) out[o++] = t[--n];
    out[o] = '\0';
    kout(label); kout(out); kout("\n");
}
/* kout + copy into the diagnostic ring (partial pieces are joined until '\n') */
static char g_klog_line[96]; static int g_klog_len;
static void klog(const char *s) {
    kout(s);
    for (; *s; s++) {
        if (*s == '\n') { g_klog_line[g_klog_len] = 0; if (g_klog_len) usbdiag_log("BOOT", g_klog_line, 0, 0); g_klog_len = 0; }
        else if (g_klog_len < 90) g_klog_line[g_klog_len++] = *s;
    }
}
static void kout_hex16(uint16_t v) {
    static const char hx[] = "0123456789ABCDEF";
    char out[5] = { hx[(v >> 12) & 15], hx[(v >> 8) & 15], hx[(v >> 4) & 15], hx[v & 15], '\0' };
    kout(out);
}

 






#ifndef FEXOX_OS_BOOT_MARKERS
#define FEXOX_OS_BOOT_MARKERS 0      /* 1 = draw "stage N" boot marks over the desktop (debugging only) */
#endif
#ifndef FEXOX_OS_STATUS_TEXT
#define FEXOX_OS_STATUS_TEXT 1       /* network + USB storage status in the taskbar */
#endif
static void boot_mark(const char *s) {
    if (splash_active() || splash_error_mode()) { splash_log(s); splash_log("\n"); return; }
#if FEXOX_OS_BOOT_MARKERS
    if (fb_get_mode() != FB_MODE_LINEAR) return;
    int32_t y = (int32_t)fb_height() - 130;
    if (y < 0) return;
    fb_draw_string(10, y, "                                        ", FB_WHITE, FB_BLACK);
    fb_draw_string(10, y, s, FB_WHITE, FB_BLACK);
    fb_flip_rect(10, y, 40 * FB_FONT_W, FB_FONT_H);
#else
    (void)s;
#endif
}

 



 
extern void usb_msc_get_stats(uint32_t *errors, uint32_t *recovered, int *last_rc, uint64_t *last_lba);
extern void kmalloc_get_diag(uint32_t *fails, uint64_t *last_fail_size, uint64_t *heap_used);
extern volatile int32_t fexox_os_dbg_wp_reason, fexox_os_dbg_wp_rc, fexox_os_dbg_spawn_rc;
extern bool usb_hid_get_kbd_stats(uint32_t *ok, uint32_t *fail, uint32_t *keys, uint8_t rep[8], char *mode);

static char *dbg_s(char *d, const char *s) { while (*s) *d++ = *s++; return d; }
static char *dbg_u(char *d, uint64_t v) {
    char t[24]; int n = 0;
    if (v == 0) t[n++] = '0';
    while (v > 0 && n < 22) { t[n++] = (char)('0' + (v % 10)); v /= 10; }
    while (n > 0) *d++ = t[--n];
    return d;
}
static char *dbg_i(char *d, int64_t v) {
    if (v < 0) { *d++ = '-'; v = -v; }
    return dbg_u(d, (uint64_t)v);
}

 







/* online / offline for the taskbar network icon.  net_is_connected() is used when the network code
   provides it; otherwise the status text decides: an IPv4 address other than 0.x means "online". */
extern int net_is_connected(void) __attribute__((weak));
static int net_text_has_ip(const char *s) {
    char prev = ' ';
    for (; *s; prev = *s, s++) {
        if (*s < '0' || *s > '9' || (prev >= '0' && prev <= '9') || prev == '.') continue;
        unsigned v[4]; int n = 0; const char *p = s;
        while (n < 4) {
            unsigned x = 0; int dg = 0;
            while (*p >= '0' && *p <= '9' && dg < 4) { x = x * 10u + (unsigned)(*p - '0'); p++; dg++; }
            if (!dg || x > 255u) break;
            v[n++] = x;
            if (n < 4) { if (*p != '.') break; p++; }
        }
        if (n == 4 && v[0] != 0u && !(v[0] == 255u && v[1] == 255u)) return 1;
    }
    return 0;
}
void fexox_os_isr_heartbeat(void) {
#if FEXOX_OS_STATUS_TEXT
    static uint32_t ticks = 0;
    if ((++ticks % 100u) != 0) return;
    if (fb_get_mode() != FB_MODE_LINEAR) return;
    int up;
    if (net_is_connected) up = net_is_connected() ? 1 : 0;
    else { char t[96]; net_status_text(t, sizeof(t)); up = net_text_has_ip(t); }
    ui_set_net_state(up);
#endif
}

 



static int ps2_controller_present(void) {
    uint8_t st;
    __asm__ volatile ("inb %1,%0" : "=a"(st) : "Nd"((uint16_t)0x64));
    return st != 0xFF;
}

 

















/* Volume discovery / mounting lives in Storage.c (FHFS root, FAT32 for removable media). */

typedef struct __attribute__((packed)) {
    uint32_t reserved0;
    uint64_t rsp0;        
    uint64_t rsp1;
    uint64_t rsp2;
    uint64_t reserved1;
    uint64_t ist[7];      
    uint64_t reserved2;
    uint16_t reserved3;
    uint16_t iopb_offset;
} tss64_t;

 










static uint64_t  g_gdt[8] __attribute__((aligned(16)));
static tss64_t   g_tss    __attribute__((aligned(16)));

 





























void tss_set_rsp0(uint64_t rsp0) {
    g_tss.rsp0 = rsp0;
}

 
#define SYSCALL_KSTACK_SIZE (16 * 1024)
static uint8_t g_syscall_kstack[SYSCALL_KSTACK_SIZE] __attribute__((aligned(16)));

static void gdt_set_entry(int idx, uint32_t base, uint32_t limit,
                          uint8_t access, uint8_t gran) {
    g_gdt[idx]  = (uint64_t)(limit & 0xFFFF);
    g_gdt[idx] |= (uint64_t)(base  & 0xFFFFFF) << 16;
    g_gdt[idx] |= (uint64_t)access             << 40;
    g_gdt[idx] |= (uint64_t)((limit >> 16) & 0x0F) << 48;
    g_gdt[idx] |= (uint64_t)(gran & 0xF0)      << 48;
    g_gdt[idx] |= (uint64_t)((base >> 24) & 0xFF) << 56;
}

static void gdt_set_tss(int idx, uint64_t base, uint32_t limit) {
     
    g_gdt[idx]     = (uint64_t)(limit & 0xFFFF);
    g_gdt[idx]    |= (base & 0xFFFFFF) << 16;
    g_gdt[idx]    |= (uint64_t)0x89 << 40;          
    g_gdt[idx]    |= (uint64_t)((limit >> 16) & 0x0F) << 48;
    g_gdt[idx]    |= (uint64_t)((base >> 24) & 0xFF) << 56;
    g_gdt[idx + 1] = (base >> 32);                  
}

 
#define MSR_EFER    0xC0000080
#define MSR_STAR    0xC0000081
#define MSR_LSTAR   0xC0000082
#define MSR_SFMASK  0xC0000084

static inline void wrmsr(uint32_t msr, uint64_t val) {
    __asm__ volatile ("wrmsr"
        :: "c"(msr), "a"((uint32_t)val), "d"((uint32_t)(val >> 32)));
}

static inline uint64_t rdmsr(uint32_t msr) {
    uint32_t lo, hi;
    __asm__ volatile ("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr));
    return ((uint64_t)hi << 32) | lo;
}

 













__attribute__((naked))
static void syscall_entry_stub(void) {
                                                                              
                                                                                
                                                                              
                                                                          
      
                                                                         
                                                 
                                                        
                                                                               
    __asm__ volatile (
        "mov %%rsp, fexox_os_percpu(%%rip)\n\t"
        "mov fexox_os_percpu+8(%%rip), %%rsp\n\t"
        "cld\n\t"

        "push %%r11\n\t"
        "push %%rcx\n\t"
        "push fexox_os_percpu(%%rip)\n\t"
        "push %%rbx\n\t"
        "push %%rbp\n\t"
        "push %%r12\n\t"
        "push %%r13\n\t"
        "push %%r14\n\t"
        "push %%r15\n\t"
        "push %%r10\n\t"
        "push %%r9\n\t"
        "push %%r8\n\t"
        "push %%rdx\n\t"
        "push %%rsi\n\t"
        "push %%rdi\n\t"

        "push %%r9\n\t"                                                                       
                                                                        
        "mov %%r8,  %%r9\n\t"
        "mov %%r10, %%r8\n\t"
        "mov %%rdx, %%rcx\n\t"
        "mov %%rsi, %%rdx\n\t"
        "mov %%rdi, %%rsi\n\t"
        "mov %%rax, %%rdi\n\t"

        "call syscall_dispatch\n\t"
        "add $8, %%rsp\n\t"

        "pop %%rdi\n\t"
        "pop %%rsi\n\t"
        "pop %%rdx\n\t"
        "pop %%r8\n\t"
        "pop %%r9\n\t"
        "pop %%r10\n\t"
        "pop %%r15\n\t"
        "pop %%r14\n\t"
        "pop %%r13\n\t"
        "pop %%r12\n\t"
        "pop %%rbp\n\t"
        "pop %%rbx\n\t"
        "mov 8(%%rsp),  %%rcx\n\t"                         
        "mov 16(%%rsp), %%r11\n\t"                         
        "mov (%%rsp),   %%rsp\n\t"                                                   
        "sysretq\n\t"
        ::: "memory"
    );
}

 






typedef struct {
    uint64_t user_rsp_scratch;    
    uint64_t kernel_rsp;          
} percpu_t;

 
percpu_t fexox_os_percpu __attribute__((aligned(16)));
#define g_percpu fexox_os_percpu

 



















void syscall_set_kstack(uint64_t rsp0) {
    g_percpu.kernel_rsp = rsp0;
}

#define MSR_GS_BASE      0xC0000101
#define MSR_KERNEL_GS    0xC0000102
#define CR4_FSGSBASE     (1U << 16)

static void usermode_init(void) {
    DBG_MSG("KR", "usermode_init: setup GDT+TSS+SYSCALL");

                                                                              
                                                                         
                                        
    {
        uint64_t cr0, cr4;
        __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
        cr0 &= ~(1ULL << 2);                           
        cr0 |=  (1ULL << 1);                           
        cr0 &= ~(1ULL << 3);                           
        __asm__ volatile ("mov %0, %%cr0" :: "r"(cr0) : "memory");
        __asm__ volatile ("mov %%cr4, %0" : "=r"(cr4));
        cr4 |= (1ULL << 9) | (1ULL << 10);                            
        __asm__ volatile ("mov %0, %%cr4" :: "r"(cr4) : "memory");
        __asm__ volatile ("fninit");
        uint32_t mxcsr = 0x1F80;
        __asm__ volatile ("ldmxcsr %0" :: "m"(mxcsr));
    }

     
    uint64_t kstack_top = (uint64_t)(uintptr_t)
        (g_syscall_kstack + SYSCALL_KSTACK_SIZE);
    kstack_top &= ~0xFULL;   

    for (int i = 0; i < (int)sizeof(tss64_t); i++)
        ((uint8_t *)&g_tss)[i] = 0;
    g_tss.rsp0        = kstack_top;
    g_tss.iopb_offset = sizeof(tss64_t);

     







    g_gdt[0] = 0;                                      
    gdt_set_entry(1, 0, 0xFFFFF, 0x9A, 0xA0);         
    gdt_set_entry(2, 0, 0xFFFFF, 0x92, 0xC0);         
    g_gdt[3] = 0;                                      
    gdt_set_entry(4, 0, 0xFFFFF, 0xF2, 0xC0);         
    gdt_set_entry(5, 0, 0xFFFFF, 0xFA, 0xA0);         
    gdt_set_tss  (6, (uint64_t)(uintptr_t)&g_tss,
                     sizeof(tss64_t) - 1);             

     
    struct __attribute__((packed)) { uint16_t limit; uint64_t base; } gdtr;
    gdtr.limit = sizeof(g_gdt) - 1;
    gdtr.base  = (uint64_t)(uintptr_t)g_gdt;
    __asm__ volatile ("lgdt %0" :: "m"(gdtr) : "memory");

     




    __asm__ volatile (
        "pushq $0x08\n\t"             
        "lea 1f(%%rip), %%rax\n\t"
        "pushq %%rax\n\t"
        "lretq\n\t"
        "1:\n\t"
        ::: "rax", "memory"
    );

     
    __asm__ volatile (
        "mov $0x10, %%ax\n\t"    
        "mov %%ax, %%ds\n\t"
        "mov %%ax, %%es\n\t"
        "mov %%ax, %%ss\n\t"
        "xor %%ax, %%ax\n\t"
        "mov %%ax, %%fs\n\t"
        "mov %%ax, %%gs\n\t"
        ::: "ax", "memory"
    );

     
    __asm__ volatile ("ltr %0" :: "r"((uint16_t)0x30));

     








    {
        uint32_t eax, ebx, ecx, edx;
        __asm__ volatile ("cpuid"
            : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
            : "a"(7), "c"(0));
        bool has_fsgsbase = (ebx & 1) != 0;

        uint64_t cr4;
        __asm__ volatile ("mov %%cr4, %0" : "=r"(cr4));
        if (has_fsgsbase) {
            __asm__ volatile ("mov %0, %%cr4" :: "r"(cr4 | CR4_FSGSBASE) : "memory");
        } else {
            DBG_MSG("KR", "usermode_init: FSGSBASE not supported, skipping CR4 bit");
        }
    }

     
    g_percpu.user_rsp_scratch = 0;
    g_percpu.kernel_rsp       = kstack_top;

     





     
    wrmsr(MSR_GS_BASE,   0ULL);
    wrmsr(MSR_KERNEL_GS, 0ULL);

     
    wrmsr(MSR_EFER, rdmsr(MSR_EFER) | 1ULL);   

     






    uint64_t star = ((uint64_t)0x0008 << 32) |
                    ((uint64_t)0x0018 << 48);
    wrmsr(MSR_STAR,   star);
    wrmsr(MSR_LSTAR,  (uint64_t)(uintptr_t)syscall_entry_stub);
    wrmsr(MSR_SFMASK, (1ULL << 9));   

     
    syscall_init();

    DBG_MSG("KR", "usermode_init: GDT/TSS/SYSCALL ok (no swapgs, RIP-relative percpu)");
}

 


__attribute__((unused)) static void worker_a(void *arg) {
    (void)arg;
    uint32_t n = 0;
    while (1) {
        if ((n & 0xFFFFF) == 0)
            DBG_MSG("SC", "worker_a tick");
        n++;
        if (n == 0x300000) sched_exit();
    }
}

__attribute__((unused)) static void worker_b(void *arg) {
    (void)arg;
    uint32_t n = 0;
    while (1) {
        if ((n & 0xFFFFF) == 0)
            DBG_MSG("SC", "worker_b tick");
        n++;
        if (n == 0x300000) sched_exit();
    }
}

 





static void try_spawn_init(void) {
     
    static const char *init_paths[] = { "/init", "/bin/init", "/sbin/init", NULL };

    for (int i = 0; init_paths[i] != NULL; i++) {
        DBG_MSG("ELF", "trying to spawn ELF...");

         
        vfs_stat_t st;
        int sr = vfs_stat(init_paths[i], &st);
        if (sr != VFS_OK) continue;
        if (st.type != VFS_TYPE_FILE) continue;

        kprint("[ELF] spawning ");
        kprint(init_paths[i]);
        kprint("\n");

        int tid = elf64_spawn(init_paths[i], "init", 0);
        if (tid >= 0) {
            kprint("[OK] ELF64 process spawned (tid=");
            dbg_dec64((uint64_t)(uint32_t)tid);
            kprint(")\n");
            return;
        }

         
        kprint("[WARN] elf64_spawn failed, code=");
        if (tid < 0) { dbg_putc('-'); dbg_dec64((uint64_t)(uint32_t)(-tid)); }
        kprint("\n");
        return;   
    }

    kprint("[INFO] no /init found - skipping ELF spawn\n");
    DBG_MSG("ELF", "no init binary on fs");
}

 


void kernel_entry(BOOT_INFO *info) {
    __asm__ volatile ("cli" ::: "memory");

     

    fexox_os_klog_head = 0;
    fexox_os_klog_hook = fexox_os_klog_putc;

    DBG_MSG("KR", "10 kernel_entry");
    vga_row = 0; vga_col = 0;
    vga = VGA_PHYS;

    if (!info)                          DBG_PANIC("KR", "info NULL");
    if (info->magic != BOOT_INFO_MAGIC) DBG_PANIC("KR", "bad magic");

    kprint("=== Fexox OS Kernel ===\n");
    DBG_MSG("KR", "11 BOOT_INFO ok");

     








    uint64_t   saved_rsdp_phys = info->rsdp_phys;
    fb_info_t  saved_fb        = info->fb;

     
    /* BIOS boot (stage2) hands over a memory map whose first entry is "loader data 0..16 MB";
       the SMP start-up uses this to know that 0x8000 (dead stage-2 memory) is free for the AP trampoline */
    bool smp_bios_boot = false;
    if (info->mem_map && info->mem_map_size >= 40) {
        const uint8_t *d0 = (const uint8_t *)info->mem_map;
        smp_bios_boot = (*(const uint32_t *)d0 == 2u) && (*(const uint64_t *)(d0 + 8) == 0u) && (*(const uint64_t *)(d0 + 24) == 0x1000u);
    }
    DBG_MSG("KR", "12 mem_control_init...");
    int ret = mem_control_init(info->mem_map, info->mem_map_size, info->desc_size,
                               info->fb.phys_addr, info->fb.width, info->fb.height,
                               info->fb.pitch, info->fb.mode);
    if (ret != 0) {
        kprint_err("[FATAL] mem_control_init", ret);
        DBG_PANIC("KR", "mem_control_init");
    }
    vga = VGA_VIRT;   
    kprint("[OK] memory\n");
    DBG_MSG("KR", "13 memory ok");
    smp_reserve_trampoline(smp_bios_boot);          /* must happen before other code takes the low frames */

     



    DBG_MSG("KR", "13a acpi_init...");
    if (acpi_init(saved_rsdp_phys) == 0) {
        kprint("[OK] acpi\n");
    } else {
        kprint("[INFO] no ACPI (rsdp not found / parse failed)\n");
    }

     
    DBG_MSG("KR", "13b fb_init...");
    int fb_mode = fb_init(&saved_fb);
    if (fb_mode == FB_MODE_LINEAR) {
         





        if (splash_init() != 0) {            /* no splash (odd framebuffer): old blue console */
            fbcon_init(0, 0, fb_width(), fb_height(), FB_WHITE, FB_DARK_BLUE);
            fbcon_puts("=== Fexox OS Kernel ===\n");
        }
        DBG_MSG("KR", "13b fb linear OK");
    } else {
         
        kprint("[INFO] no GOP, VGA text mode\n");
        DBG_MSG("KR", "13b fb VGA fallback");
    }

     















    DBG_MSG("KR", "16 usermode_init...");
    usermode_init();
    kout("[OK] usermode\n");
    DBG_MSG("KR", "17 usermode ok");

     
    DBG_MSG("KR", "14 interrupt_init...");
    ret = interrupt_init(0xFEC00000ULL, 100);
    if (ret != 0) {
        kprint_err("[FATAL] interrupt_init", ret);
        DBG_PANIC("KR", "interrupt_init");
    }
    kout("[OK] interrupts\n");
    DBG_MSG("KR", "15 interrupts ok");

     










    __asm__ volatile ("sti" ::: "memory");
    splash_attach_timer();                 /* smooth boot animation from the 100 Hz timer */

    DBG_MSG("KR", "20 vfs_init...");
    ret = vfs_init();
    if (ret != 0) {
        kprint_err("[WARN] vfs_init", ret);
        goto skip_fs;
    }
    kout("[OK] vfs\n");

     
    /* fhfs_register()/fat32_register() are called inside storage_init() */

     


    DBG_MSG("KR", "21 virtio_blk_init...");
    ret = virtio_blk_init();
    if (ret == 0) {
        kout("[OK] virtio-blk (vda)\n");
    } else {
        kprint_err("[INFO] virtio_blk_init (no device)", ret);
    }

     











#if defined(FEXOX_OS_PROBE_INTERNAL_DISKS) && FEXOX_OS_PROBE_INTERNAL_DISKS
    DBG_MSG("KR", "22 nvme_init...");
    ret = nvme_init();
    if (ret == 0) {
        kout("[OK] NVMe\n");
    } else {
        kprint_err("[INFO] nvme_init (no NVMe drives)", ret);
    }

    DBG_MSG("KR", "22 ahci_init...");
    ret = ahci_init();
    if (ret == 0) {
        kout("[OK] AHCI\n");
    } else {
        kprint_err("[INFO] ahci_init (no AHCI HBA)", ret);
    }

    DBG_MSG("KR", "23 ide_init...");
    ret = ide_init();
    if (ret == 0) {
        kout("[OK] IDE\n");
    } else {
        kprint_err("[INFO] ide_init (no IDE drives)", ret);
    }
#else
    kout("[SAFE] internal NVMe/SATA/IDE disks are NOT touched\n");
#endif

     










     






    {
        uint32_t n_uhci = 0, n_ohci = 0, n_ehci = 0, n_xhci = 0, n_other = 0;
        for (uint32_t bus = 0; bus < 256; bus++) {
            for (uint32_t dev = 0; dev < 32; dev++) {
                bool multi = false;
                for (uint32_t fn = 0; fn < 8; fn++) {
                    uint32_t id = pci_read32((uint8_t)bus, (uint8_t)dev, (uint8_t)fn, 0x00);
                    if ((id & 0xFFFFu) == 0xFFFFu) { if (fn == 0) break; else continue; }
                    uint32_t cls = pci_read32((uint8_t)bus, (uint8_t)dev, (uint8_t)fn, 0x08);
                    uint8_t class_code = (uint8_t)(cls >> 24);
                    uint8_t subclass   = (uint8_t)(cls >> 16);
                    uint8_t prog_if    = (uint8_t)(cls >> 8);
                    uint8_t hdr = (uint8_t)(pci_read32((uint8_t)bus, (uint8_t)dev, (uint8_t)fn, 0x0C) >> 16);
                    if (fn == 0) multi = (hdr & 0x80) != 0;
                    if (class_code == 0x0C && subclass == 0x03) {
                        switch (prog_if) {
                            case 0x00: n_uhci++;  break;
                            case 0x10: n_ohci++;  break;
                            case 0x20: n_ehci++;  break;
                            case 0x30: n_xhci++;  break;
                            default:   n_other++; break;
                        }
                    }
                    if (fn == 0 && !multi) break;
                }
            }
        }
        char nb[16];
        #define KOUT_NUM(label, val) do { \
            uint32_t _v = (val); int _i = 0; \
            if (_v == 0) nb[_i++] = '0'; \
            else { char _t[12]; int _tn = 0; \
                   while (_v > 0) { _t[_tn++] = (char)('0' + (_v % 10)); _v /= 10; } \
                   while (_tn > 0) nb[_i++] = _t[--_tn]; } \
            nb[_i] = '\0'; \
            kout(label); kout(nb); kout("\n"); \
        } while (0)
        kout("[DIAG] USB controllers on PCI bus:\n");
        KOUT_NUM("  UHCI (0x00): ", n_uhci);
        KOUT_NUM("  OHCI (0x10): ", n_ohci);
        KOUT_NUM("  EHCI (0x20): ", n_ehci);
        KOUT_NUM("  xHCI (0x30, supported): ", n_xhci);
        KOUT_NUM("  other prog_if: ", n_other);
        #undef KOUT_NUM
    }

    DBG_MSG("KR", "23b usb_init...");
    usb_init();

     





















    {
        /* FHFS is the system root; FAT32 volumes (USB flash, boot ESP) go to /boot and /mnt/<dev>. */
        int mounted = storage_init(klog);
        if (mounted && splash_active())                         /* black screen + UI/Load.png */
            if (!splash_set_image("/UI/Load.png")) (void)splash_set_image("/boot/UI/Load.png");
        if (mounted) {
             
            int dfd = vfs_open("/", O_DIRECTORY);
            if (dfd >= 0) {
                vfs_dirent_t de;
                kout("[LS /]\n");
                for (uint32_t i = 0; vfs_readdir(dfd, i, &de) == VFS_OK; i++) {
                    kout("  "); kout(de.name);
                    kout(de.type == VFS_TYPE_DIR ? "/\n" : "\n");
                }
                vfs_close(dfd);
            }

             
            DBG_MSG("KR", "DIAG: before try_spawn_init");
            try_spawn_init();
            DBG_MSG("KR", "DIAG: after try_spawn_init");

        } else {
            kout("[WARN] no root filesystem mounted\n");
            DBG_MSG("KR", "no root fs - continuing without storage");

             


            const usb_stats_t *us = usb_get_stats();
            kout("--- USB diagnostics ---\n");
            kout_dec("  host controllers up : ", us->hcds);
            kout_dec("  devices enumerated  : ", us->devices);
            kout_dec("  hubs                : ", us->hubs);
            kout_dec("  HID (kbd/mouse)     : ", us->hid);
            kout_dec("  mass storage OK     : ", us->msc);
            kout_dec("  LS/FS behind HS hub (skipped): ", us->split_skipped);
            kout_dec("  enumeration failures: ", us->enum_fail);
            kout_dec("  first fail step (2=desc8 3=addr 4=desc18): ", us->fail_step);
            kout_dec("  first fail rc (2=err 3=timeout): ", (uint64_t)(us->fail_rc < 0 ? -us->fail_rc : us->fail_rc));
            for (int i = 0; i < us->n_list; i++) {
                kout("  dev "); kout_hex16(us->list[i].vid); kout(":"); kout_hex16(us->list[i].pid);
                kout(us->list[i].dev_class == 9 ? " hub" : "");
                kout(us->list[i].depth ? " (behind hub)\n" : "\n");
            }
            if (us->hcds == 0)
                kout("  -> no xHCI/EHCI/UHCI controller came up\n");
            else if (us->msc == 0)
                kout("  -> flash drive not seen as mass storage; try another USB 2.0 port\n");
            {
                extern void xhci_diag_dump(void (*out)(const char *));
                extern void fbcon_clear(void);
                #ifndef FEXOX_DIAG_PAGE_SEC
                #define FEXOX_DIAG_PAGE_SEC 25
                #endif
                const uint32_t pg = FEXOX_DIAG_PAGE_SEC * 1000u;
                kout("Page 1/5 (summary). Photograph every page; next in "); kout_dec("", FEXOX_DIAG_PAGE_SEC);
                usb_delay_ms(pg);

                fbcon_clear(); kout("=== DIAG 2/5: xHCI controller + root ports ===\n");
                xhci_diag_dump(kout);
                ehci_diag_dump(kout);
                usb_delay_ms(pg);

                fbcon_clear(); kout("=== DIAG 3/5: USB event log (newest at bottom) ===\n");
                usbdiag_dump(kout, USBDIAG_VIEW_USB, 24);
                usb_delay_ms(pg);

                fbcon_clear(); kout("=== DIAG 4/5: USB event log, older part ===\n");
                usbdiag_dump(kout, USBDIAG_VIEW_USB, 52);          /* 52 newest; first lines = older */
                usb_delay_ms(pg);

                fbcon_clear(); kout("=== DIAG 5/5: storage / mount log ===\n");
                usbdiag_dump(kout, USBDIAG_VIEW_STORAGE, 24);
                kout("(+ms since first log line; value after ': 0x' is hex)\n");
                usb_delay_ms(pg);
            }
        }
    }

skip_fs:;
    /* an error screen (no root fs, ERR/FAIL lines ...) stays up for a while before the desktop */
#ifndef FEXOX_SPLASH_ERROR_HOLD_MS
#define FEXOX_SPLASH_ERROR_HOLD_MS 20000u
#endif
    splash_hold_errors(FEXOX_SPLASH_ERROR_HOLD_MS);

     

    if (fb_get_mode() == FB_MODE_LINEAR) {
        if (fb_enable_double_buffer() == 0)
            DBG_MSG("KR", "double-buffer enabled OK");
        else
            DBG_MSG("KR", "double-buffer failed, writing to front directly");
    }

     
    DBG_MSG("KR", "25 ui_draw_desktop...");
    ui_draw_desktop();
    splash_finish();                       /* the desktop has been flipped to the screen */
    fb_refresh_screen();                   /* wipe a splash frame that the timer may have drawn in between */
    DBG_MSG("KR", "25 ui ok");
    g_ui_desktop_shown = true;   
    boot_mark("stage 1: desktop drawn");

    DBG_MSG("KR", "25b ui_extra_init (cursor.png + tick clock)...");
    ui_extra_init();
    DBG_MSG("KR", "25b ui_extra ok");
    boot_mark("stage 2: ui_extra ok");

    DBG_MSG("KR", "25c ps2_mouse_init...");
    boot_mark("stage 3: ps2 init...");
    if (!ps2_controller_present()) {
        DBG_MSG("KR", "25c no 8042 (port 0x64 = 0xFF) - ps2_mouse_init skipped");
        boot_mark("stage 4: no PS/2 controller, skipped");
    } else if (ps2_mouse_init() != 0) {
        DBG_MSG("KR", "25c ps2 mouse not found (cursor will stay still)");
        boot_mark("stage 4: ps2 mouse not found");
    } else {
        DBG_MSG("KR", "25c ps2 mouse ok");
        boot_mark("stage 4: ps2 mouse ok");
    }

     
    DBG_MSG("KR", "18 sched_init...");
    boot_mark("stage 5: sched_init...");
    ret = sched_init();
    if (ret != 0) {
        kprint_err("[FATAL] sched_init", ret);
        DBG_PANIC("KR", "sched_init");
    }
    kout("[OK] scheduler\n");
    DBG_MSG("KR", "19 sched ok");
    boot_mark("stage 6: sched ok");

     







#if defined(FEXOX_OS_TEST_KTHREADS) && FEXOX_OS_TEST_KTHREADS
     



    DBG_MSG("KR", "DIAG: before worker_a create");
    sched_create_kthread(worker_a, NULL, "worker_a",  0);
    DBG_MSG("KR", "DIAG: after worker_a create, before worker_b");
    sched_create_kthread(worker_b, NULL, "worker_b", -5);
    DBG_MSG("KR", "DIAG: after worker_b create");
    kout("[OK] kthreads\n");
    boot_mark("stage 7: kthreads created");
#else
    boot_mark("stage 7: test kthreads disabled");
#endif

     
    /* SMP is ON by default.  Switch it off with a file /SMP.CFG whose first character is '0'.
       Crash guard: a marker file exists while the application processors are being started.  If it is still
       there at the next boot, that attempt hung: SMP stays off and /SMP.CFG is set to '0' (edit it to retry). */
    {
        char smp_flag = '1';
        int smp_fd = vfs_open("/SMP.CFG", O_RDONLY);
        if (smp_fd >= 0) { char c = 0; if (vfs_read(smp_fd, &c, 1) == 1) smp_flag = c; vfs_close(smp_fd); }
        vfs_stat_t smp_st;
        if (smp_flag != '0' && vfs_stat("/SMPTRY.TMP", &smp_st) == VFS_OK) {
            kout("[WARN] smp: the previous start did not finish - SMP disabled (set /SMP.CFG to 1 to retry)\n");
            int wfd = vfs_open("/SMP.CFG", O_WRONLY | O_CREAT | O_TRUNC);
            if (wfd >= 0) { vfs_write(wfd, "0\n", 2); vfs_close(wfd); }
            vfs_unlink("/SMPTRY.TMP");
            smp_flag = '0';
        }
        if (smp_flag != '0') {
            int mfd = vfs_open("/SMPTRY.TMP", O_WRONLY | O_CREAT | O_TRUNC);
            if (mfd >= 0) { vfs_write(mfd, "1", 1); vfs_close(mfd); vfs_sync_all(); }     /* on disk before the APs start */
            int aps = smp_start(saved_rsdp_phys);
            vfs_unlink("/SMPTRY.TMP");
            kout(aps > 0 ? "[OK] smp\n" : "[INFO] smp: single CPU\n");
        }
    }

    /* Потоки служб запускаются ПОСЛЕДНИМИ: этот код исполняется как idle-задача (tid 0), и после их старта
       он получает CPU только когда все спят. Нельзя, чтобы он в это время держал блокировку ФС. */
    DBG_MSG("KR", "net_init...");
    if (net_init() != 0) kout("[WARN] net_init failed (no netd thread)\n");
    if (storage_start_services() != 0) kout("[WARN] storage services not fully started\n");
    { extern void ui_jobs_start(void); ui_jobs_start(); }      /* icon launches / desktop.cfg saves run here, not in the timer interrupt */

    DBG_MSG("KR", "DIAG: before sti");
    boot_mark("stage 8: sti...");
    __asm__ volatile ("sti" ::: "memory");
    DBG_MSG("KR", "DIAG: after sti");
    kout(">>> Fexox OS running <<<\n");
    DBG_MSG("KR", "99 idle loop");
    boot_mark("stage 9: idle loop (running)");

     
    while (1)
        __asm__ volatile ("hlt");
}

#ifdef __cplusplus
}
#endif