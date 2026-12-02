# RTOS Assignment 2026 Raspberry Pi 3 Guide

Target board: Raspberry Pi 3 Model B or Raspberry Pi 3 Model B+

This guide is based on `RTOS_Assignments_2026.pdf` and the C/source files in this folder. Use it as a working guide, not as a finished submission. Your submitted logbook must contain your own measurements, screenshots, terminal output, photos, explanations, mistakes, fixes, and conclusions.

## What The Assignment Requires

- Keep answers in a logbook with a title page.
- Submit the logbook as PDF in Brightspace.
- Every answer must include an explanation that shows you understand the question and your result.
- Use the Linux command line as much as possible.
- If you cannot answer something after trying, write what you tried, what you searched, and why you could not finish it.
- You need at least 80 percent of the questions adequately answered to pass.
- Include required evidence such as photos, screenshots, command output, modified code, and measurements.

## Which Raspberry Pi To Buy

If the price difference is small, buy the Raspberry Pi 3 Model B+. The Model B also works for this assignment, but the B+ is more comfortable for networking exercises.

| Feature        |        Raspberry Pi 3 Model B |                  Raspberry Pi 3 Model B+ | Assignment impact                      |
| -------------- | ----------------------------: | ---------------------------------------: | -------------------------------------- |
| CPU            |      1.2 GHz quad-core 64-bit |                 1.4 GHz quad-core 64-bit | B+ is faster for `BenchCPU.c`          |
| RAM            |                          1 GB |                                     1 GB | Both are fine                          |
| Ethernet       |             100 Base Ethernet | Gigabit over USB 2.0, max about 300 Mbps | B+ is better for SSH and network scans |
| Wi-Fi          |                       2.4 GHz |                        2.4 GHz and 5 GHz | B+ has better wireless options         |
| Power          | Micro USB, good supply needed |           Micro USB, 5V/2.5A recommended | Use a reliable supply                  |
| Recommendation |                    Acceptable |                                Preferred | Buy B+ if available                    |

Minimum shopping list:

- Raspberry Pi 3 Model B or B+
- 16 GB or larger microSD card, preferably A1/A2 rated
- Protective case
- Good 5V micro USB power supply, preferably 2.5A
- Ethernet cable
- HDMI cable, monitor, keyboard, and mouse for first setup
- Optional: USB stick for exercise 27

## Pre-Assignment Test For A Second-Hand Raspberry Pi 3 Model B Rev 1.2

Do this before collecting assignment evidence. The goal is to prove that the board, power supply, SD card, USB, network, and cooling are reliable enough for the practical work.

### 1. Visual Inspection Before Power

Check the board without power connected:

- No burnt smell, dark marks, corrosion, or loose components.
- Micro USB power connector is not loose.
- HDMI, Ethernet, USB, audio, CSI/DSI, and GPIO header pins are not physically damaged.
- MicroSD slot grips the card properly.
- No metal object or loose screw can short the board.
- Use a case before carrying it around.

Do not connect unknown circuits to the GPIO header for this assignment. A wrong voltage on GPIO can permanently damage the board.

### 2. Use A Known-Good Power Supply And SD Card

Use:

- 5V micro USB power supply rated around 2.5A.
- Short, good-quality USB power cable.
- Freshly imaged microSD card.

An 8 GB microSD card is usable for Raspberry Pi OS Lite, which is the best choice for this assignment because the assignment asks you to use the command line. Do not use Raspberry Pi OS with Desktop on an 8 GB card unless you have no alternative; it will be tight after updates, tools, logs, screenshots, and source files. If you can get one, a 16 GB or 32 GB card is more comfortable.

Bad power causes many false problems: random reboots, SD corruption, USB dropouts, network instability, and throttling. On a Pi 3 Model B, the red power LED should stay solid. If it flickers or turns off during boot or load, suspect undervoltage.

Do not rely on a normal laptop USB-A port as the main power source. Many laptop USB ports supply only 0.5A to 0.9A, which is below what a Raspberry Pi 3 Model B may need. Use a phone/tablet charger only if it can provide stable 5V and at least 2.5A through a good micro USB cable. A proper Raspberry Pi 3 micro USB power supply is preferred.

### 2a. Flash The 8 GB SD Card With Raspberry Pi Imager

Use Raspberry Pi OS Lite for an 8 GB card:

1. Open Raspberry Pi Imager on your laptop.
2. Click `Choose Device`.
3. Select `Raspberry Pi 3`.
4. Click `Choose OS`.
5. Select `Raspberry Pi OS (other)`.
6. Select `Raspberry Pi OS Lite`.
7. Click `Choose Storage`.
8. Select the microSD card. Check this carefully because the selected drive will be erased.
9. Click `Next`.
10. Choose `Edit Settings` when Imager asks whether to apply OS customization.
11. In `General`, set:
    - hostname: `TaiPi`
    - username: tanggy_2g
    - password: Metquadi2005!
    - locale, keyboard, and timezone
12. In `Services`, enable SSH.
13. Use password authentication unless you already know how to use SSH keys.
14. Set Wi-Fi only if you will use Wi-Fi. For Ethernet, Wi-Fi settings are not required.
15. Save settings and click `Write`.
16. Wait for verify/eject to finish.
17. Insert the SD card into the Raspberry Pi before applying power.

If your Imager version does not show `Edit Settings`, update Raspberry Pi Imager. On some older Imager versions, advanced settings were opened with `Ctrl+Shift+X`.

### 3. First Boot Checks

ssh your_username@TaiPi.local

After booting into Raspberry Pi OS, create a test folder:

```bash
mkdir -p ~/pi_pretest
cd ~/pi_pretest
```

Record board identity:

```bash
cat /proc/cpuinfo | tee cpuinfo.txt
grep -E "Model|Revision|Serial" /proc/cpuinfo | tee board_identity.txt
```

Expected result:

- `Model` should say something like `Raspberry Pi 3 Model B Rev 1.2`.
- Revision can vary by factory batch, so record the exact value rather than forcing one expected code.

Record OS and kernel:

```bash
cat /etc/os-release | tee os_release.txt
uname -a | tee uname.txt
```

Check CPU and memory:

```bash
nproc | tee cpu_count.txt
free -h | tee memory.txt
lscpu | tee lscpu.txt
```

Expected result:

- `nproc` should show 4 CPU cores.
- RAM should be roughly 1 GB total, with less available to Linux because firmware/GPU reserve some memory.

### 4. Power, Temperature, And Throttling

Check temperature and throttling state:

```bash
vcgencmd measure_temp | tee temperature_idle.txt
vcgencmd get_throttled | tee throttled_idle.txt
```

Good result:

```text
throttled=0x0
```

Decode common `get_throttled` bits:

| Bit | Hex value | Meaning                                    |
| --: | --------: | ------------------------------------------ |
|   0 |     `0x1` | Under-voltage is happening now             |
|   1 |     `0x2` | ARM frequency is capped now                |
|   2 |     `0x4` | System is throttled now                    |
|   3 |     `0x8` | Soft temperature limit is active now       |
|  16 | `0x10000` | Under-voltage happened since boot          |
|  17 | `0x20000` | Frequency capping happened since boot      |
|  18 | `0x40000` | Throttling happened since boot             |
|  19 | `0x80000` | Soft temperature limit happened since boot |

If you see undervoltage bits, test again with a better power supply and cable before blaming the Pi.

### 5. SD Card And Filesystem Test

Check storage devices:

```bash
lsblk -f | tee lsblk_before.txt
df -h | tee disk_space.txt
dmesg --ctime | grep -iE "mmc|sd|error|fail" | tee storage_dmesg.txt
```

Write and verify a small test file:

```bash
dd if=/dev/zero of=~/pi_pretest/write_test.bin bs=1M count=128 conv=fsync
sha256sum ~/pi_pretest/write_test.bin | tee write_test.sha256
rm ~/pi_pretest/write_test.bin
```

