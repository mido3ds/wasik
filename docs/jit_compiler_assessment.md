---
title: Building JIT-Compiler Assessment
author:
- Mahmoud Adas, [mido3ds@gmail.com](mido3ds@gmail.com)
date: Nov. 4, 2020
---

# Abstract
This document describes briefly how could we build a jit-compiler from scratch and some of the expected challenges.

# Introduction
To run any bytecode, there is 2 ways:
- Interpreting.
- Compilation.

Interpreting is the easiest way, as it is just iterating over the bytes and (with a switch-case) tries to modify the state.
Where the state is just some buffer that should appear to the bytecode as its memory.

Interpreting is much slower than the native code, because of the overhead of the interpreter and the decisions it tries to take.

Compiling is often faster, and done in one of 2 ways:
- Ahead of Time compiling (AOT)
- Just in Time compiling (JIT) Or sometimes known as `dynamic compiling`.

AOT is the normal compilation we are used to, like in c, where you compile the whole source code at once.
It results in binary file ready to execute on the target cpu, but you can't run it somewhere else.

JIT is more common among managed languages (e.g. Java, C#) where there is a runtime with garbage collectors, 
or when we want to distribute the code to run on any architecture (as long as there is a JIT compiler for it.)
The later is the reason why all WASM and JS compilers are JIT, so you can distribute them to any arch.

JIT compilers can optimize generated code better than AOT compilers if it detected some special runtime behaviour that couldn't be known in advance,
like executing a function many times so it optimizes this particular function, or calling one function with 0 argument and JIT-compiler knows in advance the pathes that the function will take so it optimizes them in advance.

Also, JIT compilers only compile parts of code that is needed to execute.
If you have 2MB wasm and only executed some bytes of it, JIT-compiler should only compiler those bytes.

JIT compilers have their overhead, because they need from time to time to interrupt the program to continue compiling.
Also, JIT compilers slow down the execution at beginning until it compiles some instructions, which is knows as "warming up."

# How JIT Compilers work
1. Allocate some memory page(s) that are writeable and executable, and call it `exec output buffer`.
2. Allocate some memroy page(s) that are readable and writeable, and call it `data output buffer`.
3. Read `n` bytes of the bytecode input. What is `n` here? Well it depends, you need to decrease the startup overhead, but also you don't want to increase the overhead of switching back and forth between executed output code and the jit compiler.
4. Translate the `n` bytes from input buffer to `exec output buffer`. This requires knowledge about the host machine instruction set, if you are on arm64 you will generate equivalent machine code for it that if executed it should result in what was expected from the input bytecode. 
Also, any data access (read/write) that happen in input bytecode should have equivalent instructions in output buffer that operates in memory addresses in `data output buffer`.
5. Add to the end of the generated code and instruction that calls some JIT compiler function to return the control back to the compiler so it resumes compiling.
6. Mark the `exec output buffer` as only executable, for security reasons, so that the output doesn't try to rewrite itself.
7. Cast a pointer to the beginning of the generated code at `exec output buffer` to pointer to a function, then execute it.
8. After the cpu executes some of the instructions at the buffer, it should return back eventually to the compiler to continue, so you need to go to `#1`.
9. The generated code should notify the compiler that it wants to exit, by calling one of its functions, after that the compiler should return the exit code to the caller.

# Possible Challenges
- Understand the full WASM specifications. (TODO: how much time do we need to understand it fully? how well documented is it?)
- Understand some of AARCH64(arm64) instruction set architecture (ISA). We probably will not need all of them, because some are very special, or were poorly designed by ARM and have faster alternatives. (TODO: how hard is it? how many instructions? how much time do we need to understand them? how are they documented?)
- Getting into high performance. I think high performant compilers are very hard and require deep knowledge about some compilation tricks that are buried deep in research papers. I don't think we can get to wasmer/wasmtime performance in reasonable time. Plus, we need to get to faster than userspace-native performance in kernelspace, is it even possible for wasmtime/wasmer on arm64?
- WASM is stack based machine, while arm64 is register based. How can we make the transition? Of course there are answers, because there exist jit-compilers for wasm, but it feels tricky.
- Because this jit-compiler will be used in kernelspace, it shouldn't use libc directly, but rather prompt the developer to supply pointers to functions to call in place of (mmap, malloc, free) and any other system interface that may be needed by the jit compiler. So that we can, in kernelspace, supply the jit-compiler with suitable kernelspace functions. This poses a challenge in code design, but i think it's minimal.

# Time and Effort
TODO: how much each part could take from us?

