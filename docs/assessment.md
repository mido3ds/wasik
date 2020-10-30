---
title: WASM-Mobile-OS Assessment
author:
- Mahmoud Adas, [mido3ds@gmail.com](mido3ds@gmail.com)
date: Sep 29, 2020
---

# Abstract
This document describes a GP idea and tries to provide an assessment for it and list its possible challengers.

# Introduction
The goal of the project is to build an Android like OS for ARM64 mobiles, but instead of using java (JVM) bytecode for apps, it will use webassembly (WASM) bytecode.
And instead of running the code in userspace, it will attempt to run it in kernelspace, this will increase the speed greatly as it will avoid the overhead of contextswitching.

The reason behind WASM is enabling developers to use whatever languague they want, plus its simplicity over JVM bytecode.
Running WASM inside kernelspace should be safe because it's sandboxed inside a VM.

# Main Project
## Description
Write a linux module that runs WASM code in kernel space for ARM64.
This needs to be done in an arm64 emulator to speed up development.

## Challenges
- Interfacing with linux and writing modules
- Piching up JIT compiler
- Understanding JIT API
- Debugging and testing the kernel module
- Design API for userspace apps to launch/send signals to kernel space app

# Extensions
## Extension 1
### Description
Design and write GUI API for kernel-space apps.

### Challenges
- API design
- Calling Xorg (for devices input and drawing) from kernel space
- Dealing with touch input
- Testing

## Extension 2
### Description
Port and test the code for a mobile device with ARM64 cpu.

### Challenges
- Choose a device designed for ROM reflashing
- Collect device drivers and ship them with the kernel
- Choose proper kernel compiling options for the device
- Changes in environments between emulation and real device

## Extension 3
### Description
Develop an app store for the mobile with its server.
Users should be able to download an app and install one over internet.

### Challengers
- Connect app over internet
- Download/install/keep track/uninstall apps on device
