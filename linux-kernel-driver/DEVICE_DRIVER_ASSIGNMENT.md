# Device Driver Assignment Guide with Raspberry Pi 3 Model B/B+

This guide is written as a step-by-step learning path for the assignment.

Target hardware: Raspberry Pi 3 Model B or Raspberry Pi 3 Model B+.

Both boards can run Raspberry Pi OS Linux, load kernel modules with `insmod`, and expose GPIO pins to Linux kernel drivers. The Model B+ is a little nicer if the price is close because it has better networking and thermal behavior, but either board is suitable for this assignment.

Important hardware reality first:

- Use Raspberry Pi OS directly on the Pi for the final driver and GPIO demo.
- You may still use a Linux VM on your laptop for early character-driver practice before the Pi arrives.
- For the 7-segment display and button extension, use the Pi's 40-pin GPIO header directly from your kernel module.
- The Pi GPIO pins are 3.3 V only. Do not connect 5 V logic to a GPIO pin.

Recommended target for a strong submission:

1. Part 1a: build, load, test the Apriorit simple character driver.
2. Part 1b: rename it to `lastname-driver`, change the welcome text, write a C test program that reads character by character.
3. Part 2 option 1: add `write()` with a dynamic limited kernel buffer.
4. Part 2 option 2: add `ioctl()` commands such as clear buffer and get buffer size.
5. Part 2 option 3: add blocking read and `poll()`/`select()` support.
6. Part 2 option 4: connect a 7-segment display to Raspberry Pi GPIO and control it from your kernel driver.
7. Part 2 option 5: add a GPIO button interrupt and report button events through your driver.
8. Optional stretch: implement a tiny RAM block device driver.
9. Advanced stretch: implement a virtual network device.

---

## 0. What You Are Building

Userspace programs cannot directly access kernel internals. A Linux device driver provides a controlled interface.

For this assignment, the interface is a character device:

```text
user program / cat / echo
        |
        v
/dev/lastname-driver
        |
        v
Linux kernel file_operations
        |
        v
your driver buffer / command handling
        |
        v
Raspberry Pi GPIO API in kernel
        |
        v
7-segment display and button
```

A character device behaves like a file. When a userspace program calls:

- `open("/dev/lastname-driver", ...)`, the kernel calls your driver's `.open`.
- `read(fd, buffer, count)`, the kernel calls your driver's `.read`.
- `write(fd, buffer, count)`, the kernel calls your driver's `.write`.
- `close(fd)`, the kernel calls your driver's `.release`.

The important table in the driver is `struct file_operations`. It connects normal file operations to your C functions.

---

## 1. Setup: Raspberry Pi 3

Do the final version on the Raspberry Pi, not directly in Windows.

Recommended board setup:

- Raspberry Pi 3 Model B or Model B+.
- Official or good-quality 5 V, 2.5 A power supply.
- 16 GB or larger microSD card.
- Raspberry Pi OS Lite, 32-bit is fine and lighter on the Pi 3's 1 GB RAM.
- Enable SSH in Raspberry Pi Imager so you can work from your laptop terminal.

On first boot:

```bash
sudo raspi-config
```

Useful settings:

- Set hostname, locale, keyboard, and Wi-Fi if needed.
- Enable SSH if you did not already enable it in Raspberry Pi Imager.
- Leave SPI/I2C disabled unless you need them for another extension.

Update the system, reboot, then install build tools and kernel headers:

```bash
sudo apt update
sudo apt full-upgrade -y
sudo reboot
```

After reconnecting:

```bash
sudo apt install -y build-essential git kmod gcc make raspberrypi-kernel-headers
uname -r
ls -ld /lib/modules/$(uname -r)/build
```

Why these commands matter:

- `build-essential` installs the compiler and normal C build tools.
- `raspberrypi-kernel-headers` installs Raspberry Pi kernel headers.
- Kernel modules must be compiled against the running kernel version.
- `/lib/modules/$(uname -r)/build` is where the kernel build system expects to find headers and Makefiles.

Do not use WSL for the main assignment unless your teacher specifically allows it. WSL kernel module development is possible only with extra custom-kernel work, and it does not give you Raspberry Pi GPIO hardware.

Optional before the Pi arrives:

- Practice Parts 1a through 2 option 3 in an Ubuntu VM.
- Move the code to the Pi for the GPIO display and button work.

---

## 2. Part 1a: Build and Test the Apriorit Driver

Clone the tutorial code:

```bash
git clone https://github.com/apriorit/SimpleLinuxDriver.git
cd SimpleLinuxDriver
ls
```

You should see files similar to:

```text
Makefile
README.md
device_file.c
device_file.h
main.c
```

Build it:

```bash
make
ls -l *.ko
```

Load it:

```bash
sudo make load
```

If the Makefile load target does not work on your machine, load the `.ko` directly:

```bash
sudo insmod ./*.ko
```

Check that the module is loaded:

```bash
lsmod | grep simple
cat /proc/devices | grep simple
ls -l /dev/simple-driver
dmesg | tail -n 30
```

Test the device:

```bash
sudo cat /dev/simple-driver
```

Expected idea:

```text
Hello world from kernel mode!
```

Unload it:

```bash
sudo make unload
```

Or:

```bash
sudo rmmod simple-module
```

If `rmmod` says the module name is different, check:

```bash
lsmod | grep simple
```

### Theory: what just happened?

`make` compiled your `.c` files into a `.ko` kernel object. A `.ko` is not a normal userspace program. It is code that can be linked into the running kernel.

`insmod` inserts the module into the kernel. The module's `module_init(...)` function is called. In the Apriorit driver, the init function registers a character device and creates a `/dev` node.

`rmmod` removes the module. The module's `module_exit(...)` function is called. The driver must undo what it created: destroy the device, destroy the class, delete the `cdev`, unregister the device numbers, and free memory.

`dmesg` reads kernel log messages. Your driver cannot use normal `printf()` inside kernel code. It uses kernel logging such as `pr_notice()`, `pr_info()`, or `pr_err()`.

`/proc/devices` shows registered character/block device major numbers. It proves the kernel knows about the driver.

`/dev/simple-driver` is the device file used by userspace. It is the entry point for `cat`, `echo`, and your own test programs.

---

## 3. Part 1b: Rename and Change the Welcome Text

Replace `lastname` below with your real last name in lowercase.

Example:

```text
jansen-driver
```

Search for all names:

```bash
grep -R "simple-driver\|Simple-driver\|simple_driver\|simple-module\|Hello world" .
```

Change these categories:

- Device name string: `simple-driver` -> `lastname-driver`
- Class name string: `simple-driver-class` or similar -> `lastname-driver-class`
- Log prefix: `Simple-driver:` -> `Lastname-driver:`
- Welcome text: `Hello world from kernel mode!` -> your own message
- Optional module target: `simple-module` -> `lastname-driver`
- C identifiers: use underscores, for example `lastname_driver_init`, because C function names cannot contain `-`.

Examples:

```c
static const char device_name[] = "lastname-driver";
static const char class_name[] = "lastname-driver-class";
static const char g_welcome[] = "Welcome from VINH's Linux kernel driver!\n";
```

Clean and rebuild:

```bash
make clean
make
sudo make load
```

Test:

```bash
ls -l /dev/Vinh-driver
cat /dev/Vinh-driver
dmesg | tail -n 30
```

Unload before changing code again:

```bash
sudo make unload
```

### Theory: names in kernel drivers

There are several names, and they are not all the same thing:

- The module file is the `.ko` file, for example `lastname-driver.ko`.
- The device name is the string that appears in `/proc/devices`.
- The device node is the file under `/dev`, for example `/dev/lastname-driver`.
- C function names must use valid C identifiers, so use `lastname_driver_read`, not `lastname-driver-read`.

---

## 4. Part 1b C Test Program: Read Character by Character

Create `read_Vinh_driver.c`:

```c
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    const char *path = "/dev/Vinh-driver";
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        fprintf(stderr, "open(%s) failed: %s\n", path, strerror(errno));
        return 1;
    }

    for (;;) {
        char c;
        ssize_t n = read(fd, &c, 1);

        if (n < 0) {
            fprintf(stderr, "read failed: %s\n", strerror(errno));
            close(fd);
            return 1;
        }

        if (n == 0) {
            break; /* EOF */
        }

        printf("%c", c);
    }

    close(fd);
    return 0;
}
```

Compile and run:

```bash
gcc -Wall -Wextra -o read_Vinh_driver read_Vinh_driver.c
./read_Vinh_driver
```

If permission is denied, use one of these for testing:

```bash
sudo ./read_lastname_driver
```

Or, for a temporary lab-only permission change:

```bash
sudo chmod 666 /dev/lastname-driver
./read_lastname_driver
```

### Theory: why read returns 0

In a normal file, `read()` returns:

- Positive number: number of bytes read.
- `0`: end of file.
- Negative number: error, with `errno` set in userspace.

Your driver follows the same convention. The driver tracks the current file offset through the `loff_t *position` argument. Once the offset reaches the end of the welcome string, the driver returns `0`, so `cat` and your test program stop reading.

---

## 5. Theory You Must Explain in the Logbook

### `copy_to_user()`

The driver's `.read` function receives a userspace pointer. Kernel code must not directly dereference that pointer.

Bad idea:

```c
user_buffer[0] = kernel_buffer[0]; /* Do not do this in a driver. */
```

Correct idea:

```c
if (copy_to_user(user_buffer, kernel_buffer, count) != 0)
    return -EFAULT;
```

`copy_to_user()` copies data from kernel memory to userspace memory. It also handles safety checks. If it cannot copy everything, it returns a nonzero value. Driver code normally converts that to `-EFAULT`.

### `copy_from_user()`

The reverse operation is used in `.write`:

```c
if (copy_from_user(kernel_buffer, user_buffer, count) != 0)
    return -EFAULT;
```

It copies data from the userspace program into memory owned by the kernel driver.

### `register_chrdev()` vs `alloc_chrdev_region() + cdev_add()`

Older/simple tutorials often use:

```c
register_chrdev(0, "name", &fops);
```

This registers a character device major number and connects it to `file_operations`. It is compact, but less flexible.

Modern drivers usually use:

```c
alloc_chrdev_region(&devno, 0, 1, "name");
cdev_init(&cdev, &fops);
cdev_add(&cdev, devno, 1);
```

This separates the steps:

- `alloc_chrdev_region()` reserves a major/minor number range.
- `cdev_init()` connects your `struct cdev` with your `file_operations`.
- `cdev_add()` makes the character device live in the kernel.

Neither approach alone guarantees a visible file under `/dev`.

### `device_create()`

`device_create()` creates a device object in sysfs. On normal Linux systems, `udev` sees that event and creates the `/dev/lastname-driver` device node.

So:

- `alloc_chrdev_region()` / `register_chrdev()` means "kernel, reserve this device number."
- `cdev_add()` means "kernel, route file operations to my driver."
- `device_create()` means "make this device visible so userspace can open `/dev/...`."

### Why kernel code is dangerous

A normal C program crash usually kills only that program. A kernel driver bug can crash the Raspberry Pi or corrupt kernel memory. That is why you:

- Keep SSH access ready, and be prepared to reboot the Pi.
- Keep a copy of working code before loading a new module.
- Back up the microSD card or keep the project in git.
- Check return values.
- Free resources on error paths.
- Keep buffers bounded.
- Avoid dereferencing userspace pointers directly.

---

## 6. Part 2 Option 1: Add `write()` and a Dynamic Limited Buffer

For the detailed, corrected Part 2 implementation sequence, use `PART2_DETAILED_IMPLEMENTATION_GUIDE.md`. The sections below are useful as reference, but the detailed guide gives the safer order: implement one feature, rebuild, reload, test, screenshot, then continue.

Important order correction: the `echo ... | tee /dev/lastname-driver` commands in this section are **verification tests after the write feature is implemented**. Do not run them before adding `.write`; the original Apriorit driver is read-only, so writing to the device can fail with errors such as `Invalid argument`.

Use this implementation order:

1. Add the dynamic bounded kernel buffer.
2. Add `device_file_write()`.
3. Connect it in `struct file_operations` with `.write = device_file_write`.
4. Rebuild with `make clean && make`.
5. Unload the old module.
6. Load the rebuilt module.
7. Then run the `echo`, `tee`, and `cat` tests.

Goal: instead of always reading a fixed welcome string, the driver stores a buffer that userspace can overwrite.

Target behavior after implementation:

```bash
echo "5" | sudo tee /dev/Vinh-driver
cat /dev/Vinh-driver
```

Expected:

```text
5
```

Then:

```bash
echo "Driver controlled text" | sudo tee /dev/lastname-driver
cat /dev/lastname-driver
```

Expected:

```text
Driver controlled text
```

### Kernel design

Make sure the driver source includes the kernel headers needed for memory allocation, string handling, locking, and userspace copying:

```c
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>
```

Add these globals to the driver source:

```c
#define VINH_BUFFER_CAPACITY 256

static char *device_buffer;
static size_t device_buffer_size;
static DEFINE_MUTEX(device_buffer_lock);
```

In module init or register function, allocate memory:

```c
device_buffer = kzalloc(VINH_BUFFER_CAPACITY, GFP_KERNEL);
if (!device_buffer)
    return -ENOMEM;

strscpy(device_buffer, "Welcome from VINH's writable driver!\n",
        VINH_BUFFER_CAPACITY);
device_buffer_size = strlen(device_buffer);
```

In module exit or unregister function:

```c
kfree(device_buffer);
device_buffer = NULL;
device_buffer_size = 0;
```

Add `.write` to `struct file_operations`:

```c
static const struct file_operations lastname_driver_fops = {
    .owner = THIS_MODULE,
    .read = device_file_read,
    .write = device_file_write,
    .open = device_file_open,
    .release = device_file_release,
};
```

Example `.write` function:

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

    device_buffer_size = bytes_to_copy;
    *position = 0;

    mutex_unlock(&device_buffer_lock);
    return bytes_to_copy;
}
```

Update `.read` so it reads from `device_buffer`:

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

### Theory: dynamic buffer

The original tutorial has a static string compiled into the driver. A dynamic buffer is allocated at runtime using kernel memory allocation.

In kernel code:

- Use `kmalloc()` or `kzalloc()`, not userspace `malloc()`.
- Use `kfree()`, not userspace `free()`.
- Use `GFP_KERNEL` for normal sleepable kernel allocations.
- Keep the buffer size limited. Never trust userspace `count`.

### Theory: mutex

Two processes can access `/dev/lastname-driver` at the same time. For example, one process could read while another writes.

The mutex prevents both functions from changing/reading shared buffer state at the same time.

Use a mutex here because `.read` and `.write` run in process context and are allowed to sleep. Do not use a mutex inside a real interrupt handler.

---

## 7. Part 2 Option 2: Add `ioctl()` Commands

Goal: support commands that are not naturally plain read/write.

Useful commands:

- Clear the buffer.
- Get current buffer size.
- Set display mode for the Raspberry Pi GPIO display.

Create a shared header `lastname_ioctl.h`:

```c
#ifndef VINH_IOCTL_H_
#define VINH_IOCTL_H_

#include <linux/ioctl.h>

#define VINH_IOC_MAGIC 'L'

#define VINH_IOC_CLEAR    _IO(VINH_IOC_MAGIC, 0)
#define VINH_IOC_GET_SIZE _IOR(VINH_IOC_MAGIC, 1, int)

#endif
```

Include this header from both the kernel driver source and the userspace `ioctl_test.c` program. If your kernel source and userspace test live in different folders, keep one copy in a shared `include/` folder or copy the exact same command definitions into both places.

Add `.unlocked_ioctl`:

```c
static const struct file_operations lastname_driver_fops = {
    .owner = THIS_MODULE,
    .read = device_file_read,
    .write = device_file_write,
    .unlocked_ioctl = device_file_ioctl,
    .open = device_file_open,
    .release = device_file_release,
};
```

Example handler:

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

Userspace test program:

```c
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "lastname_ioctl.h"

int main(void)
{
    int size = 0;
    int fd = open("/dev/lastname-driver", O_RDWR);
    if (fd < 0) {
        perror("open");
        return 1;
    }

    if (ioctl(fd, VINH_IOC_GET_SIZE, &size) < 0) {
        perror("ioctl GET_SIZE");
        close(fd);
        return 1;
    }

    printf("buffer size: %d\n", size);

    if (ioctl(fd, VINH_IOC_CLEAR) < 0) {
        perror("ioctl CLEAR");
        close(fd);
        return 1;
    }

    close(fd);
    return 0;
}
```

Compile:

```bash
gcc -Wall -Wextra -o ioctl_test ioctl_test.c
sudo ./ioctl_test
sudo cat /dev/Vinh-driver
```

### Theory: why `ioctl()` exists

`read()` and `write()` move bytes. Some device operations are commands rather than byte streams. Examples:

- Reset device.
- Query status.
- Set mode.
- Configure speed.

`ioctl()` gives a file descriptor device-specific commands while still using the same `/dev/lastname-driver` file.

---

## 8. Part 2 Option 3: Blocking Read and `poll()`

Goal: make a userspace program wait until new data arrives instead of constantly looping.

Add the needed headers:

```c
#include <linux/poll.h>
#include <linux/wait.h>
```

Add:

```c
static DECLARE_WAIT_QUEUE_HEAD(device_read_queue);
static unsigned long device_generation;
```

In `.write`, after changing the buffer:

```c
device_generation++;
wake_up_interruptible(&device_read_queue);
```

Add `.poll`:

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

Add it to `file_operations`:

```c
.poll = device_file_poll,
```

For true blocking behavior in `.read`, add this before copying:

```c
if (device_buffer_size == 0) {
    mutex_unlock(&device_buffer_lock);

    if (file_ptr->f_flags & O_NONBLOCK)
        return -EAGAIN;

    if (wait_event_interruptible(device_read_queue, device_buffer_size > 0))
        return -ERESTARTSYS;

    if (mutex_lock_interruptible(&device_buffer_lock))
        return -ERESTARTSYS;
}
```

### Theory: wait queues

A wait queue lets the kernel put a process to sleep until something happens.

For example:

1. A process calls `read()` on an empty device.
2. Your driver places that process on a wait queue.
3. Another process writes data.
4. The driver calls `wake_up_interruptible()`.
5. The sleeping reader wakes up and continues.

This is much better than making userspace repeatedly check the device in a busy loop.

### Theory: `poll()` and `select()`

Userspace programs often need to wait for multiple things:

- Keyboard input.
- Network socket.
- Serial port.
- Your driver.

`poll()` and `select()` ask: "Which file descriptors are ready?" Your driver's `.poll` function answers for your device.

---

## 9. Raspberry Pi 3 GPIO 7-Segment Display Extension

This part uses the Raspberry Pi 3 as the Linux computer and as the GPIO controller. Your kernel module receives normal file operations through `/dev/lastname-driver`, then drives GPIO pins through the Linux GPIO API.

Suggested demonstration:

```bash
echo "7" | sudo tee /dev/lastname-driver
```

The first character written to your driver is stored in the kernel buffer and displayed on the 7-segment display.

### Hardware needed

- Raspberry Pi 3 Model B or Model B+ running Raspberry Pi OS.
- 1-digit 7-segment display.
- 7 or 8 resistors, 220 ohm to 330 ohm.
- Breadboard and jumper wires.
- Optional push button.

Do not connect LED segments without resistors. Also remember that Raspberry Pi GPIO pins are 3.3 V only and are not 5 V tolerant.

### Hardware setup checklist

Before wiring, identify which hardware path you are using:

- If you have a Raspberry Pi 3, wire the display directly to the Pi GPIO header. This is the correct setup for a real Linux kernel GPIO driver.
- If you only have a Pico W, do not wire the display to the Linux driver directly. The Pico W cannot load Linux kernel modules. Use the Pico W only as a separate USB-serial peripheral, or borrow/buy a Raspberry Pi for the final GPIO demo.

For the Raspberry Pi 3 setup, use this order:

1. Shut the Raspberry Pi down fully:

```bash
sudo poweroff
```

2. Disconnect power from the Pi.
3. Place the 7-segment display across the center gap of the breadboard.
4. Find the display type:
   - Common cathode: common pin connects to GND.
   - Common anode: common pin connects to 3V3.
5. Find the display pinout from its datasheet if possible. Do not assume all 7-segment displays have the same pin order.
6. Put one resistor in series with each segment line. Recommended value: 330 ohm.
7. Wire the segment lines from Pi GPIO pins to resistors, then from resistors to display segments.
8. Wire the display common pin last.
9. Check every wire against the table below before powering the Pi again.

Segment names:

```text
      a
     ---
  f |   | b
     -g-
  e |   | c
     ---
      d
```

The decimal point is optional. Skip it unless you want an eighth GPIO output.

Use BCM GPIO names in code. Physical pin numbers are only for wiring on the 40-pin header.

### Common cathode wiring

Example wiring:

```text
BCM GPIO17, physical pin 11 -> resistor -> segment a
BCM GPIO27, physical pin 13 -> resistor -> segment b
BCM GPIO22, physical pin 15 -> resistor -> segment c
BCM GPIO5,  physical pin 29 -> resistor -> segment d
BCM GPIO6,  physical pin 31 -> resistor -> segment e
BCM GPIO13, physical pin 33 -> resistor -> segment f
BCM GPIO19, physical pin 35 -> resistor -> segment g

Display common cathode -> Pi GND, for example physical pin 6
```

For common cathode, a GPIO output value of `1` turns a segment on.

### Common anode wiring

Use the same segment GPIO mapping, but connect the display common anode to Pi 3V3 instead of GND:

```text
Display common anode -> Pi 3V3, for example physical pin 1

BCM GPIO17, physical pin 11 -> resistor -> segment a
BCM GPIO27, physical pin 13 -> resistor -> segment b
BCM GPIO22, physical pin 15 -> resistor -> segment c
BCM GPIO5,  physical pin 29 -> resistor -> segment d
BCM GPIO6,  physical pin 31 -> resistor -> segment e
BCM GPIO13, physical pin 33 -> resistor -> segment f
BCM GPIO19, physical pin 35 -> resistor -> segment g
```

For common anode, a GPIO output value of `0` turns a segment on. That is why the driver has the `common_anode` module parameter.

Optional button:

```text
BCM GPIO26, physical pin 37 -> button -> GND
BCM GPIO26, physical pin 37 -> 10k resistor -> 3V3
```

If your display is common anode:

- Common pin goes to 3V3.
- Segment logic is inverted: `0` turns a segment on, `1` turns it off.
- Load the module with `common_anode=1` if you use the module parameter shown below.

### Safe first hardware test

Before using the kernel driver, test one segment manually with the Pi powered off.

For a common cathode display:

```text
Pi physical pin 1, 3V3 -> 330 ohm resistor -> segment a
Display common cathode -> Pi GND, physical pin 6
```

Power the Pi. Segment `a` should light. Then power off and remove this temporary test wire.

For a common anode display:

```text
Pi physical pin 1, 3V3 -> display common anode
Segment a -> 330 ohm resistor -> Pi GND, physical pin 6
```

Power the Pi. Segment `a` should light. Then power off and remove this temporary test wire.

If the segment does not light:

- The display type may be wrong.
- The segment pin may be wrong.
- The display may be rotated.
- The resistor may not be connected in series.
- The breadboard row may not be the row you think it is.

Do not proceed to the kernel driver until at least one segment can be lit with this simple test.

### Chosen hard path: GPIO descriptors with Device Tree overlay

During testing, the GPIO lines existed and were visible in `/sys/kernel/debug/gpio` and `gpioinfo`, but `gpio_request(17)` returned `-EPROBE_DEFER` (`-517`). This showed the problem was not the physical wiring but the legacy integer GPIO API on the current Raspberry Pi kernel. I added detailed `pr_err` logging around `gpio_request()` and `gpio_direction_output()` to locate the exact failing call.

Possible paths:

| Option | Difficulty | Recommendation |
|---|---:|---|
| Use older Raspberry Pi OS image, as assignment hint says | Medium | Best if the teacher expects the old `gpio.h` API |
| Convert GPIO to descriptor + Device Tree overlay | Hard | Best technical solution, but more time |
| Make GPIO optional and continue without display | Easy | Acceptable only if enough other extras already work | 
| Direct GPIO register access with `ioremap` | Medium | Works on Pi 3, but less clean than GPIO API |

Chosen solution: convert the GPIO extension to the modern descriptor-based GPIO API and declare the segment pins in a Device Tree overlay. This is technically stronger than using a temporary workaround because the hardware resources are described outside the driver, and the driver requests GPIO descriptors from the kernel instead of assuming that raw integer GPIO numbers are valid.

#### Descriptor/Device Tree file map

Create these files in the driver folder on the Raspberry Pi:

```text
~/SimpleLinuxDriver/
    Makefile
    main.c
    device_file.c
    device_file.h
    vinh-sevenseg-overlay.dts   Device Tree overlay source
    vinh-sevenseg.dtbo          compiled overlay output
```

The overlay file describes the hardware. The kernel module consumes that description.

#### Step 1: create the overlay source

Create:

```bash
nano vinh-sevenseg-overlay.dts
```

For a common-cathode display, save this:

```dts
/dts-v1/;
/plugin/;

