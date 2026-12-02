# Part 2 Detailed Implementation Guide

This guide fixes the main problem in the earlier Part 2 notes: tests must come **after** the feature is implemented, rebuilt, unloaded, and reloaded.

Current assumed names:

```text
Device file: /dev/Vinh-driver
Module file: Vinh-driver.ko
C identifiers: vinh_driver_...
Buffer macro prefix: VINH_...
```

If your final driver name changes, change the paths and macros consistently.

Recommended order:

1. Dynamic bounded buffer + `.write`
2. Debug logging with `pr_info`, `pr_notice`, `pr_err`
3. `ioctl`
4. `poll`
5. Optional blocking read
6. 7-segment GPIO display
7. GPIO button interrupt
8. Optional block-device study/extension

Do **not** implement everything at once. Add one feature, rebuild, reload, test, screenshot, then continue.

---

## 0. Before Every Part 2 Change

Work in the driver source folder on the Raspberry Pi:

```bash
cd ~/SimpleLinuxDriver
```

Check what source files exist:

```bash
ls
```

Expected core files:

```text
Makefile
main.c
device_file.c
device_file.h
```

Before editing, unload the module if it is loaded:

```bash
lsmod | grep -i vinh
sudo rmmod Vinh_driver
```

If the module name is different, use the name shown by `lsmod`.

Use this build cycle after every change:

```bash
make clean
make
sudo insmod ./Vinh-driver.ko
dmesg | tail -n 30
```

Use these quick checks:

```bash
lsmod | grep -i vinh
ls -l /dev/Vinh-driver
sudo cat /dev/Vinh-driver
```

If permissions block normal user access during testing:

```bash
sudo chmod 666 /dev/Vinh-driver
```

This is acceptable for a lab demo. In the report, state that it was a temporary test permission change.

---

## 1. Option 1: Dynamic Buffer and Write Support

### Goal

The original driver is read-only. This extension makes the device writable:

```bash
echo "hello" | sudo tee /dev/Vinh-driver
sudo cat /dev/Vinh-driver
```

Expected after implementation:

```text
hello
```

### Files Changed

```text
device_file.c
```

Possibly:

```text
device_file.h
```

only if function declarations are stored there.

### Step 1: Add Headers

Open:

```bash
nano device_file.c
```

Near the other includes, ensure these exist:

```c
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>
```

If the file has:

```c
#include <asm/uaccess.h>
```

replace it with:

```c
#include <linux/uaccess.h>
```

### Step 2: Add Global Buffer State

Near the existing global variables:

```c
#define VINH_BUFFER_CAPACITY 256

static char *device_buffer;
static size_t device_buffer_size;
static DEFINE_MUTEX(device_buffer_lock);
```

Meaning:

- `device_buffer` points to kernel memory.
- `device_buffer_size` stores how many bytes are valid.
- `device_buffer_lock` prevents read/write races.

### Step 3: Allocate Buffer During Device Registration

Find the function that registers the character device. It is probably called:

```c
register_device()
```

After the character device is successfully created, allocate the buffer:

```c
device_buffer = kzalloc(VINH_BUFFER_CAPACITY, GFP_KERNEL);
if (!device_buffer) {
    result = -ENOMEM;
    goto fail_after_device_create;
}

strscpy(device_buffer,
        "Welcome from Vinh's writable Linux kernel driver!\n",
        VINH_BUFFER_CAPACITY);
device_buffer_size = strlen(device_buffer);
```

Important: the exact `goto` label depends on your current code. If your function does not have `fail_after_device_create`, add the allocation before the final success return and, on failure, call the same cleanup functions used by later errors.

Simpler beginner version:

If you are not comfortable with the existing error labels yet, allocate the buffer near the start of `register_device()` and free it in every failure path. The clean version is better, but correctness matters first.

### Step 4: Free Buffer During Device Unregistration

Find:

```c
unregister_device()
```

Add:

```c
kfree(device_buffer);
device_buffer = NULL;
device_buffer_size = 0;
```

Put this before or after device cleanup. It is safe as long as the device is no longer being used after unregister.

### Step 5: Replace Read Function

Find your current:

```c
static ssize_t device_file_read(...)
```

Replace the body with:

```c
static ssize_t device_file_read(struct file *file_ptr,
                                char __user *user_buffer,
                                size_t count,
                                loff_t *position)
{
    ssize_t result;

    if (mutex_lock_interruptible(&device_buffer_lock))
        return -ERESTARTSYS;

    if (*position >= device_buffer_size) {
        mutex_unlock(&device_buffer_lock);
        return 0;
    }

    if (*position + count > device_buffer_size)
        count = device_buffer_size - *position;

    if (copy_to_user(user_buffer, device_buffer + *position, count) != 0) {
        mutex_unlock(&device_buffer_lock);
        return -EFAULT;
    }

    *position += count;
    result = count;

    mutex_unlock(&device_buffer_lock);
    return result;
}
```

### Step 6: Add Write Function

Add this before `struct file_operations`:

```c
static ssize_t device_file_write(struct file *file_ptr,
                                 const char __user *user_buffer,
                                 size_t count,
                                 loff_t *position)
{
    size_t bytes_to_copy;

    if (count == 0)
        return 0;

    if (count >= VINH_BUFFER_CAPACITY)
        return -EMSGSIZE;

    if (mutex_lock_interruptible(&device_buffer_lock))
        return -ERESTARTSYS;

    bytes_to_copy = count;
    memset(device_buffer, 0, VINH_BUFFER_CAPACITY);

    if (copy_from_user(device_buffer, user_buffer, bytes_to_copy) != 0) {
        mutex_unlock(&device_buffer_lock);
        return -EFAULT;
    }

    device_buffer[bytes_to_copy] = '\0';
    device_buffer_size = bytes_to_copy;
    *position = 0;

    mutex_unlock(&device_buffer_lock);

    pr_info("Vinh-driver: wrote %zu bytes\n", bytes_to_copy);

    return bytes_to_copy;
}
```

### Step 7: Connect `.write`

Find:

```c
static const struct file_operations vinh_driver_fops = {
```

Add:

```c
.write = device_file_write,
```

Example:

```c
static const struct file_operations vinh_driver_fops = {
    .owner = THIS_MODULE,
    .read = device_file_read,
    .write = device_file_write,
    .open = device_file_open,
    .release = device_file_release,
};
```

### Step 8: Build, Reload, Test

```bash
make clean
make
sudo rmmod Vinh_driver
sudo insmod ./Vinh-driver.ko
```

Test:

```bash
echo "5" | sudo tee /dev/Vinh-driver
sudo cat /dev/Vinh-driver

echo "Hello from userspace" | sudo tee /dev/Vinh-driver
sudo cat /dev/Vinh-driver

dmesg | tail -n 30
```

Expected:

```text
5
Hello from userspace
```

### Common Failures

`Invalid argument` from `tee`:

- `.write` is not connected in `file_operations`.
- Old module is still loaded.
- `device_file_write()` returns `-EINVAL` or similar.

`No such file or directory`:

- Module not loaded.
- Device name mismatch: `/dev/Vinh-driver` vs `/dev/vinh-driver`.

`Permission denied`:

- Use `sudo cat`.
- Or temporary `sudo chmod 666 /dev/Vinh-driver`.

### Report Notes

Explain:

- Why the buffer is dynamic.
- Why it is limited to 256 bytes.
- Why `copy_from_user()` is used.
- Why `copy_to_user()` is used.
- Why a mutex is used.

---

## 2. Option 2: IOCTL Commands

### Goal

`read()` and `write()` move bytes. `ioctl()` sends commands.

Useful commands:

- Clear buffer.
- Get current buffer size.
- Later: get button press count.
- Later: set display mode.

### Files Changed

```text
vinh_ioctl.h
device_file.c
ioctl_test.c
```

Exact location if you are working in the Apriorit folder on the Raspberry Pi:

```text
~/SimpleLinuxDriver/
    Makefile
    main.c
    device_file.c          kernel driver source
    device_file.h          kernel driver header, if used by the project
    vinh_ioctl.h           shared ioctl command definitions
    ioctl_test.c           normal userspace C test program
```

Meaning:

- `vinh_ioctl.h` is saved in the same folder as `device_file.c`.
- `device_file.c` is the kernel driver `.c` file. Put `device_file_ioctl()` and `.unlocked_ioctl = device_file_ioctl` here.
- `ioctl_test.c` is a separate normal Linux C program. Compile it with `gcc`, not with the kernel module Makefile.
- Both `device_file.c` and `ioctl_test.c` include the same `vinh_ioctl.h` so both sides use the same command numbers.

### Step 1: Create Shared Header

Create:

```bash
nano vinh_ioctl.h
```

Put:

```c
#ifndef VINH_IOCTL_H_
#define VINH_IOCTL_H_

#ifdef __KERNEL__
#include <linux/ioctl.h>
#else
#include <sys/ioctl.h>
#endif

#define VINH_IOC_MAGIC 'L'

#define VINH_IOC_CLEAR            _IO(VINH_IOC_MAGIC, 0)
#define VINH_IOC_GET_SIZE         _IOR(VINH_IOC_MAGIC, 1, int)
#define VINH_IOC_GET_BUTTON_COUNT _IOR(VINH_IOC_MAGIC, 2, int)

#endif
```

Why this form:

- Kernel code uses `<linux/ioctl.h>`.
- Userspace code uses `<sys/ioctl.h>`.
- The same command numbers are shared.

### Step 2: Include Header in Driver

In `device_file.c`:

```c
#include "vinh_ioctl.h"
```

### Step 3: Add IOCTL Handler

Add before `struct file_operations`:

```c
static long device_file_ioctl(struct file *file_ptr,
                              unsigned int cmd,
                              unsigned long arg)
{
    int size;

    switch (cmd) {
    case VINH_IOC_CLEAR:
        if (mutex_lock_interruptible(&device_buffer_lock))
            return -ERESTARTSYS;

        memset(device_buffer, 0, VINH_BUFFER_CAPACITY);
        device_buffer_size = 0;

        mutex_unlock(&device_buffer_lock);

        pr_info("Vinh-driver: buffer cleared by ioctl\n");
        return 0;

    case VINH_IOC_GET_SIZE:
        if (mutex_lock_interruptible(&device_buffer_lock))
            return -ERESTARTSYS;

        size = (int)device_buffer_size;
        mutex_unlock(&device_buffer_lock);

        if (copy_to_user((int __user *)arg, &size, sizeof(size)) != 0)
            return -EFAULT;

        return 0;

    default:
        return -ENOTTY;
    }
}
```

`-ENOTTY` means "this ioctl command is not supported by this device."

This function is the "handler". It is kernel code and belongs in `device_file.c`.

The flow is:

```text
userspace ioctl(fd, VINH_IOC_GET_SIZE, &size)
        |
        v
kernel calls device_file_ioctl(file_ptr, cmd, arg)
        |
        v
switch (cmd) decides which driver command to execute
```

### Step 4: Connect `.unlocked_ioctl`

In `struct file_operations`:

```c
.unlocked_ioctl = device_file_ioctl,
```

Example:

```c
static const struct file_operations vinh_driver_fops = {
    .owner = THIS_MODULE,
    .read = device_file_read,
    .write = device_file_write,
    .unlocked_ioctl = device_file_ioctl,
    .open = device_file_open,
    .release = device_file_release,
};
```

This struct is also in `device_file.c`. It is not in the test program.

If your struct is currently named differently, use your actual name. For example:

```c
static const struct file_operations vinh_driver_fops = {
    .owner = THIS_MODULE,
    .read = device_file_read,
    .write = device_file_write,
    .unlocked_ioctl = device_file_ioctl,
    .open = device_file_open,
    .release = device_file_release,
};
```

The exact variable name is not important to Linux. What matters is that `cdev_init()` uses the same variable:

```c
cdev_init(&g_cdev, &vinh_driver_fops);
```

### Step 5: Create Userspace Test

Create:

```bash
nano ioctl_test.c
```

Code:

```c
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "vinh_ioctl.h"

int main(void)
{
    int size = 0;
    int fd = open("/dev/Vinh-driver", O_RDWR);

    if (fd < 0) {
        fprintf(stderr, "open failed: %s\n", strerror(errno));
        return 1;
    }

    if (ioctl(fd, VINH_IOC_GET_SIZE, &size) < 0) {
        fprintf(stderr, "ioctl GET_SIZE failed: %s\n", strerror(errno));
        close(fd);
        return 1;
    }

    printf("buffer size before clear: %d\n", size);

    if (ioctl(fd, VINH_IOC_CLEAR) < 0) {
        fprintf(stderr, "ioctl CLEAR failed: %s\n", strerror(errno));
        close(fd);
        return 1;
    }

    if (ioctl(fd, VINH_IOC_GET_SIZE, &size) < 0) {
        fprintf(stderr, "ioctl GET_SIZE after clear failed: %s\n", strerror(errno));
        close(fd);
        return 1;
    }

    printf("buffer size after clear: %d\n", size);

    close(fd);
    return 0;
}
```

This is the full userspace test program. Save it as:

```text
~/SimpleLinuxDriver/ioctl_test.c
```

It is not part of the kernel module. It runs as a normal process and talks to the driver through `/dev/Vinh-driver`.

### Step 6: Build, Reload, Test

```bash
make clean
make
sudo rmmod Vinh_driver
sudo insmod ./Vinh-driver.ko
gcc -Wall -Wextra -o ioctl_test ioctl_test.c
```

Put data in buffer:

```bash
echo "abcdef" | sudo tee /dev/Vinh-driver
sudo ./ioctl_test
sudo cat /dev/Vinh-driver
dmesg | tail -n 30
```

Expected:

```text
buffer size before clear: 7
buffer size after clear: 0
```

Why 7? `echo` writes `abcdef\n`, so the newline counts.

After clear, `cat` prints nothing and exits if your read returns `0` on empty buffer.

### Report Notes

Explain:

- `ioctl()` is for device-specific commands.
- `_IO` means no data copied.
- `_IOR` means data is read from kernel to userspace.
- `copy_to_user()` is still needed for returning values.

---

## 3. Option 3: Kernel Debug Logging

### Goal

Add clear kernel messages so you can demonstrate internals with `dmesg`.

### Files Changed

```text
main.c
device_file.c
```

### What to Log

Add messages for:

- module init
- module exit
- device registration
- open
- read count and offset
- write byte count
- ioctl command
- GPIO init/exit later
- interrupt count later

Examples:

```c
pr_notice("Vinh-driver: initialization started\n");
pr_info("Vinh-driver: device opened\n");
pr_info("Vinh-driver: read count=%zu offset=%lld\n", count, *position);
pr_info("Vinh-driver: wrote %zu bytes\n", bytes_to_copy);
pr_err("Vinh-driver: device_create failed: %d\n", result);
```

### Test

Clear old logs:

```bash
sudo dmesg -C
```

Reload and interact:

```bash
sudo insmod ./Vinh-driver.ko
sudo cat /dev/Vinh-driver
echo "hello" | sudo tee /dev/Vinh-driver
sudo ./ioctl_test
dmesg | tail -n 50
```

### Report Notes

Explain:

- Kernel code does not use normal `printf()`.
- `printk()` is the base kernel logging function.
- `pr_info()`, `pr_notice()`, and `pr_err()` are common wrappers.
- `dmesg` displays the kernel ring buffer.

---

## 4. Option 4: Poll Support

### Goal

Allow a userspace program to wait until the driver has data available.

This is less intrusive than true blocking read. Implement `poll()` first. Add blocking read only after poll works.

### Files Changed

```text
device_file.c
poll_test.c
```

### Step 1: Add Headers

```c
#include <linux/poll.h>
#include <linux/wait.h>
```

### Step 2: Add Wait Queue

Near globals:

```c
static DECLARE_WAIT_QUEUE_HEAD(device_read_queue);
```

### Step 3: Wake Readers After Write

At the end of `device_file_write()`, after unlocking the mutex:

```c
wake_up_interruptible(&device_read_queue);
```

Example:

```c
mutex_unlock(&device_buffer_lock);
wake_up_interruptible(&device_read_queue);
pr_info("Vinh-driver: wrote %zu bytes\n", bytes_to_copy);
return bytes_to_copy;
```

### Step 4: Add Poll Function

Add before `struct file_operations`:

```c
static __poll_t device_file_poll(struct file *file_ptr, poll_table *wait)
{
    __poll_t mask = 0;

    poll_wait(file_ptr, &device_read_queue, wait);

    if (device_buffer_size > 0)
        mask |= POLLIN | POLLRDNORM;

    return mask;
}
```

### Step 5: Connect `.poll`

```c
.poll = device_file_poll,
```

### Step 6: Create Poll Test

Create:

```bash
nano poll_test.c
```

Code:

```c
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    int fd = open("/dev/Vinh-driver", O_RDONLY);
    struct pollfd pfd;

    if (fd < 0) {
        fprintf(stderr, "open failed: %s\n", strerror(errno));
        return 1;
    }

    pfd.fd = fd;
    pfd.events = POLLIN;

    printf("Waiting up to 10 seconds for driver data...\n");

    int ret = poll(&pfd, 1, 10000);
    if (ret < 0) {
        fprintf(stderr, "poll failed: %s\n", strerror(errno));
        close(fd);
        return 1;
    }

    if (ret == 0) {
        printf("timeout\n");
        close(fd);
        return 0;
    }

    if (pfd.revents & POLLIN)
        printf("device is readable\n");

    close(fd);
    return 0;
}
```

### Step 7: Test

Compile:

```bash
gcc -Wall -Wextra -o poll_test poll_test.c
```

Terminal 1:

```bash
sudo ./ioctl_test
./poll_test
```

Terminal 2, within 10 seconds:

```bash
echo "event" | sudo tee /dev/Vinh-driver
```

Expected in terminal 1:

```text
device is readable
```

### Report Notes

Explain:

- `poll()` lets userspace wait for file descriptors.
- The driver uses a wait queue.
- `wake_up_interruptible()` wakes waiting processes after new data is written.

---

## 5. Option 5: Optional Blocking Read

### Warning

Blocking read can make `cat /dev/Vinh-driver` appear to hang when the buffer is empty. That is normal behavior, but it can confuse the demo.

Implement this only after basic read/write/ioctl/poll works.

### Goal

If the buffer is empty:

- normal blocking read waits for new data
- nonblocking read returns `-EAGAIN`

### Read Logic

At the start of `device_file_read()`, after locking the mutex:

```c
while (device_buffer_size == 0) {
    mutex_unlock(&device_buffer_lock);

    if (file_ptr->f_flags & O_NONBLOCK)
        return -EAGAIN;

    if (wait_event_interruptible(device_read_queue, device_buffer_size > 0))
        return -ERESTARTSYS;

    if (mutex_lock_interruptible(&device_buffer_lock))
        return -ERESTARTSYS;
}
```

Then continue with the normal copy-to-user logic.

### Test

Terminal 1:

```bash
sudo ./ioctl_test
sudo cat /dev/Vinh-driver
```

It should wait.

Terminal 2:

```bash
echo "wake" | sudo tee /dev/Vinh-driver
```

Terminal 1 should print:

```text
wake
```

### Report Notes

Explain:

- Blocking is normal for many device files.
- `O_NONBLOCK` changes behavior.
- Wait queues avoid busy waiting.

---

## 6. Option 6: Raspberry Pi GPIO 7-Segment Display

### Prerequisite

Finish Option 1 first. The display will use the first character written to the device.

Your final working project uses the descriptor + Device Tree overlay path in `DEVICE_DRIVER_ASSIGNMENT_GUIDE.md`, Section 9. That is the chosen technical solution for the current Raspberry Pi kernel.

The older integer GPIO code below is kept only as a fallback for old Raspberry Pi OS images and as a comparison point for the report. Do not replace your working descriptor-based implementation with this legacy version.

The important debugging note for the report:

```text
The GPIO lines existed and were visible in /sys/kernel/debug/gpio and gpioinfo,
but gpio_request(17) returned -EPROBE_DEFER. This showed the problem was not
the physical wiring but the legacy integer GPIO API on the current Raspberry Pi
kernel. Detailed pr_err logging around gpio_request and gpio_direction_output
located the exact failing call.
```

Decision table:

| Option | Difficulty | Recommendation |
|---|---:|---|
| Use older Raspberry Pi OS image, as assignment hint says | Medium | Best if the teacher expects the old `gpio.h` API |
| Convert GPIO to descriptor + Device Tree overlay | Hard | Best technical solution, but more time |
| Make GPIO optional and continue without display | Easy | Acceptable only if enough other extras already work |
| Direct GPIO register access with `ioremap` | Medium | Works on Pi 3, but less clean than GPIO API |

### Files Changed

```text
device_file.c
```

Optionally, for cleaner code:

```text
sevenseg.c
sevenseg.h
```

For this assignment, keeping it in `device_file.c` is acceptable if explained clearly.

### Hardware

Use resistors. Do not connect LED segments directly to GPIO.

Example mapping:

```text
segment a -> BCM GPIO17 -> physical pin 11
segment b -> BCM GPIO27 -> physical pin 13
segment c -> BCM GPIO22 -> physical pin 15
segment d -> BCM GPIO5  -> physical pin 29
segment e -> BCM GPIO6  -> physical pin 31
segment f -> BCM GPIO13 -> physical pin 33
segment g -> BCM GPIO19 -> physical pin 35
common cathode -> GND
```

For common anode:

```text
common anode -> 3V3
```

and load with:

```bash
sudo insmod ./Vinh-driver.ko common_anode=1
```

### Step 1: Add Headers

```c
#include <linux/bits.h>
#include <linux/gpio.h>
#include <linux/moduleparam.h>
```

### Step 2: Add GPIO Configuration

```c
#define VINH_SEGMENT_COUNT 7

static int common_anode;
module_param(common_anode, int, 0444);
MODULE_PARM_DESC(common_anode, "Set to 1 for a common-anode display");

static const int segment_gpios[VINH_SEGMENT_COUNT] = {
    17, 27, 22, 5, 6, 13, 19
};

static const unsigned char digit_masks[10] = {
    0x3f,
    0x06,
    0x5b,
    0x4f,
    0x66,
    0x6d,
    0x7d,
    0x07,
    0x7f,
    0x6f,
};
```

Bit order:

```text
bit 0 = a
bit 1 = b
bit 2 = c
bit 3 = d
bit 4 = e
bit 5 = f
bit 6 = g
```

### Step 3: Add Helper Functions

```c
static void sevenseg_set_segment(unsigned int index, bool on)
{
    if (common_anode)
        on = !on;

    gpio_set_value(segment_gpios[index], on ? 1 : 0);
}

static void sevenseg_clear(void)
{
    unsigned int i;

    for (i = 0; i < VINH_SEGMENT_COUNT; i++)
        sevenseg_set_segment(i, false);
}

static void sevenseg_show_digit(unsigned int digit)
{
    unsigned int i;
    unsigned char mask;

    if (digit > 9)
        return;

    mask = digit_masks[digit];

    for (i = 0; i < VINH_SEGMENT_COUNT; i++)
        sevenseg_set_segment(i, mask & BIT(i));
}
```

### Step 4: Request GPIO Pins

```c
static int sevenseg_init(void)
{
    unsigned int i;
    int ret;

    for (i = 0; i < VINH_SEGMENT_COUNT; i++) {
        ret = gpio_request(segment_gpios[i], "vinh-7seg");
        if (ret)
            goto fail;

        ret = gpio_direction_output(segment_gpios[i],
                                    common_anode ? 1 : 0);
        if (ret) {
            gpio_free(segment_gpios[i]);
            goto fail;
        }
    }

    sevenseg_clear();
    pr_info("Vinh-driver: 7-segment GPIO initialized\n");
    return 0;

fail:
    while (i > 0) {
        i--;
        gpio_free(segment_gpios[i]);
    }

    pr_err("Vinh-driver: 7-segment GPIO init failed: %d\n", ret);
    return ret;
}

static void sevenseg_exit(void)
{
    unsigned int i;

    sevenseg_clear();

    for (i = 0; i < VINH_SEGMENT_COUNT; i++)
        gpio_free(segment_gpios[i]);

    pr_info("Vinh-driver: 7-segment GPIO released\n");
}
```

### Step 5: Call Init/Exit

In `register_device()` after the character device is working:

```c
result = sevenseg_init();
if (result)
    goto fail_after_buffer;
```

The exact failure label depends on your code.

In `unregister_device()`:

```c
sevenseg_exit();
```

### Step 6: Update Write Function

In `device_file_write()`, after copying data and before return:

```c
if (device_buffer_size > 0) {
    char display_char = device_buffer[0];

    if (display_char >= '0' && display_char <= '9')
        sevenseg_show_digit(display_char - '0');
    else if (display_char == ' ' || display_char == '\n')
        sevenseg_clear();
}
```

Do not call `copy_from_user()` from GPIO helper functions. GPIO helpers should only receive already-copied kernel data.

### Test

```bash
make clean
make
sudo rmmod Vinh_driver
sudo insmod ./Vinh-driver.ko

echo "0" | sudo tee /dev/Vinh-driver
echo "1" | sudo tee /dev/Vinh-driver
echo "2" | sudo tee /dev/Vinh-driver
echo "8" | sudo tee /dev/Vinh-driver

dmesg | tail -n 50
```

### Report Notes

Explain:

- WiringPi cannot be used in kernel space.
- Kernel code uses Linux GPIO APIs.
- GPIO pins must be requested before use and freed during cleanup.
- Common-anode displays invert the logic.

---

## 7. Option 7: GPIO Button Interrupt

