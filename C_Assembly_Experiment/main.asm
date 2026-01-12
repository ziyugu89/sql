	.file	"main.c"
 # GNU C17 (tdm64-1) version 10.3.0 (x86_64-w64-mingw32)
 #	compiled by GNU C version 10.3.0, GMP version 6.2.1, MPFR version 4.1.0, MPC version 1.2.1, isl version isl-0.23-GMP

 # GGC heuristics: --param ggc-min-expand=100 --param ggc-min-heapsize=131072
 # options passed: 
 # -iprefix D:/DTDM_GCC_64/bin/../lib/gcc/x86_64-w64-mingw32/10.3.0/
 # -D_REENTRANT main.c -mtune=generic -march=x86-64 -auxbase-strip main.asm
 # -g -fverbose-asm
 # options enabled:  -faggressive-loop-optimizations -fallocation-dce
 # -fasynchronous-unwind-tables -fauto-inc-dec -fdelete-null-pointer-checks
 # -fdwarf2-cfi-asm -fearly-inlining -feliminate-unused-debug-symbols
 # -feliminate-unused-debug-types -ffp-int-builtin-inexact -ffunction-cse
 # -fgcse-lm -fgnu-unique -fident -finline-atomics -fipa-stack-alignment
 # -fira-hoist-pressure -fira-share-save-slots -fira-share-spill-slots
 # -fivopts -fkeep-inline-dllexport -fkeep-static-consts
 # -fleading-underscore -flifetime-dse -fmath-errno -fmerge-debug-strings
 # -fpeephole -fpic -fplt -fprefetch-loop-arrays -freg-struct-return
 # -fsched-critical-path-heuristic -fsched-dep-count-heuristic
 # -fsched-group-heuristic -fsched-interblock -fsched-last-insn-heuristic
 # -fsched-rank-heuristic -fsched-spec -fsched-spec-insn-heuristic
 # -fsched-stalled-insns-dep -fschedule-fusion -fsemantic-interposition
 # -fset-stack-executable -fshow-column -fshrink-wrap-separate
 # -fsigned-zeros -fsplit-ivs-in-unroller -fssa-backprop -fstdarg-opt
 # -fstrict-volatile-bitfields -fsync-libcalls -ftrapping-math
 # -ftree-cselim -ftree-forwprop -ftree-loop-if-convert -ftree-loop-im
 # -ftree-loop-ivcanon -ftree-loop-optimize -ftree-parallelize-loops=
 # -ftree-phiprop -ftree-reassoc -ftree-scev-cprop -funit-at-a-time
 # -funwind-tables -fverbose-asm -fzero-initialized-in-bss
 # -m128bit-long-double -m64 -m80387 -maccumulate-outgoing-args
 # -malign-double -malign-stringops -mavx256-split-unaligned-load
 # -mavx256-split-unaligned-store -mfancy-math-387 -mfentry -mfp-ret-in-387
 # -mfxsr -mieee-fp -mlong-double-80 -mmmx -mms-bitfields -mno-sse4
 # -mpush-args -mred-zone -msse -msse2 -mstack-arg-probe -mstackrealign
 # -mvzeroupper

	.text
.Ltext0:
	.def	printf;	.scl	3;	.type	32;	.endef
	.seh_proc	printf
printf:
.LFB8:
	.file 1 "D:/DTDM_GCC_64/x86_64-w64-mingw32/include/stdio.h"
	.loc 1 355 1
	pushq	%rbp	 #
	.seh_pushreg	%rbp
.LCFI0:
	pushq	%rbx	 #
	.seh_pushreg	%rbx
.LCFI1:
	subq	$56, %rsp	 #,
	.seh_stackalloc	56
.LCFI2:
	leaq	48(%rsp), %rbp	 #,
	.seh_setframe	%rbp, 48
