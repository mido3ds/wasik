# WASIK
Webasembly Interface for Kernel - Run WASM in kernelspace real fast

<!-- TODO: add logo -->

# Quickstart

<!-- TODO: document how to install the module -->

# Development
## Dependencies
- qemu-system-aarch64
- wget
- ssh
- xz-utils
- gnu-make
- gcc-aarch64-linux-gnu
- gcc
- flex
- bison
- bc
- POSIX compatible shell (e.g bash)

## Setup
The following guide was tested on latest version of debian and ubuntu during 2020-10.

1. If you have debian/ubuntu based distro, you can install depenendencies with: `$ make deps`
2. Run the vm for 1 time to perform the installation with: `$ make boot`
3. When the vm completes the initialization, it should prompt for the username, type `root` and hit enter
4. Execute the following commands to install alpine (if successful, the vm will close):
```
setup-keymap us us &&
  setup-hostname wasik &&
  setup-interfaces -a &&
  rc-service networking start &&
  rc-update add networking boot &&
  setup-timezone -z UTC &&
  setup-apkrepos -1 &&
  setup-sshd -c dropbear &&
  apk add dropbear-scp &&
  sed -i 's/""/"-B"/g' /etc/conf.d/dropbear &&
  rc-service dropbear restart &&
  setup-ntp -c chrony &&
  echo 'rc_parallel="YES"' >>/etc/rc.conf &&
  echo 'WASIK aarch64 playground built on alpine linux distro.'>/etc/motd &&
  yes | setup-disk -m sys /dev/vda &&
  mount /dev/vda3 /mnt &&
  for f in vmlinuz initramfs System.map config; do \
  	mv /mnt/boot/"$f"-virt /mnt/boot/"$f"-$(uname -r) &&
  	ln /mnt/boot/"$f"-$(uname -r) /mnt/boot/"$f"-virt; \
  done &&
  umount /mnt &&
  poweroff -f
```
5. Download and compile linux kernel: `$ make linux`
6. Install the compiled kernel in the vm (vm should **NOT** be working during kernel installation): `$ make linux_install`
7. Run the vm again: `$ make boot`
8. Compile kernelspace and userspace files: `$ make build`
9. Copy compiled files to `/root/` at the running vm: `$ make copy`

## SSH
You cann access the vm from the host machine using SSH and copy files from/into the vm with SCP.
The VM SSH port is forwared to port `5555` at the host.
You can access it with `$ ssh -p5555 root@localhost`

`scripts` dir contains some wrapper scripts to make it easy:
- `sshvm [ssh args...]`: to ssh into the vm, any arguments passed to it will be passed to ssh.
- `tovm x y [scp args...]`: copies what is at path `x` in host to path `y` in vm.
- `fromvm x y [scp args...]`: the opposite of tovm.

## Debugging
To debug the kernel, you first need to run the vm with the compiled kernel and run `$ make gdb` to fetch/compile/install and run gdb for aarch64 and connect it to the running kernel.

Also see [gdb kernel debugging](https://www.kernel.org/doc/html/v4.12/dev-tools/gdb-kernel-debugging.html).

## VSCode
To use vscode to edit kernel modules, after compiling the kernel and the module, run `$ make comdb` 

To debug the kernel/module with vscode, install `Native Debug` extension.

## Makefile Variables
The used makefile has bunch of variables that could be overriden with env variables.

- `KERN_VER`: kernel version.
- `VMDIR`: path of dir to store vm files.
- `VENDORDIR`: path of dir to store linux source code files.
- `DISK_SIZE`: size of vm disk to create, e.g 5G or 800M.
- `THREADS`: number of threads to use while compiling sources, default is (number of cores * 2).

## Build Docs
0. Install dependencies: `$ make docs_deps`
1. Build docs: `$ make docs`