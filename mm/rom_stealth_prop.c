#include <linux/kernel.h>
#include <linux/cred.h>
#include <linux/fs.h>
#include <linux/dcache.h>
#include <linux/mm.h>
#include <linux/pagemap.h>
#include <linux/highmem.h>
#include <linux/shmem_fs.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/mutex.h>
#include <linux/spinlock.h>
#include <linux/jiffies.h>
#include <linux/string.h>
#include <linux/rom_stealth.h>

#define RS_MAX_UIDS       128
#define RS_MAX_PA_SIZE    (128U * 1024U)
#define RS_PA_HDR_SIZE    128U
#define RS_PA_MAGIC       0x504f5250U
#define RS_PROP_VALUE_MAX 92U
#define RS_PROP_LONG_FLAG (1U << 16)

struct rs_prop_area {
	u32 bytes_used;
	u32 serial;
	u32 magic;
	u32 version;
	u32 reserved[28];
	u8  data[];
};

struct rs_prop_bt {
	u32 namelen;
	u32 prop;
	u32 left;
	u32 right;
	u32 children;
	char name[];
};

struct rs_prop_info {
	u32 serial;
	char value[RS_PROP_VALUE_MAX];
	char name[];
};

static DEFINE_SPINLOCK(rs_uid_lock);
/* Hide Dev/ADB UIDs */
static u32 rs_app_uids[RS_MAX_UIDS];
static u32 rs_app_count;
static u32 rs_iso_uids[RS_MAX_UIDS];
static u32 rs_iso_count;
static u32 rs_iso_head;
static bool rs_global_hide_dev;

/* Hide App List caller UIDs & hidden target package UIDs */
static u32 rs_al_caller_uids[RS_MAX_UIDS];
static u32 rs_al_caller_count;
static u32 rs_al_iso_uids[RS_MAX_UIDS];
static u32 rs_al_iso_count;
static u32 rs_al_iso_head;
static u32 rs_hidden_pkg_uids[RS_MAX_UIDS];
static u32 rs_hidden_pkg_count;

static void rs_add_unique(u32 *arr, u32 *cnt, u32 val)
{
	u32 i;
	for (i = 0; i < *cnt; i++) {
		if (arr[i] == val)
			return;
	}
	if (*cnt < RS_MAX_UIDS)
		arr[(*cnt)++] = val;
}

static void rs_add_ring(u32 *arr, u32 *cnt, u32 *head, u32 val)
{
	u32 i;
	for (i = 0; i < *cnt; i++) {
		if (arr[i] == val)
			return;
	}
	if (*cnt < RS_MAX_UIDS) {
		arr[(*cnt)++] = val;
	} else {
		arr[*head] = val;
		*head = (*head + 1U) % RS_MAX_UIDS;
	}
}

long rom_stealth_dev_prctl(unsigned long cmd, unsigned long arg)
{
	unsigned long flags;
	u32 appid = (u32)arg % 100000U;

	spin_lock_irqsave(&rs_uid_lock, flags);
	switch (cmd) {
	case ROM_STEALTH_CMD_CLEAR:
		rs_app_count = 0;
		rs_iso_count = 0;
		rs_iso_head = 0;
		break;
	case ROM_STEALTH_CMD_ADD_APP:
		if (appid >= 10000U)
			rs_add_unique(rs_app_uids, &rs_app_count, appid);
		break;
	case ROM_STEALTH_CMD_ADD_ISO:
		if (appid >= 90000U)
			rs_add_ring(rs_iso_uids, &rs_iso_count, &rs_iso_head, appid);
		break;
	case ROM_STEALTH_CMD_SET_GLOBAL:
		rs_global_hide_dev = (arg != 0);
		break;
	case ROM_STEALTH_CMD_CLEAR_APPLIST:
		rs_al_caller_count = 0;
		rs_al_iso_count = 0;
		rs_al_iso_head = 0;
		rs_hidden_pkg_count = 0;
		break;
	case ROM_STEALTH_CMD_ADD_APPLIST_APP:
		if (appid >= 10000U)
			rs_add_unique(rs_al_caller_uids, &rs_al_caller_count, appid);
		break;
	case ROM_STEALTH_CMD_ADD_APPLIST_ISO:
		if (appid >= 90000U)
			rs_add_ring(rs_al_iso_uids, &rs_al_iso_count, &rs_al_iso_head, appid);
		break;
	case ROM_STEALTH_CMD_ADD_HIDDEN_UID:
		if (appid >= 10000U)
			rs_add_unique(rs_hidden_pkg_uids, &rs_hidden_pkg_count, appid);
		break;
	default:
		spin_unlock_irqrestore(&rs_uid_lock, flags);
		return -EINVAL;
	}
	spin_unlock_irqrestore(&rs_uid_lock, flags);
	return 0;
}