.LCFI3:
	.seh_endprologue
	movq	%rcx, 32(%rbp)	 # __format, __format
	movq	%rdx, 40(%rbp)	 #,
	movq	%r8, 48(%rbp)	 #,
	movq	%r9, 56(%rbp)	 #,
 # D:/DTDM_GCC_64/x86_64-w64-mingw32/include/stdio.h:357:   __builtin_va_list __local_argv; __builtin_va_start( __local_argv, __format );
	.loc 1 357 35
	leaq	40(%rbp), %rax	 #, tmp86
	movq	%rax, -16(%rbp)	 # tmp86, MEM[(char * *)&__local_argv]
 # D:/DTDM_GCC_64/x86_64-w64-mingw32/include/stdio.h:358:   __retval = __mingw_vfprintf( stdout, __format, __local_argv );
	.loc 1 358 14
	movq	-16(%rbp), %rbx	 # __local_argv, __local_argv.0_1
	movl	$1, %ecx	 #,
	movq	__imp___acrt_iob_func(%rip), %rax	 #, tmp87
	call	*%rax	 # tmp87
.LVL0:
	movq	%rbx, %r8	 # __local_argv.0_1,
	movq	32(%rbp), %rdx	 # __format,
	movq	%rax, %rcx	 # _2,
	call	__mingw_vfprintf	 #
	movl	%eax, -4(%rbp)	 # tmp88, __retval
 # D:/DTDM_GCC_64/x86_64-w64-mingw32/include/stdio.h:360:   return __retval;
	.loc 1 360 10
	movl	-4(%rbp), %eax	 # __retval, _10
 # D:/DTDM_GCC_64/x86_64-w64-mingw32/include/stdio.h:361: }
	.loc 1 361 1
	addq	$56, %rsp	 #,
	popq	%rbx	 #
.LCFI4:
	popq	%rbp	 #
.LCFI5:
	ret	
.LFE8:
	.seh_endproc
	.def	__main;	.scl	2;	.type	32;	.endef
	.section .rdata,"dr"
.LC0:
	.ascii "nDiscount=%d, nFee=%d\12\0"
	.text
	.globl	main
	.def	main;	.scl	2;	.type	32;	.endef
	.seh_proc	main
main:
.LFB29:
	.file 2 "main.c"
	.loc 2 3 1
	pushq	%rbp	 #
	.seh_pushreg	%rbp
.LCFI6:
	movq	%rsp, %rbp	 #,
	.seh_setframe	%rbp, 0
.LCFI7:
	subq	$96, %rsp	 #,
	.seh_stackalloc	96
	.seh_endprologue
	movl	%ecx, 16(%rbp)	 # argc, argc
	movq	%rdx, 24(%rbp)	 # argv, argv
 # main.c:3: {
	.loc 2 3 1
	call	__main	 #
 # main.c:5:     nWeigh = 10;
	.loc 2 5 12
	movl	$10, -20(%rbp)	 #, nWeigh
 # main.c:6:     nMiles = 5;
	.loc 2 6 12
	movl	$5, -24(%rbp)	 #, nMiles
 # main.c:7:     nLong = 0;
	.loc 2 7 11
	movl	$0, -4(%rbp)	 #, nLong
 # main.c:8:     if (nMiles > 10)
	.loc 2 8 8
	cmpl	$10, -24(%rbp)	 #, nMiles
	jle	.L4	 #,
 # main.c:9:         nLong = 1;
	.loc 2 9 15
	movl	$1, -4(%rbp)	 #, nLong
.L4:
 # main.c:10:     if (nLong == 1 && nWeigh > 50)
	.loc 2 10 8
	cmpl	$1, -4(%rbp)	 #, nLong
	jne	.L5	 #,
 # main.c:10:     if (nLong == 1 && nWeigh > 50)
	.loc 2 10 20 discriminator 1
	cmpl	$50, -20(%rbp)	 #, nWeigh
	jle	.L5	 #,
 # main.c:11:         nDiscount = 4;
	.loc 2 11 19
	movl	$4, -8(%rbp)	 #, nDiscount
	jmp	.L6	 #
.L5:
 # main.c:12:     else if (nLong == 1 && nWeigh > 40)
	.loc 2 12 13
	cmpl	$1, -4(%rbp)	 #, nLong
	jne	.L7	 #,
 # main.c:12:     else if (nLong == 1 && nWeigh > 40)
	.loc 2 12 25 discriminator 1
	cmpl	$40, -20(%rbp)	 #, nWeigh
	jle	.L7	 #,
 # main.c:13:         nDiscount = 3;
	.loc 2 13 19
	movl	$3, -8(%rbp)	 #, nDiscount
	jmp	.L6	 #