### Prerequisite

Finish the wait queue from Option 4 first. The interrupt handler will wake the queue.

Because the 7-segment display now uses Device Tree + GPIO descriptors, the button must use descriptors too. Do not use these old legacy GPIO functions:

```c
gpio_request(...)
gpio_direction_input(...)
gpio_to_irq(...)
gpio_free(...)
```

Use:

```c
devm_gpiod_get_optional(...)
gpiod_to_irq(...)
devm_request_irq(...)
```

### Files Changed

```text
device_file.c
vinh_ioctl.h
button_test.c
```

### Hardware

Button wiring:

```text
BCM GPIO26 / physical pin 37 -> one side of button
other side of button -> GND
BCM GPIO26 / physical pin 37 -> 10k resistor -> 3V3
```

Idle = `1`, pressed = `0`, so use falling-edge interrupt.

### Step 1: Add Headers

```c
#include <linux/interrupt.h>
#include <linux/atomic.h>
#include <linux/wait.h>
```

### Step 2: Add Globals

```c
static struct gpio_desc *button_desc;
static int button_irq = -1;
static atomic_t button_press_count = ATOMIC_INIT(0);
```

Also make sure the wait queue exists before the interrupt handler uses it:

```c
static DECLARE_WAIT_QUEUE_HEAD(device_read_queue);
```

If you already added this for `poll()`, do not add a duplicate.

### Step 3: Add Interrupt Handler

```c
static irqreturn_t button_irq_handler(int irq, void *data)
{
    atomic_inc(&button_press_count);
    wake_up_interruptible(&device_read_queue);
    pr_info("Vinh-driver: button interrupt, count=%d\n",
            atomic_read(&button_press_count));
    return IRQ_HANDLED;
}
```

Note: `pr_info()` in an interrupt handler is okay for a lab demo, but keep interrupt handlers short. Do not call `copy_to_user()` here.

### Step 4: Initialize Button in `vinh_sevenseg_probe()`

Put this inside `vinh_sevenseg_probe()` after the segment descriptors are initialized. This uses the `button-gpios` property from `vinh-sevenseg-overlay.dts`.

First make sure `vinh_sevenseg_probe()` has a local `int ret;`.

```c
button_desc = devm_gpiod_get_optional(&pdev->dev, "button", GPIOD_IN);
if (IS_ERR(button_desc)) {
    return dev_err_probe(&pdev->dev,
                         PTR_ERR(button_desc),
                         "failed to get button GPIO\n");
}

if (button_desc) {
    button_irq = gpiod_to_irq(button_desc);
    if (button_irq < 0)
        return dev_err_probe(&pdev->dev,
                             button_irq,
                             "failed to convert button GPIO to IRQ\n");

    ret = devm_request_irq(&pdev->dev,
                           button_irq,
                           button_irq_handler,
                           IRQF_TRIGGER_FALLING,
                           "vinh-button",
                           NULL);
    if (ret)
        return dev_err_probe(&pdev->dev,
                             ret,
                             "failed to request button IRQ\n");

    dev_info(&pdev->dev, "button IRQ ready on irq %d\n", button_irq);
}
```

### Step 5: Cleanup Button

With `devm_gpiod_get_optional()` and `devm_request_irq()`, the GPIO descriptor and IRQ are automatically released when the platform device/driver is removed.

In `vinh_sevenseg_remove()`, only clear your global state:

```c
button_desc = NULL;
button_irq = -1;
```

There is no separate `button_init()` or `button_exit()` in the descriptor version.

### Step 6: Device Tree Overlay Requirement

The overlay must contain this property inside the `vinh-sevenseg` node:

```dts
button-gpios = <&gpio 26 1>;
```

The final `1` means active-low. This matches a button connected to ground with a pull-up resistor.

### Step 7: Add IOCTL Button Count

In `vinh_ioctl.h` you already have:

```c
#define VINH_IOC_GET_BUTTON_COUNT _IOR(VINH_IOC_MAGIC, 2, int)
```

In `device_file_ioctl()`:

```c
case VINH_IOC_GET_BUTTON_COUNT:
    size = atomic_read(&button_press_count);
    if (copy_to_user((int __user *)arg, &size, sizeof(size)) != 0)
        return -EFAULT;
    return 0;
```

### Step 8: Create Button Test

Create:

```bash
nano button_test.c
```

Code:

```c
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "vinh_ioctl.h"

int main(void)
{
    int fd = open("/dev/Vinh-driver", O_RDONLY);
    int count = 0;

    if (fd < 0) {
        fprintf(stderr, "open failed: %s\n", strerror(errno));
        return 1;
    }

    if (ioctl(fd, VINH_IOC_GET_BUTTON_COUNT, &count) < 0) {
        fprintf(stderr, "GET_BUTTON_COUNT failed: %s\n", strerror(errno));
        close(fd);
        return 1;
    }

    printf("button count: %d\n", count);
    close(fd);
    return 0;
}
```

### Test

```bash
gcc -Wall -Wextra -o button_test button_test.c
./button_test
```

Press the physical button a few times, then:

```bash
./button_test
dmesg | tail -n 50
```

Expected:

```text
button count: 3
```

or whatever number of interrupts happened.

### Report Notes

Explain:

- GPIO input is obtained from Device Tree using `devm_gpiod_get_optional()`.
- GPIO descriptor is converted to an IRQ with `gpiod_to_irq()`.
- `devm_request_irq()` registers the interrupt handler and automatically releases it later.
- Interrupt handlers must not sleep.
- Interrupt handlers must not copy data to userspace.
- The handler records the event using `atomic_t`.

---

## 8. Option 8: RAM-Backed Block Device Driver

### Goal

Create a second kernel module that behaves like a tiny disk stored in RAM.

Keep it separate from the character driver:

```text
Character/GPIO driver: ~/SimpleLinuxDriver/Vinh-driver.ko
Block driver:          ~/vinh_ramdisk/vinh_ramdisk.ko
Block device node:     /dev/vinhblk
Mount point:           /mnt/vinhblk
```

This separation makes the demo clearer. The first module proves character-device, GPIO, `ioctl`, `poll`, and IRQ knowledge. The second module proves block-layer knowledge.

### Step 1: Create Project Folder

```bash
cd ~
mkdir -p vinh_ramdisk
cd vinh_ramdisk
```

### Step 2: Create Makefile

```bash
nano Makefile
```

Content:

```make
obj-m += vinh_ramdisk.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
```

The two command lines must start with a real tab.

### Step 3: Create `vinh_ramdisk.c`

```bash
nano vinh_ramdisk.c
```

Code:

```c
#include <linux/blkdev.h>
#include <linux/errno.h>
#include <linux/err.h>
#include <linux/highmem.h>
#include <linux/module.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/vmalloc.h>

#define VINH_BLK_NAME "vinhblk"
#define VINH_SECTOR_SIZE 512
#define VINH_DEFAULT_SIZE_MB 4
#define VINH_MAX_SIZE_MB 64

static unsigned int disk_size_mb = VINH_DEFAULT_SIZE_MB;
module_param(disk_size_mb, uint, 0444);
MODULE_PARM_DESC(disk_size_mb, "RAM disk size in MiB");

static int vinh_major;
static struct gendisk *vinh_disk;
static u8 *vinh_data;
static u64 vinh_capacity_bytes;
static DEFINE_SPINLOCK(vinh_lock);

static void vinh_submit_bio(struct bio *bio)
{
    struct bio_vec bvec;
    struct bvec_iter iter;
    sector_t sector = bio->bi_iter.bi_sector;
    u64 pos = (u64)sector * VINH_SECTOR_SIZE;
    unsigned long flags;
    bool is_write = bio_data_dir(bio) == WRITE;

    bio_for_each_segment(bvec, bio, iter) {
        unsigned int len = bvec.bv_len;
        char *page_addr;
        char *buffer;

        if (pos + len > vinh_capacity_bytes) {
            pr_err("vinh_ramdisk: I/O beyond end of device\n");
            bio_io_error(bio);
            return;
        }

        page_addr = kmap_local_page(bvec.bv_page);
        buffer = page_addr + bvec.bv_offset;

        spin_lock_irqsave(&vinh_lock, flags);
        if (is_write)
            memcpy(vinh_data + pos, buffer, len);
        else
            memcpy(buffer, vinh_data + pos, len);
        spin_unlock_irqrestore(&vinh_lock, flags);

        kunmap_local(page_addr);
        pos += len;
    }

    bio_endio(bio);
}

static const struct block_device_operations vinh_blk_fops = {
    .owner = THIS_MODULE,
    .submit_bio = vinh_submit_bio,
};

static int __init vinh_ramdisk_init(void)
{
    int ret;
    struct queue_limits limits = {
        .logical_block_size = VINH_SECTOR_SIZE,
        .physical_block_size = VINH_SECTOR_SIZE,
    };

    if (disk_size_mb == 0 || disk_size_mb > VINH_MAX_SIZE_MB) {
        pr_err("vinh_ramdisk: disk_size_mb must be 1..%u\n",
               VINH_MAX_SIZE_MB);
        return -EINVAL;
    }

    vinh_capacity_bytes = (u64)disk_size_mb * 1024 * 1024;

    vinh_data = vzalloc(vinh_capacity_bytes);
    if (!vinh_data)
        return -ENOMEM;

    vinh_major = register_blkdev(0, VINH_BLK_NAME);
    if (vinh_major < 0) {
        ret = vinh_major;
        pr_err("vinh_ramdisk: register_blkdev failed: %d\n", ret);
        goto fail_free_data;
    }

    vinh_disk = blk_alloc_disk(&limits, NUMA_NO_NODE);
    if (IS_ERR(vinh_disk)) {
        ret = PTR_ERR(vinh_disk);
        pr_err("vinh_ramdisk: blk_alloc_disk failed: %d\n", ret);
        vinh_disk = NULL;
        goto fail_unregister;
    }

    vinh_disk->major = vinh_major;
    vinh_disk->first_minor = 0;
    vinh_disk->minors = 1;
    vinh_disk->fops = &vinh_blk_fops;
    vinh_disk->flags |= GENHD_FL_NO_PART;
    strscpy(vinh_disk->disk_name, VINH_BLK_NAME, DISK_NAME_LEN);
    set_capacity(vinh_disk, vinh_capacity_bytes / VINH_SECTOR_SIZE);

    ret = add_disk(vinh_disk);
    if (ret) {
        pr_err("vinh_ramdisk: add_disk failed: %d\n", ret);
        goto fail_put_disk;
    }

    pr_info("vinh_ramdisk: loaded %u MiB RAM block device /dev/%s\n",
            disk_size_mb, VINH_BLK_NAME);
    return 0;

fail_put_disk:
    put_disk(vinh_disk);
    vinh_disk = NULL;
fail_unregister:
    unregister_blkdev(vinh_major, VINH_BLK_NAME);
    vinh_major = 0;
fail_free_data:
    vfree(vinh_data);
    vinh_data = NULL;
    return ret;
}

static void __exit vinh_ramdisk_exit(void)
{
    if (vinh_disk) {
        del_gendisk(vinh_disk);
        put_disk(vinh_disk);
        vinh_disk = NULL;
    }

    if (vinh_major > 0) {
        unregister_blkdev(vinh_major, VINH_BLK_NAME);
        vinh_major = 0;
    }

    vfree(vinh_data);
    vinh_data = NULL;
    vinh_capacity_bytes = 0;

    pr_info("vinh_ramdisk: unloaded\n");
}

module_init(vinh_ramdisk_init);
module_exit(vinh_ramdisk_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vinh");
MODULE_DESCRIPTION("Educational RAM-backed block device driver");
```

### Step 4: Build

```bash
make clean
make
ls -l *.ko
```

Expected:

```text
vinh_ramdisk.ko
```

If the build fails, fix the first compiler error before trying `insmod`.

### Step 5: Load and Inspect

```bash
sudo insmod ./vinh_ramdisk.ko
dmesg | tail -n 30
lsmod | grep vinh_ramdisk
lsblk -o NAME,MAJ:MIN,SIZE,TYPE,MOUNTPOINTS
ls -l /dev/vinhblk
cat /proc/devices | grep vinhblk
```

Expected:

```text
vinh_ramdisk: loaded 4 MiB RAM block device /dev/vinhblk
vinhblk ... 4M disk
```

In `ls -l /dev/vinhblk`, the first character should be `b`, meaning block device.

### Step 6: Raw Block Test

Before creating a filesystem, prove raw block I/O works:

```bash
printf "RAW-BLOCK-TEST\n" | sudo dd of=/dev/vinhblk bs=512 count=1 conv=notrunc
sudo dd if=/dev/vinhblk bs=512 count=1 status=none | hexdump -C | head
```

Expected: the hexdump contains `RAW-BLOCK-TEST`.

### Step 7: Create Filesystem

```bash
sudo apt install -y e2fsprogs
sudo mkfs.ext2 -F /dev/vinhblk
```

The `-F` option is used because this is a lab block device.

### Step 8: Mount and Use

```bash
sudo mkdir -p /mnt/vinhblk
sudo mount -t ext2 /dev/vinhblk /mnt/vinhblk
mount | grep vinhblk
df -h /mnt/vinhblk

echo "hello from Vinh's RAM block device" | sudo tee /mnt/vinhblk/test.txt
sync
cat /mnt/vinhblk/test.txt
ls -la /mnt/vinhblk
```

Expected:

```text
hello from Vinh's RAM block device
```

### Step 9: Unmount and Unload

```bash
sudo umount /mnt/vinhblk
sudo rmmod vinh_ramdisk
dmesg | tail -n 30
```

If `rmmod` says the module is in use:

```bash
mount | grep vinhblk
sudo lsof /mnt/vinhblk
sudo umount /mnt/vinhblk
sudo rmmod vinh_ramdisk
```

### Kernel API Compatibility Note

Your current Raspberry Pi kernel should support:

```c
blk_alloc_disk(&limits, NUMA_NO_NODE);
```

If it does not compile, inspect the installed headers:

```bash
grep -R "blk_alloc_disk" /lib/modules/$(uname -r)/build/include/linux/blkdev.h
```

Some older kernels use:

```c
blk_alloc_disk(NUMA_NO_NODE);
```

Use the signature that matches your installed headers. This is worth mentioning in the report because the block layer changes more often than the simple character-driver APIs.

### Report Notes

Explain:

- A character driver exposes byte-stream file operations.
- A block driver exposes disk-like sector I/O.
- `register_blkdev()` allocates a block major number.
- `blk_alloc_disk()` creates a `gendisk`.
- `set_capacity()` defines the disk size in 512-byte sectors.
- `add_disk()` makes `/dev/vinhblk` visible.
- `.submit_bio` handles read/write block requests.
- `bio_for_each_segment()` walks the memory pages in the I/O request.
- `kmap_local_page()` lets the driver access a bio page.
- `mkfs` and `mount` prove Linux can use the driver as a filesystem-backed disk.
- The disk is volatile because it is backed by RAM.

### Harder Challenges After This

Do not start these until the RAM disk works:

| Challenge | Difficulty | Comment |
|---|---:|---|
| Button debounce using delayed work | Medium | Good next improvement for the GPIO IRQ |
| sysfs status attributes | Medium | Shows Linux device model knowledge |
| `mmap()` support in character driver | Hard | Lets userspace map driver memory |
| Convert RAM disk to `blk-mq` request queue | Hard | More modern and more complex block layer |
| Partition support for `/dev/vinhblk` | Hard | Requires partition table testing |
| Add RX path to virtual network device | Very hard | Injects `sk_buff` packets back into receive path |
| USB driver | Very hard | Requires USB device matching and endpoint handling |

---

## 9. Option 9: Virtual Network Device Driver

### Goal

Create a third separate kernel module that registers a virtual Ethernet-like interface named `vinh0`.

This module is separate from the character/GPIO driver and the RAM block driver:

```text
~/SimpleLinuxDriver/Vinh-driver.ko
~/vinh_ramdisk/vinh_ramdisk.ko
~/vinh_vnet/vinh_vnet.ko
```

The first version only handles transmit. It counts outgoing packets and intentionally drops them. That still proves the Linux networking stack is calling your driver through `.ndo_start_xmit`.

### Step 1: Create Project Folder

```bash
cd ~
mkdir -p vinh_vnet
cd vinh_vnet
```

### Step 2: Create Makefile

```bash
nano Makefile
```

Content:

```make
obj-m += vinh_vnet.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
```

The command lines must start with a real tab.

### Step 3: Create `vinh_vnet.c`

```bash
nano vinh_vnet.c
```

Code:

```c
#include <linux/atomic.h>
#include <linux/etherdevice.h>
#include <linux/module.h>
#include <linux/netdevice.h>
#include <linux/skbuff.h>

#define VINH_VNET_NAME "vinh%d"

struct vinh_vnet_priv {
    atomic64_t tx_packets;
    atomic64_t tx_bytes;
    atomic64_t tx_dropped;
};

static struct net_device *vinh_dev;
static bool log_packets;
module_param(log_packets, bool, 0644);
MODULE_PARM_DESC(log_packets, "Log each transmitted packet");

static int vinh_vnet_open(struct net_device *dev)
{
    netif_carrier_on(dev);
    netif_start_queue(dev);
    netdev_info(dev, "interface opened\n");
    return 0;
}

static int vinh_vnet_stop(struct net_device *dev)
{
    netif_stop_queue(dev);
    netif_carrier_off(dev);
    netdev_info(dev, "interface stopped\n");
    return 0;
}

static netdev_tx_t vinh_vnet_start_xmit(struct sk_buff *skb,
                                        struct net_device *dev)
{
    struct vinh_vnet_priv *priv = netdev_priv(dev);
    unsigned int len = skb->len;

    atomic64_inc(&priv->tx_packets);
    atomic64_add(len, &priv->tx_bytes);
    atomic64_inc(&priv->tx_dropped);

    if (log_packets)
        netdev_info(dev, "TX packet len=%u dropped intentionally\n", len);

    dev_kfree_skb(skb);
    return NETDEV_TX_OK;
}

static void vinh_vnet_get_stats64(struct net_device *dev,
                                  struct rtnl_link_stats64 *stats)
{
    struct vinh_vnet_priv *priv = netdev_priv(dev);

    stats->tx_packets = atomic64_read(&priv->tx_packets);
    stats->tx_bytes = atomic64_read(&priv->tx_bytes);
    stats->tx_dropped = atomic64_read(&priv->tx_dropped);
}

static const struct net_device_ops vinh_vnet_ops = {
    .ndo_open = vinh_vnet_open,
    .ndo_stop = vinh_vnet_stop,
    .ndo_start_xmit = vinh_vnet_start_xmit,
    .ndo_get_stats64 = vinh_vnet_get_stats64,
    .ndo_validate_addr = eth_validate_addr,
    .ndo_set_mac_address = eth_mac_addr,
};

static void vinh_vnet_setup(struct net_device *dev)
{
    ether_setup(dev);

    dev->netdev_ops = &vinh_vnet_ops;
    dev->flags |= IFF_NOARP;
    dev->features |= NETIF_F_HW_CSUM;
    dev->min_mtu = 68;
    dev->max_mtu = ETH_DATA_LEN;

    eth_hw_addr_random(dev);
}

static int __init vinh_vnet_init(void)
{
    struct vinh_vnet_priv *priv;
    int ret;

    vinh_dev = alloc_netdev(sizeof(*priv),
                            VINH_VNET_NAME,
                            NET_NAME_UNKNOWN,
                            vinh_vnet_setup);
    if (!vinh_dev)
        return -ENOMEM;

    priv = netdev_priv(vinh_dev);
    atomic64_set(&priv->tx_packets, 0);
    atomic64_set(&priv->tx_bytes, 0);
    atomic64_set(&priv->tx_dropped, 0);

    ret = register_netdev(vinh_dev);
    if (ret) {
        pr_err("vinh_vnet: register_netdev failed: %d\n", ret);
        free_netdev(vinh_dev);
        vinh_dev = NULL;
        return ret;
    }

    pr_info("vinh_vnet: registered interface %s\n", vinh_dev->name);
    return 0;
}

static void __exit vinh_vnet_exit(void)
{
    if (vinh_dev) {
        pr_info("vinh_vnet: unregistering interface %s\n", vinh_dev->name);
        unregister_netdev(vinh_dev);
        free_netdev(vinh_dev);
        vinh_dev = NULL;
    }
}

module_init(vinh_vnet_init);
module_exit(vinh_vnet_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vinh");
MODULE_DESCRIPTION("Educational virtual Ethernet network driver");
```

### Step 4: Build and Load

```bash
make clean
make
sudo insmod ./vinh_vnet.ko log_packets=1
dmesg | tail -n 30
ip link show vinh0
```

Expected:

```text
vinh_vnet: registered interface vinh0
```

Bring it up:

```bash
sudo ip link set vinh0 up
ip link show vinh0
dmesg | tail -n 30
```

Expected:

```text
vinh0: interface opened
```

### Step 5: Create Raw Packet Test Program

This is better than relying on `ping`, because routing or ARP can stop a packet before your driver sees it.

```bash
nano send_vnet_packet.c
```

Code:

```c
#include <arpa/inet.h>
#include <errno.h>
#include <linux/if_packet.h>
#include <net/ethernet.h>
#include <net/if.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    const char *ifname = "vinh0";
    const char *payload = "hello from userspace raw packet";
    unsigned char frame[1500];
    struct sockaddr_ll addr;
    unsigned int ifindex;
    size_t payload_len;
    size_t frame_len;
    int fd;
    ssize_t sent;

    if (argc >= 2)
        ifname = argv[1];
    if (argc >= 3)
        payload = argv[2];

    ifindex = if_nametoindex(ifname);
    if (ifindex == 0) {
        fprintf(stderr, "if_nametoindex(%s) failed: %s\n",
                ifname, strerror(errno));
        return 1;
    }

    payload_len = strlen(payload);
    if (payload_len > sizeof(frame) - ETH_HLEN) {
        fprintf(stderr, "payload too large\n");
        return 1;
    }

    memset(frame, 0, sizeof(frame));
    memset(frame, 0xff, ETH_ALEN);
    frame[6] = 0x02;
    frame[7] = 0x56;
    frame[8] = 0x49;
    frame[9] = 0x4e;
    frame[10] = 0x48;
    frame[11] = 0x01;
    frame[12] = 0x88;
    frame[13] = 0xb5;
    memcpy(frame + ETH_HLEN, payload, payload_len);
    frame_len = ETH_HLEN + payload_len;

    fd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
    if (fd < 0) {
        fprintf(stderr, "socket failed: %s\n", strerror(errno));
        return 1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sll_family = AF_PACKET;
    addr.sll_ifindex = (int)ifindex;
    addr.sll_halen = ETH_ALEN;
    memset(addr.sll_addr, 0xff, ETH_ALEN);

    sent = sendto(fd, frame, frame_len, 0,
                  (struct sockaddr *)&addr, sizeof(addr));
    if (sent < 0) {
        fprintf(stderr, "sendto failed: %s\n", strerror(errno));
        close(fd);
        return 1;
    }

    printf("sent %zd bytes on %s\n", sent, ifname);
    close(fd);
    return 0;
}
```

Compile:

```bash
gcc -Wall -Wextra -o send_vnet_packet send_vnet_packet.c
```

### Step 6: Send Packets Through `vinh0`

```bash
sudo ip link set vinh0 up
sudo ./send_vnet_packet vinh0 "first virtual packet"
ip -s link show vinh0
dmesg | tail -n 50
```

Expected:

```text
sent ... bytes on vinh0
TX packet len=... dropped intentionally
```

Send several packets:

```bash
for i in 1 2 3 4 5; do
    sudo ./send_vnet_packet vinh0 "packet $i"
done

ip -s link show vinh0
```

Expected:

- TX packet count increases.
- TX byte count increases.
- TX dropped count increases.

### Step 7: Optional IP Tooling Test

```bash
sudo ip addr add 10.50.0.1/24 dev vinh0
ip addr show vinh0
ip route show dev vinh0
```

Optional:

```bash
ping -c 3 -W 1 -I vinh0 10.50.0.2 || true
ip -s link show vinh0
```

Do not use `ping` as your only proof. The raw packet sender is the direct proof that `.ndo_start_xmit` runs.

### Step 8: Unload

```bash
sudo ip link set vinh0 down
sudo rmmod vinh_vnet
dmesg | tail -n 50
```

### Common Failures

`ip link show vinh0` fails:

- The module did not load.
- Check `dmesg | tail -n 50`.

`sendto failed: Network is down`:

```bash
sudo ip link set vinh0 up
```

`socket failed: Operation not permitted`:

```bash
sudo ./send_vnet_packet vinh0 "test"
```

### Report Notes

Explain:

- `struct net_device` represents a Linux network interface.
- `alloc_netdev()` allocates the interface and private driver state.
- `ether_setup()` initializes Ethernet-like fields.
- `register_netdev()` makes the interface visible.
- `struct net_device_ops` is like `file_operations`, but for networking.
- `.ndo_start_xmit` receives outgoing `struct sk_buff` packets.
- The first version intentionally drops packets after updating statistics.
- `ip -s link show vinh0` proves the driver statistics are visible to the network stack.

---

## 10. Option 10: DMA API Demonstrator and DMA Design Notes

### Goal

Show DMA knowledge without pretending to perform a hardware DMA transfer.

This module uses the real Linux DMA API to allocate coherent DMA-safe memory. It logs:

- CPU virtual address
- DMA/bus address
- buffer size
- pattern verification result

