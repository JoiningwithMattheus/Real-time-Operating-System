# Vinh Linux Character Driver

This project is based on Apriorit's `SimpleLinuxDriver` tutorial and extends it into a Raspberry Pi character driver with:

- renamed `/dev/Vinh-driver`
- custom welcome text
- character-by-character userspace reader
- dynamic bounded read/write buffer
- `ioctl()` commands
- `poll()` / wait queue support
- Raspberry Pi 7-segment display using GPIO descriptors and a Device Tree overlay
- GPIO button interrupt support
- optional RAM-backed block device module
- optional virtual network device module
- optional DMA API coherent-buffer demonstrator
- optional DMAengine memory-to-memory copy attempt

The driver is developed and tested on a Raspberry Pi 3 running Raspberry Pi OS.

---

## 1. Source Files

Expected project layout on the Raspberry Pi:

```text
~/SimpleLinuxDriver/
    Makefile
    main.c
    device_file.c
    device_file.h
    vinh_ioctl.h
    vinh-sevenseg-overlay.dts
    vinh-sevenseg.dtbo
    read_Vinh_driver.c
    ioctl_test.c
    poll_test.c
    button_test.c

~/vinh_ramdisk/
    Makefile
    vinh_ramdisk.c

~/vinh_vnet/
    Makefile
    vinh_vnet.c
    send_vnet_packet.c

~/vinh_dma_demo/
    Makefile
    vinh_dma_demo.c

~/vinh_dma_memcpy/
    Makefile
    vinh_dma_memcpy.c
```

File roles:

| File | Role |
|---|---|
| `main.c` | Kernel module init/exit |
| `device_file.c` | Main character driver, buffer, ioctl, poll, GPIO display/button logic |
| `device_file.h` | Driver function declarations |
| `vinh_ioctl.h` | Shared ioctl command definitions for kernel and userspace |
| `read_Vinh_driver.c` | Userspace char-by-char read test |
| `ioctl_test.c` | Userspace ioctl test |
| `poll_test.c` | Userspace poll test |
| `button_test.c` | Userspace button count test |
| `vinh-sevenseg-overlay.dts` | Device Tree overlay source |
| `vinh_ramdisk.c` | Separate RAM-backed block device driver |
| `vinh_vnet.c` | Separate virtual Ethernet-like network driver |
| `send_vnet_packet.c` | Userspace raw packet sender for testing `vinh0` |
| `vinh_dma_demo.c` | Separate DMA API coherent-buffer demonstrator |
| `vinh_dma_memcpy.c` | Separate DMAengine memory-to-memory copy test client |

---

## 2. Build, Load, Unload

Build:

```bash
cd ~/SimpleLinuxDriver
make clean
make
ls -l *.ko
```

Load:

```bash
sudo insmod ./Vinh-driver.ko
dmesg | tail -n 50
```

Check:

```bash
lsmod | grep -i vinh
ls -l /dev/Vinh-driver
```

Unload:

```bash
sudo rmmod Vinh_driver
```

If the unload name is wrong:

```bash
lsmod | grep -i vinh
modinfo ./Vinh-driver.ko | grep '^name'
```

Use the name shown by `lsmod`.

---

## 3. Basic Read/Write Tests

Read:

```bash
sudo cat /dev/Vinh-driver
```

Write then read:

```bash
echo "abcdef" | sudo tee /dev/Vinh-driver
sudo cat /dev/Vinh-driver
```

Expected:

```text
abcdef
```

Temporary permission change for lab testing:

```bash
sudo chmod 666 /dev/Vinh-driver
cat /dev/Vinh-driver
```

---

## 4. IOCTL Commands

Compile and test:

```bash
gcc -Wall -Wextra -o ioctl_test ioctl_test.c
echo "abcdef" | sudo tee /dev/Vinh-driver
sudo ./ioctl_test
sudo cat /dev/Vinh-driver
sudo ./ioctl_test
```

Expected:

```text
buffer size before clear: 7
buffer size after clear: 0
```

The size is `7` because `echo "abcdef"` writes `abcdef\n`.

---

## 5. Poll Test

Compile:

```bash
gcc -Wall -Wextra -o poll_test poll_test.c
```

Clear the buffer first:

```bash
sudo ./ioctl_test
```

Single-terminal test:

```bash
./poll_test &
sleep 10
echo "event" | sudo tee /dev/Vinh-driver
wait
```

Expected:

```text
Waiting up to 10 seconds for driver data...
event
device is readable
```

If `poll_test` returns immediately, verify:

```bash
grep -n "device_file_poll\|\\.poll\|poll_wait\|wake_up_interruptible" device_file.c
```

The driver must contain:

```c
.poll = device_file_poll,
```

---

## 6. Device Tree Overlay for 7-Segment Display

The legacy integer GPIO API failed with:

```text
gpio_request failed for GPIO 17: -517
```

The fix is to use a Device Tree overlay plus GPIO descriptors.

Overlay source:

```bash
nano vinh-sevenseg-overlay.dts
```

Common-cathode display.