.L7:
 # main.c:14:     else if (nLong == 1 && nWeigh > 30)
	.loc 2 14 13
	cmpl	$1, -4(%rbp)	 #, nLong
	jne	.L8	 #,
 # main.c:14:     else if (nLong == 1 && nWeigh > 30)
	.loc 2 14 25 discriminator 1
	cmpl	$30, -20(%rbp)	 #, nWeigh
	jle	.L8	 #,
 # main.c:15:         nDiscount = 2;
	.loc 2 15 19
	movl	$2, -8(%rbp)	 #, nDiscount
	jmp	.L6	 #
.L8:
 # main.c:17:         nDiscount = 1;
	.loc 2 17 19
	movl	$1, -8(%rbp)	 #, nDiscount
.L6:
 # main.c:18:     for (i = 0; i < 10; i++)
	.loc 2 18 12
	movl	$0, -12(%rbp)	 #, i
 # main.c:18:     for (i = 0; i < 10; i++)
	.loc 2 18 5
	jmp	.L9	 #
.L10:
 # main.c:19:         Price[i] = i * 20;
	.loc 2 19 22 discriminator 3
	movl	-12(%rbp), %edx	 # i, tmp86
	movl	%edx, %eax	 # tmp86, tmp87
	sall	$2, %eax	 #, tmp87
	addl	%edx, %eax	 # tmp86, tmp87
	sall	$2, %eax	 #, tmp88
	movl	%eax, %edx	 # tmp87, _1
 # main.c:19:         Price[i] = i * 20;
	.loc 2 19 18 discriminator 3
	movl	-12(%rbp), %eax	 # i, tmp90
	cltq
	movl	%edx, -64(%rbp,%rax,4)	 # _1, Price[i_5]
 # main.c:18:     for (i = 0; i < 10; i++)
	.loc 2 18 26 discriminator 3
	addl	$1, -12(%rbp)	 #, i
.L9:
 # main.c:18:     for (i = 0; i < 10; i++)
	.loc 2 18 5 discriminator 1
	cmpl	$9, -12(%rbp)	 #, i
	jle	.L10	 #,
 # main.c:20:     i = 0;
	.loc 2 20 7
	movl	$0, -12(%rbp)	 #, i
 # main.c:21:     nFee = 0;
	.loc 2 21 10
	movl	$0, -16(%rbp)	 #, nFee
 # main.c:22:     while (i < nMiles && nFee < 100)
	.loc 2 22 11
	jmp	.L11	 #
.L13:
 # main.c:24:         nFee = nFee + Price[i];
	.loc 2 24 28
	movl	-12(%rbp), %eax	 # i, tmp92
	cltq
	movl	-64(%rbp,%rax,4), %eax	 # Price[i_6], _2
 # main.c:24:         nFee = nFee + Price[i];
	.loc 2 24 14
	addl	%eax, -16(%rbp)	 # _2, nFee
 # main.c:25:         i++;
	.loc 2 25 10
	addl	$1, -12(%rbp)	 #, i
.L11:
 # main.c:22:     while (i < nMiles && nFee < 100)
	.loc 2 22 11
	movl	-12(%rbp), %eax	 # i, tmp93
	cmpl	-24(%rbp), %eax	 # nMiles, tmp93
	jge	.L12	 #,
 # main.c:22:     while (i < nMiles && nFee < 100)
	.loc 2 22 23 discriminator 1
	cmpl	$99, -16(%rbp)	 #, nFee
	jle	.L13	 #,
.L12:
 # main.c:27:     switch (nDiscount)
	.loc 2 27 5
	cmpl	$4, -8(%rbp)	 #, nDiscount
	je	.L14	 #,
	cmpl	$4, -8(%rbp)	 #, nDiscount
	jg	.L15	 #,
	cmpl	$3, -8(%rbp)	 #, nDiscount
	je	.L16	 #,
	cmpl	$3, -8(%rbp)	 #, nDiscount
	jg	.L15	 #,
	cmpl	$1, -8(%rbp)	 #, nDiscount
	je	.L17	 #,
	cmpl	$2, -8(%rbp)	 #, nDiscount
	je	.L18	 #,
	jmp	.L15	 #
