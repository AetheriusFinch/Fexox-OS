/* Fexox OS Project, EULA GPLv2 */
 


#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "ELF64.h"
#include "VFS.h"
#include "Scheduler.h"
#include "SMP.h"
#include "debug_out.h"

 


extern void    *kmalloc(size_t size);
extern void     kfree(void *ptr);
extern uint64_t pmm_alloc_frames(size_t count, size_t align);
extern void     pmm_free_frames(uint64_t pa, size_t count);
 
extern int      vmm_map_user(uint64_t va, uint64_t pa, bool rw, bool exec);
 


extern uint64_t vmm_create_user_pml4(void);
extern int      vmm_map_user_in(uint64_t pml4_phys, uint64_t va, uint64_t pa, bool rw, bool exec);
extern void     vmm_free_user_pml4(uint64_t pml4_phys);

 


#define PAGE_SIZE       4096ULL
#define PAGE_SHIFT      12
#define PAGE_MASK       (~(PAGE_SIZE - 1ULL))
#define ROUND_UP(n, a)  (((uint64_t)(n) + (uint64_t)(a) - 1ULL) & ~((uint64_t)(a) - 1ULL))
#define ROUND_DOWN(n,a) ((uint64_t)(n) & ~((uint64_t)(a) - 1ULL))

 
#define USER_STACK_TOP      0x00007FFF00000000ULL
#define USER_STACK_PAGES    128                   

 

#define PIE_LOAD_BASE       0x0000000000400000ULL

 
#define ELF_MAX_PHDRS       64
#define ELF_MAX_PHDR_BYTES  (ELF_MAX_PHDRS * sizeof(Elf64_Phdr))

 
#define ELF_MAX_SEG_BYTES   (128ULL * 1024 * 1024)

#ifndef ELF_DIRECT_MAP_OFFSET
#define ELF_DIRECT_MAP_OFFSET 0xFFFF880000000000ULL
#endif

 


int elf64_validate_header(const Elf64_Ehdr *ehdr) {
    if (!ehdr) return ELF_ERR_INVAL;

     
    if (ehdr->e_ident[EI_MAG0] != ELFMAG0 ||
        ehdr->e_ident[EI_MAG1] != ELFMAG1 ||
        ehdr->e_ident[EI_MAG2] != ELFMAG2 ||
        ehdr->e_ident[EI_MAG3] != ELFMAG3) {
        DBG_MSG("ELF", "bad magic");
        return ELF_ERR_MAGIC;
    }

     
    if (ehdr->e_ident[EI_CLASS] != ELFCLASS64) {
        DBG_MSG("ELF", "not ELF64");
        return ELF_ERR_CLASS;
    }

     
    if (ehdr->e_ident[EI_DATA] != ELFDATA2LSB) {
        DBG_MSG("ELF", "not LE");
        return ELF_ERR_ENDIAN;
    }

     
    if (ehdr->e_ident[EI_VERSION] != EV_CURRENT || ehdr->e_version != EV_CURRENT) {
        DBG_MSG("ELF", "bad version");
        return ELF_ERR_INVAL;
    }

     
    if (ehdr->e_type != ET_EXEC && ehdr->e_type != ET_DYN) {
        DBG_MSG("ELF", "not ET_EXEC/ET_DYN");
        return ELF_ERR_TYPE;
    }

     
    if (ehdr->e_machine != EM_X86_64) {
        DBG_MSG("ELF", "not x86_64");
        return ELF_ERR_ARCH;
    }

     
    if (ehdr->e_phentsize != sizeof(Elf64_Phdr)) {
        DBG_MSG("ELF", "bad phentsize");
        return ELF_ERR_INVAL;
    }

     
    if (ehdr->e_phnum == 0 || ehdr->e_phnum > ELF_MAX_PHDRS) {
        DBG_MSG("ELF", "phnum out of range");
        return ELF_ERR_INVAL;
    }

    return ELF_OK;
}

 



