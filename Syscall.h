/* Fexox OS Project, EULA GPLv2 */
 

#ifndef SYSCALL_H
#define SYSCALL_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

 


#define SYS_READ          0
#define SYS_WRITE         1
#define SYS_OPEN          2
#define SYS_CLOSE         3
#define SYS_STAT          4
#define SYS_FSTAT         5
#define SYS_LSEEK         8
#define SYS_MMAP          9
#define SYS_MPROTECT      10
#define SYS_MUNMAP        11
#define SYS_BRK           12
#define SYS_GETPID        39                                            
#define SYS_SCHED_YIELD   24
#define SYS_GETPID2       SYS_GETPID
#define SYS_CLONE         56
#define SYS_FORK          57
#define SYS_EXECVE        59
#define SYS_EXIT          60
#define SYS_WAIT4         61
#define SYS_FCNTL         72
#define SYS_CHDIR         80
#define SYS_RENAME        82
#define SYS_MKDIR         83
#define SYS_RMDIR         84
#define SYS_UNLINK        87
#define SYS_READDIR       89
#define SYS_FTRUNCATE     77                                            
#define SYS_ARCH_PRCTL    158
#define SYS_GET_FRAMEBUFFER 500   
#define SYS_PIPE          22                   
#define SYS_PIPE_LEGACY   502                                         
#define SYS_SHM_GET       503
#define SYS_SHM_AT        504
#define SYS_SHM_DETACH    505
#define SYS_WIN_CREATE    600   
#define SYS_WIN_CLOSE     601   
#define SYS_WIN_MOVE      602   
#define SYS_WIN_GET_RECT  603   
#define SYS_INPUT_POLL    604   
#define SYS_KBD_READ_CHAR 605   
#define SYS_WIN_GET_BUFFER 606  /* a1 = win id, a2 = sc_win_buf_t * : the window's private pixel buffer (compositor) -> 0 / -errno */
#define SYS_WIN_PRESENT   607   /* a1 = win id, a2,a3 = x,y, a4,a5 = w,h (client coordinates): copy that part of the buffer to the screen */
#define SYS_KLOG_READ     880   
#define SYS_TRACE_CTL     881   /* a1: 0 = read, 1 = set;  a2: 0/1.  Per-syscall debug trace ([SC] syscall nr=...). Off by default.  -> current state */

/* display control (FexoxDriverDisplay) */
#define SYS_DISPLAY_GET   530   /* a1 = sc_display_info_t *                         -> 0 / -errno */
#define SYS_DISPLAY_SET   531   /* a1 = const sc_display_mode_t *                   -> 0 / -errno */
#define SYS_DISPLAY_WAIT  532   /* a1 = known generation, a2 = timeout ms (0 = poll) -> new generation, 0 = timeout */

/* file-manager helpers */
#define SYS_MOUNT_INFO    534   /* a1 = index, a2 = sc_mount_info_t *               -> 0 / -ENOENT past the end */
#define SYS_IMAGE_LOAD    535   /* a1 = path, a2 = sc_image_req_t *                  -> 0 / -errno */
#define SYS_LAUNCH_ELF    536   /* a1 = path of an .elf: starts it as a new program (like a desktop icon) -> tid / -errno */
#define SYS_DESKTOP_SHORTCUT 537 /* a1 = path of an .elf, a2 = title or 0: puts an icon on the desktop -> 0 queued / 1 already there / -errno */
#define SYS_DISPLAY_MODE_AT 538  /* a1 = index, a2 = uint32_t out[2] (width, height): the resolutions the display offers -> 0 / -ENOENT past the end */
#define SYS_THEME_GET     539    /* a1 = sc_theme_info_t *                            -> 0 / -errno */
#define SYS_THEME_SET     540    /* a1 = theme index                                  -> 0 / -EINVAL */