bool rom_stealth_is_hide_dev_current(void)
{
	u32 appid = from_kuid_munged(current_user_ns(), current_uid()) % 100000U;
	unsigned long flags;
	u32 i;
	bool hit = false;

	if (appid < 10000U)
		return false;

	if (READ_ONCE(rs_global_hide_dev))
		return true;

	if (READ_ONCE(rs_app_count) == 0 && READ_ONCE(rs_iso_count) == 0)
		return false;

	spin_lock_irqsave(&rs_uid_lock, flags);
	for (i = 0; i < rs_app_count; i++) {
		if (rs_app_uids[i] == appid) {
			hit = true;
			goto out;
		}
	}
	if (appid >= 90000U) {
		for (i = 0; i < rs_iso_count; i++) {
			if (rs_iso_uids[i] == appid) {
				hit = true;
				goto out;
			}
		}
	}
out:
	spin_unlock_irqrestore(&rs_uid_lock, flags);
	return hit;
}

bool rom_stealth_is_hide_applist_current(void)
{
	u32 appid = from_kuid_munged(current_user_ns(), current_uid()) % 100000U;
	unsigned long flags;
	u32 i;
	bool hit = false;

	if (appid < 10000U)
		return false;

	if (READ_ONCE(rs_al_caller_count) == 0 && READ_ONCE(rs_al_iso_count) == 0)
		return false;

	spin_lock_irqsave(&rs_uid_lock, flags);
	for (i = 0; i < rs_al_caller_count; i++) {
		if (rs_al_caller_uids[i] == appid) {
			hit = true;
			goto out;
		}
	}
	if (appid >= 90000U) {
		for (i = 0; i < rs_al_iso_count; i++) {
			if (rs_al_iso_uids[i] == appid) {
				hit = true;
				goto out;
			}
		}
	}
out:
	spin_unlock_irqrestore(&rs_uid_lock, flags);
	return hit;
}

bool rom_stealth_is_hidden_pkg_appid(u32 appid)
{
	unsigned long flags;
	u32 i;
	bool hit = false;

	if (appid < 10000U || READ_ONCE(rs_hidden_pkg_count) == 0)
		return false;

	spin_lock_irqsave(&rs_uid_lock, flags);
	for (i = 0; i < rs_hidden_pkg_count; i++) {
		if (rs_hidden_pkg_uids[i] == appid) {
			hit = true;
			break;
		}
	}
	spin_unlock_irqrestore(&rs_uid_lock, flags);
	return hit;
}

static const char * const rs_hidden_sdcard_dirs[] = {
	"MT2",
	"TWRP",
	"Fox",
	"OrangeFox",
	"KernelSU",
	"Magisk",
	"LSPosed",
	"BakaSU",
	"SukiSU",
	"APatch",
	"LuckyPatcher",
	"SwiftBackup",
	"TitaniumBackup",
};

static bool rs_is_storage_root_parent(const struct dentry *parent, const struct super_block *sb)
{
	if (!parent)
		return false;
	if (sb && parent == sb->s_root)
		return true;
	if (parent->d_name.len == 1 && parent->d_name.name[0] == '0')
		return true;
	if (strcmp(parent->d_name.name, "legacy") == 0 ||
	    strcmp(parent->d_name.name, "emulated") == 0 ||
	    strcmp(parent->d_name.name, "primary") == 0)
		return true;
	return false;
}