It does not start a hardware DMA engine. That is intentional and should be stated clearly in the report.

### Step 1: Create Project Folder

```bash
cd ~
mkdir -p vinh_dma_demo
cd vinh_dma_demo
```

### Step 2: Create Makefile

```bash
nano Makefile
```

Content:

```make
obj-m += vinh_dma_demo.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
```

The command lines must start with a real tab.

### Step 3: Create `vinh_dma_demo.c`

```bash
nano vinh_dma_demo.c
```

Code:

```c
#include <linux/dma-mapping.h>
#include <linux/errno.h>
#include <linux/err.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/types.h>

#define VINH_DMA_NAME "vinh-dma-demo"
#define VINH_DMA_PATTERN 0x56494e48U
#define VINH_DMA_MAX_SIZE 65536U

static unsigned int buffer_size = 4096;
module_param(buffer_size, uint, 0444);
MODULE_PARM_DESC(buffer_size, "DMA coherent buffer size in bytes");

static struct platform_device *vinh_dma_pdev;
static void *dma_cpu_addr;
static dma_addr_t dma_bus_addr;

static int vinh_dma_fill_and_verify(void)
{
    u32 *words = dma_cpu_addr;
    unsigned int word_count = buffer_size / sizeof(*words);
    unsigned int i;

    for (i = 0; i < word_count; i++)
        words[i] = VINH_DMA_PATTERN ^ i;

    for (i = 0; i < word_count; i++) {
        if (words[i] != (VINH_DMA_PATTERN ^ i)) {
            pr_err("vinh_dma_demo: verify failed at word %u\n", i);
            return -EIO;
        }
    }

    return 0;
}

static int __init vinh_dma_demo_init(void)
{
    struct platform_device_info pdevinfo = {
        .name = VINH_DMA_NAME,
        .id = -1,
        .dma_mask = DMA_BIT_MASK(32),
    };
    int ret;

    if (buffer_size == 0 || buffer_size > VINH_DMA_MAX_SIZE ||
        buffer_size % sizeof(u32) != 0) {
        pr_err("vinh_dma_demo: buffer_size must be 4..%u and 4-byte aligned\n",
               VINH_DMA_MAX_SIZE);
        return -EINVAL;
    }

    vinh_dma_pdev = platform_device_register_full(&pdevinfo);
    if (IS_ERR(vinh_dma_pdev)) {
        ret = PTR_ERR(vinh_dma_pdev);
        pr_err("vinh_dma_demo: platform_device_register_full failed: %d\n",
               ret);
        vinh_dma_pdev = NULL;
        return ret;
    }

    ret = dma_set_mask_and_coherent(&vinh_dma_pdev->dev, DMA_BIT_MASK(32));
    if (ret) {
        pr_err("vinh_dma_demo: dma_set_mask_and_coherent failed: %d\n",
               ret);
        goto fail_unregister_device;
    }

    dma_cpu_addr = dma_alloc_coherent(&vinh_dma_pdev->dev,
                                      buffer_size,
                                      &dma_bus_addr,
                                      GFP_KERNEL);
    if (!dma_cpu_addr) {
        ret = -ENOMEM;
        pr_err("vinh_dma_demo: dma_alloc_coherent failed\n");
        goto fail_unregister_device;
    }

    ret = vinh_dma_fill_and_verify();
    if (ret)
        goto fail_free_dma;

    pr_info("vinh_dma_demo: coherent DMA buffer allocated\n");
    pr_info("vinh_dma_demo: size=%u CPU virtual=%p DMA bus=%pad\n",
            buffer_size, dma_cpu_addr, &dma_bus_addr);
    pr_info("vinh_dma_demo: CPU pattern write/read verification passed\n");
    pr_info("vinh_dma_demo: note: this demo allocates DMA-safe memory but does not start a hardware DMA transfer\n");

    return 0;

fail_free_dma:
    dma_free_coherent(&vinh_dma_pdev->dev,
                      buffer_size,
                      dma_cpu_addr,
                      dma_bus_addr);
    dma_cpu_addr = NULL;
fail_unregister_device:
    platform_device_unregister(vinh_dma_pdev);
    vinh_dma_pdev = NULL;
    return ret;
}

static void __exit vinh_dma_demo_exit(void)
{
    if (dma_cpu_addr) {
        dma_free_coherent(&vinh_dma_pdev->dev,
                          buffer_size,
                          dma_cpu_addr,
                          dma_bus_addr);
        dma_cpu_addr = NULL;
    }

    if (vinh_dma_pdev) {
        platform_device_unregister(vinh_dma_pdev);
        vinh_dma_pdev = NULL;
    }

    pr_info("vinh_dma_demo: unloaded\n");
}

module_init(vinh_dma_demo_init);
module_exit(vinh_dma_demo_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vinh");
MODULE_DESCRIPTION("Educational DMA API coherent-buffer demonstrator");
```

### Step 4: Build and Test

```bash
make clean
make
sudo insmod ./vinh_dma_demo.ko
dmesg | tail -n 40
sudo rmmod vinh_dma_demo
```

Expected:

```text
vinh_dma_demo: coherent DMA buffer allocated
vinh_dma_demo: size=4096 CPU virtual=... DMA bus=...
vinh_dma_demo: CPU pattern write/read verification passed
```

Test a different size:

```bash
sudo insmod ./vinh_dma_demo.ko buffer_size=8192
dmesg | tail -n 40
sudo rmmod vinh_dma_demo
```

### Report Notes

Explain:

- DMA means hardware moves data without the CPU copying each byte.
- Kernel code uses CPU virtual addresses.
- DMA hardware uses DMA/bus addresses.
- `dma_addr_t` stores a DMA address.
- `dma_alloc_coherent()` returns both a CPU pointer and a DMA address.
- Coherent memory avoids explicit cache sync operations.
- Streaming DMA uses `dma_map_single()` and `dma_unmap_single()`.
- A real DMAengine transfer would need `dma_request_chan()`, descriptor preparation, `dmaengine_submit()`, `dma_async_issue_pending()`, and a callback.
- This module demonstrates DMA-safe memory allocation, not a real hardware DMA transfer.

### Real DMAengine Design Skeleton

Use this as design notes, not as drop-in code:

```c
chan = dma_request_chan(dev, "tx");
if (IS_ERR(chan))
    return PTR_ERR(chan);

dma_dev = dmaengine_get_dma_device(chan);

dma_addr = dma_map_single(dma_dev, buffer, len, DMA_TO_DEVICE);
if (dma_mapping_error(dma_dev, dma_addr))
    goto fail_release_channel;

desc = dmaengine_prep_slave_single(chan,
                                   dma_addr,
                                   len,
                                   DMA_MEM_TO_DEV,
                                   DMA_PREP_INTERRUPT);
if (!desc)
    goto fail_unmap;

desc->callback = complete_fn;
desc->callback_param = context;

cookie = dmaengine_submit(desc);
dma_async_issue_pending(chan);
```

Cleanup after completion:

```c
dma_unmap_single(dma_dev, dma_addr, len, DMA_TO_DEVICE);
dma_release_channel(chan);
```

This needs a real DMA channel from Device Tree:

```dts
dmas = <...>;
dma-names = "tx";
```

Do not claim a real DMA transfer unless you can show a DMA channel, descriptor submission, callback/completion, and data moved by hardware.

---

## 10B. Hard DMA Option: DMAengine Memory-to-Memory Copy Attempt

### Goal

Try the next technical step after the coherent DMA buffer demo: a real DMAengine memory-to-memory copy.

This module:

- requests a `DMA_MEMCPY` capable DMAengine channel
- allocates coherent source and destination buffers
- fills the source buffer with a pattern
- prepares a DMA memcpy descriptor
- submits the descriptor
- starts pending DMA work
- waits for the completion callback
- verifies that destination equals source

This is intentionally a separate module. If the kernel does not expose a suitable DMA channel, this module can fail cleanly without breaking the rest of the assignment.

### Step 1: Create Project Folder

```bash
cd ~
mkdir -p vinh_dma_memcpy
cd vinh_dma_memcpy
```

### Step 2: Create Makefile

```bash
nano Makefile
```

Content:

```make
obj-m += vinh_dma_memcpy.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
```

The command lines under `all:` and `clean:` must start with a real tab.

### Step 3: Create `vinh_dma_memcpy.c`

Use the source file from the repository:

```text
examples/vinh_dma_memcpy/vinh_dma_memcpy.c
```

Copy it to the Pi as:

```text
~/vinh_dma_memcpy/vinh_dma_memcpy.c
```

### Step 4: Check DMAengine Channels

```bash
ls -1 /sys/class/dma/ || true
```