#define SYS_NET_SOCKET    700
#define SYS_NET_CONNECT   701
#define SYS_NET_SEND      702
#define SYS_NET_RECV      703
#define SYS_NET_CLOSE     704
#define SYS_NET_RESOLVE   705
#define SYS_NET_STATUS    706

#define SC_NET_SOCK_STREAM 1    
#define SC_NET_SOCK_DGRAM  2    

 
#define SYS_PREAD64       17    
#define SYS_PWRITE64      18    
#define SYS_READV         19    
#define SYS_ACCESS        21    
#define SYS_MREMAP        25    
#define SYS_MINCORE       27    
#define SYS_MADVISE       28    
#define SYS_DUP           32    
#define SYS_DUP2          33    
#define SYS_NANOSLEEP     35    
#define SYS_SENDFILE      40    
#define SYS_UNAME         63    
#define SYS_TRUNCATE      76    
#define SYS_GETCWD        79    
#define SYS_GETTIMEOFDAY  96    
#define SYS_SYSINFO       99    
#define SYS_GETDENTS64    217   
#define SYS_CLOCK_GETTIME 228   
#define SYS_GETRANDOM     318   
#define SYS_WRITEV        20                   
#define SYS_WRITEV_LEGACY 506                                         

                                                                             
#define SYS_STAT_FEX      510                                                   
#define SYS_FSTAT_FEX     511
#define SYS_LSTAT         6
#define SYS_POLL          7
#define SYS_RT_SIGACTION  13
#define SYS_RT_SIGPROCMASK 14
#define SYS_IOCTL         16
#define SYS_UMASK         95
#define SYS_GETRLIMIT     97
#define SYS_READLINK      89                                                               
#define SYS_FSYNC         74
#define SYS_FDATASYNC     75
#define SYS_FCHDIR        81
#define SYS_CHMOD         90
#define SYS_FCHMOD        91
#define SYS_CHOWN         92
#define SYS_FCHOWN        93
#define SYS_LCHOWN        94
#define SYS_GETUID        102
#define SYS_GETGID        104
#define SYS_GETEUID       107
#define SYS_GETEGID       108
#define SYS_SETPGID       109
#define SYS_GETPGRP       111
#define SYS_SETSID        112
#define SYS_GETPGID       121
#define SYS_GETSID        124
#define SYS_SIGALTSTACK   131
#define SYS_PRCTL         157
#define SYS_SYNC          162
#define SYS_KILL          62
#define SYS_FUTEX         202
#define SYS_TKILL         200
#define SYS_SET_TID_ADDRESS 218
#define SYS_FADVISE64     221
#define SYS_TGKILL        234
#define SYS_OPENAT        257
#define SYS_MKDIRAT       258
#define SYS_NEWFSTATAT    262
#define SYS_UNLINKAT      263
#define SYS_RENAMEAT      264
#define SYS_READLINKAT    267
#define SYS_FCHMODAT      268
#define SYS_FACCESSAT     269
#define SYS_DUP3          292
#define SYS_PIPE2         293

/* POSIX file API for FexoxHybridFS (links, ownership, times, xattr, statfs, credentials) */
#define SYS_STATX              332
#define SYS_SYNCFS             306
#define SYS_FCHMODAT2          452
#define SYS_FCHOWNAT           260
#define SYS_SYMLINK            88
#define SYS_SYMLINKAT          266
#define SYS_LINK               86
#define SYS_LINKAT             265
#define SYS_MKNOD              133
#define SYS_MKNODAT            259
#define SYS_UTIME              132
#define SYS_UTIMES             235
#define SYS_FUTIMESAT          261
#define SYS_UTIMENSAT          280
#define SYS_STATFS             137
#define SYS_FSTATFS            138
#define SYS_FLOCK              73
#define SYS_SETXATTR           188
#define SYS_LSETXATTR          189
#define SYS_FSETXATTR          190
#define SYS_GETXATTR           191
#define SYS_LGETXATTR          192
#define SYS_FGETXATTR          193
#define SYS_LISTXATTR          194
#define SYS_LLISTXATTR         195
#define SYS_FLISTXATTR         196
#define SYS_REMOVEXATTR        197
#define SYS_LREMOVEXATTR       198
#define SYS_FREMOVEXATTR       199
#define SYS_SETUID             105
#define SYS_SETGID             106
#define SYS_SETREUID           113
#define SYS_SETREGID           114
#define SYS_GETGROUPS          115
#define SYS_SETGROUPS          116
#define SYS_SETRESUID          117
#define SYS_GETRESUID          118
#define SYS_SETRESGID          119
#define SYS_GETRESGID          120
#define SYS_SETFSUID           122
#define SYS_SETFSGID           123
#define SYS_FALLOCATE          285
#define SYS_FHFS_SNAPSHOT      520
/* custom: cmd 1 create, 2 delete, 3 list, 4 mount-readonly (root only) */
#define SYS_PRLIMIT64     302
#define SYS_RENAMEAT2     316
#define SYS_FACCESSAT2    439

