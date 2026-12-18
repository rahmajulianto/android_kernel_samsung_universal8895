#ifndef _LINUX_ROM_STEALTH_H
#define _LINUX_ROM_STEALTH_H

#include <linux/types.h>

struct file;
struct inode;
struct page;

#define ROM_STEALTH_PRCTL_OPT            0x52535444 /* 'RSTD' */
#define ROM_STEALTH_CMD_CLEAR            0UL
#define ROM_STEALTH_CMD_ADD_APP          1UL
#define ROM_STEALTH_CMD_ADD_ISO          2UL
#define ROM_STEALTH_CMD_SET_GLOBAL       3UL
#define ROM_STEALTH_CMD_CLEAR_APPLIST    10UL
#define ROM_STEALTH_CMD_ADD_APPLIST_APP  11UL
#define ROM_STEALTH_CMD_ADD_APPLIST_ISO  12UL
#define ROM_STEALTH_CMD_ADD_HIDDEN_UID   13UL

long rom_stealth_dev_prctl(unsigned long cmd, unsigned long arg);
bool rom_stealth_is_hide_dev_current(void);
bool rom_stealth_is_hide_applist_current(void);
bool rom_stealth_is_hidden_pkg_appid(u32 appid);
bool rom_stealth_is_hidden_app_inode(struct inode *inode);
bool rom_stealth_is_hidden_map_file(struct file *file);
bool rom_stealth_is_prop_file_candidate(struct file *file);
bool rom_stealth_should_shadow_prop_file(struct file *file);
struct inode *rom_stealth_get_prop_shadow_inode(struct file *real_file);
int shmem_stealth_getpage(struct inode *inode, pgoff_t index,
			  struct page **pagep, bool write);

#endif /* _LINUX_ROM_STEALTH_H */
