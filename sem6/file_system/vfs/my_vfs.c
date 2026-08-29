#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>

#include <asm/atomic.h>
#include <asm/uaccess.h>
#include <linux/slab.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ilchenko Eva");

#define MYFS_MAGIC_NUMBER 0x13131313
#define SLAB_NAME "myfs_cache"

static void **cache_mem_area = NULL;
struct kmem_cache *cache = NULL;

static struct myfs_inode
{
    int i_mode;
    unsigned long i_ino;
} myfs_inode;

static struct inode *myfs_make_inode(struct super_block *sb, int mode)
{
    struct inode *ret = new_inode(sb);
    if (ret)
    {
        inode_init_owner(&nop_mnt_idmap, ret, NULL, mode);
        ret->i_size = PAGE_SIZE;
        simple_inode_init_ts(ret);
        ret->i_private = &myfs_inode;
        ret->i_ino = 1;
    }
    printk(KERN_INFO "--- myfs: struct inode created\n");
    return ret;
}

static void myfs_put_super(struct super_block *sb)
{
    printk(KERN_INFO "--- myfs: super block destroyed\n");
}

static struct super_operations const myfs_super_ops = {
    .put_super = myfs_put_super,
    .statfs = simple_statfs,
    .drop_inode = generic_delete_inode
};

static int myfs_fill_sb(struct super_block *sb, void *data, int silent)
{
    struct inode *root = NULL;
    sb->s_blocksize = PAGE_SIZE;
    sb->s_blocksize_bits = PAGE_SHIFT;
    sb->s_magic = MYFS_MAGIC_NUMBER;
    sb->s_op = &myfs_super_ops;
    root = myfs_make_inode(sb, S_IFDIR | 0755);
    if (!root)
    {
        printk(KERN_ERR "--- myfs: myfs_make_inode error\n");
        return -ENOMEM;
    }
    root->i_op = &simple_dir_inode_operations;
    root->i_fop = &simple_dir_operations;

    sb->s_root = d_make_root(root);
    if (sb->s_root == NULL)
    {
        printk(KERN_ERR "--- myfs: d_make_root error\n");
        iput(root);
        return -ENOMEM;
    }
    else
        printk(KERN_INFO "--- myfs: VFS root created\n");
    printk(KERN_INFO "--- myfs: super_block init");
    return 0;
}

static struct dentry *myfs_mount(struct file_system_type *type, int flags, const char *dev, void *data)
{
    struct dentry *const entry = mount_nodev(type, flags, data, myfs_fill_sb);
    if (IS_ERR(entry))
        printk(KERN_ERR "--- myfs: mounting failed\n");
    else
        printk(KERN_INFO "--- myfs: mounted\n");
    return entry;
}

static void func_init(void *p)
{
    *(int *)p = (int)p;
}

static struct file_system_type myfs_type = {
    .owner   = THIS_MODULE,
    .name    = "myfs",
    .mount   = myfs_mount, 
    .kill_sb = kill_litter_super
};

static int __init myfs_init(void)
{
    int ret = register_filesystem(&myfs_type);
    if (ret)
    {
        printk(KERN_ERR "--- myfs: register_filesystem error\n");
        return ret;
    }
    if ((cache_mem_area = (void **)kmalloc(sizeof(void *), GFP_KERNEL)) == NULL)
    {
        printk(KERN_ERR "--- myfs: cache_mem_area error\n");
        return -ENOMEM;
    }
    if ((cache = kmem_cache_create(SLAB_NAME, sizeof(void *), 0, SLAB_HWCACHE_ALIGN, func_init)) == NULL)
    {
        printk(KERN_ERR "--- myfs: kmem_cache_create error\n");
        kfree(cache_mem_area);
        return -ENOMEM;
    }
    if (((*cache_mem_area) = kmem_cache_alloc(cache, GFP_KERNEL)) == NULL)
    {
        printk(KERN_ERR "--- myfs: kmem_cache_alloc error\n");
        kmem_cache_destroy(cache);
        kfree(cache_mem_area);
        return -ENOMEM;
    }
    printk(KERN_INFO "--- myfs: loaded\n");
    return 0;
}


static void __exit myfs_exit(void)
{
    kmem_cache_free(cache, *cache_mem_area);
    kmem_cache_destroy(cache);
    kfree(cache_mem_area);
    int ret = unregister_filesystem(&myfs_type);
    if (ret)
        printk(KERN_ERR "--- myfs: unregister_filesystem error\n");
    printk(KERN_INFO "--- myfs: unloaded\n");
}


module_init(myfs_init);
module_exit(myfs_exit);