static bool rs_is_hidden_sdcard_dir_inode(struct inode *inode)
{
	struct dentry *d;
	bool hit = false;
	size_t i;

	if (!S_ISDIR(inode->i_mode))
		return false;

	spin_lock(&inode->i_lock);
	hlist_for_each_entry(d, &inode->i_dentry, d_u.d_alias) {
		if (d->d_name.len < 3 || d->d_name.len > 15)
			continue;
		for (i = 0; i < ARRAY_SIZE(rs_hidden_sdcard_dirs); i++) {
			if (strcmp(d->d_name.name, rs_hidden_sdcard_dirs[i]) == 0 &&
			    rs_is_storage_root_parent(d->d_parent, d->d_sb)) {
				hit = true;
				break;
			}
		}
		if (hit)
			break;
	}
	spin_unlock(&inode->i_lock);
	return hit;
}

static bool rs_is_custom_rom_dir_inode(struct inode *inode)
{
	struct dentry *d;
	bool hit = false;

	if (!S_ISDIR(inode->i_mode))
		return false;

	spin_lock(&inode->i_lock);
	hlist_for_each_entry(d, &inode->i_dentry, d_u.d_alias) {
		if (d->d_name.len == 7 &&
		    memcmp(d->d_name.name, "addon.d", 7) == 0 &&
		    d->d_parent &&
		    (strcmp(d->d_parent->d_name.name, "system") == 0 ||
		     (d->d_sb && d->d_parent == d->d_sb->s_root))) {
			hit = true;
			break;
		}
	}
	spin_unlock(&inode->i_lock);
	return hit;
}

bool rom_stealth_is_hidden_app_inode(struct inode *inode)
{
	u32 cur_appid, ino_appid;
	bool hide_al, hide_dev;

	if (!inode)
		return false;
	hide_al = rom_stealth_is_hide_applist_current();
	hide_dev = rom_stealth_is_hide_dev_current();
	if (!hide_al && !hide_dev)
		return false;

	ino_appid = from_kuid_munged(current_user_ns(), inode->i_uid) % 100000U;
	if (hide_al) {
		cur_appid = from_kuid_munged(current_user_ns(), current_uid()) % 100000U;
		if (ino_appid >= 10000U && ino_appid != cur_appid &&
		    READ_ONCE(rs_hidden_pkg_count) > 0 &&
		    rom_stealth_is_hidden_pkg_appid(ino_appid))
			return true;

		if (ino_appid < 10000U && rs_is_hidden_sdcard_dir_inode(inode))
			return true;
	}

	if (ino_appid < 10000U && rs_is_custom_rom_dir_inode(inode))
		return true;

	return false;
}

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

struct rs_prop_slot {
	const char *ctx_name;
	bool all_user_apps;
	struct mutex lock;
	struct file *shadow_file;
	u8 *buf;
	u32 last_bytes_used;
	u32 last_serial;
	unsigned long last_sync;
	bool synced_once;
};

static struct rs_prop_slot rs_slots[] = {
	{ .ctx_name = "u:object_r:system_prop:s0",       .all_user_apps = false, .lock = __MUTEX_INITIALIZER(rs_slots[0].lock) },
	{ .ctx_name = "u:object_r:system_radio_prop:s0", .all_user_apps = false, .lock = __MUTEX_INITIALIZER(rs_slots[1].lock) },
	{ .ctx_name = "u:object_r:ffs_prop:s0",          .all_user_apps = false, .lock = __MUTEX_INITIALIZER(rs_slots[2].lock) },
	{ .ctx_name = "u:object_r:default_prop:s0",      .all_user_apps = false, .lock = __MUTEX_INITIALIZER(rs_slots[3].lock) },
	{ .ctx_name = "u:object_r:vold_prop:s0",         .all_user_apps = true,  .lock = __MUTEX_INITIALIZER(rs_slots[4].lock) },
};