/ {
    compatible = "brcm,bcm2835";

    fragment@0 {
        target-path = "/";
        __overlay__ {
            vinh_sevenseg: vinh-sevenseg {
                compatible = "vinh,sevenseg";
                status = "okay";

                /*
                 * Segment order: a, b, c, d, e, f, g
                 * GPIO_ACTIVE_HIGH is encoded as 0.
                 */
                segment-gpios = <&gpio 17 0>,
                                <&gpio 27 0>,
                                <&gpio 22 0>,
                                <&gpio 5  0>,
                                <&gpio 6  0>,
                                <&gpio 19 0>,
                                <&gpio 13 0>;
            };
        };
    };
};
```

For a common-anode display, use `1` instead of `0` for each GPIO flag. That marks the line as active-low, so the descriptor API can keep using logical values.

#### Step 2: compile and install the overlay

Install the compiler if needed:

```bash
sudo apt install -y device-tree-compiler
```

Compile:

```bash
dtc -@ -I dts -O dtb -o vinh-sevenseg.dtbo vinh-sevenseg-overlay.dts
```

Install to the Raspberry Pi overlay folder:

```bash
if [ -d /boot/firmware/overlays ]; then
    sudo cp vinh-sevenseg.dtbo /boot/firmware/overlays/
else
    sudo cp vinh-sevenseg.dtbo /boot/overlays/
fi
```

Enable it in the boot config:

```bash
if [ -f /boot/firmware/config.txt ]; then
    sudo nano /boot/firmware/config.txt
else
    sudo nano /boot/config.txt
fi
```

Add this line at the end:

```text
dtoverlay=vinh-sevenseg
```

Reboot:

```bash
sudo reboot
```

After reboot, verify the overlay node exists:

```bash
ls /proc/device-tree/vinh-sevenseg
tr -d '\0' < /proc/device-tree/vinh-sevenseg/compatible
```

Expected compatible string:

```text
vinh,sevenseg
```

#### Step 3: replace legacy GPIO includes

In `device_file.c`, remove the old legacy GPIO include if present:

```c
#include <linux/gpio.h>
```

Use descriptor/platform headers instead:

```c
#include <linux/err.h>
#include <linux/gpio/consumer.h>
#include <linux/mod_devicetable.h>
#include <linux/of.h>
#include <linux/platform_device.h>
```

#### Step 4: replace integer GPIO array with descriptor storage

Remove the old array:

```c
static const int segment_gpios[VINH_SEGMENT_COUNT] = {
    17, 27, 22, 5, 6, 19, 13
};
```

Use:

```c
#define VINH_SEGMENT_COUNT 7

