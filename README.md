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
<!-- TODO: switch to makefile -->

0. If you have debian/ubuntu based distro, you can install depenendencies with: `$ sudo ./install`
0. Prepare the vm with: `$ ./prepare-vm`
0. Run the vm for 1 time to perform the installation with: `$ ./vm`
0. When the vm completes the initialization, it should prompt for the username, type `root` and hit enter
0. Execute the following commands to install alpine (if successful, the vm will close):
```
setup-keymap us us &&
  setup-hostname wasik &&
  setup-interfaces -a &&
  rc-service networking start &&
  rc-update add networking boot &&
  setup-timezone -z UTC &&
  setup-apkrepos -1 &&
  setup-sshd -c dropbear &&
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
0. Download and compile linux kernel: `$ ./compile-linux`
0. Install the kernel in the vm (vm should **NOT** be working during kernel installation): `$ ./install-linux`
0. Run the vm again: `$ ./vm`

## SSH
You cann access the vm from the host machine using SSH and copy files from/into the vm with SCP.
The VM SSH port is forwared to port `5555` at the host.
You can access it with `$ ssh -p5555 root@localhost`

The following are wrapper scripts to make it easy:
- `sshvm [ssh args...]`: to ssh into the vm, any arguments passed to it will be passed to ssh.
- `tovm x y [scp args...]`: copies what is at path `x` in host to path `y` in vm.
- `fromvm x y [scp args...]`: the opposite of tovm.
