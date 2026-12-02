# Real-Time Operating Systems & Linux Kernel Drivers

Systems programming portfolio covering **out-of-tree Linux kernel module development**, **ARM Linux POSIX IPC**, and **FreeRTOS concurrency** on Raspberry Pi 3 and RP2040.

---

## Repository Structure

| Directory | Platform | Highlights |
| :--- | :--- | :--- |
| `linux-kernel-driver/` | Raspberry Pi 3 (ARM Linux) | Out-of-tree character driver (`/dev/Vinh-driver`) with bounded kernel buffers, `ioctl()`, `poll()`/wait queues, GPIO button interrupts, Device Tree overlay (`7`-segment display), plus RAM-disk block (`vinh_ramdisk`), virtual network (`vinh_vnet`), and DMA/DMAengine modules. |
| `arm-linux-ipc/` | Raspberry Pi 3 (ARM Linux) | POSIX C systems programming labs covering `fork()`, pthreads (`MyThread.c`), unnamed pipes (`Pipe.c`), named FIFOs (`Fifo.c`), process memory layout (`ProcessLayout.c`, `AddressSpace.c`), directory traversal (`Readdir.c`), `lastlog` parsing, and CPU benchmarking (`BenchCPU.c`). |
| `freertos-examples/` | RP2040 / Pico SDK | FreeRTOS kernel exercises (`ASSIGNMENTS.md`, `main.c`, and template tasks `app1`–`app4`) covering task creation, mutex-protected shared serial I/O, queue-based inter-task communication, and dining-philosophers deadlock resolution. |

---

## Building & Running

### Linux Kernel DMA Examples (`linux-kernel-driver/examples/`)
Requires Linux kernel headers on Raspberry Pi OS / ARM Linux:
```bash
cd linux-kernel-driver/examples/vinh_dma_demo
make
sudo insmod vinh_dma_demo.ko
```

### ARM Linux POSIX Programs (`arm-linux-ipc/`)
```bash
cd arm-linux-ipc
gcc -Wall -Wextra -pthread MyThread.c -o mythread
./mythread
```

### FreeRTOS Examples (`freertos-examples/`)
Requires the Raspberry Pi Pico C/C++ SDK (`PICO_SDK_PATH`) and `FreeRTOS-Kernel` (`FREERTOS_KERNEL_PATH`).
