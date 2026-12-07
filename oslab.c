#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/timekeeping.h>
#include <linux/uaccess.h>
#include <linux/version.h>
#include <linux/delay.h>
#include <linux/random.h>
#include <linux/workqueue.h>
#include <linux/atomic.h>

static struct proc_dir_entry* pfile;

static ssize_t procfile_read(struct file* file, char __user* buffer, size_t buffer_length, loff_t* offset) {
    u64 total_seconds = ktime_get_boottime_seconds();
    unsigned int sec = total_seconds % 60;
    unsigned int min = (total_seconds / 60) % 60;
    unsigned int hour = total_seconds / 3600;
    char message[32];
    int length;

    if (*offset != 0)
        return 0;

    length = scnprintf(message, sizeof(message), "%02u:%02u:%02u\n",
        hour, min, sec);
    length = min_t(size_t, length, buffer_length);
    if (copy_to_user(buffer, message, length))
        return -EFAULT;
    *offset += length;
    return length;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops proc_file_ops = {
    .proc_read = procfile_read,
};
#else
static const struct file_operations proc_file_ops = {
    .read = procfile_read,
};
#endif

// workqueue

static atomic_t stop = ATOMIC_INIT(0);

struct lab_work {
    struct work_struct work;
    int id;
    int stages;
    int completed;
};

static void lab_work_handler(struct work_struct* work) {
    struct lab_work* item = container_of(work, struct lab_work, work);
    for (int stage = 1; stage <= item->stages; ++stage) {
        if (atomic_read(&stop)) {
            pr_info("work %u: cancel on %u/%u\n", item->id, stage, item->stages);
            return;
        }

        pr_info("work %u: %u/%u\n", item->id, stage, item->stages);
        msleep(1000);
        item->completed = stage;
    }
    pr_info("work %u: finish\n", item->id);
}


#define WORKS_NUM 5
static struct lab_work items[WORKS_NUM];
static struct workqueue_struct* queue;

static int __init mod_init(void) {
    pr_info("Welcome to the Tomsk State University with workqueue\n");

    pfile = proc_create("tsulab", 0644, NULL, &proc_file_ops);
    if (!pfile) return -ENOMEM;

    queue = alloc_workqueue("lab_queue", WQ_UNBOUND, 1);

    if (!queue) {
        proc_remove(pfile);
        return -ENOMEM;
    }

    for (int i = 0; i < WORKS_NUM; ++i) {
        items[i].id = i + 1;
        items[i].stages = 1 + get_random_u32() % WORKS_NUM;
        items[i].completed = 0;
        INIT_WORK(&items[i].work, lab_work_handler);
        queue_work(queue, &items[i].work);
    }

    return 0;
}

static void __exit mod_exit(void) {

    proc_remove(pfile);
    atomic_set(&stop, 1);


    for (int i = 0; i < WORKS_NUM; ++i) {
        cancel_work_sync(&items[i].work);
        pr_info("work %u: do %u from %u stages\n", items[i].id, items[i].completed, items[i].stages);
    }

    destroy_workqueue(queue);
    pr_info("Tomsk State University (with workqueue) forever!\n");
}


module_init(mod_init);
module_exit(mod_exit);
MODULE_LICENSE("GPL");