Good result:

- `dd` completes without I/O errors.
- `dmesg` does not show repeated `mmc`, filesystem, or I/O errors.

### 6. USB Port Test

Insert a USB stick or USB keyboard/mouse, then run:

```bash
lsusb | tee lsusb.txt
lsblk -f | tee lsblk_after_usb.txt
dmesg --ctime | tail -n 80 | tee usb_dmesg.txt
```

Good result:

- USB device appears in `lsusb`.
- USB storage appears as something like `/dev/sda` and `/dev/sda1`.
- No repeated disconnect/reconnect errors.

Safely remove a USB stick:

```bash
sync
sudo umount /dev/sda1
```

If it was mounted somewhere else, find the mount point with:

```bash
findmnt | grep sda
```

### 7. Ethernet And Wi-Fi Test

The Raspberry Pi 3 Model B supports 2.4 GHz Wi-Fi only. It does not support 5 GHz Wi-Fi. Ethernet is usually best for this assignment.

Check interfaces:

```bash
ip addr | tee ip_addr.txt
ip route | tee ip_route.txt
```

Test network and DNS:

```bash
ping -c 4 1.1.1.1 | tee ping_ip.txt
ping -c 4 raspberrypi.com | tee ping_dns.txt
```

Check SSH:

```bash
sudo systemctl status ssh --no-pager | tee ssh_status.txt
hostname -I | tee pi_ip.txt
```

From your laptop:

```bash
ssh yourname@pi-ip-address
```

Good result:

- Pi receives an IP address.
- Pinging an IP works.
- Pinging a domain name works.
- SSH login works from your laptop.

### 8. Short Stability Test

Install a stress tool:

```bash
sudo apt update
sudo apt install stress-ng
```

Run a 10 minute CPU test:

```bash
stress-ng --cpu 4 --timeout 10m --metrics-brief | tee stress_ng.txt
vcgencmd measure_temp | tee temperature_after_stress.txt
vcgencmd get_throttled | tee throttled_after_stress.txt
```

If you do not want to install `stress-ng`, run a simple load test:

```bash
for i in 1 2 3 4; do yes > /dev/null & done
sleep 300
pkill yes
vcgencmd measure_temp
vcgencmd get_throttled
```

Good result:

- No reboot or freeze.
- Temperature stays under the throttling range.
- `get_throttled` does not show undervoltage.
- If temperature throttling appears, add a heatsink, case ventilation, or small fan.

### 9. Reboot And Shutdown Test

Reboot:

```bash
sudo reboot
```

After it comes back:

```bash
uptime
vcgencmd get_throttled
dmesg --ctime | grep -iE "error|fail|undervoltage|voltage|mmc"
```

Shutdown:

```bash
sudo shutdown -h now
```

Wait until the system is halted before removing power.

### 10. Pass/Fail Decision

Use this checklist before starting the assignment:

| Test              | Pass condition                                    | Result  |
| ----------------- | ------------------------------------------------- | ------- |
| Visual inspection | No obvious physical damage                        | Fill in |
| Board identity    | Reports Raspberry Pi 3 Model B Rev 1.2            | Fill in |
| Boot              | Boots reliably from known-good SD                 | Fill in |
| Power             | No undervoltage flags in `vcgencmd get_throttled` | Fill in |
| Temperature       | No thermal throttling during normal use           | Fill in |
| CPU/RAM           | 4 cores and about 1 GB RAM detected               | Fill in |
| SD card           | No I/O errors during write test                   | Fill in |
| USB               | USB devices detected without disconnect loops     | Fill in |
| Ethernet/Wi-Fi    | Network and DNS work                              | Fill in |
| SSH               | Laptop can log in over SSH                        | Fill in |
| Reboot/shutdown   | Reboots and shuts down cleanly                    | Fill in |

If the Pi fails only the undervoltage test, replace the power supply and cable first. If it fails SD or USB tests with multiple known-good devices, the board may be unreliable for the assignment.

## Recommended Working Style

Use a repeatable folder structure on the Pi:

```bash
mkdir -p ~/rtos_assignment/{src,logs,screenshots,outputs}
cd ~/rtos_assignment
```

Use a clear command-output habit:

```bash
date
hostname
uname -a
pwd
```

When a command proves something, save the output:

```bash
command_here | tee outputs/qXX_short_name.txt
```

For commands that write both standard output and errors:

```bash
command_here > outputs/qXX_short_name.txt 2>&1
```

## Overall Setup Diagram

```mermaid
flowchart LR
    A[Laptop] -->|Raspberry Pi Imager| B[microSD card]
    B --> C[Raspberry Pi 3]
    C -->|Ethernet or Wi-Fi| D[Router or direct network]
    A -->|ssh user@pi-address| C
    C -->|apt update / install tools| E[Raspberry Pi OS packages]
    C -->|gcc / shell / Linux commands| F[Assignment evidence]
    F --> G[Logbook PDF]
```

## Source List To Use While Working

Use these as starting points when you need to justify commands or theory:

| Topic                                                | Source                                                                            |
| ---------------------------------------------------- | --------------------------------------------------------------------------------- |
| Assignment requirements                              | `E:\Downloads\RTOS_Assignments_2026.pdf`                                          |
| Raspberry Pi setup, Imager, headless setup           | https://www.raspberrypi.com/documentation/computers/getting-started.html          |
| Raspberry Pi remote access and SSH                   | https://www.raspberrypi.com/documentation/computers/remote-access.html            |
| Raspberry Pi OS package updates                      | https://www.raspberrypi.com/documentation/computers/os.html                       |
| Raspberry Pi 3 Model B official specs                | https://www.raspberrypi.com/products/raspberry-pi-3-model-b/                      |
| Raspberry Pi 3 Model B+ official specs               | https://www.raspberrypi.com/products/raspberry-pi-3-model-b-plus/                 |
| Oracle VirtualBox Guest Additions and shared folders | https://docs.oracle.com/en/virtualization/virtualbox/7.2/user/guestadditions.html |
| GCC manual                                           | https://gcc.gnu.org/onlinedocs/gcc/                                               |
| Linux man-pages project                              | https://www.man7.org/linux/man-pages/                                             |
| `fork(2)`                                            | https://man7.org/linux/man-pages/man2/fork.2.html                                 |
| `pthread_create(3)`                                  | https://man7.org/linux/man-pages/man3/pthread_create.3.html                       |
| `pipe(7)`                                            | https://man7.org/linux/man-pages/man7/pipe.7.html                                 |
| `fifo(7)`                                            | https://man7.org/linux/man-pages/man7/fifo.7.html                                 |
| Nmap official guide                                  | https://nmap.org/book/port-scanning.html                                          |
| OpenBSD `nc` manual                                  | https://man.openbsd.org/nc.1                                                      |

On the Pi itself, `man command_name` is also an important source. Example:

```bash
man usermod
man chmod
man fork
man pipe
```

## Part 1: Getting To Know The Basics

### Exercise 1: Buy And Set Up The Raspberry Pi

Goal: install Raspberry Pi OS on the microSD card, boot the Pi, configure the user, and record first-boot evidence.

Current Raspberry Pi OS no longer depends on everyone using the old default `pi` account. Raspberry Pi Imager normally asks you to configure a username and password before first boot. If your teacher specifically expects the username `pi`, set the username to `pi` in Imager. If you use your own username, explain that current Raspberry Pi OS requires a configured user.

Steps:

1. Install Raspberry Pi Imager on your laptop.
2. Insert the microSD card.
3. Choose the Pi model.
4. Choose Raspberry Pi OS. For a Pi 3, Raspberry Pi OS Lite is enough for CLI work; Desktop is also acceptable.
5. Open OS customization.
6. Set hostname, username, password, locale, keyboard, Wi-Fi if needed, and SSH if you want headless access.
7. Write the image to the microSD card.
8. Insert the microSD card into the Pi.
9. Connect monitor, keyboard, Ethernet, and power.
10. Boot and log in.

