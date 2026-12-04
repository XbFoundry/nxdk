// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2021 Stefan Schmidt

.include "prelude.s.inc"
safeseh_prelude

// Clang passes the function's EH metadata in EAX, above the four SEH arguments.
.globl ___CxxFrameHandler3
___CxxFrameHandler3:
    pushl %eax
    pushl 20(%esp)
    pushl 20(%esp)
    pushl 20(%esp)
    pushl 20(%esp)
    call _xbdkCxxFrameHandler
    addl $20, %esp
    retl

// The Xbox kernel may clobber nonvolatile registers during RtlUnwind.
.globl _xbdkCxxUnwind
_xbdkCxxUnwind:
    movl 4(%esp), %eax
    movl 8(%esp), %edx
    pushl %ebp
    pushl %ebx
    pushl %esi
    pushl %edi
    pushl $0
    pushl %edx
    pushl $0
    pushl %eax
    call _RtlUnwind@16
    popl %edi
    popl %esi
    popl %ebx
    popl %ebp
    retl

// Funclets expect EBP to point at their parent function's frame.
.globl _xbdkCxxCallFunclet
_xbdkCxxCallFunclet:
    movl 4(%esp), %eax
    movl 8(%esp), %edx
    pushl %ebp
    pushl %ebx
    pushl %esi
    pushl %edi
    movl %edx, %ebp
    call *%eax
    popl %edi
    popl %esi
    popl %ebx
    popl %ebp
    retl

// Resume at the catch continuation after the runtime has unwound the chain.
.globl _xbdkCxxResume
_xbdkCxxResume:
    movl 4(%esp), %eax
    movl 8(%esp), %edx
    movl 12(%esp), %ecx
    movl %edx, %ebp
    movl %ecx, %esp
    jmp *%eax