#define AT_FDCWD            (-100)
#define AT_SYMLINK_NOFOLLOW 0x100
#define AT_REMOVEDIR        0x200
#define AT_EMPTY_PATH       0x1000

                                                                                    
#define LX_O_EXCL      0x0080
#define LX_O_NONBLOCK  0x0800
#define LX_O_DIRECTORY 0x10000
#define LX_O_CLOEXEC   0x80000

#define SC_S_IFMT   0170000
#define SC_S_IFDIR  0040000
#define SC_S_IFCHR  0020000
#define SC_S_IFREG  0100000
#define SC_S_IFIFO  0010000

                                                                 
typedef struct {
    uint64_t st_dev, st_ino, st_nlink;
    uint32_t st_mode, st_uid, st_gid, __pad0;
    uint64_t st_rdev;
    int64_t  st_size, st_blksize, st_blocks;
    int64_t  st_atime_sec, st_atime_nsec;
    int64_t  st_mtime_sec, st_mtime_nsec;
    int64_t  st_ctime_sec, st_ctime_nsec;
    int64_t  __unused[3];
} sc_kstat_t;

                    
#define SC_TCGETS     0x5401
#define SC_TCSETS     0x5402
#define SC_TCSETSW    0x5403
#define SC_TCSETSF    0x5404
#define SC_TIOCGPGRP  0x540F
#define SC_TIOCSPGRP  0x5410
#define SC_TIOCGWINSZ 0x5413
#define SC_TIOCSWINSZ 0x5414
#define SC_FIONREAD   0x541B
#define SC_FIONBIO    0x5421
#define SC_FIONCLEX   0x5450
#define SC_FIOCLEX    0x5451

          
#define SC_POLLIN   0x001
#define SC_POLLOUT  0x004
#define SC_POLLERR  0x008
#define SC_POLLHUP  0x010
#define SC_POLLNVAL 0x020
typedef struct { int32_t fd; int16_t events; int16_t revents; } sc_pollfd_t;

                                
#define SC_NSIG     65
#define SC_SIGHUP   1
#define SC_SIGINT   2
#define SC_SIGQUIT  3
#define SC_SIGKILL  9
#define SC_SIGUSR1  10
#define SC_SIGSEGV  11
#define SC_SIGUSR2  12
#define SC_SIGPIPE  13
#define SC_SIGALRM  14
#define SC_SIGTERM  15
#define SC_SIGCHLD  17
#define SC_SIGCONT  18
#define SC_SIGSTOP  19
#define SC_SIGURG   23
#define SC_SIGWINCH 28
#define SC_SIG_DFL  0ULL
#define SC_SIG_IGN  1ULL
#define SC_SIG_BLOCK   0
#define SC_SIG_UNBLOCK 1
#define SC_SIG_SETMASK 2
typedef struct { uint64_t handler, flags, restorer, mask; } sc_ksigaction_t;
typedef struct { uint64_t ss_sp; int32_t ss_flags; int32_t pad; uint64_t ss_size; } sc_stack_t;

           
#define SC_FUTEX_WAIT          0
#define SC_FUTEX_WAKE          1
#define SC_FUTEX_REQUEUE       3
#define SC_FUTEX_CMP_REQUEUE   4
#define SC_FUTEX_WAIT_BITSET   9
#define SC_FUTEX_WAKE_BITSET   10

            
#define SC_RLIMIT_CPU    0
#define SC_RLIMIT_DATA   2
#define SC_RLIMIT_STACK  3
#define SC_RLIMIT_NOFILE 7
#define SC_RLIMIT_AS     9
#define SC_RLIM_INFINITY (~0ULL)
typedef struct { uint64_t rlim_cur, rlim_max; } sc_rlimit_t;

                       
#define CLONE_SIGHAND  0x00000800
#define CLONE_VFORK    0x00004000
#define CLONE_SETTLS   0x00080000
#define CLONE_PARENT_SETTID  0x00100000
#define CLONE_CHILD_CLEARTID 0x00200000
#define CLONE_CHILD_SETTID   0x01000000

                                                                              
#define SYS_VFORK         58                                                    
#define SYS_GETRUSAGE     98
#define SYS_TIMES         100
#define SYS_GETPPID       110
#define SYS_SETTIMEOFDAY  164
#define SYS_GETTID        186
#define SYS_TIME          201
#define SYS_CLOCK_SETTIME 227
#define SYS_CLOCK_GETRES  229
#define SYS_CLOCK_NANOSLEEP 230
#define SYS_EXIT_GROUP    231

 


