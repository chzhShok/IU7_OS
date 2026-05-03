#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/sched.h>
#include <linux/sched/task.h>
#include <linux/sched/signal.h>
#include <linux/rcupdate.h>
#include <linux/stdarg.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ilchenko Eva");

static struct file *log_file;
static loff_t log_pos;

static void log_to_file(const char *fmt, ...)
{
	char buf[1024];
	va_list args;
	int len;

	if (!log_file || IS_ERR(log_file))
		return;

	va_start(args, fmt);
	len = vscnprintf(buf, sizeof(buf), fmt, args);
	va_end(args);

	if (len > 0)
		kernel_write(log_file, buf, len, &log_pos);
}

static void print_task_fields(struct task_struct *task, const char *tag)
{
	printk(KERN_INFO "--- %s pid=%d tgid=%d comm=%s parent=%px ppid=%d pcomm=%s cpu=%d state=%d flags=0x%x on_cpu=%d prio=%d static_prio=%d normal_prio=%d policy=%u migration_flags=0x%x tasks=%px mm=%px active_mm=%px exit_state=%d exit_code=%d exit_signal=%d utime=%llu stime=%llu nvcsw=%lu nivcsw=%lu sum=%lu last_switch_count=%lu last_switch_time=%lu sessionid=%u\n",
	       tag, task->pid, task->tgid, task->comm,
	       task->parent, task->parent->pid, task->parent->comm,
	       task->cpu, task->__state, task->flags, task->on_cpu,
	       task->prio, task->static_prio, task->normal_prio, task->policy,
	       task->migration_flags, &task->tasks, task->mm, task->active_mm,
	       task->exit_state, task->exit_code, task->exit_signal,
	       (unsigned long long)task->utime, (unsigned long long)task->stime,
	       task->nvcsw, task->nivcsw, task->nvcsw + task->nivcsw,
	       task->last_switch_count, task->last_switch_time, task->sessionid);

	log_to_file("--- %s pid=%d tgid=%d comm=%s parent=%px ppid=%d pcomm=%s cpu=%d state=%d flags=0x%x on_cpu=%d prio=%d static_prio=%d normal_prio=%d policy=%u migration_flags=0x%x tasks=%px mm=%px active_mm=%px exit_state=%d exit_code=%d exit_signal=%d utime=%llu stime=%llu nvcsw=%lu nivcsw=%lu sum=%lu last_switch_count=%lu last_switch_time=%lu sessionid=%u\n",
		    tag, task->pid, task->tgid, task->comm,
		    task->parent, task->parent->pid, task->parent->comm,
		    task->cpu, task->__state, task->flags, task->on_cpu,
		    task->prio, task->static_prio, task->normal_prio, task->policy,
		    task->migration_flags, &task->tasks, task->mm, task->active_mm,
		    task->exit_state, task->exit_code, task->exit_signal,
		    (unsigned long long)task->utime, (unsigned long long)task->stime,
		    task->nvcsw, task->nivcsw, task->nvcsw + task->nivcsw,
		    task->last_switch_count, task->last_switch_time, task->sessionid);
}

static int __init my_module_init(void)
{
	struct task_struct *task = &init_task;

	log_file = filp_open("/mnt/c/Users/eva.ilchenko.INSIDE/Desktop/my_module.log", O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (IS_ERR(log_file)) {
		pr_err("Cannot open /mnt/c/Users/eva.ilchenko.INSIDE/Desktop/my_module.log\n");
		log_file = NULL;
	}
	log_pos = 0;

	do {
		print_task_fields(task, "task");
	} while ((task = next_task(task)) != &init_task);

	print_task_fields(current, "current");

	return 0;
}

static void __exit my_module_exit(void)
{
	if (log_file) {
		log_to_file("Module unloaded!\n");
		filp_close(log_file, NULL);
		log_file = NULL;
	}
	printk(KERN_INFO "Module unloaded\n");
}

module_init(my_module_init);
module_exit(my_module_exit);