This only checks whether DMAengine channels are registered. It does not guarantee that a channel supports memory-to-memory copy.

### Step 5: Build and Test

```bash
make clean
make
sudo insmod ./vinh_dma_memcpy.ko transfer_size=4096 timeout_ms=3000
dmesg | tail -n 80
```

If the module loaded successfully:

```bash
sudo rmmod vinh_dma_memcpy
```

### Successful Expected Result

```text
vinh_dma_memcpy: DMAengine memcpy verified: 4096 bytes copied correctly
vinh_dma_memcpy: channel device=... src_dma=... dst_dma=...
```

That proves a real descriptor-based DMAengine copy completed and the callback fired.

### Clean Limitation Result

On some Raspberry Pi kernels, this may be the result:

```text
vinh_dma_memcpy: no DMA_MEMCPY-capable DMAengine channel available
```

This is not the same as a broken module. It means the module asked for a `DMA_MEMCPY` channel, but the kernel did not provide one. Keep this as evidence of a correct technical investigation.

Good report wording:

```text
The coherent DMA demo proves DMA-safe allocation and DMA bus addresses.
The DMAengine memcpy module attempts a real descriptor-based DMA transfer.
If no DMA_MEMCPY channel is available on the Raspberry Pi kernel, the module fails safely and documents the platform limitation.
```

### Optional Official `dmatest`

Linux includes an official DMAengine test module:

This is optional. Some Raspberry Pi kernels do not install `dmatest.ko`.

Check first:

```bash
modinfo dmatest
```

If the result is:

```text
modinfo: ERROR: Module dmatest not found.
modprobe: FATAL: Module dmatest not found in directory /lib/modules/...
```

then the helper module is not available for this kernel. This is not caused by unloading modules. `rmmod` and `modprobe -r` unload modules from memory; they do not delete `.ko` files from `/lib/modules/$(uname -r)`.

Verify with:

```bash
find /lib/modules/$(uname -r) -name '*dmatest*'
zgrep CONFIG_DMATEST /proc/config.gz 2>/dev/null || grep CONFIG_DMATEST /boot/config-$(uname -r) 2>/dev/null
```

If `dmatest` is missing, skip it and continue with `vinh_dma_memcpy.ko`.

```bash
modinfo dmatest
sudo modprobe dmatest iterations=1 timeout=3000 run=1 wait=1
dmesg | grep -i dmatest | tail -n 50
sudo modprobe -r dmatest
```

If `/sys/class/dma/` lists a channel, try that channel explicitly:

```bash
ls -1 /sys/class/dma/
sudo modprobe dmatest iterations=1 timeout=3000 channel=dma0chan0 run=1 wait=1
dmesg | grep -i dmatest | tail -n 50
sudo modprobe -r dmatest
```

Replace `dma0chan0` with the actual channel name.

### Functions to Explain

| Function | Meaning |
|---|---|
| `dma_cap_zero()` | Clears the DMA capability mask |
| `dma_cap_set(DMA_MEMCPY, mask)` | Requests memory-to-memory copy capability |
| `dma_request_channel()` | Requests a channel matching the capability mask |
| `dmaengine_get_dma_device()` | Gets the DMA device used for DMA allocation |
| `dma_alloc_coherent()` | Allocates CPU-visible and DMA-visible memory |
| `dmaengine_prep_dma_memcpy()` | Creates a memcpy DMA descriptor |
| `dmaengine_submit()` | Submits the descriptor |
| `dma_async_issue_pending()` | Starts queued DMA work |
| `wait_for_completion_timeout()` | Waits for the callback |
| `dma_async_is_tx_complete()` | Checks completion status |
| `dmaengine_terminate_sync()` | Stops outstanding DMA work before cleanup |
| `dma_release_channel()` | Releases the DMA channel |

### Evidence to Capture

Successful path:

```text
make success
insmod success
dmesg shows DMAengine memcpy verified
dmesg shows channel device and DMA addresses
rmmod success
```

Clean limitation path:

```text
make success
ls -1 /sys/class/dma/
insmod returns no DMA_MEMCPY-capable DMAengine channel available
optional dmatest result
```

---

## 11. Final Part 2 Demo Order

Use this order during the final assessment:

```bash
make clean
make
sudo insmod ./Vinh-driver.ko

lsmod | grep -i vinh
ls -l /dev/Vinh-driver
dmesg | tail -n 30

sudo cat /dev/Vinh-driver

echo "7" | sudo tee /dev/Vinh-driver
sudo cat /dev/Vinh-driver

gcc -Wall -Wextra -o ioctl_test ioctl_test.c
sudo ./ioctl_test

gcc -Wall -Wextra -o poll_test poll_test.c
./poll_test

gcc -Wall -Wextra -o button_test button_test.c
./button_test

dmesg | tail -n 50

sudo rmmod Vinh_driver
```

For `poll_test`, run the write command from another terminal while it waits:

```bash
echo "event" | sudo tee /dev/Vinh-driver
```

After the character/GPIO driver demo, run the block-device demo separately:

```bash
cd ~/vinh_ramdisk
make clean
make
sudo insmod ./vinh_ramdisk.ko

lsmod | grep vinh_ramdisk
lsblk -o NAME,MAJ:MIN,SIZE,TYPE,MOUNTPOINTS
ls -l /dev/vinhblk

printf "RAW-BLOCK-TEST\n" | sudo dd of=/dev/vinhblk bs=512 count=1 conv=notrunc
sudo dd if=/dev/vinhblk bs=512 count=1 status=none | hexdump -C | head

sudo mkfs.ext2 -F /dev/vinhblk
sudo mkdir -p /mnt/vinhblk
sudo mount -t ext2 /dev/vinhblk /mnt/vinhblk
echo "hello block device" | sudo tee /mnt/vinhblk/test.txt
cat /mnt/vinhblk/test.txt
df -h /mnt/vinhblk

sudo umount /mnt/vinhblk
sudo rmmod vinh_ramdisk
dmesg | tail -n 50
```

After the block-device demo, run the virtual-network demo separately:

```bash
cd ~/vinh_vnet
make clean
make
sudo insmod ./vinh_vnet.ko log_packets=1

lsmod | grep vinh_vnet
ip link show vinh0
ip -d link show vinh0

sudo ip link set vinh0 up
ip link show vinh0

gcc -Wall -Wextra -o send_vnet_packet send_vnet_packet.c
sudo ./send_vnet_packet vinh0 "first virtual packet"
for i in 1 2 3; do
    sudo ./send_vnet_packet vinh0 "packet $i"
done

ip -s link show vinh0
dmesg | tail -n 50

sudo ip link set vinh0 down
sudo rmmod vinh_vnet
dmesg | tail -n 50
```

After the virtual-network demo, run the DMA API demonstrator:

```bash
cd ~/vinh_dma_demo
make clean
make
sudo insmod ./vinh_dma_demo.ko
dmesg | tail -n 40
sudo rmmod vinh_dma_demo

sudo insmod ./vinh_dma_demo.ko buffer_size=8192
dmesg | tail -n 40
sudo rmmod vinh_dma_demo
```

After the coherent DMA demo, run the DMAengine memcpy attempt:

```bash
cd ~/vinh_dma_memcpy
make clean
make
ls -1 /sys/class/dma/ || true
sudo insmod ./vinh_dma_memcpy.ko transfer_size=4096 timeout_ms=3000
dmesg | tail -n 80
sudo rmmod vinh_dma_memcpy
```

If `insmod` fails because no `DMA_MEMCPY` channel is available, use the `dmesg` output as platform-limitation evidence.

---

## 12. What to Capture for the Report

For every option, capture:

```text
1. Source code snippet
2. Build command
3. Load command
4. Test command
5. Expected output
6. Actual screenshot
7. Explanation
8. Problem/fix if anything failed
```

Minimum screenshots/photos for excellence:

```text
make success
insmod + lsmod
/dev/Vinh-driver exists
cat read test
C char-by-char reader
write + readback test
ioctl_test
dmesg logs
poll test
7-segment wiring photo
7-segment showing a digit
button wiring photo
button_test count changing
vinh_ramdisk build success
lsblk showing /dev/vinhblk
raw dd/hexdump block test
mkfs.ext2 success
mounted RAM disk file write/read
vinh_vnet build success
ip link showing vinh0
send_vnet_packet output
ip -s link showing TX counters
dmesg showing ndo_start_xmit packet logs
vinh_dma_demo build success
dmesg showing CPU virtual and DMA bus addresses
dmesg showing DMA buffer verification passed
DMA buffer-size parameter test
vinh_dma_memcpy build success
vinh_dma_memcpy dmesg showing either verified DMAengine copy or no-channel limitation
final rmmod
```