#define EPERM     1    
#define ENOENT    2    
#define ESRCH     3    
#define EINTR     4    
#define EIO       5    
#define EBADF     9    
#define ECHILD    10   
#define EAGAIN    11   
#define ENOMEM    12   
#define EACCES    13   
#define EFAULT    14   
#define EEXIST    17   
#define EXDEV     18   
#define ENOTDIR   20   
#define EISDIR    21   
#define EINVAL    22   
#define ENFILE    23   
#define EMFILE    24   
#define ENOSPC    28   
#define EROFS     30   
#define EPIPE     32   
#define ESPIPE    29   
#define ERANGE    34   
#define ENOSYS    38   
#define ENOTEMPTY 39   
#define EOVERFLOW 75   

 


#define PROT_NONE   0x00
#define PROT_READ   0x01
#define PROT_WRITE  0x02
#define PROT_EXEC   0x04

#define MAP_SHARED    0x01
#define MAP_PRIVATE   0x02
#define MAP_FIXED     0x10
#define MAP_ANON      0x20
#define MAP_ANONYMOUS 0x20
#define MAP_FAILED    ((void *)(uintptr_t)-1)

 


#define CLONE_VM      0x00000100   
#define CLONE_FS      0x00000200   
#define CLONE_FILES   0x00000400   
#define CLONE_THREAD  0x00010000   

 


#define F_DUPFD   0
#define F_GETFD   1
#define F_SETFD   2
#define F_GETFL   3
#define F_SETFL   4
#define FD_CLOEXEC 1

 


#define ARCH_SET_FS 0x1002
#define ARCH_GET_FS 0x1003
#define ARCH_SET_GS 0x1001
#define ARCH_GET_GS 0x1004

 


typedef struct {
    uint8_t  type;        
    uint64_t size;
    uint64_t alloc_size;
    uint32_t ctime;
    uint32_t mtime;
    uint32_t atime;
    uint32_t attr;
    uint32_t cluster;
} sc_stat_t;

 


#define SHM_MAX_REGIONS  32
#define SHM_MAX_NAME     64

typedef struct {
    char     name[SHM_MAX_NAME];
    uint64_t phys_base;     
    uint64_t virt_kernel;   
    uint64_t size;          
    uint32_t pages;         
    uint32_t refcount;      
    bool     valid;
} shm_region_t;

 