extern void *memset(void *dst, int c, size_t n);
extern void *memcpy(void *dst, const void *src, size_t n);
extern size_t strlen(const char *s);

                                                                         
                                                            
  
                                                          
                                          
                                                        
                                          
                                            
                                                       
                                          
                                                       
                                          
                                                           
                                          
  
                                                                          
                                                        
                                                                            
#define AT_NULL    0
#define AT_PHDR    3
#define AT_PHENT   4
#define AT_PHNUM   5
#define AT_PAGESZ  6
#define AT_BASE    7
#define AT_FLAGS   8
#define AT_ENTRY   9
#define AT_UID     11
#define AT_EUID    12
#define AT_GID     13
#define AT_EGID    14
#define AT_HWCAP   16
#define AT_CLKTCK  17
#define AT_SECURE  23
#define AT_RANDOM  25

static uint64_t g_rand_state;

static uint64_t stack_rand64(void) {
    uint32_t lo, hi;
    __asm__ volatile ("rdtsc" : "=a"(lo), "=d"(hi));
    uint64_t x = ((uint64_t)hi << 32) | lo;
    g_rand_state += x + 0x9E3779B97F4A7C15ULL;
    uint64_t z = g_rand_state;                                       
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static void build_user_stack(elf64_image_t *img, const char *prog,
                             const char *const *argv, const char *const *envp)
{
    uint8_t *kbase = (uint8_t *)(uintptr_t)(img->stack_phys + ELF_DIRECT_MAP_OFFSET);
    uint64_t va_base = USER_STACK_TOP - (img->stack_pages << PAGE_SHIFT);
    uint64_t sp = USER_STACK_TOP;
    #define KP(va) (kbase + ((va) - va_base))

    const char *def_argv[2] = { prog, NULL };
    if (!argv || !argv[0]) argv = def_argv;

    size_t argc = 0, envc = 0;
    while (argv[argc] && argc < ELF_ARG_MAX_COUNT) argc++;
    if (envp) while (envp[envc] && envc < ELF_ARG_MAX_COUNT) envc++;

                                                                                
    uint64_t arg_va[ELF_ARG_MAX_COUNT];
    uint64_t env_va[ELF_ARG_MAX_COUNT];

    size_t budget = ELF_ARG_MAX_BYTES;
    for (size_t i = envc; i-- > 0; ) {
        size_t n = strlen(envp[i]) + 1;
        if (n > budget) { envc = 0; break; }
        budget -= n;
        sp -= n; memcpy(KP(sp), envp[i], n); env_va[i] = sp;
    }
    for (size_t i = argc; i-- > 0; ) {
        size_t n = strlen(argv[i]) + 1;
        if (n > budget) { argc = i + 1; continue; }
        budget -= n;
        sp -= n; memcpy(KP(sp), argv[i], n); arg_va[i] = sp;
    }

    sp -= 16;                                                             
    {
        uint64_t *r = (uint64_t *)KP(sp);
        r[0] = stack_rand64();
        r[1] = stack_rand64();
    }
    uint64_t rnd_va = sp;
    sp &= ~0xFULL;

    uint64_t aux[][2] = {
        { AT_PHDR,   img->phdr_va },
        { AT_PHENT,  sizeof(Elf64_Phdr) },
        { AT_PHNUM,  img->phnum },
        { AT_PAGESZ, PAGE_SIZE },
        { AT_BASE,   img->interp_base },
        { AT_FLAGS,  0 },
        { AT_ENTRY,  img->prog_entry ? img->prog_entry : img->entry },
        { AT_UID, 0 }, { AT_EUID, 0 }, { AT_GID, 0 }, { AT_EGID, 0 },
        { AT_CLKTCK, 100 },
        { AT_SECURE, 0 },
        { AT_RANDOM, rnd_va },
        { AT_NULL,   0 },
    };
    size_t naux   = sizeof(aux) / sizeof(aux[0]);
    size_t nwords = 1 + (argc + 1) + (envc + 1) + naux * 2;

    sp -= nwords * 8;
    sp &= ~0xFULL;                                                                        

    uint64_t *w = (uint64_t *)KP(sp);
    size_t k = 0;
    w[k++] = argc;
    for (size_t i = 0; i < argc; i++) w[k++] = arg_va[i];
    w[k++] = 0;
    for (size_t i = 0; i < envc; i++) w[k++] = env_va[i];
    w[k++] = 0;
    for (size_t i = 0; i < naux; i++) { w[k++] = aux[i][0]; w[k++] = aux[i][1]; }

    img->stack_top = sp;
    #undef KP
}



 


/* ------------------------- dynamic linker support ------------------------- */
#define INTERP_LOAD_BASE  0x00007F0000000000ULL   /* ld-musl lives here (above the FB window, below the stack) */
extern size_t strlcpy(char *dst, const char *src, size_t n);
extern char  *strrchr(const char *s, int c);
extern char  *strncat(char *dst, const char *src, size_t n);

/* Maps every PT_LOAD of `fd` at load_base into out->pml4_phys and appends it to out->segs.
   On error out->nseg already counts what was mapped, the caller does elf64_free(out). */
static int elf_map_loads(int fd, const Elf64_Ehdr *eh, const Elf64_Phdr *phdrs,
                         uint64_t load_base, elf64_image_t *out, bool main_prog)
{
    for (uint16_t i = 0; i < eh->e_phnum; i++) {
        const Elf64_Phdr *ph = &phdrs[i];
        if (ph->p_type != PT_LOAD) continue;
        if (out->nseg >= ELF64_MAX_SEGS) {
            DBG_MSG("ELF", "too many PT_LOAD segments");
            return ELF_ERR_INVAL;
        }
        if (ph->p_memsz == 0) continue;

        if (main_prog && eh->e_phoff >= ph->p_offset && eh->e_phoff < ph->p_offset + ph->p_filesz)
            out->phdr_va = ph->p_vaddr + load_base + (eh->e_phoff - ph->p_offset);

        if (ph->p_memsz > ELF_MAX_SEG_BYTES || ph->p_filesz > ph->p_memsz) {
            DBG_MSG("ELF", "invalid segment sizes");
            return ELF_ERR_INVAL;
        }

        uint64_t seg_vaddr = ROUND_DOWN(ph->p_vaddr + load_base, PAGE_SIZE);
        uint64_t seg_vend  = ROUND_UP(ph->p_vaddr + load_base + ph->p_memsz, PAGE_SIZE);
        uint64_t seg_pages = (seg_vend - seg_vaddr) >> PAGE_SHIFT;

        for (uint32_t k = 0; k < out->nseg; k++) {            /* two segments must not share a page */
            uint64_t ks = out->segs[k].vaddr, ke = ks + (out->segs[k].num_pages << PAGE_SHIFT);
            if (seg_vaddr < ke && seg_vend > ks) {
                DBG_MSG("ELF", "PT_LOAD segments share a page: link with -z max-page-size=4096 -z separate-code");
                return ELF_ERR_INVAL;
            }
        }

        DBG_VAL("ELF", "seg vaddr",  seg_vaddr);
        DBG_VAL("ELF", "seg pages",  seg_pages);

        uint64_t phys = pmm_alloc_frames((size_t)seg_pages, 1);
        if (phys == (uint64_t)-1) {
            DBG_MSG("ELF", "pmm_alloc_frames OOM for segment");
            return ELF_ERR_NOMEM;
        }
        uint8_t *kva = (uint8_t *)(uintptr_t)(phys + ELF_DIRECT_MAP_OFFSET);
        memset(kva, 0, (size_t)(seg_pages << PAGE_SHIFT));

        if (ph->p_filesz > 0) {
            uint64_t page_offset = (ph->p_vaddr + load_base) - seg_vaddr;
            uint8_t *dst = kva + page_offset;
            if (vfs_seek(fd, (int64_t)ph->p_offset, 0) < 0) {
                DBG_MSG("ELF", "seek to segment data failed");
                pmm_free_frames(phys, (size_t)seg_pages);
                return ELF_ERR_IO;
            }
            uint64_t remain = ph->p_filesz, written = 0;
            while (remain > 0) {
                int64_t chunk = vfs_read(fd, dst + written, remain);
                if (chunk <= 0) {
                    DBG_MSG("ELF", "vfs_read segment data failed");
                    pmm_free_frames(phys, (size_t)seg_pages);
                    return ELF_ERR_IO;
                }
                written += (uint64_t)chunk;
                remain  -= (uint64_t)chunk;
            }
        }

        bool seg_rw   = (ph->p_flags & PF_W) != 0;
        bool seg_exec = (ph->p_flags & PF_X) != 0;
        for (uint64_t p = 0; p < seg_pages; p++) {
            uint64_t va = seg_vaddr + (p << PAGE_SHIFT);
            uint64_t pa = phys      + (p << PAGE_SHIFT);
            if (vmm_map_user_in(out->pml4_phys, va, pa, seg_rw, seg_exec) != 0) {
                DBG_MSG("ELF", "vmm_map_user_in failed");
                pmm_free_frames(phys, (size_t)seg_pages);
                return ELF_ERR_NOMEM;
            }
        }
        out->segs[out->nseg].vaddr     = seg_vaddr;
        out->segs[out->nseg].num_pages = seg_pages;
        out->segs[out->nseg].phys_base = phys;
        out->segs[out->nseg].exec      = seg_exec;
        out->segs[out->nseg].write     = seg_rw;
        out->nseg++;
    }
    return ELF_OK;
}

/* Loads the program interpreter named by PT_INTERP (ld-musl-x86_64.so.1) at INTERP_LOAD_BASE into
   the same address space.  Afterwards out->entry is the interpreter's entry (the kernel starts it,
   it relocates the program and jumps to out->prog_entry = AT_ENTRY). */
static int elf_load_interp(const char *ipath, elf64_image_t *out) {
    int fd = vfs_open(ipath, O_RDONLY);
    if (fd < 0) {                                   /* /lib may not be seeded yet: try the usual places */
        static const char *const dirs[] = { "/lib/", "/APPS/", "/boot/LIB/", "/boot/APPS/", NULL };
        const char *base = strrchr(ipath, '/');
        base = base ? base + 1 : ipath;
        for (int d = 0; dirs[d] && fd < 0; d++) {
            char p[192];
            strlcpy(p, dirs[d], sizeof(p));
            strncat(p, base, sizeof(p) - strlen(p) - 1);
            fd = vfs_open(p, O_RDONLY);
        }
    }
    if (fd < 0) { DBG_MSG("ELF", "interpreter (ld-musl) not found"); return ELF_ERR_INTERP; }

    Elf64_Ehdr ih;
    if (vfs_read(fd, &ih, sizeof(ih)) != (int64_t)sizeof(ih)) { vfs_close(fd); return ELF_ERR_IO; }
    int vr = elf64_validate_header(&ih);
    if (vr != ELF_OK) { vfs_close(fd); return vr; }
    if (ih.e_type != ET_DYN || ih.e_phnum == 0 || ih.e_phnum > ELF_MAX_PHDRS) {
        DBG_MSG("ELF", "interpreter must be a shared object (ET_DYN)");
        vfs_close(fd);
        return ELF_ERR_INTERP;
    }
    size_t pb = (size_t)ih.e_phnum * sizeof(Elf64_Phdr);
    Elf64_Phdr *ph = (Elf64_Phdr *)kmalloc(pb);
    if (!ph) { vfs_close(fd); return ELF_ERR_NOMEM; }
    if (vfs_seek(fd, (int64_t)ih.e_phoff, 0) < 0 || vfs_read(fd, ph, pb) != (int64_t)pb) {
        kfree(ph); vfs_close(fd); return ELF_ERR_IO;
    }
    int r = elf_map_loads(fd, &ih, ph, INTERP_LOAD_BASE, out, false);
    kfree(ph);
    vfs_close(fd);
    if (r != ELF_OK) return r;

    out->interp_base = INTERP_LOAD_BASE;
    out->entry       = ih.e_entry + INTERP_LOAD_BASE;
    DBG_VAL("ELF", "interp base",  out->interp_base);
    DBG_VAL("ELF", "interp entry", out->entry);
    return ELF_OK;
}

int elf64_load_ex(const char *path, const char *const *argv, const char *const *envp,
                  elf64_image_t *out) {
    if (!path || !out) return ELF_ERR_INVAL;

     
    memset(out, 0, sizeof(elf64_image_t));

     






    DBG_MSG("ELF", "diag: vfs_open...");
    int fd = vfs_open(path, O_RDONLY);
    if (fd < 0 && path[0] != '/') {
        char abspath[256];
        size_t n = strlen(path);
        if (n < sizeof(abspath) - 1) {
            abspath[0] = '/';
            memcpy(abspath + 1, path, n + 1);
            fd = vfs_open(abspath, O_RDONLY);
        }
    }
    if (fd < 0) {
        DBG_MSG("ELF", "vfs_open failed");
        return ELF_ERR_IO;
    }

     
    DBG_MSG("ELF", "diag: vfs_open ok, reading header...");
    Elf64_Ehdr ehdr;
    int64_t nr = vfs_read(fd, &ehdr, sizeof(Elf64_Ehdr));
    if (nr != (int64_t)sizeof(Elf64_Ehdr)) {
        DBG_MSG("ELF", "short read on ehdr");
        vfs_close(fd);
        return ELF_ERR_IO;
    }

     
    int vr = elf64_validate_header(&ehdr);
    if (vr != ELF_OK) {
        vfs_close(fd);
        return vr;
    }

    DBG_VAL("ELF", "e_type",  ehdr.e_type);
    DBG_VAL("ELF", "e_entry", ehdr.e_entry);
    DBG_VAL("ELF", "e_phnum", ehdr.e_phnum);

     
    size_t phdr_bytes = (size_t)ehdr.e_phnum * sizeof(Elf64_Phdr);
    Elf64_Phdr *phdrs = (Elf64_Phdr *)kmalloc(phdr_bytes);
    if (!phdrs) {
        DBG_MSG("ELF", "kmalloc phdrs OOM");
        vfs_close(fd);
        return ELF_ERR_NOMEM;
    }

    if (vfs_seek(fd, (int64_t)ehdr.e_phoff, 0) < 0) {
        DBG_MSG("ELF", "seek to phoff failed");
        kfree(phdrs);
        vfs_close(fd);
        return ELF_ERR_IO;
    }

    nr = vfs_read(fd, phdrs, phdr_bytes);
    if (nr != (int64_t)phdr_bytes) {
        DBG_MSG("ELF", "short read on phdrs");
        kfree(phdrs);
        vfs_close(fd);
        return ELF_ERR_IO;
    }

     
    char interp[128];
    bool has_interp = false;
    for (uint16_t i = 0; i < ehdr.e_phnum; i++) {
        if (phdrs[i].p_type != PT_INTERP) continue;
        if (phdrs[i].p_filesz < 2 || phdrs[i].p_filesz >= sizeof(interp) ||
            vfs_seek(fd, (int64_t)phdrs[i].p_offset, 0) < 0 ||
            vfs_read(fd, interp, phdrs[i].p_filesz) != (int64_t)phdrs[i].p_filesz) {
            DBG_MSG("ELF", "bad PT_INTERP");
            kfree(phdrs);
            vfs_close(fd);
            return ELF_ERR_INTERP;
        }
        interp[phdrs[i].p_filesz] = 0;
        has_interp = true;
        DBG_MSG("ELF", "PT_INTERP found, loading the dynamic linker");
        break;
    }

     



    out->pml4_phys = vmm_create_user_pml4();
    if (out->pml4_phys == (uint64_t)-1) {
        DBG_MSG("ELF", "vmm_create_user_pml4 OOM");
        out->pml4_phys = 0;
        kfree(phdrs);
        vfs_close(fd);
        return ELF_ERR_NOMEM;
    }

     



    uint64_t load_base = (ehdr.e_type == ET_DYN) ? PIE_LOAD_BASE : 0ULL;
    out->load_base = load_base;
    out->entry     = ehdr.e_entry + load_base;
    out->prog_entry = out->entry;

    out->phnum = ehdr.e_phnum;
    DBG_VAL("ELF", "load_base",  load_base);
    DBG_VAL("ELF", "entry_virt", out->entry);

     
    int lr = elf_map_loads(fd, &ehdr, phdrs, load_base, out, true);
    if (lr != ELF_OK) {
        kfree(phdrs);
        vfs_close(fd);
        elf64_free(out);
        return lr;
    }
    uint32_t nseg = out->nseg;
    kfree(phdrs);
    vfs_close(fd);
    if (nseg == 0) {
        DBG_MSG("ELF", "no PT_LOAD segments found");
        elf64_free(out);
        return ELF_ERR_INVAL;
    }
    if (has_interp) {                              /* dynamic executable: map ld-musl next to it */
        int ir = elf_load_interp(interp, out);
        if (ir != ELF_OK) { elf64_free(out); return ir; }
    }

     
    {
        uint64_t stack_pages = USER_STACK_PAGES;
        uint64_t stack_phys  = pmm_alloc_frames((size_t)stack_pages, 1);
        if (stack_phys == (uint64_t)-1) {
            DBG_MSG("ELF", "OOM for user stack");
            elf64_free(out);
            return ELF_ERR_NOMEM;
        }

         
        uint8_t *sk = (uint8_t *)(uintptr_t)(stack_phys + ELF_DIRECT_MAP_OFFSET);
        memset(sk, 0, (size_t)(stack_pages << PAGE_SHIFT));

        uint64_t stack_va_base = USER_STACK_TOP - (stack_pages << PAGE_SHIFT);

         
        for (uint64_t p = 0; p < stack_pages; p++) {
            uint64_t va = stack_va_base + (p << PAGE_SHIFT);
            uint64_t pa = stack_phys    + (p << PAGE_SHIFT);
            if (vmm_map_user_in(out->pml4_phys, va, pa, true, false) != 0) {
                DBG_MSG("ELF", "vmm_map_user_in stack failed");
                pmm_free_frames(stack_phys, (size_t)stack_pages);
                elf64_free(out);
                return ELF_ERR_NOMEM;
            }
        }

         

        out->stack_pages = stack_pages;
        out->stack_phys  = stack_phys;
        build_user_stack(out, path, argv, envp);

        DBG_VAL("ELF", "stack_top",  out->stack_top);
    }

    DBG_MSG("ELF", "elf64_load OK");
    return ELF_OK;

}

 


int elf64_load(const char *path, elf64_image_t *out) {
    return elf64_load_ex(path, NULL, NULL, out);
}

void elf64_free(elf64_image_t *img) {
    if (!img) return;

     
    for (uint32_t i = 0; i < img->nseg; i++) {
        if (img->segs[i].phys_base && img->segs[i].num_pages) {
            pmm_free_frames(img->segs[i].phys_base, (size_t)img->segs[i].num_pages);
            img->segs[i].phys_base = 0;
            img->segs[i].num_pages = 0;
        }
    }
    img->nseg = 0;

     
    if (img->stack_phys && img->stack_pages) {
        pmm_free_frames(img->stack_phys, (size_t)img->stack_pages);
        img->stack_phys  = 0;
        img->stack_pages = 0;
    }

     



    if (img->pml4_phys) {
        vmm_free_user_pml4(img->pml4_phys);
        img->pml4_phys = 0;
    }
}

 


typedef struct {
    elf64_image_t image;
} elf64_spawn_arg_t;

 













static void user_entry_trampoline(void *arg) {
    elf64_spawn_arg_t *sa = (elf64_spawn_arg_t *)arg;

    uint64_t user_rip = sa->image.entry;
    uint64_t user_rsp = sa->image.stack_top;

    DBG_VAL("ELF", "trampoline rip", user_rip);
    DBG_VAL("ELF", "trampoline rsp", user_rsp);

     
    kfree(sa);

    /* SMP: kernel code runs under the big kernel lock (taken in task_wrapper); user mode must not own it */
    bkl_release_all();

     
    __asm__ volatile (
         
        "push $0x23\n\t"             
        "push %[ursp]\n\t"           
        "pushfq\n\t"                 
        "pop %%rax\n\t"
        "or $0x200, %%rax\n\t"       
        "push %%rax\n\t"             
        "push $0x2B\n\t"             
        "push %[urip]\n\t"           

         


         
        "xor %%rax, %%rax\n\t"
        "xor %%rbx, %%rbx\n\t"
        "xor %%rcx, %%rcx\n\t"
        "xor %%rdx, %%rdx\n\t"
        "xor %%rsi, %%rsi\n\t"
        "xor %%rdi, %%rdi\n\t"
        "xor %%r8,  %%r8\n\t"
        "xor %%r9,  %%r9\n\t"
        "xor %%r10, %%r10\n\t"
        "xor %%r11, %%r11\n\t"
        "xor %%r12, %%r12\n\t"
        "xor %%r13, %%r13\n\t"
        "xor %%r14, %%r14\n\t"
        "xor %%r15, %%r15\n\t"
        "xor %%rbp, %%rbp\n\t"
        "iretq\n\t"
        :
        : [urip] "r"(user_rip), [ursp] "r"(user_rsp)
        : "rax", "memory"
    );

     
    __builtin_unreachable();
}

 


int elf64_spawn(const char *path, const char *name, int prio) {
    return elf64_spawn_ex(path, name, prio, NULL, NULL);
}

int elf64_spawn_ex(const char *path, const char *name, int prio,
                   const char *const *argv, const char *const *envp) {
    if (!path || !name) return ELF_ERR_INVAL;

    dbg_puts("[ELF] elf64_spawn: loading '"); dbg_puts(path);
    dbg_puts("' as '"); dbg_puts(name); dbg_puts("'\n");

     
    elf64_spawn_arg_t *sa = (elf64_spawn_arg_t *)kmalloc(sizeof(elf64_spawn_arg_t));
    if (!sa) {
        DBG_MSG("ELF", "elf64_spawn: OOM for spawn arg");
        return ELF_ERR_NOMEM;
    }
    memset(sa, 0, sizeof(elf64_spawn_arg_t));

     
    int r = elf64_load_ex(path, argv, envp, &sa->image);
    if (r != ELF_OK) {
        DBG_RC("ELF", "elf64_spawn: elf64_load failed, rc", r);
        kfree(sa);
        return r;
    }

    DBG_VAL("ELF", "spawn entry", sa->image.entry);

     
                                                                          
                                                                                      
    uint64_t irq_fl;
    __asm__ volatile ("pushfq; popq %0; cli" : "=r"(irq_fl) :: "memory");
    int tid = sched_create_kthread(user_entry_trampoline, sa, name, prio);
    if (tid < 0) {
        if (irq_fl & 0x200) __asm__ volatile ("sti" ::: "memory");
        DBG_MSG("ELF", "elf64_spawn: sched_create_kthread failed");
        elf64_free(&sa->image);
        kfree(sa);
        return ELF_ERR_NOMEM;
    }

     








    task_t *t = sched_find((uint32_t)tid);
    if (t) {
        t->pml4_phys = sa->image.pml4_phys;
        if (irq_fl & 0x200) __asm__ volatile ("sti" ::: "memory");
    } else {
        if (irq_fl & 0x200) __asm__ volatile ("sti" ::: "memory");
         



        DBG_MSG("ELF", "elf64_spawn: sched_find(tid) did not find the newly created task");
    }

    dbg_puts("[ELF] spawned '"); dbg_puts(name); dbg_puts("' tid=");
    dbg_dec64((uint64_t)(uint32_t)tid); dbg_puts("\n");
    return tid;
}

#ifdef __cplusplus
}
#endif