Commands to record after login:

```bash
whoami
hostname
uname -a
date
ip addr
```

Evidence for logbook:

- Photo of the hardware with the login prompt visible.
- Time needed to set up, measured from starting Imager to first login.
- OS name and version:

```bash
cat /etc/os-release
```

Theory:

- A Raspberry Pi is a single-board computer. Unlike a microcontroller, it runs a full operating system.
- Boot media is the storage device containing the operating system, normally a microSD card for the Pi 3.
- The hostname is the network name of the machine.
- SSH allows terminal login over a network.

### Exercise 2: VM Alternative If You Do Not Have A Working Pi

Goal: install Raspberry Pi OS Desktop or Ubuntu in a VirtualBox virtual machine.

Steps:

1. Install Oracle VirtualBox and the extension pack.
2. Create a new Linux VM. Use 32-bit if required by the assignment, but 64-bit is usually fine if your ISO and CPU support it.
3. Attach the Raspberry Pi Desktop ISO or Ubuntu ISO.
4. Boot and install the OS.
5. Create a user and password.
6. Update the VM.
7. Install Guest Additions if needed for clipboard/shared folders.

Commands:

```bash
cat /etc/os-release
uname -a
ip addr
```

Theory:

- A virtual machine emulates a computer in software.
- Guest OS means the OS inside VirtualBox.
- Host OS means the OS running VirtualBox.
- Guest Additions install drivers and services that improve integration with the host.

### Exercise 3: Create A New User

Goal: create a personal account and explain why default passwords are dangerous.

Command:

```bash
sudo adduser yourname
```

Check:

```bash
id yourname
getent passwd yourname
```

Theory:

- `adduser` creates a new login account, home directory, and default shell.
- A default password is dangerous because attackers know common factory credentials and can automate login attempts.
- Every device on a network should have unique credentials.

Logbook answer should include:

- Command used.
- Output of `id yourname`.
- Explanation of default-password risk.

During Raspberry Pi Imager setup I created my own user account named tanggy_2g. This means I am not relying on the old default Raspberry Pi account pi. I checked the active user with whoami and confirmed that I log in using tanggy_2g.

### Exercise 4: Explain Why Root Login Is Disabled By Default

Useful checks:

```bash
sudo passwd -S root
sudo grep '^root:' /etc/shadow
```

Do not paste the full password hash into your public work. You only need the account status.

Theory:

- `root` is the superuser account. It can change or delete anything on the system.
- Many Linux distributions lock direct root password login by default.
- Instead of logging in as root, a normal user uses `sudo` for individual administrative commands.
- This improves accountability because actions are associated with a named user.

Good explanation:

- Direct root login increases the impact of a guessed password.
- `sudo` gives controlled, logged privilege escalation.
- Locking root reduces one well-known attack target.

$ sudo passwd -S root
sudo grep '^root:' /etc/shadow
root L 2026-04-21 0 99999 7 -1
root:\*:20564:0:99999:7:::

root = the account name
L = locked password
2026-04-21 = date of last password status change
0 = minimum days before password can be changed again
99999 = maximum password age, effectively no expiry
7 = warning period before expiry
-1 = inactivity value not set

This line:

root:\*:20564:0:99999:7:::
is from /etc/shadow.

The important part is:

root:_
The _ means there is no usable password hash for root. So you cannot log in as root using a password.

### Exercise 5: Set Up The Pi As A Headless Device

Goal: connect to the Pi from your laptop using SSH without monitor, keyboard, or mouse.

Network options:

| Option                  | Description                               | Good for                         |
| ----------------------- | ----------------------------------------- | -------------------------------- |
| Ethernet through router | Pi and laptop both connect to home router | Easiest                          |
| Wi-Fi through router    | Pi joins Wi-Fi configured in Imager       | Convenient                       |
| Direct Ethernet         | Laptop connects directly to Pi            | Useful in lab, needs IP handling |

Headless SSH diagram:

```mermaid
flowchart LR
    Laptop[Laptop terminal] -->|ssh username@hostname.local| Router[Router / local network]
    Router --> Pi[Raspberry Pi SSH server]
    Laptop -->|ssh username@static-ip| Pi
```

Steps using Imager:

1. In Raspberry Pi Imager, enable SSH under OS customization.
2. Configure username/password or public key login.
3. Configure Wi-Fi if not using Ethernet.
4. Boot the Pi.
5. Find the IP address:

```bash
hostname -I
ip addr
```

192.168.178.192 2001:1c06:1b1d:5e00:ba27:ebff:feb1:97df
1: lo: <LOOPBACK,UP,LOWER_UP> mtu 65536 qdisc noqueue state UNKNOWN group default qlen 1000
link/loopback 00:00:00:00:00:00 brd 00:00:00:00:00:00
inet 127.0.0.1/8 scope host lo
valid_lft forever preferred_lft forever
inet6 ::1/128 scope host noprefixroute
valid_lft forever preferred_lft forever
2: eth0: <NO-CARRIER,BROADCAST,MULTICAST,UP> mtu 1500 qdisc fq_codel state DOWN group default qlen 1000
link/ether b8:27:eb:e4:c2:8a brd ff:ff:ff:ff:ff:ff
3: wlan0: <BROADCAST,MULTICAST,UP,LOWER_UP> mtu 1500 qdisc fq_codel state UP group default qlen 1000
link/ether b8:27:eb:b1:97:df brd ff:ff:ff:ff:ff:ff
inet 192.168.178.192/24 brd 192.168.178.255 scope global dynamic noprefixroute wlan0
valid_lft 72671sec preferred_lft 72671sec
inet6 2001:1c06:1b1d:5e00:ba27:ebff:feb1:97df/64 scope global dynamic mngtmpaddr proto kernel_ra
valid_lft 1143683sec preferred_lft 538883sec
inet6 fe80::ba27:ebff:feb1:97df/64 scope link proto kernel_ll
valid_lft forever preferred_lft forever

From laptop:

```bash
ssh yourname@raspberrypi.local
ssh yourname@192.168.x.y
```

If you are already logged into the Pi and need to enable SSH:

```bash
sudo systemctl enable --now ssh
sudo systemctl status ssh
```

Fixed IP recommendation:

- Prefer DHCP reservation in your router. This keeps the Pi configuration simple while always giving the same IP address.
- Record router page screenshot if possible.
- If you must configure the Pi manually, use current Raspberry Pi network configuration documentation for your OS version because older `dhcpcd.conf` instructions may not match every release.

Logbook evidence:

- Screenshot of first successful SSH login.
- IP address used.
- Steps you followed.
- Whether you used router DHCP reservation, hostname `.local`, or manual static IP.

### Exercise 6: VM Communication, Clipboard, Shared Folders, And `usermod`

Goal: make the VM communicate with the host machine.

Install Guest Additions inside Linux guest:

```bash
sudo apt update
sudo apt install build-essential dkms linux-headers-$(uname -r)
```

Then use the VirtualBox menu:

```text
Devices -> Insert Guest Additions CD Image
```

Inside the mounted CD:

```bash
cd /media/$USER/VBox_GAs_*
sudo sh ./VBoxLinuxAdditions.run
sudo reboot
```

Shared folder access:

```bash
sudo usermod -aG vboxsf yourname
sudo reboot
groups
ls /media
```

Theory:

- `usermod` modifies a user account.
- `-aG vboxsf` appends the user to the `vboxsf` group.
- Appending is important because replacing groups accidentally can remove existing permissions.
- Linux shared-folder access in VirtualBox is normally restricted to `root` and users in the `vboxsf` group.

### Exercise 7: Update The Pi And Install Tools

Goal: update package metadata, upgrade installed packages, and install tools used later.

Commands:

```bash
sudo apt update
sudo apt full-upgrade
sudo apt install iftop htop atop nmap netcat-openbsd psmisc procps gcc make unzip
sudo apt install raspberrypi-kernel-headers
```

If `netcat-openbsd` is unavailable on your OS, try:

```bash
sudo apt install netcat
```

Purpose of each command:

| Command                      | Purpose                                                    |
| ---------------------------- | ---------------------------------------------------------- |
| `sudo apt update`            | Refreshes package lists                                    |
| `sudo apt full-upgrade`      | Installs available upgrades and handles dependency changes |
| `sudo apt install ...`       | Installs named packages                                    |
| `raspberrypi-kernel-headers` | Installs kernel header files useful for kernel/module work |
| `iftop`                      | Shows live network bandwidth by connection                 |
| `htop`                       | Interactive process viewer                                 |
| `atop`                       | System and process activity monitor                        |
| `nmap`                       | Network and port scanner                                   |
| `netcat-openbsd`             | TCP/UDP connection tool, often invoked as `nc`             |
| `gcc`                        | C compiler                                                 |
| `make`                       | Build automation tool                                      |
| `unzip`                      | Extracts zip files                                         |

Check installed packages:

```bash
which gcc nmap nc htop atop iftop
gcc --version
nmap --version
```

--! Hostname: 192.168.178.192

### Exercise 8: Turn The Pi Off Properly

Correct shutdown commands:

```bash
sudo shutdown -h now
```

or:

```bash
sudo poweroff
```

or:

```bash
sudo halt
```

Theory:

- Linux caches writes in memory before committing them to storage.
- Unplugging power can interrupt writes and corrupt the filesystem.
- The Pi has no built-in battery-backed shutdown, so use software shutdown and wait until activity stops.

Logbook evidence:

- Command used.
- Explanation of filesystem corruption risk.

I shut down the Raspberry Pi using sudo shutdown -h now. The SSH session disconnected because the operating system stopped. After shutdown, the Pi no longer answered SSH or hostname requests, which confirms it was halted. To start it again, I had to remove and reconnect power.

### Exercise 9: Run `uname -a`, Change Hostname, Run Again

Commands:

```bash
uname -a
sudo raspi-config
```

In `raspi-config`, change hostname under system options.

Alternative CLI:

```bash
sudo hostnamectl set-hostname your-pi-name
sudo reboot
uname -a
hostname
```

Theory:

`uname -a` usually shows:

- Kernel name, commonly `Linux`
- Hostname
- Kernel release
- Kernel build/version
- Machine architecture such as `armv7l` or `aarch64`
- Operating system

After changing hostname, the hostname field should change while the kernel version stays the same.

-- ! Clicked S4 -> new hostname (after rebooting) from TaiPi to TanggyPi

### Exercise 10: Explore Common Linux Commands

| Command  | Definition                         | Example                      |
| -------- | ---------------------------------- | ---------------------------- |
| `cat`    | Print file contents                | `cat /etc/os-release`        |
| `cd`     | Change directory                   | `cd /var/log`                |
| `ls`     | List files                         | `ls -la`                     |
| `df`     | Show filesystem disk space         | `df -h`                      |
| `echo`   | Print text or variables            | `echo $HOME`                 |
| `find`   | Search files by name/type/etc.     | `find /etc -name "*.conf"`   |
| `finger` | Show user information if installed | `finger yourname`            |
| `free`   | Show memory usage                  | `free -h`                    |
| `grep`   | Search text using patterns         | `grep ssh /var/log/auth.log` |
| `groups` | Show group memberships             | `groups`                     |
| `ps`     | Show processes                     | `ps aux`                     |
| `kill`   | Send a signal to a process         | `kill PID`                   |
| `man`    | Read manual page                   | `man ls`                     |
| `mv`     | Move or rename files               | `mv old.txt new.txt`         |
| `ping`   | Test network reachability          | `ping -c 4 raspberrypi.com`  |
| `pwd`    | Print current directory            | `pwd`                        |
| `top`    | Live process monitor               | `top`                        |
| `lsblk`  | List block storage devices         | `lsblk -f`                   |

For each command in your logbook:

1. Write what it does.
2. Run one example.
3. Paste or screenshot the output.
4. Explain one useful option, for example `ls -l` or `df -h`.

### Exercise 11: Explore The Top Two Levels Of The Directory Structure

Commands:

```bash
ls -la /
find / -maxdepth 2 -type d 2>/dev/null | sort | less
```

Common top-level directories:

| Directory | Purpose                                       |
| --------- | --------------------------------------------- |
| `/bin`    | Essential user commands                       |
| `/boot`   | Boot files, firmware, kernel-related files    |
| `/dev`    | Device files                                  |
| `/etc`    | System configuration                          |
| `/home`   | User home directories                         |
| `/lib`    | Essential libraries and kernel modules        |
| `/media`  | Removable media mount points                  |
| `/mnt`    | Temporary manual mount points                 |
| `/opt`    | Optional third-party software                 |
| `/proc`   | Virtual process/kernel information filesystem |
| `/root`   | Root user's home directory                    |
| `/run`    | Runtime state files                           |
| `/sbin`   | System administration binaries                |
| `/sys`    | Virtual device/kernel information filesystem  |
| `/tmp`    | Temporary files                               |
| `/usr`    | User-space programs, libraries, documentation |
| `/var`    | Variable data such as logs and caches         |

Theory:

- Linux uses one directory tree starting at `/`.
- Devices and kernel information appear as files through virtual filesystems such as `/dev`, `/proc`, and `/sys`.
- This design lets many tools inspect system state using ordinary file operations.

### Exercise 12: Use `visudo` To Give Your Account `sudo`

Safer option: add your user to the `sudo` group:

```bash
sudo usermod -aG sudo yourname
su - yourname
groups
sudo whoami
```

If the assignment specifically asks for `visudo`:

```bash
sudo visudo
```

Add a line only if required:

```text
yourname ALL=(ALL:ALL) ALL
```

Theory:

- `sudo` allows controlled administrative command execution.
- `visudo` edits the sudoers file safely and checks syntax before saving.
- Advantage: you can administer the system from your normal account.
- Disadvantage: if your normal account is compromised, the attacker may gain admin access.

### Exercise 13: Boot Messages And `/var/log`

Commands:

```bash
dmesg | less
dmesg --ctime | less
journalctl -b | less
ls -lah /var/log
sudo less /var/log/syslog
sudo less /var/log/auth.log
```

Interesting things to look for:

- Kernel version and boot arguments
- Detected CPU and memory
- USB devices
- Network interfaces
- Storage devices
- Authentication failures
- Service start failures

Theory:

- `dmesg` reads the kernel ring buffer.
- `journalctl -b` shows logs from the current boot if systemd journal is enabled.
- `/var/log` stores persistent logs and is important for system administration.

### Exercise 14: Date And Time

Commands:

```bash
date
timedatectl
timedatectl status
```

If time sync is working, you should see NTP/system clock synchronization in `timedatectl`.

Set timezone:

```bash
sudo timedatectl set-timezone Europe/Amsterdam
```

If you must manually set date and time:

```bash
sudo timedatectl set-ntp false
sudo date -s "2026-05-14 14:30:00"
date
```

Then re-enable network time:

```bash
sudo timedatectl set-ntp true
```

Theory:

- Raspberry Pi boards usually do not have a battery-backed real-time clock unless you add one.
- Correct time is normally obtained from network time synchronization.
- Wrong time can break logs, certificates, updates, and debugging.

## Part 2: Compiling And Running Programs

### Exercise 15: GCC, Command-Line Arguments, And Hello World

Goal: write a program that reads your name from command-line arguments.

Create file:

```bash
nano HelloName.c
```

Code:

```c
#include <stdio.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s your_name\n", argv[0]);
        return 1;
    }

    printf("Hello, %s\n", argv[1]);
    return 0;
}
```

Compile and run:

```bash
gcc -Wall -Wextra -o hello_name HelloName.c
./hello_name Alice
```

Theory:

- `argc` is the number of command-line arguments.
- `argv` is an array of strings.
- `argv[0]` is the program name.
- `argv[1]` is the first user-provided argument.
- `gcc -Wall -Wextra` enables useful compiler warnings.
- `-o hello_name` sets the output executable name.

### Exercise 16: Transfer `download.zip` To The Pi And Unzip It

From your laptop, using `scp`:

```bash
scp download.zip yourname@192.168.x.y:~
```

From your laptop, using `sftp`:

```bash
sftp yourname@192.168.x.y
put download.zip
quit
```

On the Pi:

```bash
cd ~
unzip download.zip -d ~/rtos_assignment/src
ls -la ~/rtos_assignment/src
```

Theory:

- `scp` copies files over SSH.
- `sftp` is an interactive file transfer protocol over SSH.
- Both normally use TCP port 22.

Logbook:

- Explain which method you used.
- Include command output showing files after unzip.

First create the folder on the Pi:

ssh tanggy_2g@192.168.178.192 "mkdir -p ~/rtos_assignment/src"
Then copy the zip:

scp "E:\Downloads\download.zip" tanggy_2g@192.16

On the Pi, unzip it:

unzip ~/download.zip -d ~/rtos_assignment/src
ls -la ~/rtos_assignment/src

### Exercise 17: Compare CPU Speed With `BenchCPU.c`

Compile:

```bash
gcc -Wall -Wextra -O0 -o bench_cpu BenchCPU.c
time ./bench_cpu
```

Adjust `N` until runtime is about 10 seconds. Do this on the Pi and your laptop.
new_N = old_N \* 10 / measured_seconds
new N = 1142

Recommended table:

| Machine      | CPU/OS  | `N` value | Runtime real | Runtime user | Runtime sys | Notes   |
| ------------ | ------- | --------: | -----------: | -----------: | ----------: | ------- |
| Laptop       | fill in |   fill in |      fill in |      fill in |     fill in | fill in |
| Raspberry Pi | fill in |   fill in |      fill in |      fill in |     fill in | fill in |

Theory:

- `real` time is wall-clock time.
- `user` time is CPU time spent running program code.
- `sys` time is CPU time spent in the kernel.
- The laptop is likely faster because it has a higher-performance CPU, better cooling, faster memory, and often a higher clock speed.

Could `printf` print a negative value?

Yes, depending on the platform and `N`. In `BenchCPU.c`, `k` is a signed `long int`. On a 32-bit Linux system, `long int` is usually 32 bits with a maximum value around 2.1 billion. The default loop count is `3600 * 1024 * 1024`, which is about 3.77 billion increments, so a 32-bit signed long cannot represent it. Signed integer overflow in C is undefined behavior. On typical two's-complement systems it may wrap around and print a negative value. On a 64-bit OS, `long int` is usually 64 bits, so this particular value should not overflow.

## Part 3: Process And Memory

### Memory Layout Diagram

```text
High addresses
+-----------------------------+
| Stack                       | automatic variables, function calls, alloca
| grows downward              |
+-----------------------------+
| Memory mappings             | shared libraries, mmap regions
+-----------------------------+
| Heap                        | malloc/free, grows upward with brk/sbrk
+-----------------------------+
| BSS                         | zero-initialized global/static variables
+-----------------------------+
| Data                        | initialized global/static variables
+-----------------------------+
| Text                        | program machine code, read-only
+-----------------------------+
Low addresses
```

### Exercise 18: `Endless.c`, Background Jobs, And Process Control

Compile and run:

```bash
gcc -Wall -Wextra -o endless Endless.c
./endless
```

Stop foreground execution:

```text
Ctrl-C
```

Run in background:

```bash
./endless &
```

Useful commands:

```bash
jobs
ps
ps aux | grep endless
top
fg
bg
kill PID
kill %1
```

Theory:

- A foreground process owns the terminal, so your shell waits.
- `&` starts the process in the background and returns the prompt.
- `Ctrl-C` sends SIGINT.
- `kill` sends a signal, SIGTERM by default.
- `fg` brings a background job to the foreground.
- `bg` resumes a stopped job in the background.

### Exercise 19: `AddressSpace.c`

Compile:

```bash
gcc -Wall -Wextra -o address_space AddressSpace.c
./address_space
./address_space
```

What to discuss:

- Data segment: initialized global/static variables. In this file, `a = 0xaaaa`.
- BSS segment: zero-initialized or uninitialized global/static variables. In this file, `b`.
- Heap: dynamic memory from `malloc`.
- Stack: function frames and automatic variables such as `argc`, `c`, and memory from `alloca`.
- `malloc`: allocates heap memory that remains until `free`.
- `alloca`: allocates memory on the current stack frame and is automatically discarded when the function returns.
- `sbrk(0)`: shows the current program break, historically related to the top of the heap.

Why output changes between runs:

- Linux uses Address Space Layout Randomization (ASLR).
- ASLR changes memory locations between runs to make exploitation harder.
- Some relative ordering should stay similar, but absolute addresses can change.

Useful extra checks:

```bash
cat /proc/sys/kernel/randomize_va_space
pmap -x $$
```

### Exercise 20: `ProcessLayout.c`, Threads, And `pmap`

Compile:

```bash
gcc -Wall -Wextra -o process_layout ProcessLayout.c -lpthread
./process_layout
```

If your compiler warns or fails, prefer:

```bash
gcc -Wall -Wextra -pthread -o process_layout ProcessLayout.c
```

Change:

```c
#define N 3
```

to:

```c
#define N 2
```

Compile again and compare.

Theory:

- Threads share one process address space.
- Threads share text, global data, heap, open file descriptors, and process ID.
- Each thread has its own stack and thread ID.
- `pmap -x PID` shows memory mappings for a process.
- Changing `N` changes how many times the program calls `sbrk(M)` and how many threads it creates.

Thread/process diagram:

```mermaid
flowchart TB
    P[Process PID] --> T1[Main thread stack]
    P --> T2[Thread 1 stack]
    P --> T3[Thread 2 stack]
    P --> H[Shared heap]
    P --> D[Shared data and BSS]
    P --> X[Shared text/code]
```

### Exercise 21: `Fork.c`, Background Execution, And `top`

Compile and run:

```bash
gcc -Wall -Wextra -o fork_demo Fork.c
./fork_demo
```

Run in background and quickly watch:

```bash
./fork_demo &
top -u yourname
```

Theory:

- `fork()` creates a child process.
- Parent and child both continue after `fork()`.
- In the child, `fork()` returns `0`.
- In the parent, `fork()` returns the child PID.
- `execv()` replaces the child program image with another program, here `/bin/echo`.
- `waitpid()` makes the parent wait for the child to finish.

If the program finishes too quickly, create a copy and add a sleep in the child.

Do not overwrite your original unless you want to. Use:

```bash
cp Fork.c Fork_slow.c
nano Fork_slow.c
```

Modified code for the logbook:

```c
/* Fork_slow.c - slowed down so top can show parent and child */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char *argv[]) {
    pid_t pid = fork();

    printf("program=%s pid=%d fork_return=%d\n", argv[0], getpid(), pid);
    fflush(stdout);

    if (pid == 0) {
        static char *child_argv[] = {"echo", "Foo", NULL};
        sleep(20);
        execv("/bin/echo", child_argv);
        exit(127);
    } else {
        waitpid(pid, 0, 0);
    }

    return 0;
}
```

Compile:

```bash
gcc -Wall -Wextra -o fork_slow Fork_slow.c
./fork_slow &
top -u yourname
```

Logbook:

You saw:

[1] 1078
./fork_demo
./fork_demo
Foo
Explanation:

[1] 1078 means the shell started fork_demo as background job number 1 with PID 1078.
./fork_demo printed twice because both parent and child continue after fork() and both execute:
printf("%s\n", argv[0]);