.L17:
 # main.c:30:         nFee = nFee + 100;
	.loc 2 30 14
	addl	$100, -16(%rbp)	 #, nFee
 # main.c:31:         break;
	.loc 2 31 9
	jmp	.L19	 #
.L18:
 # main.c:33:         nFee = nFee + 80;
	.loc 2 33 14
	addl	$80, -16(%rbp)	 #, nFee
 # main.c:34:         break;
	.loc 2 34 9
	jmp	.L19	 #
.L16:
 # main.c:36:         nFee = nFee + 40;
	.loc 2 36 14
	addl	$40, -16(%rbp)	 #, nFee
.L14:
 # main.c:38:         nFee = nFee + 10;
	.loc 2 38 14
	addl	$10, -16(%rbp)	 #, nFee
 # main.c:39:         break;
	.loc 2 39 9
	jmp	.L19	 #
.L15:
 # main.c:41:         nFee = 200;
	.loc 2 41 14
	movl	$200, -16(%rbp)	 #, nFee
.L19:
 # main.c:44:     printf("nDiscount=%d, nFee=%d\n", nDiscount, nFee);
	.loc 2 44 5
	movl	-16(%rbp), %edx	 # nFee, tmp94
	movl	-8(%rbp), %eax	 # nDiscount, tmp95
	movl	%edx, %r8d	 # tmp94,
	movl	%eax, %edx	 # tmp95,
	leaq	.LC0(%rip), %rcx	 #,
	call	printf	 #
 # main.c:45:     return 0;
	.loc 2 45 12
	movl	$0, %eax	 #, _31
 # main.c:46: }
	.loc 2 46 1
	addq	$96, %rsp	 #,
	popq	%rbp	 #
.LCFI8:
	ret	
.LFE29:
	.seh_endproc
	.section	.debug_frame,"dr"
.Lframe0:
	.long	.LECIE0-.LSCIE0
.LSCIE0:
	.long	0xffffffff
	.byte	0x3
	.ascii "\0"
	.uleb128 0x1
	.sleb128 -8
	.uleb128 0x10
	.byte	0xc
	.uleb128 0x7
	.uleb128 0x8
	.byte	0x90
	.uleb128 0x1
	.align 8
.LECIE0:
.LSFDE0:
	.long	.LEFDE0-.LASFDE0
.LASFDE0:
	.secrel32	.Lframe0
	.quad	.LFB8
	.quad	.LFE8-.LFB8
	.byte	0x4
	.long	.LCFI0-.LFB8
	.byte	0xe
	.uleb128 0x10
	.byte	0x86
	.uleb128 0x2
	.byte	0x4
	.long	.LCFI1-.LCFI0
	.byte	0xe
	.uleb128 0x18
	.byte	0x83
	.uleb128 0x3
	.byte	0x4
	.long	.LCFI2-.LCFI1
	.byte	0xe
	.uleb128 0x50
	.byte	0x4
	.long	.LCFI3-.LCFI2
	.byte	0xc
	.uleb128 0x6
	.uleb128 0x20
	.byte	0x4
	.long	.LCFI4-.LCFI3
	.byte	0xc3
	.byte	0x4
	.long	.LCFI5-.LCFI4
	.byte	0xc6
	.byte	0x12
	.uleb128 0x7
	.sleb128 5
	.align 8
.LEFDE0:
.LSFDE2:
	.long	.LEFDE2-.LASFDE2
.LASFDE2:
	.secrel32	.Lframe0
	.quad	.LFB29
	.quad	.LFE29-.LFB29
	.byte	0x4
	.long	.LCFI6-.LFB29
	.byte	0xe
	.uleb128 0x10
	.byte	0x86
	.uleb128 0x2
	.byte	0x4
	.long	.LCFI7-.LCFI6
	.byte	0xd
	.uleb128 0x6
	.byte	0x4
	.long	.LCFI8-.LCFI7
	.byte	0xc6
	.byte	0xc
	.uleb128 0x7
	.uleb128 0x8
	.align 8