#define PIPE_BUF_SIZE  4096
#define PIPE_MAX       64

typedef struct {
    uint8_t  buf[PIPE_BUF_SIZE];
    uint32_t read_pos;
    uint32_t write_pos;
    uint32_t count;        
    bool     valid;
    bool     write_closed;
    bool     read_closed;
    uint8_t  rd_refs;      
    uint8_t  wr_refs;      
} pipe_t;

 




typedef struct {
    uint64_t phys_addr;    
    uint64_t virt_addr;    
    uint32_t width;        
    uint32_t height;       
    uint32_t pitch;        
    uint32_t bpp;          
    uint8_t  mode;         
     





    uint8_t  r_shift, g_shift, b_shift;
} sc_framebuffer_t;

 





typedef struct {
    int32_t  x, y;
    uint32_t w, h;
    uint32_t redraw_gen;
} sc_win_rect_t;

/* Private pixel buffer of a window.  Pixels are in the native framebuffer format (same shifts as SYS_GET_FRAMEBUFFER).
   Draw the client area at (0,0) .. (w,h) of the window; pitch and capacity stay fixed while the window lives. */
typedef struct {
    uint64_t virt_addr;
    uint32_t pitch;          /* bytes per row */
    uint32_t cap_w, cap_h;   /* pixels that fit; the window is never drawn larger than this */
    uint32_t reserved;
} sc_win_buf_t;

/* Display state.  `generation` changes on every resolution / rotation / filter change: an app
   keeps the value it saw, polls SYS_DISPLAY_GET (or sleeps in SYS_DISPLAY_WAIT) and relayouts
   when it changes.  The framebuffer pointer from SYS_GET_FRAMEBUFFER stays valid (fixed pitch,
   the mapping covers `max_w` x `max_h`); only width / height change. */
#define SC_DISPLAY_F_FDD     1u     /* run-time mode changes are available */
#define SC_ROT_0   0
#define SC_ROT_90  1                /* clockwise */
#define SC_ROT_180 2
#define SC_ROT_270 3
#define SC_DISPLAY_KEEP 0xFFFFFFFFu /* sc_display_mode_t field: leave unchanged */
typedef struct {
    uint32_t version;               /* 1 */
    uint32_t generation;
    uint32_t width, height;         /* logical (what apps draw on) */
    uint32_t phys_w, phys_h;        /* real screen */
    uint32_t max_w, max_h;          /* largest logical size */
    uint32_t pitch;                 /* bytes per row of the logical surface (constant) */
    uint32_t rotation;              /* SC_ROT_* */
    uint32_t filter;                /* 0 nearest, 1 bilinear */
    uint32_t fit;                   /* 0 letterbox, 1 stretch */
    uint32_t flags;                 /* SC_DISPLAY_F_* */
    uint32_t reserved[4];
} sc_display_info_t;
typedef struct {
    uint32_t width, height, rotation, filter, fit;      /* SC_DISPLAY_KEEP = unchanged */
} sc_display_mode_t;

typedef struct {
    char     path[128];             /* mount point, e.g. "/" or "/mnt/uda" */
    char     dev[32];               /* block device, e.g. "vdap2" */
    char     fs[16];                /* "fhfs", "fat32" */
    uint64_t dev_bytes;             /* size of the block device */
    uint64_t total_bytes;           /* file system size (FHFS), 0 = unknown */
    uint64_t free_bytes;            /* free space (FHFS), 0 = unknown */
    uint32_t flags;                 /* 1 = read-only */
    uint32_t pad;
} sc_mount_info_t;

/* Decodes a PNG or JPEG into RGBA (8 bit) and shrinks it to fit cap_w x cap_h (never enlarges).
   `pixels` is a user buffer of at least cap_w * cap_h * 4 bytes. */
typedef struct {
    uint64_t pixels;
    uint32_t cap_w, cap_h;
    uint32_t out_w, out_h;
} sc_image_req_t;