static struct gpio_descs *segment_descs;
```

Keep the digit masks:

```c
static const unsigned char digit_masks[10] = {
    0x3f, /* 0: a b c d e f */
    0x06, /* 1: b c */
    0x5b, /* 2: a b d e g */
    0x4f, /* 3: a b c d g */
    0x66, /* 4: b c f g */
    0x6d, /* 5: a c d f g */
    0x7d, /* 6: a c d e f g */
    0x07, /* 7: a b c */
    0x7f, /* 8: all */
    0x6f, /* 9: a b c d f g */
};
```

#### Step 5: update the segment helper functions

Use descriptor-based writes:

```c
static void sevenseg_set_segment(unsigned int index, bool on)
{
    if (!segment_descs || index >= segment_descs->ndescs)
        return;

    gpiod_set_value_cansleep(segment_descs->desc[index], on);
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

No manual common-anode inversion is needed here if the overlay uses active-low flags. `gpiod_set_value_cansleep()` takes a logical value and the GPIO framework applies active-high or active-low semantics.

#### Step 6: add a platform driver probe/remove

Add this in `device_file.c`:

```c
static int vinh_sevenseg_probe(struct platform_device *pdev)
{
    segment_descs = devm_gpiod_get_array(&pdev->dev,
                                         "segment",
                                         GPIOD_OUT_LOW);
    if (IS_ERR(segment_descs)) {
        return dev_err_probe(&pdev->dev,
                             PTR_ERR(segment_descs),
                             "failed to get segment GPIOs\n");
    }

    if (segment_descs->ndescs < VINH_SEGMENT_COUNT) {
        dev_err(&pdev->dev,
                "expected %u segment GPIOs, got %u\n",
                VINH_SEGMENT_COUNT,
                segment_descs->ndescs);
        return -EINVAL;
    }

    sevenseg_clear();
    dev_info(&pdev->dev,
             "7-segment GPIO descriptors ready: %u lines\n",
             segment_descs->ndescs);

    return 0;
}

static void vinh_sevenseg_remove(struct platform_device *pdev)
{
    sevenseg_clear();
    segment_descs = NULL;
    dev_info(&pdev->dev, "7-segment GPIO descriptors released\n");
}

static const struct of_device_id vinh_sevenseg_of_match[] = {
    { .compatible = "vinh,sevenseg" },
    { }
};
MODULE_DEVICE_TABLE(of, vinh_sevenseg_of_match);

static struct platform_driver vinh_sevenseg_platform_driver = {
    .probe = vinh_sevenseg_probe,
    .remove = vinh_sevenseg_remove,
    .driver = {
        .name = "vinh-sevenseg",
        .of_match_table = vinh_sevenseg_of_match,
    },
};
```

#### Step 7: expose register/unregister wrappers

Still in `device_file.c`, add:

```c
int register_vinh_sevenseg_driver(void)
{
    return platform_driver_register(&vinh_sevenseg_platform_driver);
}

void unregister_vinh_sevenseg_driver(void)
{
    platform_driver_unregister(&vinh_sevenseg_platform_driver);
}
```

In `device_file.h`, add prototypes:

```c
int register_vinh_sevenseg_driver(void);
void unregister_vinh_sevenseg_driver(void);
```

#### Step 8: call the platform driver from `main.c`

In `main.c`, update module init so both the character device and platform driver are registered:

```c
static int vinh_driver_init(void)
{
    int result;

    pr_notice("Vinh-driver: Initialization started\n");

    result = register_device();
    if (result) {
        pr_err("Vinh-driver: Failed to register character device\n");
        return result;
    }

    result = register_vinh_sevenseg_driver();
    if (result) {
        pr_err("Vinh-driver: Failed to register sevenseg platform driver: %d\n",
               result);
        unregister_device();
        return result;
    }

    return 0;
}
```

Update module exit:

```c
static void vinh_driver_exit(void)
{
    pr_notice("Vinh-driver: Exiting\n");
    unregister_vinh_sevenseg_driver();
    unregister_device();
}
```

#### Step 9: update `.write()` to display digits

After copying userspace data into the kernel buffer:

```c
if (device_buffer_size > 0) {
    char display_char = device_buffer[0];

    if (display_char >= '0' && display_char <= '9') {
        sevenseg_show_digit(display_char - '0');
        pr_info("Vinh-driver: displayed digit %c\n", display_char);
    } else if (display_char == ' ' || display_char == '\n') {
        sevenseg_clear();
        pr_info("Vinh-driver: display cleared\n");
    }
}
```

#### Step 10: build, load, and verify

Build:

```bash
make clean
make
```

Load:

```bash
sudo insmod ./Vinh-driver.ko
dmesg | tail -n 80
```

Expected log:

```text
Vinh-driver: Initialization started
Vinh-driver: register_device() is called.
vinh-sevenseg vinh-sevenseg: 7-segment GPIO descriptors ready: 7 lines
```

Test digits:

```bash
echo "0" | sudo tee /dev/Vinh-driver
echo "1" | sudo tee /dev/Vinh-driver
echo "2" | sudo tee /dev/Vinh-driver
echo "7" | sudo tee /dev/Vinh-driver
echo "8" | sudo tee /dev/Vinh-driver
dmesg | tail -n 80
```

Expected display behavior:

```text
0 -> a b c d e f on, g off
1 -> b c on
2 -> a b d e g on
7 -> a b c on
8 -> all segments on
```

Unload:

```bash
sudo rmmod Vinh_driver
```

### Legacy fallback only: integer GPIO code idea

Do not use this section for your final working project if the descriptor + Device Tree version above works. This older version is kept only for comparison, for older Raspberry Pi OS images, or for explaining why `gpio_request(17)` failed with `-EPROBE_DEFER` on the current kernel.

This beginner-friendly version uses BCM GPIO numbers with the legacy Linux GPIO API. New production drivers usually use GPIO descriptors and Device Tree. Your chosen final solution is the stronger descriptor-based design above.

Add these headers:

```c
#include <linux/bits.h>
#include <linux/gpio.h>
#include <linux/moduleparam.h>
```

Add GPIO configuration:

```c
#define VINH_SEGMENT_COUNT 7

static int common_anode;
module_param(common_anode, int, 0444);
MODULE_PARM_DESC(common_anode, "Set to 1 for a common-anode display");

static const int segment_gpios[VINH_SEGMENT_COUNT] = {
    17, 27, 22, 5, 6, 13, 19
};

static const unsigned char digit_masks[10] = {
    0x3f, /* 0: a b c d e f */
    0x06, /* 1: b c */
    0x5b, /* 2: a b d e g */
    0x4f, /* 3: a b c d g */
    0x66, /* 4: b c f g */
    0x6d, /* 5: a c d f g */
    0x7d, /* 6: a c d e f g */
    0x07, /* 7: a b c */
    0x7f, /* 8: all */
    0x6f, /* 9: a b c d f g */
};
```

Helper functions:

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

static int sevenseg_init(void)
{
    unsigned int i;
    int ret;

    for (i = 0; i < VINH_SEGMENT_COUNT; i++) {
        ret = gpio_request(segment_gpios[i], "lastname-7seg");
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
    return 0;

fail:
    while (i > 0) {
        i--;
        gpio_free(segment_gpios[i]);
    }

    return ret;
}

static void sevenseg_exit(void)
{
    unsigned int i;

    sevenseg_clear();

    for (i = 0; i < VINH_SEGMENT_COUNT; i++)
        gpio_free(segment_gpios[i]);
}
```

Call `sevenseg_init()` from your module init function after the character device setup succeeds. Call `sevenseg_exit()` from your module exit function and from any init error path after GPIO setup succeeds.

Update `.write` so a digit written to the driver updates the display:

```c
static ssize_t device_file_write(struct file *file_ptr,
                                 const char __user *user_buffer,
                                 size_t count,
                                 loff_t *position)
{
    char display_char = '\0';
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

    device_buffer_size = bytes_to_copy;
    *position = 0;

    if (device_buffer_size > 0)
        display_char = device_buffer[0];

    mutex_unlock(&device_buffer_lock);

    if (display_char >= '0' && display_char <= '9')
        sevenseg_show_digit(display_char - '0');
    else if (display_char == ' ' || display_char == '\n')
        sevenseg_clear();

    return bytes_to_copy;
}
```

Build, load, and test:

```bash
make clean
make
sudo insmod ./*.ko

echo "0" | sudo tee /dev/lastname-driver
echo "1" | sudo tee /dev/lastname-driver
echo "2" | sudo tee /dev/lastname-driver
echo "7" | sudo tee /dev/lastname-driver

sudo rmmod lastname-driver
```

For a common-anode display, load with:

```bash
sudo insmod ./*.ko common_anode=1
```

If your module name is not `lastname-driver`, check it with:

```bash
lsmod | grep lastname
```

### Theory: why this is real Raspberry Pi GPIO

In this version, userspace writes to `/dev/lastname-driver`, but the hardware action happens inside your Linux kernel module through GPIO calls.

That means your report can honestly say:

- The character driver provides the userspace interface.
- The kernel module stores data and validates commands.
- The same kernel module controls Raspberry Pi GPIO pins.
- The 7-segment display is controlled directly by Linux, not by a separate microcontroller.

---

## 10. Raspberry Pi GPIO Button Interrupt Extension

This extension adds a physical button connected to a Raspberry Pi GPIO pin. Your working project uses the descriptor-based GPIO path through Device Tree, so the button instructions below match the same technical direction as the 7-segment display.

Important: do not mix the old integer GPIO functions with the descriptor version.

Avoid these in the current project:

```c
gpio_request(...)
gpio_direction_input(...)
gpio_to_irq(...)
gpio_free(...)
```

Use these instead:

```c
devm_gpiod_get_optional(...)
gpiod_to_irq(...)
devm_request_irq(...)
```

### Button wiring

Use a stable pull-up circuit:

```text
BCM GPIO26, physical pin 37 -> one side of button
Other side of button -> GND, for example physical pin 39
BCM GPIO26, physical pin 37 -> 10k resistor -> 3V3, for example physical pin 1
```

Idle state is `1`. Pressed state is `0`, so the interrupt trigger is falling edge.

### Device Tree overlay requirement

The overlay node for the display should also contain the button GPIO:

```dts
button-gpios = <&gpio 26 1>;
```

The final `1` means active-low. That matches a button connected to ground with a pull-up resistor.

After rebooting with the overlay enabled, verify the node:

```bash
ls /proc/device-tree/vinh-sevenseg
tr -d '\0' < /proc/device-tree/vinh-sevenseg/compatible
```

Expected:

```text
compatible  name  phandle  segment-gpios  status  button-gpios
vinh,sevenseg
```

Depending on kernel and shell formatting, the two commands may print on one line. The important proof is that `button-gpios` exists and the compatible string is `vinh,sevenseg`.

### Kernel code: required headers

In `device_file.c`, make sure these headers exist:

```c
#include <linux/atomic.h>
#include <linux/gpio/consumer.h>
#include <linux/interrupt.h>
#include <linux/wait.h>
```

### Kernel code: global state

Near the other globals:

```c
static struct gpio_desc *button_desc;
static int button_irq = -1;
static atomic_t button_press_count = ATOMIC_INIT(0);
```

Also make sure the wait queue exists once:

```c
static DECLARE_WAIT_QUEUE_HEAD(device_read_queue);
```

If you already added the wait queue for `poll()`, do not add a second one.

### Kernel code: interrupt handler

Add this before the platform-driver probe function:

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

This handler intentionally does little work:

- It increments an atomic counter.
- It wakes any process waiting on the driver's wait queue.
- It logs a short debug message.
- It returns `IRQ_HANDLED`.

Do not call `copy_to_user()` from an interrupt handler.

### Kernel code: initialize button in `vinh_sevenseg_probe()`

Inside `vinh_sevenseg_probe()`, after the segment descriptors are initialized, add:

```c
int ret;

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

If your `vinh_sevenseg_probe()` already has an `int ret;` at the top, do not declare it twice.

### Kernel code: cleanup

With `devm_gpiod_get_optional()` and `devm_request_irq()`, the GPIO descriptor and IRQ are automatically released when the platform device is removed.

In `vinh_sevenseg_remove()`, only clear your global state:

```c
button_desc = NULL;
button_irq = -1;
```

### IOCTL command for button count

In `vinh_ioctl.h`:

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

### Userspace test program

Create `button_test.c`:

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

Compile and test:

```bash
gcc -Wall -Wextra -o button_test button_test.c
./button_test
```

Press the button several times:

```bash
./button_test
dmesg | tail -n 50
```

Expected:

```text
button count: 3
```

The number may be higher than the number of physical presses if the switch bounces. That is normal with mechanical buttons. For a higher-quality extension, add software debounce later.

### Report notes

Explain:

- The button GPIO is described by Device Tree, not hard-coded only as an integer.
- `devm_gpiod_get_optional()` reads the GPIO descriptor from the overlay.
- `gpiod_to_irq()` converts the GPIO line into a Linux IRQ number.
- `devm_request_irq()` registers the interrupt handler.
- The handler records the event in `atomic_t`.
- Userspace reads the count later using `ioctl()`.
- Interrupt handlers must be short and must not copy data to userspace.

---

## 11. Part 2 Challenge: RAM-Backed Block Device Driver

Now that the character device, GPIO display, and button interrupt are working, the next serious challenge is a small RAM-backed block device.

Do this as a separate kernel module from `Vinh-driver.ko`.

Recommended names:

```text
Folder: ~/vinh_ramdisk
Source file: vinh_ramdisk.c
Makefile: Makefile
Module file after build: vinh_ramdisk.ko
Module name in lsmod/rmmod: vinh_ramdisk
Block device node: /dev/vinhblk
Mount point: /mnt/vinhblk
```

### What a block device is

Your character driver behaves like a byte stream:

```text
cat /dev/Vinh-driver
echo "7" > /dev/Vinh-driver
```

A block device behaves like a disk:

```text
mkfs.ext2 /dev/vinhblk
mount /dev/vinhblk /mnt/vinhblk
echo "file data" > /mnt/vinhblk/test.txt
```

The important conceptual difference:

```text
character driver:
userspace read/write -> your file_operations read/write

block driver:
filesystem/VFS -> block layer -> bio requests -> your submit_bio handler
```

The block driver does not receive simple text strings. It receives block I/O requests, usually in 512-byte sectors.

### Step 1: Create a separate folder

On the Raspberry Pi:

```bash
cd ~
mkdir -p vinh_ramdisk
cd vinh_ramdisk
```

Do not put this inside the character driver Makefile at first. Keeping the block driver separate makes debugging easier and makes the report clearer.

### Step 2: Create the Makefile

Create:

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

Important: the command lines under `all:` and `clean:` must start with a real tab character, not spaces.

### Step 3: Create `vinh_ramdisk.c`

Create:

```bash
nano vinh_ramdisk.c
```

Use this educational RAM block driver:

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

### API note for different Raspberry Pi kernels

The code above uses the newer `blk_alloc_disk(&limits, NUMA_NO_NODE)` style.

If your kernel headers reject that line with "too many arguments" or "too few arguments", check the declaration:

```bash
grep -R "blk_alloc_disk" /lib/modules/$(uname -r)/build/include/linux/blkdev.h
```

Older kernels may use:

```c
vinh_disk = blk_alloc_disk(NUMA_NO_NODE);
```

For your current Raspberry Pi kernel, prefer the version that matches the installed headers. The report should mention that block APIs change more often than simple character-driver APIs.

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

If build fails, do not run `insmod`. Fix the first compiler error first. Kernel build output often prints many follow-up errors caused by the first one.

### Step 5: Load and verify the block device

```bash
sudo insmod ./vinh_ramdisk.ko
dmesg | tail -n 30
lsmod | grep vinh_ramdisk
lsblk -o NAME,MAJ:MIN,SIZE,TYPE,MOUNTPOINTS
ls -l /dev/vinhblk
cat /proc/devices | grep vinhblk
```

Expected ideas:

```text
vinh_ramdisk: loaded 4 MiB RAM block device /dev/vinhblk
vinhblk ... 4M disk
brw-rw---- 1 root disk ... /dev/vinhblk
```

The `b` at the start of the `ls -l` output means block device. Character devices show `c`.

### Step 6: Raw block test before filesystem

This proves the driver can store and return block data even before a filesystem exists:

```bash
printf "RAW-BLOCK-TEST\n" | sudo dd of=/dev/vinhblk bs=512 count=1 conv=notrunc
sudo dd if=/dev/vinhblk bs=512 count=1 status=none | hexdump -C | head
```

Expected: the hexdump should contain `RAW-BLOCK-TEST`.

Theory:

- `dd` writes raw bytes to sector 0.
- The block layer sends a write `bio` to your driver.
- Your `.submit_bio` copies data from the bio page into `vinh_data`.
- The read command sends a read `bio`.
- Your driver copies data from `vinh_data` back into the bio page.

### Step 7: Create a filesystem

Install tools if needed:

```bash
sudo apt install -y e2fsprogs
```

Format the RAM disk:

```bash
sudo mkfs.ext2 -F /dev/vinhblk
```

Expected idea:

```text
Creating filesystem with ...
Writing superblocks and filesystem accounting information: done
```

Use `-F` because this is a lab-created block device, not a normal partition.

### Step 8: Mount and use it like a disk

```bash
sudo mkdir -p /mnt/vinhblk
sudo mount -t ext2 /dev/vinhblk /mnt/vinhblk
mount | grep vinhblk
df -h /mnt/vinhblk
```

Write and read a file:

```bash
echo "hello from Vinh's RAM block device" | sudo tee /mnt/vinhblk/test.txt
sync
cat /mnt/vinhblk/test.txt
ls -la /mnt/vinhblk
```

Expected:

```text
hello from Vinh's RAM block device
```

This is the strongest demo proof: the Linux filesystem stack is using your driver as a disk.

### Step 9: Unmount and unload

Always unmount before removing the module:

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

Do not force-remove the module while the filesystem is mounted.

### Optional size parameter test

Load an 8 MiB RAM disk:

```bash
sudo insmod ./vinh_ramdisk.ko disk_size_mb=8
lsblk -o NAME,SIZE,TYPE
sudo rmmod vinh_ramdisk
```

Expected:

```text
vinhblk    8M disk
```

### What to screenshot for the report

Capture:

- `make` success for `vinh_ramdisk.ko`
- `sudo insmod ./vinh_ramdisk.ko`
- `dmesg | tail -n 30`
- `lsblk` showing `vinhblk`
- `ls -l /dev/vinhblk` showing a block device
- raw `dd` + `hexdump` test
- `mkfs.ext2 -F /dev/vinhblk`
- `mount | grep vinhblk`
- file write/read under `/mnt/vinhblk`
- `umount` and `rmmod`

### Report explanation checklist

Explain these points in your own words:

- A character driver is opened directly by a userspace process.
- A block driver is normally used through the Linux block layer and a filesystem.
- `register_blkdev()` allocates a block-device major number.
- `blk_alloc_disk()` creates a `gendisk`, which represents a disk-like block device.
- `set_capacity()` tells the kernel how many 512-byte sectors the disk has.
- `add_disk()` makes the disk visible to userspace.
- `submit_bio()` receives block I/O requests.
- `bio_for_each_segment()` walks through the memory pages involved in the I/O.
- `kmap_local_page()` temporarily maps a page so the driver can copy data.
- `bio_endio()` completes successful I/O.
- `bio_io_error()` reports failed I/O.
- `mkfs.ext2` writes filesystem metadata to your RAM disk.
- `mount` lets normal file operations use your driver through the filesystem.
- The RAM disk is volatile: all data disappears when the module is unloaded.

### Common errors and fixes

`insmod: No such file or directory`:

- The build failed, so `vinh_ramdisk.ko` was not created.
- Run `make` and fix the first compiler error.

`/dev/vinhblk` does not exist:

- Check `dmesg`.
- Check `lsblk`.
- Check whether `add_disk()` succeeded.
- Confirm `vinh_disk->disk_name` is `vinhblk`.

`rmmod: module is in use`:

- The filesystem is still mounted.
- Run `mount | grep vinhblk`.
- Run `sudo umount /mnt/vinhblk`.

`mkfs.ext2` asks for confirmation or refuses:

- Use `sudo mkfs.ext2 -F /dev/vinhblk`.
- Confirm you are formatting `/dev/vinhblk`, not the Raspberry Pi SD card.

Compile error around `blk_alloc_disk`:

- Your kernel headers use a different block API signature.
- Inspect `/lib/modules/$(uname -r)/build/include/linux/blkdev.h`.
- Adjust only the allocation call, then rebuild.

---

## 12. Challenges Harder Than the RAM Block Driver

The RAM block device is already a high-value extension. For this assignment, the priority should be: working features, strong tests, and a clear explanation. If you still want harder challenges, choose one at a time.

| Challenge | Difficulty | Why it is harder |
|---|---:|---|
| Add debounce to the GPIO interrupt | Medium | Requires timing, delayed work, and clean interrupt design |
| Add `mmap()` to the character driver | Hard | Exposes kernel-backed memory to userspace safely |
| Add sysfs attributes for runtime status | Medium | Uses the Linux device model beyond `/dev` files |
| Convert the RAM disk to a `blk-mq` request-queue driver | Hard | Uses the modern multi-queue block layer instead of simple `submit_bio` |
| Add partition support to the block device | Hard | Requires removing `GENHD_FL_NO_PART` and testing partition tables |
| Add RX path to the virtual network device | Very hard | Requires injecting `sk_buff` packets back into the receive path correctly |
| Write a USB driver for a real USB device | Very hard | Requires USB descriptors, probing, endpoints, and hotplug behavior |
| Real DMAengine transfer with a hardware peripheral | Very hard | Requires hardware DMA request lines, Device Tree DMA channels, callbacks, and cache-safe buffers |

Best challenge order after the RAM block device:

1. Add button debounce using delayed work.
2. Add sysfs status attributes.
3. Add `mmap()` to expose the character driver's buffer.
4. Convert the block driver to `blk-mq`.
5. Add RX behavior to the virtual network driver.
6. Only then consider USB driver work.

For the current assignment, the most defensible "excellent" scope is:

- Required character driver work.
- Dynamic buffer.
- `ioctl()`.
- debug logging.
- `poll()` or blocking read.
- Device Tree + GPIO descriptor 7-segment display.
- GPIO button interrupt.
- RAM-backed block device.

That is already more than the assignment asks for and gives enough material for a strong demo and report.

---

## 13. Part 2 Challenge: Virtual Network Device Driver

A virtual network device is harder than the RAM block driver because it enters the Linux networking stack. The driver creates a network interface such as `vinh0`, and Linux tools can manage it with `ip link`.

Build this as a third separate module:

```text
Character/GPIO driver: ~/SimpleLinuxDriver/Vinh-driver.ko
Block driver:          ~/vinh_ramdisk/vinh_ramdisk.ko
Network driver:        ~/vinh_vnet/vinh_vnet.ko
Network interface:     vinh0
```

### What this first version does

This first network driver is intentionally minimal:

- It creates an Ethernet-like interface named `vinh0`.
- It supports `ip link set vinh0 up`.
- It implements `.ndo_start_xmit`.
- It counts transmitted packets and bytes.
- It frees transmitted packets instead of sending them to real hardware.
- It reports statistics through `ip -s link show vinh0`.

It does not yet receive packets, answer ARP, or reply to `ping`. That is a later challenge. The first goal is to prove that packets can enter your driver through the Linux network stack.

### Theory: character vs block vs network driver

```text
character driver:
userspace read/write -> file_operations -> driver buffer/GPIO

block driver:
filesystem -> block layer -> bio -> RAM disk storage

network driver:
socket/network stack -> net_device_ops -> sk_buff packets
```

The key object is `struct net_device`. The key callback table is `struct net_device_ops`.

The most important callback in this first version is:

```c
.ndo_start_xmit = vinh_vnet_start_xmit
```

When Linux wants to transmit a packet through `vinh0`, it calls your `ndo_start_xmit()` function with an `sk_buff`.

### Step 1: create a separate folder

On the Raspberry Pi:

```bash
cd ~
mkdir -p vinh_vnet
cd vinh_vnet
```

### Step 2: create the Makefile

Create:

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

The lines under `all:` and `clean:` must begin with a real tab.

### Step 3: create `vinh_vnet.c`

Create:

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

### Step 4: build

```bash
make clean
make
ls -l *.ko
```

Expected:

```text
vinh_vnet.ko
```

### Step 5: load and inspect the interface

```bash
sudo insmod ./vinh_vnet.ko log_packets=1
dmesg | tail -n 30
ip link show vinh0
ip -d link show vinh0
```

Expected ideas:

```text
vinh_vnet: registered interface vinh0
vinh0: <BROADCAST,NOARP> ...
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
vinh0: <BROADCAST,NOARP,UP,LOWER_UP> ...
```

### Step 6: create a raw packet sender test

Do not rely only on `ping` for the first test. Routing and ARP can prevent packets from reaching your driver. A raw `AF_PACKET` sender is better because it sends one Ethernet frame directly through `vinh0`.

Create:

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

    memset(frame, 0xff, ETH_ALEN);                  /* destination */
    frame[6] = 0x02;                                /* source */
    frame[7] = 0x56;
    frame[8] = 0x49;
    frame[9] = 0x4e;
    frame[10] = 0x48;
    frame[11] = 0x01;
    frame[12] = 0x88;                               /* ethertype */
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

### Step 7: transmit test packet

Make sure the interface is up:

```bash
sudo ip link set vinh0 up
```

Send a frame:

```bash
sudo ./send_vnet_packet vinh0 "first virtual packet"
ip -s link show vinh0
dmesg | tail -n 50
```

Expected ideas:

```text
sent 34 bytes on vinh0
TX: packets 1  bytes 34
TX packet len=34 dropped intentionally
```

Send more:

```bash
for i in 1 2 3 4 5; do
    sudo ./send_vnet_packet vinh0 "packet $i"
done

ip -s link show vinh0
dmesg | tail -n 50
```

Expected:

- TX packet count increases.
- TX byte count increases.
- TX dropped count increases because this first driver intentionally frees packets instead of delivering them.

### Step 8: optional IP configuration test

This is optional. It shows that normal Linux networking tools recognize the interface:

```bash
sudo ip addr add 10.50.0.1/24 dev vinh0
ip addr show vinh0
ip route show dev vinh0
```

You may try:

```bash
ping -c 3 -W 1 -I vinh0 10.50.0.2 || true
ip -s link show vinh0
```

Do not depend on this as your only proof. The raw packet sender is more direct for demonstrating `.ndo_start_xmit()`.

### Step 9: unload

```bash
sudo ip link set vinh0 down
sudo rmmod vinh_vnet
dmesg | tail -n 50
```

Expected:

```text
vinh_vnet: unregistering interface vinh0
```

### Report explanation checklist

Explain:

- `struct net_device` represents a network interface.
- `alloc_netdev()` allocates the interface and private driver memory.
- `ether_setup()` initializes Ethernet-like defaults.
- `eth_hw_addr_random()` gives the interface a valid random MAC address.
- `register_netdev()` makes the interface visible to userspace.
- `unregister_netdev()` removes the interface and waits for users to stop using it.
- `struct net_device_ops` is the network equivalent of character driver's `struct file_operations`.
- `.ndo_open` runs when the interface is brought up.
- `.ndo_stop` runs when the interface is brought down.
- `.ndo_start_xmit` runs when the network stack transmits a packet through the device.
- Packets are represented by `struct sk_buff`.
- This first driver intentionally drops transmitted packets after counting them.
- `ip -s link show vinh0` proves the network stack sees the driver's statistics.

### Common errors and fixes

`ip link show vinh0` says the device does not exist:

- The module did not load.
- Check `dmesg | tail -n 50`.
- Check `lsmod | grep vinh_vnet`.

`sendto failed: Network is down`:

- Bring the interface up:

```bash
sudo ip link set vinh0 up
```

`socket failed: Operation not permitted`:

- Raw packet sockets require root:

```bash
sudo ./send_vnet_packet vinh0 "test"
```

`rmmod: module is in use`:

- Bring the interface down and stop tools using it:

```bash
sudo ip link set vinh0 down
sudo rmmod vinh_vnet
```

### Next harder network challenge

After this first virtual network device works, the next step is to add receive behavior:

- Accept a transmitted packet.
- Clone or modify the `sk_buff`.
- Inject it back into the receive path with `netif_rx()` or NAPI.
- Update RX statistics.

That is significantly harder because receive path correctness matters. First prove TX, stats, registration, and cleanup.

---

## 14. Part 2 Challenge: DMA-Style Design Notes and DMA API Demonstrator

DMA is one of the hardest topics in this assignment because a real DMA transfer requires a DMA-capable hardware device or DMA controller channel. A normal kernel module cannot simply say "use DMA" and move bytes by itself. DMA means a device or DMA controller reads/writes system memory without the CPU copying each byte.

For this project, use two levels:

1. DMA-style design notes: explain how a real driver would use DMA safely.
2. DMA API demonstrator: build a small module that allocates coherent DMA memory and prints both the CPU virtual address and DMA bus address.

This is defensible because it uses the real Linux DMA API, while being honest that no external hardware transfer is performed.

### What DMA means

Normal CPU copy:

```text
CPU reads source byte -> CPU writes destination byte
```

DMA transfer:

```text
driver prepares DMA-safe memory
driver gives DMA address to hardware/DMA engine
hardware moves data
interrupt/callback tells driver transfer finished
driver checks/synchronizes buffer
```

The key address types:

| Address type | Meaning |
|---|---|
| CPU virtual address | Pointer used by kernel C code, for example `void *cpu_addr` |
| CPU physical address | Address in physical RAM from the CPU side |
| DMA/bus address | Address given to a device or DMA controller, stored in `dma_addr_t` |

Do not give a normal C pointer to DMA hardware. DMA hardware needs a DMA/bus address produced by the DMA API.

### Coherent DMA vs streaming DMA

Coherent DMA memory:

- Allocated with `dma_alloc_coherent()`.
- Returns a CPU virtual pointer and a DMA address.
- CPU and device can both see updates without explicit cache sync calls.
- Often used for descriptor rings, control blocks, and small shared buffers.
- Can be more expensive than normal memory.

Streaming DMA mapping:

- Uses normal DMA-capable memory, then maps it temporarily with `dma_map_single()` or `dma_map_sg()`.
- Must be unmapped later with `dma_unmap_single()` or `dma_unmap_sg()`.
- Direction matters: `DMA_TO_DEVICE`, `DMA_FROM_DEVICE`, or `DMA_BIDIRECTIONAL`.
- May require sync calls if CPU and device take turns accessing the same buffer.

### Files for the DMA demonstrator

Create this as a separate module:

```text
Folder: ~/vinh_dma_demo
Source file: vinh_dma_demo.c
Makefile: Makefile
Module file: vinh_dma_demo.ko
```

### Step 1: create the folder

```bash
cd ~
mkdir -p vinh_dma_demo
cd vinh_dma_demo
```

### Step 2: create the Makefile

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

The commands under `all:` and `clean:` must start with a real tab.

### Step 3: create `vinh_dma_demo.c`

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

### Step 4: build and load

```bash
make clean
make
sudo insmod ./vinh_dma_demo.ko
dmesg | tail -n 40
```

Expected idea:

```text
vinh_dma_demo: coherent DMA buffer allocated
vinh_dma_demo: size=4096 CPU virtual=... DMA bus=...
vinh_dma_demo: CPU pattern write/read verification passed
vinh_dma_demo: note: this demo allocates DMA-safe memory but does not start a hardware DMA transfer
```

Unload:

```bash
sudo rmmod vinh_dma_demo
dmesg | tail -n 20
```

### Step 5: test buffer size parameter

```bash
sudo insmod ./vinh_dma_demo.ko buffer_size=8192
dmesg | tail -n 40
sudo rmmod vinh_dma_demo
```

Expected:

```text
size=8192
```

### What this proves

This proves:

- The module can create a kernel device object.
- The driver can set a DMA mask.
- The driver can allocate coherent DMA-safe memory.
- The driver receives a CPU virtual address for kernel code.
- The driver receives a DMA/bus address suitable for DMA-capable hardware.
- The driver frees the coherent memory correctly on unload.

This does not prove:

- That a hardware DMA controller moved data.
- That a peripheral generated a DMA request.
- That a DMA completion interrupt or callback occurred.

Use that distinction in the report. It shows technical honesty.

### Real DMAengine transfer design notes

A real DMAengine client driver would normally follow this flow:

```text
probe hardware device
request DMA channel from Device Tree
allocate or map DMA-safe buffer
configure DMA slave parameters
prepare DMA descriptor
set completion callback
submit descriptor
issue pending transfer
wait for callback or completion
unmap/free DMA buffer
release DMA channel
```

Typical kernel APIs:

```c
chan = dma_request_chan(dev, "tx");
dmaengine_slave_config(chan, &config);
dma_addr = dma_map_single(dma_dev, buffer, len, DMA_TO_DEVICE);
desc = dmaengine_prep_slave_single(chan, dma_addr, len,
                                   DMA_MEM_TO_DEV,
                                   DMA_PREP_INTERRUPT);
desc->callback = callback_fn;
cookie = dmaengine_submit(desc);
dma_async_issue_pending(chan);
```

The driver must later call:

```c
dma_unmap_single(dma_dev, dma_addr, len, DMA_TO_DEVICE);
dma_release_channel(chan);
```

Why this is not implemented as the default path:

- A real DMA transfer needs a real DMA-capable peripheral or a DMAengine channel that supports the requested transfer type.
- The DMA channel must be described correctly in Device Tree with `dmas` and `dma-names`.
- Incorrect DMA programming can corrupt memory or hang the system.
- The Raspberry Pi DMA controller is usually already used by existing kernel drivers, and arbitrary channels should not be taken without a clear hardware design.

### Report explanation checklist

Explain:

- DMA lets hardware move data without the CPU copying every byte.
- Kernel C code uses CPU virtual addresses.
- DMA hardware uses DMA/bus addresses.
- `dma_addr_t` stores a DMA address.
- `dma_alloc_coherent()` returns both CPU and DMA addresses.
- Coherent memory avoids explicit cache synchronization.
- Streaming mappings use `dma_map_single()` and `dma_unmap_single()`.
- Direction matters for streaming DMA.
- A real DMAengine transfer needs `dma_request_chan()`, a descriptor, `dmaengine_submit()`, and `dma_async_issue_pending()`.
- The implemented demo is DMA API preparation, not a real hardware transfer.

### Evidence to capture

Capture:

- `make` success for `vinh_dma_demo.ko`
- `sudo insmod ./vinh_dma_demo.ko`
- `dmesg` showing CPU virtual address and DMA bus address
- `dmesg` showing verification passed
- `sudo insmod ./vinh_dma_demo.ko buffer_size=8192`
- `sudo rmmod vinh_dma_demo`

---

## 14B. Hard DMA Option: Real DMAengine Memcpy Attempt

This is the harder follow-up to the coherent DMA demo.

The goal is to try a real Linux DMAengine memory-to-memory copy:

```text
allocate source coherent buffer
allocate destination coherent buffer
request a DMA_MEMCPY-capable DMAengine channel
prepare a memcpy DMA descriptor
submit the descriptor
issue pending DMA work
wait for the completion callback
verify destination buffer equals source buffer
release all resources
```

This is more technically complete than only allocating coherent memory. It proves descriptor submission and completion if the kernel exposes a suitable channel.

Important limitation:

```text
Some Raspberry Pi kernels do not expose a generic DMA_MEMCPY channel to arbitrary client modules.
```

If the module prints `no DMA_MEMCPY-capable DMAengine channel available`, that is a clean technical result, not a wiring or coding error. It means this kernel does not provide the requested DMAengine capability to this module.

### Files for the DMAengine memcpy attempt

Create this as a separate module:

```text
Folder: ~/vinh_dma_memcpy
Source file: vinh_dma_memcpy.c
Makefile: Makefile
Module file: vinh_dma_memcpy.ko
```

### Your exact error and why it happened

If you run:

```bash
mkdir -p ~/vinh_dma_memcpy
cd ~/vinh_dma_memcpy
make clean
make
```

and get:

```text
make: *** No rule to make target 'clean'.  Stop.
make: *** No targets specified and no makefile found.  Stop.
```

the problem is simple: the folder exists, but it is empty. `mkdir` only creates a directory. It does not copy the `Makefile` or `vinh_dma_memcpy.c`.

If `insmod` then says:

```text
insmod: ERROR: could not load module ./vinh_dma_memcpy.ko: No such file or directory
```

that is a consequence of the same problem. Since `make` did not build anything, there is no `.ko` module to load.

Your output:

```text
dma0chan0
dma0chan1
dma0chan2
...
dma0chan9
```

is good. It means DMAengine channels are visible under `/sys/class/dma/`. It does not yet prove that one supports `DMA_MEMCPY`, but it means this option is worth trying.

The repeated messages:

```text
hwmon hwmon1: Undervoltage detected!
hwmon hwmon1: Voltage normalised
```

are not caused by the driver. They mean the Raspberry Pi power supply is weak or unstable. Use a proper Pi power supply if possible, because undervoltage can cause random failures during kernel-module testing.

### Step 1: create the folder

```bash
cd ~
mkdir -p vinh_dma_memcpy
cd vinh_dma_memcpy
pwd
```

Expected:

```text
/home/tanggy_2g/vinh_dma_memcpy
```

### Step 2: put the files into the folder

You need exactly two source files before running `make`:

```text
~/vinh_dma_memcpy/Makefile
~/vinh_dma_memcpy/vinh_dma_memcpy.c
```

Choose one method.

#### Method A: copy from Windows to the Pi with `scp`

Run these commands in Windows PowerShell from the project folder:

```powershell
cd "E:\Year 2\Q3\Real-time Operating System\deviceDriver"
scp .\examples\vinh_dma_memcpy\Makefile tanggy_2g@192.168.178.192:~/vinh_dma_memcpy/Makefile
scp .\examples\vinh_dma_memcpy\vinh_dma_memcpy.c tanggy_2g@192.168.178.192:~/vinh_dma_memcpy/vinh_dma_memcpy.c
```

Replace `192.168.178.192` with the current IP address of the Pi if it changed.

Then SSH back into the Pi:

```powershell
ssh tanggy_2g@192.168.178.192
```

Check that the files arrived:

```bash
cd ~/vinh_dma_memcpy
ls -l
```

Expected:

```text
Makefile
vinh_dma_memcpy.c
```

#### Method B: create the files manually with `nano`

Use this method if copying from Windows is inconvenient.

Create the Makefile:

```bash
cd ~/vinh_dma_memcpy
nano Makefile
```

Paste:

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

Save in nano:

```text
Ctrl+O
Enter
Ctrl+X
```

Create the C file:

```bash
nano vinh_dma_memcpy.c
```

Paste:

```c
#include <linux/completion.h>
#include <linux/device.h>
#include <linux/dmaengine.h>
#include <linux/dma-mapping.h>
#include <linux/errno.h>
#include <linux/err.h>
#include <linux/gfp.h>
#include <linux/jiffies.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/types.h>

#define VINH_DMA_MEMCPY_DEFAULT_SIZE 4096U
#define VINH_DMA_MEMCPY_DEFAULT_TIMEOUT_MS 3000U
#define VINH_DMA_MEMCPY_MAX_SIZE 65536U

static unsigned int transfer_size = VINH_DMA_MEMCPY_DEFAULT_SIZE;
module_param(transfer_size, uint, 0444);
MODULE_PARM_DESC(transfer_size, "DMA memcpy transfer size in bytes");

static unsigned int timeout_ms = VINH_DMA_MEMCPY_DEFAULT_TIMEOUT_MS;
module_param(timeout_ms, uint, 0444);
MODULE_PARM_DESC(timeout_ms, "DMA memcpy timeout in milliseconds");

struct vinh_dma_memcpy_ctx {
	struct dma_chan *chan;
	struct device *dma_dev;
	void *src_cpu;
	void *dst_cpu;
	dma_addr_t src_dma;
	dma_addr_t dst_dma;
	struct completion complete;
	dma_cookie_t cookie;
};

static struct vinh_dma_memcpy_ctx ctx;

static void vinh_dma_memcpy_complete(void *param)
{
	struct completion *done = param;

	complete(done);
}

static void vinh_dma_fill_buffers(u8 *src, u8 *dst, unsigned int len)
{
	unsigned int i;

	for (i = 0; i < len; i++) {
		src[i] = (u8)(0x5aU ^ (i & 0xffU));
		dst[i] = 0;
	}
}

static void vinh_dma_cleanup(void)
{
	if (ctx.chan)
		dmaengine_terminate_sync(ctx.chan);

	if (ctx.src_cpu) {
		dma_free_coherent(ctx.dma_dev, transfer_size,
				  ctx.src_cpu, ctx.src_dma);
		ctx.src_cpu = NULL;
	}

	if (ctx.dst_cpu) {
		dma_free_coherent(ctx.dma_dev, transfer_size,
				  ctx.dst_cpu, ctx.dst_dma);
		ctx.dst_cpu = NULL;
	}

	if (ctx.chan) {
		dma_release_channel(ctx.chan);
		ctx.chan = NULL;
	}

	ctx.dma_dev = NULL;
}

static int __init vinh_dma_memcpy_init(void)
{
	struct dma_async_tx_descriptor *desc;
	enum dma_status status;
	dma_cap_mask_t mask;
	unsigned long wait_ret;
	int ret;

	memset(&ctx, 0, sizeof(ctx));

	if (transfer_size == 0 || transfer_size > VINH_DMA_MEMCPY_MAX_SIZE) {
		pr_err("vinh_dma_memcpy: transfer_size must be 1..%u\n",
		       VINH_DMA_MEMCPY_MAX_SIZE);
		return -EINVAL;
	}

	dma_cap_zero(mask);
	dma_cap_set(DMA_MEMCPY, mask);

	ctx.chan = dma_request_channel(mask, NULL, NULL);
	if (!ctx.chan) {
		pr_err("vinh_dma_memcpy: no DMA_MEMCPY-capable DMAengine channel available\n");
		pr_err("vinh_dma_memcpy: keep vinh_dma_demo as fallback evidence for DMA-safe memory concepts\n");
		return -ENODEV;
	}

	ctx.dma_dev = dmaengine_get_dma_device(ctx.chan);
	if (!ctx.dma_dev) {
		pr_err("vinh_dma_memcpy: dmaengine_get_dma_device returned NULL\n");
		ret = -ENODEV;
		goto fail;
	}

	ctx.src_cpu = dma_alloc_coherent(ctx.dma_dev, transfer_size,
					&ctx.src_dma, GFP_KERNEL);
	if (!ctx.src_cpu) {
		pr_err("vinh_dma_memcpy: failed to allocate source buffer\n");
		ret = -ENOMEM;
		goto fail;
	}

	ctx.dst_cpu = dma_alloc_coherent(ctx.dma_dev, transfer_size,
					&ctx.dst_dma, GFP_KERNEL);
	if (!ctx.dst_cpu) {
		pr_err("vinh_dma_memcpy: failed to allocate destination buffer\n");
		ret = -ENOMEM;
		goto fail;
	}

	vinh_dma_fill_buffers(ctx.src_cpu, ctx.dst_cpu, transfer_size);
	init_completion(&ctx.complete);

	desc = dmaengine_prep_dma_memcpy(ctx.chan, ctx.dst_dma, ctx.src_dma,
					 transfer_size,
					 DMA_PREP_INTERRUPT | DMA_CTRL_ACK);
	if (!desc) {
		pr_err("vinh_dma_memcpy: dmaengine_prep_dma_memcpy failed\n");
		ret = -EIO;
		goto fail;
	}

	desc->callback = vinh_dma_memcpy_complete;
	desc->callback_param = &ctx.complete;

	ctx.cookie = dmaengine_submit(desc);
	ret = dma_submit_error(ctx.cookie);
	if (ret) {
		pr_err("vinh_dma_memcpy: dmaengine_submit failed: %d\n", ret);
		goto fail;
	}

	dma_async_issue_pending(ctx.chan);

	wait_ret = wait_for_completion_timeout(&ctx.complete,
					       msecs_to_jiffies(timeout_ms));
	if (!wait_ret) {
		pr_err("vinh_dma_memcpy: timeout after %u ms\n", timeout_ms);
		ret = -ETIMEDOUT;
		goto fail;
	}

	status = dma_async_is_tx_complete(ctx.chan, ctx.cookie, NULL, NULL);
	if (status != DMA_COMPLETE) {
		pr_err("vinh_dma_memcpy: transfer did not complete cleanly, status=%d\n",
		       status);
		ret = -EIO;
		goto fail;
	}

	if (memcmp(ctx.src_cpu, ctx.dst_cpu, transfer_size) != 0) {
		pr_err("vinh_dma_memcpy: destination buffer does not match source\n");
		ret = -EIO;
		goto fail;
	}

	pr_info("vinh_dma_memcpy: DMAengine memcpy verified: %u bytes copied correctly\n",
		transfer_size);
	pr_info("vinh_dma_memcpy: channel device=%s src_dma=%pad dst_dma=%pad\n",
		dev_name(ctx.dma_dev), &ctx.src_dma, &ctx.dst_dma);

	return 0;

fail:
	vinh_dma_cleanup();
	return ret;
}

static void __exit vinh_dma_memcpy_exit(void)
{
	vinh_dma_cleanup();
	pr_info("vinh_dma_memcpy: unloaded\n");
}

module_init(vinh_dma_memcpy_init);
module_exit(vinh_dma_memcpy_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vinh");
MODULE_DESCRIPTION("DMAengine memory-to-memory memcpy test client");
```

Save in nano:

```text
Ctrl+O
Enter
Ctrl+X
```

### Step 3: verify the folder before building

Always run this before `make`:

```bash
cd ~/vinh_dma_memcpy
pwd
ls -l
test -f Makefile && echo "Makefile OK"
test -f vinh_dma_memcpy.c && echo "C source OK"
```

Expected:

```text
/home/tanggy_2g/vinh_dma_memcpy
Makefile
vinh_dma_memcpy.c
Makefile OK
C source OK
```

### Step 4: check DMAengine visibility

```bash
ls -1 /sys/class/dma/ || true
```

Possible outcomes:

| Output | Meaning |
|---|---|
| Channel names appear | The kernel has DMAengine channels registered |
| No directory or no channels | The kernel may not expose DMAengine channels to generic clients |

This check does not prove that a channel supports `DMA_MEMCPY`; it only tells you whether DMAengine devices are visible.

### Step 5: build and run the module

```bash
make clean
make
sudo insmod ./vinh_dma_memcpy.ko transfer_size=4096 timeout_ms=3000
dmesg | tail -n 80
```

If `make clean` says there is no rule or no Makefile, stop and check:

```bash
pwd
ls -la
```

If the folder does not contain `Makefile` and `vinh_dma_memcpy.c`, go back to Step 2. Do not run `insmod` until `make` creates:

```text
vinh_dma_memcpy.ko
```

Verify the module exists:

```bash
ls -l vinh_dma_memcpy.ko
modinfo ./vinh_dma_memcpy.ko | head
```

If it loaded successfully, unload it:

```bash
sudo rmmod vinh_dma_memcpy
```

### Successful expected output

```text
vinh_dma_memcpy: DMAengine memcpy verified: 4096 bytes copied correctly
vinh_dma_memcpy: channel device=... src_dma=... dst_dma=...
```

This proves:

- A DMAengine channel with `DMA_MEMCPY` capability was acquired.
- The driver prepared a memcpy descriptor.
- The descriptor was submitted.
- The transfer completion callback ran.
- The copied data was verified.

### Clean failure expected on some Pi kernels

```text
vinh_dma_memcpy: no DMA_MEMCPY-capable DMAengine channel available
```

This proves:

- The module correctly asked the DMAengine core for a `DMA_MEMCPY` channel.
- The kernel did not provide one.
- The module failed safely instead of taking a random DMA channel.

This is the correct explanation to give:

```text
The coherent DMA demo proves DMA-safe allocation and DMA bus addresses.
The DMAengine memcpy module tries the next technical step: a real descriptor-based DMA transfer.
On this kernel, if no DMA_MEMCPY channel is exposed, the correct behavior is to fail cleanly and document the hardware/kernel limitation.
```

### Optional official kernel `dmatest`

Linux also provides `dmatest`, an official DMAengine test module.

This is optional. It may not be shipped in the Raspberry Pi kernel package. If it is missing, that does not mean your driver is wrong.

Check whether it exists:

```bash
modinfo dmatest
```

If you get:

```text
modinfo: ERROR: Module dmatest not found.
modprobe: FATAL: Module dmatest not found in directory /lib/modules/...
```

then `dmatest.ko` is not installed for the running kernel. This is not caused by unloading modules. `rmmod` and `modprobe -r` remove a module from the running kernel only; they do not delete module files from `/lib/modules/$(uname -r)`.

Verify the situation:

```bash
uname -r
find /lib/modules/$(uname -r) -name '*dmatest*'
zgrep CONFIG_DMATEST /proc/config.gz 2>/dev/null || grep CONFIG_DMATEST /boot/config-$(uname -r) 2>/dev/null
```

Interpretation:

| Result | Meaning |
|---|---|
| `find` shows `dmatest.ko` | The module file exists and should be loadable. |
| `find` shows nothing | The running kernel package did not install `dmatest.ko`. |
| `CONFIG_DMATEST=m` | The kernel was configured to build it as a module, but the module may still be missing from the installed package. |
| `CONFIG_DMATEST=y` | It was built into the kernel, not as a loadable `.ko`. |
| `# CONFIG_DMATEST is not set` | The helper test was disabled in this kernel build. |

If `dmatest` is missing, skip it and continue with your own `vinh_dma_memcpy.ko` module. The useful evidence is:

```bash
ls -1 /sys/class/dma/
cd ~/vinh_dma_memcpy
make clean
make
sudo dmesg -C
sudo insmod ./vinh_dma_memcpy.ko transfer_size=4096 timeout_ms=3000
dmesg | grep -i "vinh_dma_memcpy\|dma" | tail -n 80
lsmod | grep vinh_dma_memcpy && sudo rmmod vinh_dma_memcpy
```

Only run the official `dmatest` commands if `modinfo dmatest` succeeds.

```bash
modinfo dmatest
sudo modprobe dmatest iterations=1 timeout=3000 run=1 wait=1
dmesg | grep -i dmatest | tail -n 50
sudo modprobe -r dmatest
```

If you see channel names:

```bash
ls -1 /sys/class/dma/
```

You can try a specific channel:

```bash
sudo modprobe dmatest iterations=1 timeout=3000 channel=dma0chan0 run=1 wait=1
dmesg | grep -i dmatest | tail -n 50
sudo modprobe -r dmatest
```

Replace `dma0chan0` with a real channel name from `/sys/class/dma/`.

### Theory to explain

Important API roles:

| API | Role |
|---|---|
| `dma_cap_zero()` | Clears a DMA capability mask |
| `dma_cap_set(DMA_MEMCPY, mask)` | Requests a memory-to-memory DMA capability |
| `dma_request_channel()` | Asks the DMAengine core for a matching channel |
| `dmaengine_get_dma_device()` | Gets the device used for DMA mappings/allocations |
| `dma_alloc_coherent()` | Allocates DMA-safe memory and returns CPU and DMA addresses |
| `dmaengine_prep_dma_memcpy()` | Builds a DMA memcpy descriptor |
| `dmaengine_submit()` | Submits the descriptor to the DMAengine driver |
| `dma_async_issue_pending()` | Starts queued DMA work |
| Completion callback | Signals that the DMA transfer finished |
| `dma_async_is_tx_complete()` | Checks final transfer status |
| `dma_release_channel()` | Gives the DMA channel back |

### Evidence to capture

Capture one of these:

Successful path:

- `make` success for `vinh_dma_memcpy.ko`
- `sudo insmod ./vinh_dma_memcpy.ko transfer_size=4096 timeout_ms=3000`
- `dmesg` showing `DMAengine memcpy verified`
- `dmesg` showing channel device and DMA addresses
- `sudo rmmod vinh_dma_memcpy`

Clean limitation path:

- `make` success for `vinh_dma_memcpy.ko`
- `ls -1 /sys/class/dma/`
- `sudo insmod ./vinh_dma_memcpy.ko transfer_size=4096 timeout_ms=3000`
- `dmesg` showing `no DMA_MEMCPY-capable DMAengine channel available`
- Optional `dmatest` result

---

## 15. Suggested Milestones

Do not try to build everything at once. Use this order:

### Milestone 1: Apriorit unchanged

Proof:

- Screenshot of `make`.
- Screenshot of `sudo make load`.
- Screenshot of `cat /dev/simple-driver`.
- Screenshot of `dmesg | tail`.

### Milestone 2: Renamed driver

Proof:

- Screenshot of `grep -R "simple-driver" .` showing no old device names.
- Screenshot of `ls -l /dev/lastname-driver`.
- Screenshot of `cat /dev/lastname-driver`.
- Screenshot of your C char-by-char test program.

### Milestone 3: Writable dynamic buffer

Proof:

```bash
echo "A" | sudo tee /dev/lastname-driver
cat /dev/lastname-driver
echo "Hello from userspace" | sudo tee /dev/lastname-driver
cat /dev/lastname-driver
```

Explain:

- `write()` uses `copy_from_user()`.
- `read()` uses `copy_to_user()`.
- Buffer is allocated with `kzalloc()`.
- Buffer is protected with a mutex.
- Oversized writes are rejected.

### Milestone 4: `ioctl`

Proof:

- Run `ioctl_test`.
- Show buffer size before clear.
- Clear the buffer.
- Show `cat /dev/lastname-driver` has no output or blocks, depending on your design.

### Milestone 5: `poll`/blocking read

Proof:

- Terminal 1 waits in a reader program.
- Terminal 2 writes to `/dev/lastname-driver`.
- Terminal 1 wakes up and prints the data.

Explain:

- Wait queue.
- `wake_up_interruptible()`.
- Difference between blocking and nonblocking file descriptors.

### Milestone 6: Raspberry Pi GPIO 7-segment

Proof:

- Photo of wiring.
- Screenshot of `echo "5" | sudo tee /dev/lastname-driver`.
- Photo of display showing `5`.
- Screenshot of `dmesg | tail -n 30` after loading the module.
- Photo/video showing the display changes for digits `0` through `9`.

Explain:

- Linux driver stores the command.
- The kernel module uses Raspberry Pi GPIO pins to control the display.
- Each segment has a current-limiting resistor.
- Common cathode and common anode displays need opposite output logic.

### Milestone 7: Raspberry Pi button interrupt

Proof:

- Press button.
- `ioctl_test` or your reader program shows the button count changed.
- `dmesg` shows your module loaded and requested the GPIO IRQ.

Explain:

- GPIO26 is converted to an IRQ with `gpio_to_irq()`.
- The interrupt handler records the event and wakes readers.
- Slower work stays outside the interrupt handler.

---

### Milestone 8: RAM-backed block device

Proof:

```bash
cd ~/vinh_ramdisk
make clean
make
sudo insmod ./vinh_ramdisk.ko
lsblk -o NAME,MAJ:MIN,SIZE,TYPE,MOUNTPOINTS
ls -l /dev/vinhblk
printf "RAW-BLOCK-TEST\n" | sudo dd of=/dev/vinhblk bs=512 count=1 conv=notrunc
sudo dd if=/dev/vinhblk bs=512 count=1 status=none | hexdump -C | head
sudo mkfs.ext2 -F /dev/vinhblk
sudo mkdir -p /mnt/vinhblk
sudo mount -t ext2 /dev/vinhblk /mnt/vinhblk
echo "block test" | sudo tee /mnt/vinhblk/test.txt
cat /mnt/vinhblk/test.txt
sudo umount /mnt/vinhblk
sudo rmmod vinh_ramdisk
```

Explain:

- The driver is a separate block-device module.
- The disk is backed by RAM allocated with `vzalloc()`.
- The block layer calls `.submit_bio`, not `.read` and `.write`.
- The filesystem uses the driver through `/dev/vinhblk`.
- The data disappears when the module unloads.

### Milestone 9: Virtual network device

Proof:

```bash
cd ~/vinh_vnet
make clean
make
sudo insmod ./vinh_vnet.ko log_packets=1
ip link show vinh0
sudo ip link set vinh0 up
gcc -Wall -Wextra -o send_vnet_packet send_vnet_packet.c
sudo ./send_vnet_packet vinh0 "first virtual packet"
ip -s link show vinh0
dmesg | tail -n 50
sudo ip link set vinh0 down
sudo rmmod vinh_vnet
```

Explain:

- The driver registers a `struct net_device`.
- `net_device_ops` is the network equivalent of `file_operations`.
- `.ndo_open` runs when the interface is brought up.
- `.ndo_start_xmit` receives outgoing `sk_buff` packets.
- The first version intentionally drops packets after counting them.
- `ip -s link show vinh0` proves that the network stack sees the driver's statistics.

### Milestone 10: DMA API demonstrator

Proof:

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

Explain:

- The module allocates coherent DMA-safe memory.
- `dma_alloc_coherent()` returns a CPU virtual address and a DMA/bus address.
- The demo verifies CPU access to the coherent buffer.
- No hardware transfer is performed in this demo.
- A real DMAengine transfer would additionally need a DMA channel, descriptor submission, and a completion callback.

### Milestone 11: DMAengine memcpy attempt

Proof:

```bash
cd ~/vinh_dma_memcpy
make clean
make
ls -1 /sys/class/dma/ || true
sudo insmod ./vinh_dma_memcpy.ko transfer_size=4096 timeout_ms=3000
dmesg | tail -n 80
sudo rmmod vinh_dma_memcpy
```

If the module loads successfully, show:

```text
vinh_dma_memcpy: DMAengine memcpy verified: 4096 bytes copied correctly
```

If the module does not load because no channel exists, show:

```text
vinh_dma_memcpy: no DMA_MEMCPY-capable DMAengine channel available
```

Explain:

- The module requests a `DMA_MEMCPY` channel from the DMAengine core.
- It allocates source and destination coherent buffers.
- It prepares and submits a DMA memcpy descriptor.
- It waits for the completion callback.
- If no channel exists, the module fails safely and documents a platform limitation.

## 16. Logbook Template

Use this structure for your report/logbook.

````markdown
# Device Driver Assignment Logbook

## Environment

- Host OS:
- Raspberry Pi OS version:
- Raspberry Pi model:
- Kernel version from `uname -r`:
- Compiler version from `gcc --version`:
- Hardware used:
  - Raspberry Pi 3 Model B/B+ for kernel driver
  - 1-digit 7-segment display on GPIO
  - Push button on GPIO26, if implemented

## Part 1a: Apriorit Driver

### Commands

```bash
sudo apt install ...
git clone ...
make
sudo make load
cat /dev/simple-driver
sudo make unload
```

### Explanation

Explain what each command does.

### Test Evidence

Insert screenshots and short observations.

## Part 1b: Renamed Driver

### Changes Made

- Replaced `simple-driver` with `lastname-driver`.
- Changed welcome string.
- Added `read_lastname_driver.c`.

### Commands

```bash
make clean
make
sudo make load
cat /dev/lastname-driver
gcc -Wall -Wextra -o read_lastname_driver read_lastname_driver.c
./read_lastname_driver
sudo make unload
```

### Explanation

Explain major/minor number, `/dev`, `file_operations`, `copy_to_user()`.

## Part 2: Dynamic Buffer

### Feature

The driver now supports `write()` and stores user-provided data in a limited dynamic kernel buffer.

### Tests

```bash
echo "test" | sudo tee /dev/lastname-driver
cat /dev/lastname-driver
```

### Explanation

Explain `copy_from_user()`, `kzalloc()`, `kfree()`, mutex.

## Part 2: IOCTL

### Feature

The driver supports clear and get-size commands.

### Tests

Show `ioctl_test` output.

### Explanation

Explain why `ioctl()` is useful for commands.

## Part 2: Blocking Read and Poll

### Feature

The driver can wake readers when new data arrives.

### Tests

Show two-terminal test.

### Explanation

Explain wait queues and `poll()`.

## Part 2: Raspberry Pi GPIO 7-Segment Extension

### Feature

The kernel driver controls a 7-segment display using Raspberry Pi GPIO pins.

### Tests

Include wiring photo, command screenshots, and result photos.

### Explanation

Explain how userspace writes to `/dev/lastname-driver`, how the driver updates its buffer, and how the kernel module maps digits to GPIO output states.

## Part 2: Raspberry Pi Button Interrupt Extension

### Feature

The driver handles a button press through a GPIO interrupt.

### Tests

Show the button count before and after pressing the button.

### Explanation

Explain `gpio_to_irq()`, `request_irq()`, the interrupt handler, and why `copy_to_user()` is done outside the interrupt handler.

## Part 2: RAM Block Device Extension

### Feature

The project includes a separate RAM-backed block device module.

### Tests

Show `lsblk`, raw `dd`/`hexdump`, `mkfs.ext2`, `mount`, file write/read, `umount`, and `rmmod`.

### Explanation

Explain `register_blkdev()`, `gendisk`, `submit_bio()`, sectors, and why the RAM disk is volatile.

## Part 2: Virtual Network Device Extension

### Feature

The project includes a separate virtual Ethernet-like network interface named `vinh0`.

### Tests

Show `insmod`, `ip link show vinh0`, `ip link set vinh0 up`, `send_vnet_packet`, `ip -s link show vinh0`, and `dmesg`.

### Explanation

Explain `struct net_device`, `struct net_device_ops`, `.ndo_open`, `.ndo_stop`, `.ndo_start_xmit`, `struct sk_buff`, and why the first version intentionally drops packets.

## Part 2: DMA API Demonstrator and DMA Design Notes

### Feature

The project includes a separate module that allocates coherent DMA-safe memory and logs both the CPU virtual address and DMA bus address.

### Tests

Show `insmod`, `dmesg` with CPU/DMA addresses, pattern verification, buffer-size parameter test, and `rmmod`.

### Explanation

Explain CPU virtual address vs DMA bus address, `dma_addr_t`, coherent memory, streaming DMA mappings, DMA direction, and why this demo is not the same as a real hardware DMA transfer.

## Part 2: DMAengine Memcpy Attempt

### Feature

The project includes a separate module that attempts a real DMAengine memory-to-memory copy using a `DMA_MEMCPY` channel.

### Tests

Show `make`, `ls -1 /sys/class/dma/`, `insmod`, and `dmesg`. If it succeeds, show `DMAengine memcpy verified`. If it fails because no channel exists, show the `no DMA_MEMCPY-capable DMAengine channel available` message.

### Explanation

Explain `dma_request_channel()`, `dmaengine_prep_dma_memcpy()`, `dmaengine_submit()`, `dma_async_issue_pending()`, the completion callback, and why the result depends on the DMAengine capabilities exposed by the current Raspberry Pi kernel.

## Reflection

- What worked first try?
- What failed?
- How did you debug it?
- What did you learn about the boundary between userspace, kernel code, and GPIO hardware?
````

---

## 17. Debugging Checklist

### Build fails: missing headers

```bash
sudo apt install raspberrypi-kernel-headers
ls -ld /lib/modules/$(uname -r)/build
```

If the header path still does not match the running kernel, run:

```bash
sudo apt update
sudo apt full-upgrade -y
sudo reboot
```

Then reconnect and check again.

### Load fails: operation not permitted

Use `sudo`:

```bash
sudo make load
```

On Raspberry Pi OS, this is usually just a missing `sudo`. On a separate VM, Secure Boot can also block unsigned modules.

### Device file does not appear

Check:

```bash
dmesg | tail -n 50
cat /proc/devices | grep lastname
ls -l /dev/lastname-driver
```

If `/proc/devices` has the driver but `/dev` does not, inspect `class_create()` and `device_create()` error handling.

### Cannot unload

Check whether a process still has the device open:

```bash
sudo lsof /dev/lastname-driver
```

Close that process, then:

```bash
sudo make unload
```

### Raspberry Pi freezes or drops SSH

This can happen with kernel bugs. Power-cycle the Pi if SSH stops responding, then inspect recent code changes before loading the module again.

### GPIO display does not light

- Confirm each segment has a resistor.
- Confirm the display type: common cathode or common anode.
- Confirm you used BCM GPIO numbers, not physical pin numbers, in the code.
- Check that another service or overlay is not already using the same GPIO pins.

```bash
dmesg | tail -n 50
sudo cat /sys/kernel/debug/gpio
```

If `/sys/kernel/debug/gpio` is missing:

```bash
sudo mount -t debugfs none /sys/kernel/debug
sudo cat /sys/kernel/debug/gpio
```

### Button interrupt does not trigger

- Check the button wiring and the 10k pull-up resistor.
- Confirm the idle value is high and pressed value is low.
- Confirm `request_irq()` succeeds in `dmesg`.
- Try a simple polling read of the GPIO in a temporary test before debugging the interrupt path.

### Virtual network interface does not appear

Check:

```bash
dmesg | tail -n 50
lsmod | grep vinh_vnet
ip link show
```

If the module failed to register the interface, fix the first error in `dmesg`.

### Raw packet sender fails

If it says `Operation not permitted`, run it with `sudo`.

If it says `Network is down`, bring the interface up:

```bash
sudo ip link set vinh0 up
```

### DMA demo fails to load

Check:

```bash
dmesg | tail -n 50
lsmod | grep vinh_dma_demo
```

If `dma_alloc_coherent()` fails, try a smaller buffer:

```bash
sudo insmod ./vinh_dma_demo.ko buffer_size=4096
```

If `buffer_size` is rejected, it must be nonzero, no larger than 65536, and divisible by 4.

---

## 18. Final Demonstration Script

Use this as your assessment flow.

```bash
cd ~/SimpleLinuxDriver
make clean
make
sudo make load

lsmod | grep lastname
cat /proc/devices | grep lastname
ls -l /dev/lastname-driver

cat /dev/lastname-driver
./read_lastname_driver

echo "7" | sudo tee /dev/lastname-driver
cat /dev/lastname-driver

sudo ./ioctl_test

echo "0" | sudo tee /dev/lastname-driver
echo "1" | sudo tee /dev/lastname-driver
echo "2" | sudo tee /dev/lastname-driver
echo "3" | sudo tee /dev/lastname-driver

# If you implemented the button IRQ:
# press the button, then run your ioctl/read test to show the count

sudo make unload
```

If you also implemented the RAM block device, run this as a separate demo after unloading the character driver:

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

If you also implemented the virtual network device, run this as a separate demo:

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

If you also implemented the DMA API demonstrator, run this as a separate demo:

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

If you also implemented the DMAengine memcpy attempt, run this after the coherent DMA demo:

```bash
cd ~/vinh_dma_memcpy
make clean
make
ls -1 /sys/class/dma/ || true
sudo insmod ./vinh_dma_memcpy.ko transfer_size=4096 timeout_ms=3000
dmesg | tail -n 80
sudo rmmod vinh_dma_memcpy
```

If `insmod` fails with `no DMA_MEMCPY-capable DMAengine channel available`, keep the `dmesg` output as evidence of a clean platform limitation.

During the demo, explain:

- The module is loaded dynamically, so no kernel rebuild is required.
- `/dev/lastname-driver` is the userspace interface.
- `file_operations` maps file calls to driver functions.
- `read()` uses `copy_to_user()`.
- `write()` uses `copy_from_user()`.
- The buffer is kernel memory and must be bounded/protected.
- `device_create()` helps create the visible `/dev` node.
- The 7-segment display is controlled directly through Raspberry Pi GPIO.
- The button extension uses a real GPIO interrupt through `gpio_to_irq()` and `request_irq()`.
- The block driver is separate from the character driver and is accessed through the Linux block layer as `/dev/vinhblk`.
- `mkfs` and `mount` prove that a real filesystem can use the RAM-backed block device.
- The network driver is separate from both earlier modules and is accessed through Linux networking tools as `vinh0`.
- `send_vnet_packet` proves that packets reach `.ndo_start_xmit()`.
- The coherent DMA demo allocates DMA-safe coherent memory and exposes the difference between a CPU virtual address and a DMA bus address.
- The DMAengine memcpy attempt tries a descriptor-based transfer and may fail cleanly if the kernel exposes no `DMA_MEMCPY` channel.

---

## 19. Sources Checked

- Apriorit Linux device driver tutorial: https://www.apriorit.com/dev-blog/195-simple-driver-for-linux-os
- Apriorit SimpleLinuxDriver repository: https://github.com/apriorit/SimpleLinuxDriver
- Linux Device Drivers, 3rd edition, useful for concepts but older APIs may need adaptation.
- Linux kernel block documentation index: https://docs.kernel.org/block/index.html
- Linux kernel `blk-mq` documentation, useful for harder block-driver follow-up work: https://docs.kernel.org/block/blk-mq.html
- Current Linux kernel `include/linux/blkdev.h`, checked for `add_disk()` and `blk_alloc_disk()` signatures: https://github.com/torvalds/linux/blob/master/include/linux/blkdev.h
- Linux kernel network-device lifetime documentation: https://docs.kernel.org/networking/netdevices.html
- Linux kernel networking API documentation: https://docs.kernel.org/networking/kapi.html
- Current Linux kernel dummy network driver, useful as a reference for minimal virtual interfaces: https://github.com/torvalds/linux/blob/master/drivers/net/dummy.c
- Linux kernel Dynamic DMA mapping guide: https://docs.kernel.org/core-api/dma-api-howto.html
- Linux kernel generic DMA API reference: https://docs.kernel.org/core-api/dma-api.html
- Linux kernel DMAengine client API guide: https://docs.kernel.org/driver-api/dmaengine/client.html
- Linux kernel DMAengine dmatest guide: https://docs.kernel.org/driver-api/dmaengine/dmatest.html

Understood. I will treat the project target as excellence, not just pass-level completion.

The assignment has three scoring areas:

Report: 10 points
Demo: 15 points
Extras: 15 points
Total: 40 points
So the strategy should be:

Implement required Part 1a and 1b cleanly.
Add several Part 2 extensions, but only ones you can explain and demonstrate.
Collect proof for every feature: command output, screenshots/photos, C test programs, and dmesg logs.
Write the LaTeX report as an engineering report, not just a diary.
Recommended Excellence Scope

Do these in this order:

Priority Feature Why
1 Apriorit driver unchanged Required Part 1a
2 Rename to lastname-driver + custom welcome text Required Part 1b
3 C program reading character by character Required Part 1b
4 Dynamic limited buffer with read() + write() Strong Part 2 feature
5 ioctl() commands: clear, get buffer size, get button count Shows deeper driver interface knowledge
6 pr_info / pr_notice / pr_err debug logging Required demo category says kprintf/debug/test
7 Blocking read + wait queue + poll() Advanced character-driver behavior
8 Raspberry Pi GPIO 7-segment display Direct match with assignment Part 2
9 GPIO button interrupt Direct match with assignment Part 2
10 Optional RAM block device Only if the above is stable first
Do not rush the block device. A broken block driver is worse than a clean character driver with GPIO, IRQ, ioctl, and proper tests.

Files You Will Likely Have

A strong final source tree could look like:

Makefile
main.c
device_file.c
device_file.h
lastname_ioctl.h

tests/
read_char_by_char.c
write_test.c
ioctl_test.c
poll_test.c
button_test.c

report/
report.tex
images/
part1a_cat.png
part1b_cat.png
dmesg_logs.png
seven_segment_photo.jpg
button_demo.jpg
For a simpler version, you can keep everything in main.c, device_file.c, and device_file.h, but for excellence I would separate GPIO/button logic once it grows.

Report Structure For LaTeX

Use this structure:

\section{Introduction}
\section{Environment and Hardware}
\section{Part 1a: Original Apriorit Driver}
\section{Part 1b: Renamed Driver and Custom Buffer}
\section{Character Device Internals}
\section{Userspace C Test Programs}
\section{Part 2 Extension 1: Dynamic Read/Write Buffer}
\section{Part 2 Extension 2: IOCTL Interface}
\section{Part 2 Extension 3: Blocking Read and Poll}
\section{Part 2 Extension 4: 7-Segment GPIO Driver}
\section{Part 2 Extension 5: GPIO Button Interrupt}
\section{Testing and Demonstration}
\section{Problems Encountered}
\section{Conclusion and Reflection}
\appendix
\section{Important Source Code}
\section{Command Log}
What The Report Must Explain

For Part 1:

What make does.
What insmod does.
What rmmod does.
What lsmod shows.
What /dev/lastname-driver is.
What cat /dev/lastname-driver actually triggers.
Why no new kernel build is needed.
Why raspberrypi-kernel-headers are needed.
For internals:

module_init()
module_exit()
struct file_operations
.open
.read
.write
.release
copy_to_user()
copy_from_user()
alloc_chrdev_region()
cdev_init()
cdev_add()
class_create()
device_create()
difference between registering a device and creating /dev/...
For debug:

Use pr_notice(), pr_info(), pr_err().
Show logs with:
dmesg | tail -n 50
The assignment says kprintf, but in Linux driver code you should explain that the modern/common mechanism is printk() and wrappers like pr_info().

Demo Checklist

During assessment, you should be able to run:

make clean
make
sudo insmod ./lastname-driver.ko
lsmod | grep lastname
cat /proc/devices | grep lastname
ls -l /dev/lastname-driver
cat /dev/lastname-driver
./tests/read_char_by_char
echo "123" | sudo tee /dev/lastname-driver
cat /dev/lastname-driver
./tests/ioctl_test
./tests/poll_test
dmesg | tail -n 50
sudo rmmod lastname_driver
For GPIO:

echo "0" | sudo tee /dev/lastname-driver
echo "1" | sudo tee /dev/lastname-driver
echo "2" | sudo tee /dev/lastname-driver
echo "8" | sudo tee /dev/lastname-driver
For button interrupt:

./tests/button_test
Then press the button and show the count/event changing.

Quality Bar

For every extra feature, we need four things:

1. Code implementation
2. Test command or C test program
3. Screenshot/photo/output evidence
4. Explanation in the report
   That is how we aim for the full score, not just by adding code.

The best final project would be:

lastname-driver:

- custom renamed character driver
- custom welcome text
- char-by-char C reader
- dynamic bounded kernel buffer
- write support
- ioctl clear/get-size/get-button-count
- debug logs visible in dmesg
- blocking read and poll
- Raspberry Pi GPIO 7-segment output
- GPIO button interrupt
