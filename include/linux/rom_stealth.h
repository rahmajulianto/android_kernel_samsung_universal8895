#ifndef _LINUX_ROM_STEALTH_H
#define _LINUX_ROM_STEALTH_H

#include <linux/types.h>

struct file;

bool rom_stealth_is_hidden_map_file(struct file *file);
bool rom_stealth_ext4_loop_visible(const char *dev_name);

#endif /* _LINUX_ROM_STEALTH_H */