`button-gpios = <&gpio 26 1>;` means GPIO26 is active-low. This matches a button wired to ground with a pull-up resistor.

Compile:

```bash
dtc -@ -I dts -O dtb -o vinh-sevenseg.dtbo vinh-sevenseg-overlay.dts
```

Install:

```bash
if [ -d /boot/firmware/overlays ]; then
    sudo cp vinh-sevenseg.dtbo /boot/firmware/overlays/
else
    sudo cp vinh-sevenseg.dtbo /boot/overlays/
fi
```

Enable in boot config:

```bash
if [ -f /boot/firmware/config.txt ]; then
    sudo nano /boot/firmware/config.txt
else
    sudo nano /boot/config.txt
fi
```

Add:

```text
dtoverlay=vinh-sevenseg
```

Reboot:

```bash
sudo reboot
```

Verify:

```bash
ls /proc/device-tree/vinh-sevenseg
tr -d '\0' < /proc/device-tree/vinh-sevenseg/compatible
```

Expected:

```text
vinh,sevenseg
```

---

## 7. 7-Segment Display Test

Load driver:

```bash
cd ~/SimpleLinuxDriver
sudo insmod ./Vinh-driver.ko
dmesg | tail -n 80
```

Expected log:

```text
7-segment GPIO descriptors ready: 7 lines
```

Test digits:

```bash
echo "0" | sudo tee /dev/Vinh-driver
echo "1" | sudo tee /dev/Vinh-driver
echo "2" | sudo tee /dev/Vinh-driver
echo "7" | sudo tee /dev/Vinh-driver
echo "8" | sudo tee /dev/Vinh-driver
```

Expected display:

```text
0 -> a b c d e f
1 -> b c
2 -> a b d e g
7 -> a b c
8 -> all segments
```

---

## 8. Button Interrupt Test

### Required Kernel Pieces

### Userspace Test Program

Compile:

```bash
gcc -Wall -Wextra -o button_test button_test.c
```

Test:

```bash
./button_test
```

Press the physical button several times, then:

```bash
./button_test
dmesg | tail -n 50
```

---

## 9. RAM Block Device Quick Test

Build and load:

```bash
cd ~/vinh_ramdisk
make clean
make
sudo insmod ./vinh_ramdisk.ko
lsblk -o NAME,MAJ:MIN,SIZE,TYPE,MOUNTPOINTS
ls -l /dev/vinhblk
```

Raw block test:

```bash
printf "RAW-BLOCK\nHelloworld" | sudo dd of=/dev/vinhblk bs=512 count=1 conv=notrunc
sudo dd if=/dev/vinhblk bs=512 count=1 status=none | hexdump -C | head
```

Filesystem test:

```bash
sudo mkfs.ext2 -F /dev/vinhblk
sudo mkdir -p /mnt/vinhblk
sudo mount -t ext2 /dev/vinhblk /mnt/vinhblk
echo "hello block device" | sudo tee /mnt/vinhblk/test.txt
cat /mnt/vinhblk/test.txt
sudo umount /mnt/vinhblk
sudo rmmod vinh_ramdisk
```

---

## 10. Virtual Network Device Quick Test

Build and load:

```bash
cd ~/vinh_vnet
make clean
make
sudo insmod ./vinh_vnet.ko log_packets=1
ip link show vinh0
sudo ip link set vinh0 up
```

Compile and run the packet sender:

```bash
gcc -Wall -Wextra -o send_vnet_packet send_vnet_packet.c
sudo ./send_vnet_packet vinh0 "first virtual packet"
ip -s link show vinh0
dmesg | tail -n 50
```

Unload:

```bash
sudo ip link set vinh0 down
sudo rmmod vinh_vnet
```

Expected:

- `ip link show vinh0` shows the virtual interface.
- `send_vnet_packet` reports that bytes were sent.

---

## 11. DMA API Demonstrator Quick Test

Build and load:

```bash
cd ~/vinh_dma_demo
make clean
make
sudo insmod ./vinh_dma_demo.ko
dmesg | tail -n 40
sudo rmmod vinh_dma_demo
```

Test a different coherent buffer size:

```bash
sudo insmod ./vinh_dma_demo.ko buffer_size=8192
dmesg | tail -n 40
sudo rmmod vinh_dma_demo
```

---

## 12. DMAengine Memcpy Attempt Quick TestIt tries to request a real DMAengine channel that supports `DMA_MEMCPY`, submits a memory-to-memory copy descriptor, waits for the completion callback, and verifies that the destination buffer matches the source buffer.

First check whether the kernel exposes DMAengine channels:

```bash
ls -1 /sys/class/dma/ || true
```

Then build and load:

```bash
cd ~/vinh_dma_memcpy
make clean
make
sudo insmod ./vinh_dma_memcpy.ko transfer_size=4096 timeout_ms=3000
dmesg | tail -n 80
```

Unload if it loaded successfully:

```bash
sudo rmmod vinh_dma_memcpy
```

Successful expected proof:

```text
vinh_dma_memcpy: DMAengine memcpy verified: 4096 bytes copied correctly
vinh_dma_memcpy: channel device=... src_dma=... dst_dma=...
```