.LEFDE2:
	.text
.Letext0:
	.section	.debug_info,"dr"
.Ldebug_info0:
	.long	0x288
	.word	0x4
	.secrel32	.Ldebug_abbrev0
	.byte	0x8
	.uleb128 0x1
	.ascii "GNU C17 10.3.0 -mtune=generic -march=x86-64 -g\0"
	.byte	0xc
	.ascii "main.c\0"
	.ascii "D:\\\261\340\322\353\274\274\312\365\\C_Assembly_Experiment\0"
	.quad	.Ltext0
	.quad	.Letext0-.Ltext0
	.secrel32	.Ldebug_line0
	.uleb128 0x2
	.byte	0x8
	.ascii "__builtin_va_list\0"
	.long	0x91
	.uleb128 0x3
	.byte	0x1
	.byte	0x6
	.ascii "char\0"
	.uleb128 0x4
	.long	0x91
	.uleb128 0x3
	.byte	0x8
	.byte	0x7
	.ascii "long long unsigned int\0"
	.uleb128 0x3
	.byte	0x8
	.byte	0x5
	.ascii "long long int\0"
	.uleb128 0x3
	.byte	0x2
	.byte	0x7
	.ascii "short unsigned int\0"
	.uleb128 0x3
	.byte	0x4
	.byte	0x5
	.ascii "int\0"
	.uleb128 0x3
	.byte	0x4
	.byte	0x5
	.ascii "long int\0"
	.uleb128 0x5
	.byte	0x8
	.long	0x91
	.uleb128 0x3
	.byte	0x4
	.byte	0x7
	.ascii "unsigned int\0"
	.uleb128 0x3
	.byte	0x4
	.byte	0x7
	.ascii "long unsigned int\0"
	.uleb128 0x3
	.byte	0x1
	.byte	0x8
	.ascii "unsigned char\0"
	.uleb128 0x6
	.ascii "main\0"
	.byte	0x2
	.byte	0x2
	.byte	0x5
	.long	0xdf
	.quad	.LFB29
	.quad	.LFE29-.LFB29
	.uleb128 0x1
	.byte	0x9c
	.long	0x1eb
	.uleb128 0x7
	.ascii "argc\0"
	.byte	0x2
	.byte	0x2
	.byte	0xe
	.long	0xdf
	.uleb128 0x2
	.byte	0x91
	.sleb128 0
	.uleb128 0x7
	.ascii "argv\0"
	.byte	0x2
	.byte	0x2
	.byte	0x1a
	.long	0x1eb
	.uleb128 0x2
	.byte	0x91
	.sleb128 8
	.uleb128 0x8
	.ascii "nWeigh\0"
	.byte	0x2
	.byte	0x4
	.byte	0x9
	.long	0xdf
	.uleb128 0x2
	.byte	0x91
	.sleb128 -36
	.uleb128 0x8
	.ascii "nMiles\0"
	.byte	0x2
	.byte	0x4
	.byte	0x11
	.long	0xdf
	.uleb128 0x2
	.byte	0x91
	.sleb128 -40
	.uleb128 0x8
	.ascii "nLong\0"
	.byte	0x2
	.byte	0x4
	.byte	0x19
	.long	0xdf
	.uleb128 0x2
	.byte	0x91
	.sleb128 -20
	.uleb128 0x8
	.ascii "nDiscount\0"
	.byte	0x2
	.byte	0x4
	.byte	0x20
	.long	0xdf
	.uleb128 0x2
	.byte	0x91
	.sleb128 -24
	.uleb128 0x8
	.ascii "Price\0"
	.byte	0x2
	.byte	0x4
	.byte	0x2b
	.long	0x1f1
	.uleb128 0x3
	.byte	0x91
	.sleb128 -80
	.uleb128 0x8
	.ascii "i\0"
	.byte	0x2
	.byte	0x4
	.byte	0x36
	.long	0xdf
	.uleb128 0x2
	.byte	0x91
	.sleb128 -28
	.uleb128 0x8
	.ascii "nFee\0"
	.byte	0x2
	.byte	0x4
	.byte	0x39
	.long	0xdf
	.uleb128 0x2
	.byte	0x91
	.sleb128 -32
	.byte	0
	.uleb128 0x5
	.byte	0x8
	.long	0xf2
	.uleb128 0x9
	.long	0xdf
	.long	0x201
	.uleb128 0xa
	.long	0x9e
	.byte	0x9
	.byte	0
	.uleb128 0xb
	.ascii "printf\0"
	.byte	0x1
	.word	0x162
	.byte	0x5
	.long	0xdf
	.quad	.LFB8
	.quad	.LFE8-.LFB8
	.uleb128 0x1
	.byte	0x9c
	.long	0x279
	.uleb128 0xc
	.ascii "__format\0"
	.byte	0x1
	.word	0x162
	.byte	0x19
	.long	0x279
	.uleb128 0x2
	.byte	0x91
	.sleb128 0
	.uleb128 0xd
	.uleb128 0xe
	.ascii "__retval\0"
	.byte	0x1
	.word	0x164
	.byte	0x7
	.long	0xdf
	.uleb128 0x2
	.byte	0x91
	.sleb128 -36
	.uleb128 0xe
	.ascii "__local_argv\0"
	.byte	0x1
	.word	0x165
	.byte	0x15
	.long	0x79
	.uleb128 0x2
	.byte	0x91
	.sleb128 -48
	.uleb128 0xf
	.quad	.LVL0
	.long	0x27f
	.byte	0
	.uleb128 0x5
	.byte	0x8
	.long	0x99
	.uleb128 0x10
	.secrel32	.LASF0
	.secrel32	.LASF0
	.byte	0x1
	.byte	0x50
	.byte	0x17
	.byte	0
	.section	.debug_abbrev,"dr"
