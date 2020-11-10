---
title: Writting Rust's libstd for kernelspace 
author:
- Mahmoud Adas, [mido3ds@gmail.com](mido3ds@gmail.com)
date: Nov. 6, 2020
---

# Abstract
This document tries to give a rough assessment of the challenges of writting a rust libstd for kernelspace so we can port wasmtime to wasik module.

# Introduction
Wasmtime is a fast and stable wasm jit-compiler created by mozilla who has contributed a lot to the wasm standard.

Wasmtime is written in rust, and uses the std library to access system resources for code generation and also for WASI api calls from inside the wasm code.

To port wasmtime to kernelspace and use it as a library, we need to do one of the following:
- Modify wasmtime and its dependencies to become no_std, that's it, it's doesn't use the standard library. This could be done by providing callback mechanism to the library to define memory (de)allocation and mapping functions by the library user.
- Implement a special libstd for kernelspace, we only need to define the used functions by wasmtime.
- Implement a special libc for kernelspace. If we only implemented the used functions by wasmtime, we still need to modify libstd to remove calls to non-implemented and non-used functions.

Modifying wasmtime is a tedious way to port it, because it has many dependencies, so we will need to rewrite many crates (libraries).

Implementing libstd will help us write all changes to one repo, which is libstd, and link all dependencies to it.

Implementing libc is out of scope of this paper.

# Goals
We need to do the following to be able to port wasmtime:
- List what functions needs to be defined for libstd.
- Plan on how to define them.
  * What are their equivalent in kernelspace.
  * How to call those kernelspace foreign functions from rust.
- Compile new libstd. Notice we are targetting arm64(AArch64).
- Use new libstd to build wasmtime-c-api.

# What functions to define?
## Crates In wasmtime-c-api
By using `cargo-crate` and running:
```
wasmtime$ cargo install cargo-tree && cargo tree \
  --all-features -p wasmtime-c-api \
  --prefix none | sort | uniq | wc -l
186
```
We know that there is 186 unique crate in wasmtime-c-api, that means it's very time consuming to port them all to `no_std`.

By running 
```
wasmtime$ cargo tree --all-features \
  -p wasmtime-c-api --prefix none | grep libc | wc -l
```
We know there are 19 crates that use `libc` drectly. 
This means we can't only port `libstd`, we also want to port `libc`.

# libstd Compiling
[See xargo](https://github.com/japaric/xargo)

# Conclusion
Implementing libstd would require reimplementing libc, which is a great effort.