Foo is printed by the child after it runs:
execv("/bin/echo", argv);
The parent waits for the child using:
waitpid(pid, 0, 0);

Parent And Child Process Explanation
fork() creates a new child process by duplicating the current process.

After fork():

Parent and child both continue executing from the next line.
In the child process, pid == 0.
In the parent process, pid contains the child’s process ID.
The child calls execv("/bin/echo", argv), so the child process is replaced by the /bin/echo program.
The parent calls waitpid(), so it waits until the child finishes.
So the sequence is:

parent starts fork_demo
fork creates child
parent prints ./fork_demo
child prints ./fork_demo
child becomes /bin/echo
child prints Foo
parent waits
both finish
Why It Was Hard To Catch In top
The original program is hard to see in top because it runs for only a fraction of a second:

fork() is fast.
/bin/echo Foo finishes almost immediately.
waitpid() returns as soon as the child exits.
By the time top opens and refreshes, both parent and child are already gone.

- Screenshot of `top`.
- Explanation of parent and child process.
- Explanation of why the original was hard to catch.

### Exercise 22: `Pipe.c`

Compile:

```bash
gcc -Wall -Wextra -o pipe_demo Pipe.c
./pipe_demo
./pipe_demo
```

parent 1235990641
child 1235990641
parent 1235990641
child 1235990641

Theory:

- `pipe(fd)` creates an unnamed one-way communication channel.
- `fd[0]` is the read end.
- `fd[1]` is the write end.
- After `fork()`, both parent and child inherit both file descriptors.
- The program closes unused ends to avoid resource leaks and to make EOF behavior correct.

Why four `close()` calls:

- Child closes write end before reading.
- Child closes read end after reading.
- Parent closes read end before writing.
- Parent closes write end after writing.

Why output can differ:

- The parent seeds the random number generator using `time(NULL)`.
- Different run times usually produce different seeds.
- If you run multiple times in the same second, the seed may be the same and output may repeat.

The parent and child print the same number because the parent generates one random integer and writes it into the pipe. The child reads that integer from the pipe, so both outputs should match.

When I ran the program multiple times quickly, the number was repeated because srand(time(NULL)) uses the current time in seconds as the seed. Runs started within the same second get the same seed and therefore rand() returns the same first value. Waiting one second between runs produces different values.

There are four close calls because after fork both parent and child have both pipe file descriptors. The child closes the write end because it only reads, then closes the read end after reading. The parent closes the read end because it only writes, then closes the write end after writing. This avoids unused descriptors and allows correct pipe behavior.

for i in 1 2 3; do ./pipe_demo; sleep 1; done
parent 1494155363
child 1494155363
parent 123532001
child 123532001
parent 1968044735
child 1968044735

=> The random number should change

### Exercise 23: `Fifo.c`

Compile:

```bash
gcc -Wall -Wextra -o fifo_demo Fifo.c
./fifo_demo myfifo
ls -l myfifo
rm myfifo
```

Theory:

- A FIFO is a named pipe.
- It appears in the filesystem.
- The data still passes through the kernel; the FIFO file is a name/reference, not a regular file containing the data.
- `ls -l` shows a FIFO with file type `p`.

Similarities with `Pipe.c`:

- Both are one-way IPC mechanisms.
- Both transfer bytes through the kernel.
- Both use file descriptors and `read`/`write`.

Differences:

- `Pipe.c` uses an unnamed pipe created before `fork`, mainly for related processes.
- `Fifo.c` uses `mkfifo`, creating a named filesystem entry.
- A FIFO can be opened by unrelated processes if permissions allow.

## Part 4: Linux Files And I/O

### Exercise 24: Users, Groups, Ownership, And Permissions

Example setup:

```bash
sudo adduser alice
sudo adduser bob
sudo groupadd rtosgrp
sudo usermod -aG rtosgrp alice
sudo usermod -aG rtosgrp bob
mkdir ~/permtest
cd ~/permtest
touch file_public file_private file_group file_readonly file_exec script.sh
echo '#!/bin/sh' > script.sh
echo 'echo hello' >> script.sh
```

alice: Nhucunha2005!
bob: Metquadi2005!

Set ownership and permissions:

```bash
sudo chown alice:alice file_private
sudo chown alice:rtosgrp file_group
chmod 644 file_public
chmod 600 file_private
chmod 660 file_group
chmod 444 file_readonly
chmod 755 file_exec
chmod 750 script.sh
ls -la
```

Test as users:

```bash
su - alice
cd /home/yourname/permtest
cat file_private
exit

su - bob
cd /home/yourname/permtest
cat file_private
cat file_group
exit
```

Theory:

- `ls -la` shows hidden files, long format, permissions, owner, group, size, and timestamps.
- `chown owner:group file` changes ownership.
- `chmod` changes permissions.
- Permission triplets are user, group, other.
- `r` means read, `w` means write, `x` means execute or directory traversal.
- Numeric permissions: read = 4, write = 2, execute = 1. Example: `750` means user `rwx`, group `r-x`, other `---`.

Logbook:

- Include a table of at least six files.
- Include expected access and actual test result.

### Exercise 25: `ln.sh`, Hard Links, Symbolic Links, And Redirection

Run:

```bash
sh -x ln.sh >& ln.log &
```

If your shell does not accept that syntax, use:

```bash
sh -x ln.sh > ln.log 2>&1 &
```

Then inspect:

```bash
cat ln.log
```

Theory:

- `sh -x` runs the script and prints each command before executing it.
- `>` redirects standard output.
- `2>&1` redirects standard error to the same place as standard output.
- `&` runs the command in the background.
- `ln a b` creates a hard link. `a` and `b` point to the same inode.
- `ln -s a c` creates a symbolic link. `c` stores a path to `a`.
- Removing one hard link does not remove the file data while another hard link exists.
- Removing the target of a symbolic link makes the symlink dangling.

What to explain in `ls -li`:

- The first column is the inode number.
- Hard-linked files share the same inode.
- A symbolic link has its own inode and points to a path.
- Link count changes when hard links are created or removed.

I ran the script with sh -x ln.sh >& ln.log &. The option -x printed each command before execution, >& redirected the script output to ln.log, and & ran the script in the background.

The command ln a b created a hard link. In the first ls -li output, files a and b both had inode number 281831 and link count 2. This means a and b are two directory entries pointing to the same file data. When a was removed, cat b still printed "Hello World" because the inode still existed through b.

The command ln -s a c created a symbolic link. The ls -li output showed c -> a and c had a different inode number, 281832. This means c does not share the same inode as a; instead, it stores a pathname pointing to a.

After rm a b, only c remained. cat c failed with "No such file or directory" because c pointed to a, but a no longer existed. This is a dangling symbolic link. After the script created a new file named a, cat c worked again because symbolic links follow the pathname.

### Exercise 26: Modify `Readdir.c` To Output File Size

Compile original:

```bash
gcc -Wall -Wextra -o readdir_demo Readdir.c
./readdir_demo .
```

Modified code:

```c
/* Readdir_size.c - Read a directory and print inode, type, size, and name */

#define _DEFAULT_SOURCE

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

int main(int argc, char *argv[]) {
    if (argc >= 2) {
        DIR *dirp = opendir(argv[1]);
        if (dirp != NULL) {
            struct dirent *dp;
            while ((dp = readdir(dirp))) {
                char t;
                struct stat st;
                int stat_result;

                switch (dp->d_type) {
                    case DT_BLK:     t = 'b'; break;
                    case DT_CHR:     t = 'c'; break;
                    case DT_DIR:     t = 'd'; break;
                    case DT_FIFO:    t = 'p'; break;
                    case DT_LNK:     t = 'l'; break;
                    case DT_REG:     t = '-'; break;
                    case DT_SOCK:    t = 's'; break;
                    case DT_UNKNOWN: t = 'u'; break;
                    default:         t = '?';
                }

                stat_result = fstatat(dirfd(dirp), dp->d_name, &st,
                                      AT_SYMLINK_NOFOLLOW);

                if (stat_result == 0) {
                    printf("%8lu %c %10lld %s\n",
                           (unsigned long) dp->d_ino,
                           t,
                           (long long) st.st_size,
                           dp->d_name);
                } else {
                    printf("%8lu %c %10s %s\n",
                           (unsigned long) dp->d_ino,
                           t,
                           "?",
                           dp->d_name);
                }
            }
            closedir(dirp);
        } else {
            printf("cannot open %s: %s\n", argv[1], strerror(errno));
            return 1;
        }
        return 0;
    } else {
        printf("usage: %s dir\n", argv[0]);
        return 1;
    }
}
```