static int rs_find_slot(struct file *file)
{
	struct dentry *dentry, *parent;
	int i;

	if (!file)
		return -1;
	dentry = file->f_path.dentry;
	if (!dentry)
		return -1;
	parent = dentry->d_parent;
	if (!parent || parent == dentry)
		return -1;
	if (parent->d_name.len != 14 ||
	    memcmp(parent->d_name.name, "__properties__", 14) != 0)
		return -1;

	for (i = 0; i < ARRAY_SIZE(rs_slots); i++) {
		if (strcmp(dentry->d_name.name, rs_slots[i].ctx_name) == 0)
			return i;
	}
	return -1;
}

bool rom_stealth_is_prop_file_candidate(struct file *file)
{
	return rs_find_slot(file) >= 0;
}

bool rom_stealth_should_shadow_prop_file(struct file *file)
{
	int idx = rs_find_slot(file);
	u32 appid;

	if (idx < 0)
		return false;
	appid = from_kuid_munged(current_user_ns(), current_uid()) % 100000U;
	if (appid < 10000U)
		return false;
	if (rs_slots[idx].all_user_apps)
		return true;
	return rom_stealth_is_hide_dev_current();
}

static const char *rs_lookup_clean_value(const char *name)
{
	if (strcmp(name, "persist.sys.usb.config") == 0 ||
	    strcmp(name, "sys.usb.config") == 0 ||
	    strcmp(name, "sys.usb.state") == 0)
		return "mtp";
	if (strcmp(name, "sys.usb.ffs.ready") == 0)
		return "0";
	if (strcmp(name, "init.svc.adbd") == 0 ||
	    strcmp(name, "init.svc.adb_root") == 0)
		return "stopped";
	if (strcmp(name, "dev.usbsetting.embedded") == 0)
		return "off";
	if (strcmp(name, "sys.oem_unlock_allowed") == 0)
		return "0";
	if (strcmp(name, "ro.crypto.state") == 0)
		return "encrypted";
	return NULL;
}

static void rs_sanitize_prop_area(u8 *buf, size_t size)
{
	struct rs_prop_area *pa = (struct rs_prop_area *)buf;
	u32 data_cap, used;
	u32 stack[128];
	int sp = 0;
	int visited = 0;

	if (size <= RS_PA_HDR_SIZE + sizeof(struct rs_prop_bt))
		return;
	if (pa->magic != RS_PA_MAGIC)
		return;

	data_cap = (u32)(size - RS_PA_HDR_SIZE);
	used = pa->bytes_used;
	if (used < sizeof(struct rs_prop_bt) || used > data_cap)
		used = data_cap;

	stack[sp++] = 0;
	while (sp > 0 && visited < 4096) {
		u32 off = stack[--sp];
		struct rs_prop_bt *bt;

		visited++;
		if (off > used - sizeof(struct rs_prop_bt))
			continue;
		bt = (struct rs_prop_bt *)(pa->data + off);

		if (bt->left && sp < ARRAY_SIZE(stack))
			stack[sp++] = bt->left;
		if (bt->right && sp < ARRAY_SIZE(stack))
			stack[sp++] = bt->right;
		if (bt->children && sp < ARRAY_SIZE(stack))
			stack[sp++] = bt->children;

		if (bt->prop && bt->prop <= used - sizeof(struct rs_prop_info) - 2U) {
			struct rs_prop_info *pi = (struct rs_prop_info *)(pa->data + bt->prop);
			u32 max_nlen = used - bt->prop - (u32)sizeof(struct rs_prop_info);
			size_t nlen;
			const char *clean;

			if (pi->serial & RS_PROP_LONG_FLAG)
				continue;
			nlen = strnlen(pi->name, max_nlen);
			if (nlen == 0 || nlen >= max_nlen)
				continue;

			clean = rs_lookup_clean_value(pi->name);
			if (clean) {
				u32 vlen = (u32)strlen(clean);
				if (vlen < RS_PROP_VALUE_MAX) {
					memset(pi->value, 0, RS_PROP_VALUE_MAX);
					memcpy(pi->value, clean, vlen);
					pi->serial = (vlen << 24);
				}
			}
		}
	}
}

