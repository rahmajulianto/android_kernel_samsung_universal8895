/* KInjector ioctl ABI, shared between the module and the userspace injector.
 * pid == 0 means the caller everywhere. */
#ifndef _KINJECTOR_UAPI_H
#define _KINJECTOR_UAPI_H

#include <linux/types.h>
#include <linux/ioctl.h>

#define KINJECTOR_IOC_MAGIC  'A'

/* KINJECTOR_MEMORY -- target-process memory operations. */

#define KINJECTOR_PROT_READ  0x1
#define KINJECTOR_PROT_WRITE 0x2
#define KINJECTOR_PROT_EXEC  0x4
#define KINJECTOR_PROT_MASK  (KINJECTOR_PROT_READ | KINJECTOR_PROT_WRITE | KINJECTOR_PROT_EXEC)

struct kinjector_memory_alloc {
	__s32 pid;
	__u32 prot;       /* KINJECTOR_PROT_* mask */
	__u64 size;       /* bytes, page-aligned */
	__u64 hint_addr;  /* 0 = anywhere; otherwise the required exact VA */
	__u64 addr;       /* out: VA inside the target */
	__u64 handle;     /* out: opaque id for FREE / DETACH */
};

struct kinjector_memory_handle {
	__u64 handle;     /* in: id from kinjector_memory_alloc.handle */
};

struct kinjector_memory_io {
	__s32 pid;
	__u32 _pad;
	__u64 addr;       /* address in the target */
	__u64 buf;        /* userspace buffer in the caller */
	__u64 len;        /* bytes */
	__u64 done;       /* out: bytes actually transferred */
};

struct kinjector_memory_protect {
	__s32 pid;
	__u32 prot;       /* KINJECTOR_PROT_* mask */
	__u64 addr;
	__u64 len;
};

#define KINJECTOR_IOC_MEMORY_ALLOC   _IOWR(KINJECTOR_IOC_MAGIC, 0x10, struct kinjector_memory_alloc)
#define KINJECTOR_IOC_MEMORY_FREE    _IOW (KINJECTOR_IOC_MAGIC, 0x11, struct kinjector_memory_handle)
#define KINJECTOR_IOC_MEMORY_DETACH  _IOW (KINJECTOR_IOC_MAGIC, 0x12, struct kinjector_memory_handle)
#define KINJECTOR_IOC_MEMORY_READ    _IOWR(KINJECTOR_IOC_MAGIC, 0x20, struct kinjector_memory_io)
#define KINJECTOR_IOC_MEMORY_WRITE   _IOWR(KINJECTOR_IOC_MAGIC, 0x21, struct kinjector_memory_io)
#define KINJECTOR_IOC_MEMORY_PROTECT _IOW (KINJECTOR_IOC_MAGIC, 0x22, struct kinjector_memory_protect)

/* KINJECTOR_MAPS -- visibility of a target's /proc/<pid>/maps and friends. */

/* Mask the VMA to ---p in maps and block non-root introspection via
 * /proc/<pid>/{mem,smaps,pagemap}, process_vm_readv/writev and mincore.
 * Page-table perms are untouched, so the target keeps running. Flag clear
 * shows real perms + name. New allocations default to this flag set. */
#define KINJECTOR_MAPS_HIDE_FROM_MEMORY  0x1

struct kinjector_maps_set_attrs {
	__s32 pid;        /* target pid (0 = caller) */
	__u32 flags;      /* KINJECTOR_MAPS_* bitmap */
	__u64 addr;       /* any byte of the target-side allocation */
	__u64 name_addr;  /* user-pointer to path string, 0 = clear */
	__u32 name_len;   /* bytes of name (excluding NUL); <= 4095 */
	__u32 _pad;
};

struct kinjector_maps_set_process_flags {
	__s32 pid;        /* target pid (0 = caller) */
	__u32 flags;      /* KINJECTOR_PROC_* mask. Replaces existing flags. */
};

/* Mask every WX anonymous mapping to ---p in maps; page-table perms
 * unchanged, so JIT / codegen pages keep working. */
#define KINJECTOR_PROC_HIDE_RWX_ANON  0x1

#define KINJECTOR_IOC_MAPS_SET_ATTRS \
	_IOW(KINJECTOR_IOC_MAGIC, 0x30, struct kinjector_maps_set_attrs)
#define KINJECTOR_IOC_MAPS_SET_PROCESS_FLAGS \
	_IOW(KINJECTOR_IOC_MAGIC, 0x31, struct kinjector_maps_set_process_flags)

/* KINJECTOR_HIDE -- hide paths/modules/ports from non-root listings/lookups.
 * All hooks short-circuit for root. */

#define KINJECTOR_HIDE_KIND_PATH      0
#define KINJECTOR_HIDE_KIND_MODULE    1
#define KINJECTOR_HIDE_KIND_TCP_PORT  2
#define KINJECTOR_HIDE_KIND_UDP_PORT  3

#define KINJECTOR_HIDE_NAME_MAX  256

struct kinjector_hide_target {
	__u32 kind;                      /* KINJECTOR_HIDE_KIND_* */
	__u32 port;                      /* TCP_PORT / UDP_PORT */
	__u8  name[KINJECTOR_HIDE_NAME_MAX]; /* PATH / MODULE; NUL-terminated */
};

#define KINJECTOR_IOC_HIDE_ADD     _IOW(KINJECTOR_IOC_MAGIC, 0x40, struct kinjector_hide_target)
#define KINJECTOR_IOC_HIDE_REMOVE  _IOW(KINJECTOR_IOC_MAGIC, 0x41, struct kinjector_hide_target)

/* KINJECTOR_TASK_WORK -- queue a task_work callback in a target thread. On its
 * next return-to-userspace the callback optionally snapshots pt_regs, then
 * sets x0 = arg0 and pc = pc. No userspace artifacts, no signal. */

struct kinjector_task_work {
	__s32 pid;
	__u32 _pad;
	__u64 pc;                 /* target VA the hijacked thread jumps to */
	__u64 arg0;               /* value loaded into x0 before the jump */
	__u64 saved_state_addr;   /* target VA for pt_regs snapshot, or 0 to skip */
};

#define KINJECTOR_IOC_ADD_TASK_WORK \
	_IOW(KINJECTOR_IOC_MAGIC, 0x70, struct kinjector_task_work)

#endif /* _KINJECTOR_UAPI_H */