Compile:

```bash
gcc -Wall -Wextra -o readdir_size Readdir_size.c
./readdir_size .
```

Theory:

- `readdir()` reads directory entries.
- `struct dirent` gives name, inode, and sometimes file type.
- File size is not stored directly in `struct dirent`.
- `fstatat()` retrieves metadata such as size from the filesystem.
- `AT_SYMLINK_NOFOLLOW` means a symlink's own size is reported instead of following it to the target.

### Exercise 27: USB Stick, `fdisk`, `dmesg`, `lsusb`, And Safe Removal

Before inserting USB:

```bash
sudo fdisk -l
lsblk -f
dmesg --ctime | tail -n 30
```

Insert USB stick, then:

```bash
sudo fdisk -l
lsblk -f
dmesg --ctime | tail -n 50
lsusb
findmnt
```

Before and after inserting usb stick

Where USB may appear:

- Device node: `/dev/sda`, partition `/dev/sda1`
- Desktop automount: `/media/yourname/LABEL`
- Manual mount point: `/mnt/usb`

Manual mount example:

```bash
sudo mkdir -p /mnt/usb
sudo mount /dev/sda1 /mnt/usb
ls -la /mnt/usb
```

Safe removal:

```bash
sync
sudo umount /mnt/usb
```

If mounted automatically:

```bash
sync
sudo umount /media/yourname/LABEL
```

Optional power off:

```bash
udisksctl power-off -b /dev/sda
```

Theory:

- `fdisk -l` lists partition tables.
- `dmesg` shows kernel messages, including USB detection and block device assignment.
- `lsusb` lists USB devices known to the USB subsystem.
- `mount` attaches a filesystem into the Linux directory tree.
- `umount` detaches it safely so cached writes are flushed.

### Exercise 28: Use `nmap` And `netcat`

Only scan your own Raspberry Pi or systems you have permission to scan.

Find Pi IP:

```bash
hostname -I
```

From laptop or another machine:

```bash
nmap 192.168.178.192
nmap -sV 192.168.178.192
```

If asked to scan all TCP ports and you have time:

```bash
nmap -p- 192.168.178.192
```

Retrieve banners with netcat:

```bash
nc -v -w 3 192.168.178.192 22
```

For HTTP if port 80 is open:

```bash
printf "HEAD / HTTP/1.0\r\n\r\n" | nc -w 3 192.168.178.192 80
```

Theory:

- A port is a numbered endpoint for a network service.
- An open port means some service is accepting connections.
- Nmap classifies ports as open, closed, filtered, and related states.
- Netcat creates TCP/UDP connections and can show server banners.
- Not every service sends a banner automatically.

Logbook:

- Include Nmap output.
- For each open port, identify the likely service.
- Include netcat output or explain why no banner appeared.
- Explain whether the result is expected, for example SSH on port 22.

### Exercise 29: Reflection And Conclusion

Suggested structure:

1. What you understood better after the assignment.
2. Which Linux commands became easier.
3. Which process/memory concept was hardest.
4. What went wrong and how you fixed it.
5. How the Pi differs from using a laptop or VM.
6. What you would do differently next time.

Avoid writing only "it was useful". Give concrete examples:

- "The pipe exercise helped me understand that parent and child processes inherit file descriptors after `fork()`."
- "The address-space exercise showed that heap and stack are different regions and that ASLR changes addresses between runs."

## Code Appendix

This appendix collects the supplied assignment code and the modified solution code from this guide. Keep your actual edited files separate on the Pi.

### Supplied `AddressSpace.c`

```c
/*  AddressSpace.c - Discover the address space layout by printing
    relevant addresses in the stack, data and bss segments */

#include <stdio.h>
#include <stdlib.h>
#include <alloca.h>
#include <unistd.h>

extern char etext, edata, end;
int a = 0xaaaa, b;

int main(int argc, char * argv[]) {
    int i, c = 0xcccc;
    int *d_ptr = (int*) malloc(sizeof(int));
    int *e_ptr = (int*) alloca(sizeof(int));
    b = 0xbbbb;
    *d_ptr = 0xdddd;
    *e_ptr = 0xeeee;
    printf("%p:main\n", &main);
    printf("%p:etext\n\n", &etext);
    printf("%p:a=%0x\n", (void *) &a, a);
    printf("%p:edata\n\n", &edata);
    printf("%p:b=%0x\n", (void *) &b, b);
    printf("%p:end\n\n", &end);
    printf("%p:d=%0x\n", (void *) d_ptr, *d_ptr);
    printf("%p:brk\n\n", sbrk(0));
    for(i = 1; i <= 8192; i++) {
        d_ptr = (int*) malloc(sizeof(int));
        *d_ptr = 0xdddd;
    }
    printf("%p:d=%0x\n", (void *) d_ptr, *d_ptr);
    printf("%p:brk\n\n", sbrk(0));
    printf("%p:e=%0x\n", (void *) e_ptr, *e_ptr);
    printf("%p:argc=%0x\n", (void *) &argc, argc);
    printf("%p:c=%0x\n", (void *) &c, c);
    return 0;
}
```

### Supplied `BenchCPU.c`

```c
#include <stdio.h>
#define N 3600
#define M 1024*1024

int main(int argc, char * argv[]) {
    int i, j;
    long int k=0;
    for(i = 0; i < N; i++) {
        for(j = 0; j < M; j++) {
            k++ ;
        }
    }
    printf("k=%li\n", k);
    return 0 ;
}
```

### Supplied `Endless.c`

```c
#include <stdio.h>
#include <unistd.h>

int main(int argc, char * argv[]) {
    int i=0;
    while(1) {
        usleep(1000);
        i++;
    }
    return 0 ;
}
```

### Supplied `Fifo.c`

```c
/*  Fifo.c - Demonstrate the use of a named pipe connecting a parent and a
    child process to transfer a random number.*/

#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/wait.h>
#include <time.h>
#include <sys/stat.h>
#include <fcntl.h>

int main(int argc, char **argv) {
    if(argc>=2) {
        int r;
        mkfifo(argv[1], 0666) ;
        pid_t pid=fork();
        if(pid== 0) {
            int fd = open(argv[1], O_RDONLY);
            read(fd, &r, sizeof (int));
            printf("child  %d\n", r);
            close(fd);
        } else {
            int fd = open(argv[1], O_WRONLY, 0666);
            srand(time(NULL));
            r = rand();
            printf("parent %d\n", r);
            write(fd, &r, sizeof (int));
            close(fd);
            waitpid(pid,0,0);
        }
        return 0;
    } else {
        printf("usage: %s fifo\n", argv[0]);
        return 1;
    }
}
```

### Supplied `Fork.c`

```c
/*  Fork.c - Demonstrate how the fork system call creates a clone of
    the parent process which then executes the echo command. Then waits
    until the child finishes. */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char *argv[]) {
    pid_t pid=fork();
    printf("%s\n", argv[0]);
    if (pid==0) { /* child process */
        static char *argv[]={"echo","Foo",NULL};
        execv("/bin/echo",argv);
        exit(127); /* only if execv fails */
    } else { /* pid!=0; parent process */
        waitpid(pid,0,0); /* wait for child exit */
    }
    return 0;
}
```