struct inode *rom_stealth_get_prop_shadow_inode(struct file *real_file)
{
	int idx = rs_find_slot(real_file);
	struct rs_prop_slot *slot;
	struct inode *real_inode, *shadow_inode;
	loff_t real_size;
	pgoff_t nr_pages, p;
	u32 cur_used = 0, cur_serial = 0;
	bool need_sync = false;
	struct page *hdr_page = NULL;

	if (idx < 0)
		return NULL;

	slot = &rs_slots[idx];
	real_inode = file_inode(real_file);
	real_size = i_size_read(real_inode);
	if (real_size <= 0 || real_size > RS_MAX_PA_SIZE)
		return NULL;

	mutex_lock(&slot->lock);

	if (!slot->shadow_file) {
		struct file *sf = shmem_file_setup("rom_stealth_prop", RS_MAX_PA_SIZE, 0);
		if (IS_ERR(sf)) {
			mutex_unlock(&slot->lock);
			return NULL;
		}
		mapping_set_unevictable(file_inode(sf)->i_mapping);
		slot->shadow_file = sf;
	}
	if (!slot->buf) {
		slot->buf = vmalloc(RS_MAX_PA_SIZE);
		if (!slot->buf) {
			mutex_unlock(&slot->lock);
			return NULL;
		}
	}

	shadow_inode = file_inode(slot->shadow_file);

	if (!slot->synced_once || time_after(jiffies, slot->last_sync + HZ / 2)) {
		need_sync = true;
	} else {
		if (shmem_stealth_getpage(real_inode, 0, &hdr_page, false) == 0 && hdr_page) {
			struct rs_prop_area *pa0 = kmap_atomic(hdr_page);
			cur_used = pa0->bytes_used;
			cur_serial = pa0->serial;
			kunmap_atomic(pa0);
			unlock_page(hdr_page);
			page_cache_release(hdr_page);
			if (cur_used != slot->last_bytes_used || cur_serial != slot->last_serial)
				need_sync = true;
		}
	}

	if (need_sync) {
		nr_pages = (pgoff_t)((real_size + PAGE_SIZE - 1) >> PAGE_SHIFT);
		if (nr_pages > (RS_MAX_PA_SIZE >> PAGE_SHIFT))
			nr_pages = RS_MAX_PA_SIZE >> PAGE_SHIFT;

		for (p = 0; p < nr_pages; p++) {
			struct page *rpage = NULL;
			int err = shmem_stealth_getpage(real_inode, p, &rpage, false);
			if (err == 0 && rpage) {
				void *kaddr = kmap_atomic(rpage);
				memcpy(slot->buf + (p << PAGE_SHIFT), kaddr, PAGE_SIZE);
				kunmap_atomic(kaddr);
				unlock_page(rpage);
				page_cache_release(rpage);
			} else {
				memset(slot->buf + (p << PAGE_SHIFT), 0, PAGE_SIZE);
			}
		}

		slot->last_bytes_used = ((struct rs_prop_area *)slot->buf)->bytes_used;
		slot->last_serial = ((struct rs_prop_area *)slot->buf)->serial;

		rs_sanitize_prop_area(slot->buf, (size_t)real_size);

		for (p = 0; p < nr_pages; p++) {
			struct page *spage = NULL;
			int err = shmem_stealth_getpage(shadow_inode, p, &spage, true);
			if (err == 0 && spage) {
				void *kaddr = kmap_atomic(spage);
				memcpy(kaddr, slot->buf + (p << PAGE_SHIFT), PAGE_SIZE);
				kunmap_atomic(kaddr);
				SetPageUptodate(spage);
				set_page_dirty(spage);
				unlock_page(spage);
				page_cache_release(spage);
			}
		}

		i_size_write(shadow_inode, real_size);
		slot->last_sync = jiffies;
		slot->synced_once = true;
	}

	mutex_unlock(&slot->lock);
	return shadow_inode;
}