.Ldebug_abbrev0:
	.uleb128 0x1
	.uleb128 0x11
	.byte	0x1
	.uleb128 0x25
	.uleb128 0x8
	.uleb128 0x13
	.uleb128 0xb
	.uleb128 0x3
	.uleb128 0x8
	.uleb128 0x1b
	.uleb128 0x8
	.uleb128 0x11
	.uleb128 0x1
	.uleb128 0x12
	.uleb128 0x7
	.uleb128 0x10
	.uleb128 0x17
	.byte	0
	.byte	0
	.uleb128 0x2
	.uleb128 0xf
	.byte	0
	.uleb128 0xb
	.uleb128 0xb
	.uleb128 0x3
	.uleb128 0x8
	.uleb128 0x49
	.uleb128 0x13
	.byte	0
	.byte	0
	.uleb128 0x3
	.uleb128 0x24
	.byte	0
	.uleb128 0xb
	.uleb128 0xb
	.uleb128 0x3e
	.uleb128 0xb
	.uleb128 0x3
	.uleb128 0x8
	.byte	0
	.byte	0
	.uleb128 0x4
	.uleb128 0x26
	.byte	0
	.uleb128 0x49
	.uleb128 0x13
	.byte	0
	.byte	0
	.uleb128 0x5
	.uleb128 0xf
	.byte	0
	.uleb128 0xb
	.uleb128 0xb
	.uleb128 0x49
	.uleb128 0x13
	.byte	0
	.byte	0
	.uleb128 0x6
	.uleb128 0x2e
	.byte	0x1
	.uleb128 0x3f
	.uleb128 0x19
	.uleb128 0x3
	.uleb128 0x8
	.uleb128 0x3a
	.uleb128 0xb
	.uleb128 0x3b
	.uleb128 0xb
	.uleb128 0x39
	.uleb128 0xb
	.uleb128 0x27
	.uleb128 0x19
	.uleb128 0x49
	.uleb128 0x13
	.uleb128 0x11
	.uleb128 0x1
	.uleb128 0x12
	.uleb128 0x7
	.uleb128 0x40
	.uleb128 0x18
	.uleb128 0x2116
	.uleb128 0x19
	.uleb128 0x1
	.uleb128 0x13
	.byte	0
	.byte	0
	.uleb128 0x7
	.uleb128 0x5
	.byte	0
	.uleb128 0x3
	.uleb128 0x8
	.uleb128 0x3a
	.uleb128 0xb
	.uleb128 0x3b
	.uleb128 0xb
	.uleb128 0x39
	.uleb128 0xb
	.uleb128 0x49
	.uleb128 0x13
	.uleb128 0x2
	.uleb128 0x18
	.byte	0
	.byte	0
	.uleb128 0x8
	.uleb128 0x34
	.byte	0
	.uleb128 0x3
	.uleb128 0x8
	.uleb128 0x3a
	.uleb128 0xb
	.uleb128 0x3b
	.uleb128 0xb
	.uleb128 0x39
	.uleb128 0xb
	.uleb128 0x49
	.uleb128 0x13
	.uleb128 0x2
	.uleb128 0x18
	.byte	0
	.byte	0
	.uleb128 0x9
	.uleb128 0x1
	.byte	0x1
	.uleb128 0x49
	.uleb128 0x13
	.uleb128 0x1
	.uleb128 0x13
	.byte	0
	.byte	0
	.uleb128 0xa
	.uleb128 0x21
	.byte	0
	.uleb128 0x49
	.uleb128 0x13
	.uleb128 0x2f
	.uleb128 0xb
	.byte	0
	.byte	0
	.uleb128 0xb
	.uleb128 0x2e
	.byte	0x1
	.uleb128 0x3
	.uleb128 0x8
	.uleb128 0x3a
	.uleb128 0xb
	.uleb128 0x3b
	.uleb128 0x5
	.uleb128 0x39
	.uleb128 0xb
	.uleb128 0x27
	.uleb128 0x19
	.uleb128 0x49
	.uleb128 0x13
	.uleb128 0x11
	.uleb128 0x1
	.uleb128 0x12
	.uleb128 0x7
	.uleb128 0x40
	.uleb128 0x18
	.uleb128 0x2116
	.uleb128 0x19
	.uleb128 0x1
	.uleb128 0x13
	.byte	0
	.byte	0
	.uleb128 0xc
	.uleb128 0x5
	.byte	0
	.uleb128 0x3
	.uleb128 0x8
	.uleb128 0x3a
	.uleb128 0xb
	.uleb128 0x3b
	.uleb128 0x5
	.uleb128 0x39
	.uleb128 0xb
	.uleb128 0x49
	.uleb128 0x13
	.uleb128 0x2
	.uleb128 0x18
	.byte	0
	.byte	0
	.uleb128 0xd
	.uleb128 0x18
	.byte	0
	.byte	0
	.byte	0
	.uleb128 0xe
	.uleb128 0x34
	.byte	0
	.uleb128 0x3
	.uleb128 0x8
	.uleb128 0x3a
	.uleb128 0xb
	.uleb128 0x3b
	.uleb128 0x5
	.uleb128 0x39
	.uleb128 0xb
	.uleb128 0x49
	.uleb128 0x13
	.uleb128 0x2
	.uleb128 0x18
	.byte	0
	.byte	0
	.uleb128 0xf
	.uleb128 0x4109
	.byte	0
	.uleb128 0x11
	.uleb128 0x1
	.uleb128 0x31
	.uleb128 0x13
	.byte	0
	.byte	0
	.uleb128 0x10
	.uleb128 0x2e
	.byte	0
	.uleb128 0x3f
	.uleb128 0x19
	.uleb128 0x3c
	.uleb128 0x19
	.uleb128 0x6e
	.uleb128 0xe
	.uleb128 0x3
	.uleb128 0xe
	.uleb128 0x3a
	.uleb128 0xb
	.uleb128 0x3b
	.uleb128 0xb
	.uleb128 0x39
	.uleb128 0xb
	.byte	0
	.byte	0
	.byte	0
	.section	.debug_aranges,"dr"
	.long	0x2c
	.word	0x2
	.secrel32	.Ldebug_info0
	.byte	0x8
	.byte	0
	.word	0
	.word	0
	.quad	.Ltext0
	.quad	.Letext0-.Ltext0
	.quad	0
	.quad	0
	.section	.debug_line,"dr"
.Ldebug_line0:
	.section	.debug_str,"dr"
.LASF0:
	.ascii "__acrt_iob_func\0"
	.ident	"GCC: (tdm64-1) 10.3.0"
	.def	__mingw_vfprintf;	.scl	2;	.type	32;	.endef