### Supplied `Lastlog.c`

```c
/*  Lastlog.c - print the name of the line, system, date and time from
    the last login of the users passed as command line arguments. */

#include <time.h>
#include <lastlog.h>
#include <stdio.h>
#include <pwd.h>
#include <stdlib.h>

#define llsz sizeof(struct lastlog)

int main(int argc, char *argv[]) {
    FILE *fp=fopen("/var/log/lastlog", "r");
    int i;
    for(i=1;i<argc;i++) {
        struct passwd *p = getpwnam(argv[i]);
        if(p == NULL) {
            printf("unknown user: %s\n", argv[i]);
        } else {
            struct lastlog ll;
            fseek(fp, p->pw_uid*llsz, 0);
            fread(&ll, llsz, 1, fp);
            time_t t = ll.ll_time;
            printf("%s %s %s %s", argv[i], ll.ll_line,
                ll.ll_host, ctime(&t));
        }
    }
    fclose(fp);
    return 0;
}
```

### Supplied `MyThread.c`

```c
/* Thread.c */
#include<stdio.h>
#include<pthread.h>
#define N 50

void* tproc(void *arg) {
    printf("Thread %d\n", *((int *) arg));
    return NULL;
}

int main(int argc, char * argv[]) {
    int i;
    int targ[N];
    pthread_t tid[N];
    for(i = 0; i < N; i++) {
        targ[i] = i*i;
        if(pthread_create(&(tid[i]), NULL, &tproc, &targ[i]) != 0) {
            printf("Can't create thread %d\n", i);
            return 1;
        }
    }
    for(i = 0; i < N; i++) {
        if(pthread_join(tid[i], NULL) != 0) {
            printf("Can't join thread %d\n", i);
        }
    }
    return 0;
}
```

### Supplied `Pipe.c`

```c
/*  Pipe.c - Demonstrate the use of an unnamed pipe connecting a parent and a
    child process to transfer a random number.*/

#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/wait.h>
#include <time.h>

int main(int argc, char **argv) {
    int r;
    int fd[2];
    pipe(fd);
    pid_t pid=fork();
    if(pid== 0) {
        close(fd[1]);
        read(fd[0], &r, sizeof (int));
        printf("child  %d\n", r);
        close(fd[0]);
    } else {
        close(fd[0]);
        srand(time(NULL));
        r = rand();
        printf("parent %d\n", r);
        write(fd[1], &r, sizeof (int));
        close(fd[1]);
        waitpid(pid,0,0);
    }
    return 0;
}
```

### Supplied `ProcessLayout.c`

```c
/*  ProcessLayout.c - discover the memory layout of a process */
#include <unistd.h>
#include <stdio.h>
#include <pthread.h>
#include <alloca.h>

#define M 1024*1024
#define N 3
#define B 64

void *tproc(void *ptr) {
    printf("tid=%p stack=%p\n", (void *) pthread_self(), (void *) &ptr);
    fflush(stdout);
    sleep(1);
    pthread_exit(0);
}

char s[B];

int main(int argc, char * argv[]) {
    int i ;
    pthread_t thread;
    snprintf(s, B, "%d", getpid());
    printf("pid=%s, tid=%p\n", s, (void *) pthread_self());
    fflush(stdout);
    for(i = 0; i < N; i++) {
       void * p = sbrk(M) ;
       pthread_create(&thread, NULL, &tproc, NULL);
       printf("sbrk %p\n", p);
    }
    pid_t pid=fork();
    if (pid==0) {
        char *pmap_argv[]={"pmap","-x",s,NULL};
        execv("/usr/bin/pmap", pmap_argv);
    }
    sleep(1);
    return 0;
}
```

### Supplied `Readdir.c`

```c
/*  Readdir.c - Read the current working directory */

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char * argv[]) {
    if(argc>=2) {
        DIR *dirp = opendir(argv[1]) ;
        if ( dirp != NULL ) {
            struct dirent *dp ;
            while ((dp = readdir(dirp))) {
                char t;
                switch( dp->d_type ) {
                    case DT_BLK     : t = 'b' ; break ;
                    case DT_CHR     : t = 'c' ; break ;
                    case DT_DIR     : t = 'd' ; break ;
                    case DT_FIFO    : t = 'p' ; break ;
                    case DT_LNK     : t = 'l' ; break ;
                    case DT_REG     : t = '-' ; break ;
                    case DT_SOCK    : t = 's' ; break ;
                    case DT_UNKNOWN : t = 'u' ; break ;
                    default         : t = '?' ;
                }
                printf("%8d %c %s\n", (int)dp->d_ino, t, dp->d_name);
            }
            closedir(dirp);
        }
        return 0;
    } else {
        printf("usage: %s dir\n", argv[0]);
        return 1;
    }
}
```

### Supplied `ln.sh`

```sh
/bin/rm -rf ln.dir
mkdir ln.dir
cd ln.dir

echo "Hello World" >a
ln a b
ls -li
rm a
cat b
ln b a
ls -li
ln -s a c
cat c
/bin/rm a b
ls -li
cat c
echo "Hello World" >a
ls -li
cat c
cd ..
```

### Modified `Fork_slow.c`

```c
/* Fork_slow.c - slowed down so top can show parent and child */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char *argv[]) {
    pid_t pid = fork();

    printf("program=%s pid=%d fork_return=%d\n", argv[0], getpid(), pid);
    fflush(stdout);

    if (pid == 0) {
        static char *child_argv[] = {"echo", "Foo", NULL};
        sleep(20);
        execv("/bin/echo", child_argv);
        exit(127);
    } else {
        waitpid(pid, 0, 0);
    }

    return 0;
}
```

### Modified `Readdir_size.c`

```c
/* Readdir_size.c - Read a directory and print inode, type, size, and name */

#define _DEFAULT_SOURCE

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

int main(int argc, char *argv[]) {
    if (argc >= 2) {
        DIR *dirp = opendir(argv[1]);
        if (dirp != NULL) {
            struct dirent *dp;
            while ((dp = readdir(dirp))) {
                char t;
                struct stat st;
                int stat_result;

                switch (dp->d_type) {
                    case DT_BLK:     t = 'b'; break;
                    case DT_CHR:     t = 'c'; break;
                    case DT_DIR:     t = 'd'; break;
                    case DT_FIFO:    t = 'p'; break;
                    case DT_LNK:     t = 'l'; break;
                    case DT_REG:     t = '-'; break;
                    case DT_SOCK:    t = 's'; break;
                    case DT_UNKNOWN: t = 'u'; break;
                    default:         t = '?';
                }

                stat_result = fstatat(dirfd(dirp), dp->d_name, &st,
                                      AT_SYMLINK_NOFOLLOW);

                if (stat_result == 0) {
                    printf("%8lu %c %10lld %s\n",
                           (unsigned long) dp->d_ino,
                           t,
                           (long long) st.st_size,
                           dp->d_name);
                } else {
                    printf("%8lu %c %10s %s\n",
                           (unsigned long) dp->d_ino,
                           t,
                           "?",
                           dp->d_name);
                }
            }
            closedir(dirp);
        } else {
            printf("cannot open %s: %s\n", argv[1], strerror(errno));
            return 1;
        }
        return 0;
    } else {
        printf("usage: %s dir\n", argv[0]);
        return 1;
    }
}
```

## Final Logbook Checklist

Before submitting, check that your logbook includes:

- Title page with name, student number, course, assignment, date, board/VM used.
- A short hardware/software overview.
- Answers for exercises 1 to 29.
- Photos/screenshots where requested.
- Commands used and important output.
- Your explanations in your own words.
- Source links where you used external information.
- Modified source code for exercises 21 and 26.
- Reflection/conclusion.
- Exported PDF version for Brightspace.
