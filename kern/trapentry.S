/* See COPYRIGHT for copyright information. */

#include <inc/mmu.h>
#include <inc/memlayout.h>
#include <inc/trap.h>

#include <kern/picirq.h>


###################################################################
# exceptions/interrupts
###################################################################

/* TRAPHANDLER defines a globally-visible function for handling a trap.
 * It pushes a trap number onto the stack, then jumps to _alltraps.
 * Use TRAPHANDLER for traps where the CPU automatically pushes an error code.
 *
 * You shouldn't call a TRAPHANDLER function from C, but you may
 * need to _declare_ one in C (for instance, to get a function pointer
 * during IDT setup).  You can declare the function with
 *   void NAME();
 * where NAME is the argument passed to TRAPHANDLER.
 */
#define TRAPHANDLER(name, num)						\
	.globl name;		/* define global symbol for 'name' */	\
	.type name, @function;	/* symbol type is function */		\
	.align 2;		/* align function definition */		\
	name:			/* function starts here */		\
	pushl $(num);							\
	jmp _alltraps

/* Use TRAPHANDLER_NOEC for traps where the CPU doesn't push an error code.
 * It pushes a 0 in place of the error code, so the trap frame has the same
 * format in either case.
 */
#define TRAPHANDLER_NOEC(name, num)					\
	.globl name;							\
	.type name, @function;						\
	.align 2;							\
	name:								\
	pushl $0;							\
	pushl $(num);							\
	jmp _alltraps

// Challenge:

#define ec(name, num)\
.data;\
	.long name;\
.text;\
	.globl name;\
	.type name, @function;\
	.align 2;\
name:\
	pushl $(num);\
	jmp _alltraps

#define noec(name, num)\
.data;\
	.long name;\
.text;\
	.globl name;\
	.type name, @function;\
	.align 2;\
name:\
	pushl $0;\
	pushl $(num);\
	jmp _alltraps

#define reserved()\
.data;\
	.long 0

.data
  .p2align 2
  .globl handlers
handlers:
.text
/*
 * Lab 3: Your code here for generating entry points for the different traps.
 */
; TRAPHANDLER_NOEC(th_divide, T_DIVIDE)
; TRAPHANDLER_NOEC(th_debug, T_DEBUG)
; TRAPHANDLER_NOEC(th_nmi, T_NMI)
; TRAPHANDLER_NOEC(th_brkpt, T_BRKPT)
; TRAPHANDLER_NOEC(th_oflow, T_OFLOW)
; TRAPHANDLER_NOEC(th_bound, T_BOUND)
; TRAPHANDLER_NOEC(th_illop, T_ILLOP)
; TRAPHANDLER_NOEC(th_device, T_DEVICE)
; TRAPHANDLER(th_dblflt, T_DBLFLT)
; TRAPHANDLER(th_tss, T_TSS)
; TRAPHANDLER(th_segnp, T_SEGNP)
; TRAPHANDLER(th_stack, T_STACK)
; TRAPHANDLER(th_gpflt, T_GPFLT)
; TRAPHANDLER(th_pgflt, T_PGFLT)
; TRAPHANDLER_NOEC(th_fperr, T_FPERR)
; TRAPHANDLER(th_align, T_ALIGN)
; TRAPHANDLER_NOEC(th_mchk, T_MCHK)
; TRAPHANDLER_NOEC(th_simderr, T_SIMDERR)
; TRAPHANDLER_NOEC(th_syscall, T_SYSCALL)
;
	noec(th0, 0)
	noec(th1, 1)
	reserved()
	noec(th3, 3)
	noec(th4, 4)
	noec(th5, 5)
	noec(th6, 6)
	noec(th7, 7)
	ec(th8, 8)
	noec(th9, 9)
	ec(th10, 10)
	ec(th11, 11)
	ec(th12, 12)
	ec(th13, 13)
	ec(th14, 14)
	reserved()
	noec(th16, 16)
.data
	.space 124
.text
  noec(th32, 32)
	noec(th33, 33)
	noec(th34, 34)
	noec(th35, 35)
	noec(th36, 36)
	noec(th37, 37)
	noec(th38, 38)
	noec(th39, 39)
	noec(th40, 40)
	noec(th41, 41)
	noec(th42, 42)
	noec(th43, 43)
	noec(th44, 44)
	noec(th45, 45)
	noec(th46, 46)
	noec(th47, 47)
	noec(th48, 48)
/*
 * Lab 3: Your code here for _alltraps
 */
_alltraps:
pushl %ds
pushl %es
pushal
movw $GD_KD, %ax
movw %ax, %ds
movw %ax, %es
pushl %esp
call trap