/* desktop themes (Settings app): what the kernel offers and which one is active */
typedef struct {
    char     name[24];
    uint32_t taskbar_bg, titlebar_bg, popup_bg, text;      /* 0xRRGGBB, for a small preview */
} sc_theme_entry_t;
typedef struct {
    uint32_t count, current;                               /* count <= 8 */
    sc_theme_entry_t t[8];
} sc_theme_info_t;

 








typedef struct {
    int32_t x, y;
    uint8_t buttons;
} sc_input_t;

 



 
typedef struct { int64_t tv_sec; int64_t tv_nsec; } sc_timespec_t;
 
typedef struct { int64_t tv_sec; int64_t tv_usec; } sc_timeval_t;

 
#define SC_CLOCK_REALTIME            0    
#define SC_CLOCK_MONOTONIC           1
#define SC_CLOCK_PROCESS_CPUTIME_ID  2    
#define SC_CLOCK_THREAD_CPUTIME_ID   3
#define SC_CLOCK_MONOTONIC_RAW       4
#define SC_CLOCK_BOOTTIME            7

#define SC_TIMER_ABSTIME             1                              
#define SC_WNOHANG                   1                      
#define SC_TICKS_PER_SEC             100                                           

#define SC_RUSAGE_SELF       0
#define SC_RUSAGE_CHILDREN   (-1)
#define SC_RUSAGE_THREAD     1

             
typedef struct { int64_t tms_utime, tms_stime, tms_cutime, tms_cstime; } sc_tms_t;

                                                                                
typedef struct {
    sc_timeval_t ru_utime;
    sc_timeval_t ru_stime;
    int64_t ru_maxrss, ru_ixrss, ru_idrss, ru_isrss, ru_minflt, ru_majflt, ru_nswap;
    int64_t ru_inblock, ru_oublock, ru_msgsnd, ru_msgrcv, ru_nsignals, ru_nvcsw, ru_nivcsw;
} sc_rusage_t;

 
#define SC_UTS_LEN 65
typedef struct {
    char sysname[SC_UTS_LEN];
    char nodename[SC_UTS_LEN];
    char release[SC_UTS_LEN];
    char version[SC_UTS_LEN];
    char machine[SC_UTS_LEN];
    char domainname[SC_UTS_LEN];
} sc_utsname_t;

 
typedef struct { uint64_t iov_base; uint64_t iov_len; } sc_iovec_t;
#define SC_IOV_MAX 1024

 
typedef struct {
    int64_t  uptime;
    uint64_t loads[3];
    uint64_t totalram, freeram, sharedram, bufferram, totalswap, freeswap;
    uint16_t procs;
    uint16_t pad;
    uint32_t pad2;
    uint64_t totalhigh, freehigh;
    uint32_t mem_unit;
    uint32_t pad3;
} sc_sysinfo_t;

 
#define MREMAP_MAYMOVE  1
#define MREMAP_FIXED    2    

 
#define MADV_NORMAL      0
#define MADV_RANDOM      1
#define MADV_SEQUENTIAL  2
#define MADV_WILLNEED    3
#define MADV_DONTNEED    4    
#define MADV_FREE        8
#define MADV_DONTFORK    10
#define MADV_DOFORK      11
#define MADV_HUGEPAGE    14
#define MADV_NOHUGEPAGE  15

 
#define SC_F_OK 0
#define SC_X_OK 1
#define SC_W_OK 2
#define SC_R_OK 4

 
#define GRND_NONBLOCK 1
#define GRND_RANDOM   2
#define GRND_INSECURE 4

 
#define SC_DT_UNKNOWN 0
#define SC_DT_DIR     4
#define SC_DT_REG     8
 


void syscall_init(void);

 




int64_t syscall_dispatch(uint64_t nr,
                         uint64_t a1, uint64_t a2, uint64_t a3,
                         uint64_t a4, uint64_t a5, uint64_t a6);

 




bool syscall_validate_ptr(const void *ptr, size_t size);

#endif  
