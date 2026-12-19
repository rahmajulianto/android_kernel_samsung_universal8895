#include <linux/cred.h>
#include <linux/dcache.h>
#include <linux/fs.h>
#include <linux/rcupdate.h>
#include <linux/rom_stealth.h>
#include <linux/string.h>

bool rom_stealth_is_hidden_map_file(struct file *file)
{
	u32 appid;
	struct dentry *d, *parent;
	int depth;
	bool hit = false;

	if (!file)
		return false;
	appid = from_kuid_munged(current_user_ns(), current_uid()) % 100000U;
	if (appid < 10000U)
		return false;

	rcu_read_lock();
	d = file->f_path.dentry;
	for (depth = 0; d && depth < 16; depth++) {
		parent = READ_ONCE(d->d_parent);
		if (d->d_name.len == 3 &&
		    d->d_name.name &&
		    memcmp(d->d_name.name, "adb", 3) == 0 &&
		    parent &&
		    ((d->d_sb && parent == d->d_sb->s_root) ||
		     (parent->d_name.len == 4 && parent->d_name.name &&
		      memcmp(parent->d_name.name, "data", 4) == 0))) {
			hit = true;
			break;
		}
		if (!parent || parent == d)
			break;
		d = parent;
	}
	rcu_read_unlock();
	return hit;
}