Clean failure expected on some Raspberry Pi kernels:

```text
vinh_dma_memcpy: no DMA_MEMCPY-capable DMAengine channel available
```

That failure is still useful evidence. It means the kernel did not expose a memory-to-memory DMAengine channel to generic clients. In that case, keep the coherent-buffer DMA demo as the working implementation and explain that a real DMAengine transfer requires an available DMA channel with the correct capability.

Optional official kernel test:

This test is optional. Some Raspberry Pi kernel packages do not ship `dmatest.ko`.

Check first:

```bash
modinfo dmatest
```

If:

```text
modinfo: ERROR: Module dmatest not found.
modprobe: FATAL: Module dmatest not found in directory /lib/modules/...
```

then skip `dmatest`. It was not installed for the running kernel. This is not caused by unloading modules; unloading removes code from memory, not from `/lib/modules/$(uname -r)`.

Useful checks:

```bash
find /lib/modules/$(uname -r) -name '*dmatest*'
zgrep CONFIG_DMATEST /proc/config.gz 2>/dev/null || grep CONFIG_DMATEST /boot/config-$(uname -r) 2>/dev/null
```

If `dmatest` is missing, continue with `vinh_dma_memcpy.ko`.

```bash
modinfo dmatest
sudo modprobe dmatest iterations=1 timeout=3000 run=1 wait=1
dmesg | grep -i dmatest | tail -n 50
sudo modprobe -r dmatest
```

If a specific channel appears under `/sys/class/dma/`, test that channel:

```bash
ls -1 /sys/class/dma/
sudo modprobe dmatest iterations=1 timeout=3000 channel=dma0chan0 run=1 wait=1
dmesg | grep -i dmatest | tail -n 50
sudo modprobe -r dmatest
```

Replace `dma0chan0` with the channel name that exists on the Pi.

---

## 13. Nano Editing Shortcuts

Nano does not have a separate "delete block without cutting" command in the usual workflow. `Ctrl+K` cuts text. If you do not paste it, it effectively acts as delete.

Important shortcuts:

| Action | Shortcut |
|---|---|
| Save | `Ctrl+O`, then `Enter` |
| Exit | `Ctrl+X` |
| Search | `Ctrl+W` |
| Search next | `Alt+W` |
| Go to line | `Ctrl+_` |
| Show cursor line/column | `Ctrl+C` |
| Cut current line | `Ctrl+K` |
| Paste cut text | `Ctrl+U` |
| Start selecting block | `Alt+A` |
| Copy selected block | `Alt+6` |
| Cut selected block | `Ctrl+K` |
| Undo | `Alt+U` |
| Redo | `Alt+E` |
| Replace text | `Ctrl+\` |

Delete a block:

```text
Alt+A       start marking
arrow keys  select block
Ctrl+K      cut/delete selected block
```

Copy a block without deleting:

```text
Alt+A       start marking
arrow keys  select block
Alt+6       copy selected block
Ctrl+U      paste where needed
```

Open with line numbers:

```bash
nano -l device_file.c
```

Open at a specific line:

```bash
nano +120 device_file.c
```

Search for a function:

```text
Ctrl+W
device_file_write
Enter
```

For large edits, VS Code Remote SSH is faster than nano.

---

## 13. Troubleshooting

Check logs:

```bash
dmesg | tail -n 80
```

Check module state:

```bash
lsmod | grep -i vinh
modinfo ./Vinh-driver.ko | grep '^name'
```

Check device node:

```bash
ls -l /dev/Vinh-driver
```

Check overlay:

```bash
ls /proc/device-tree/vinh-sevenseg
tr -d '\0' < /proc/device-tree/vinh-sevenseg/compatible
```

Check GPIO state:

```bash
sudo mount -t debugfs none /sys/kernel/debug 2>/dev/null
sudo cat /sys/kernel/debug/gpio
gpioinfo
```

Common errors:

| Error | Likely cause | Fix |
|---|---|---|
| `No such file or directory` opening `/dev/Vinh-driver` | Module not loaded or wrong path in test program | Load module and check exact path |
| `Permission denied` | Device node permissions | Use `sudo` or temporary `chmod 666` |
| `Invalid argument` from `tee` | `.write` missing or broken | Connect `.write = device_file_write` |
| `insmod: File exists` | Module/resource already registered | Check `lsmod` and `dmesg`; unload actual module |
| `Unknown error 517` | Legacy `gpio_request()` failed with `-EPROBE_DEFER` | Use descriptor GPIO + Device Tree overlay |
| `poll_test` returns immediately | Buffer not empty or `.poll` not connected correctly | Clear buffer and verify `.poll = device_file_poll` |
| `sendto failed: Network is down` | `vinh0` exists but is down | `sudo ip link set vinh0 up` |
| `socket failed: Operation not permitted` | Raw packet socket needs root | Run `send_vnet_packet` with `sudo` |
| `vinh_dma_demo` rejects `buffer_size` | Size is zero, too large, or not 4-byte aligned | Use `buffer_size=4096` or `buffer_size=8192` |
