#include "dolphin.h"

/* m776Dll tail: a second copy of the MSL 64-bit runtime helpers (Runtime.PPCEABI.H/runtime.c),
 * linked after runtime.c. */

asm u64 fn_1_126DC(u64 dividend, u64 divisor);
asm s64 fn_1_127C8(s64 dividend, s64 divisor);
asm u64 fn_1_12900(u64 dividend, u64 divisor);
asm s64 fn_1_129E4(s64 dividend, s64 divisor);
asm s64 fn_1_12AF0(s64 x, s32 n);
asm u64 fn_1_12B14(u64 x, s32 n);
asm s64 fn_1_12B38(s64 x, s32 n);
asm f64 fn_1_12B60(s64 value);
asm f64 fn_1_12C10(u64 value);
asm f32 fn_1_12CAC(s64 value);
asm f32 fn_1_12D60(u64 value);
asm s64 fn_1_12E00(f64 value);

/* Divide an unsigned two-word integer (runtime helper copy). */
asm u64 fn_1_126DC(u64 dividend, u64 divisor) {
	nofralloc
	cmpwi   cr0,r3,0
	cntlzw  r0,r3
	cntlzw  r9,r4
	bne     cr0,lab1
	addi    r0,r9,32
lab1:
	cmpwi   cr0,r5,0
	cntlzw  r9,r5
	cntlzw  r10,r6
	bne     cr0,lab2
	addi    r9,r10,32
lab2:
	cmpw    cr0,r0,r9
	subfic  r10,r0,64
	bgt     cr0,lab9
	addi    r9,r9,1
	subfic  r9,r9,64
	add     r0,r0,r9
	subf    r9,r9,r10
	mtctr   r9
	cmpwi   cr0,r9,32
	addi    r7,r9,-32
	blt     cr0,lab3
	srw     r8,r3,r7
	li      r7,0
	b       lab4
lab3:
	srw     r8,r4,r9
	subfic  r7,r9,32
	slw     r7,r3,r7
	or      r8,r8,r7
	srw     r7,r3,r9
lab4:
	cmpwi   cr0,r0,32
	addic   r9,r0,-32
	blt     cr0,lab5
	slw     r3,r4,r9
	li      r4,0
	b       lab6
lab5:
	slw     r3,r3,r0
	subfic  r9,r0,32
	srw     r9,r4,r9
	or      r3,r3,r9
	slw     r4,r4,r0
lab6:
	li      r10,-1
	addic   r7,r7,0
lab7:
	adde    r4,r4,r4
	adde    r3,r3,r3
	adde    r8,r8,r8
	adde    r7,r7,r7
	subfc   r0,r6,r8
	subfe.  r9,r5,r7
	blt     cr0,lab8
	mr      r8,r0
	mr      r7,r9
	addic   r0,r10,1
lab8:
	bdnz    lab7
	adde    r4,r4,r4
	adde    r3,r3,r3
	blr
lab9:
	li      r4,0
	li      r3,0
	blr
}

/* Divide a signed two-word integer (runtime helper copy). */
asm s64 fn_1_127C8(s64 dividend, s64 divisor) {
	nofralloc
	stwu    r1,-16(r1)
	rlwinm. r9,r3,0,0,0
	beq     cr0,positive1
	subfic  r4,r4,0
	subfze  r3,r3
positive1:
	stw     r9,8(r1)
	rlwinm. r10,r5,0,0,0
	beq     cr0,positive2
	subfic  r6,r6,0
	subfze  r5,r5
positive2:
	stw     r10,12(r1)
	cmpwi   cr0,r3,0
	cntlzw  r0,r3
	cntlzw  r9,r4
	bne     cr0,lab1
	addi    r0,r9,32
lab1:
	cmpwi   cr0,r5,0
	cntlzw  r9,r5
	cntlzw  r10,r6
	bne     cr0,lab2
	addi    r9,r10,32
lab2:
	cmpw    cr0,r0,r9
	subfic  r10,r0,64
	bgt     cr0,lab9
	addi    r9,r9,1
	subfic  r9,r9,64
	add     r0,r0,r9
	subf    r9,r9,r10
	mtctr   r9
	cmpwi   cr0,r9,32
	addi    r7,r9,-32
	blt     cr0,lab3
	srw     r8,r3,r7
	li      r7,0
	b       lab4
lab3:
	srw     r8,r4,r9
	subfic  r7,r9,32
	slw     r7,r3,r7
	or      r8,r8,r7
	srw     r7,r3,r9
lab4:
	cmpwi   cr0,r0,32
	addic   r9,r0,-32
	blt     cr0,lab5
	slw     r3,r4,r9
	li      r4,0
	b       lab6
lab5:
	slw     r3,r3,r0
	subfic  r9,r0,32
	srw     r9,r4,r9
	or      r3,r3,r9
	slw     r4,r4,r0
lab6:
	li      r10,-1
	addic   r7,r7,0
lab7:
	adde    r4,r4,r4
	adde    r3,r3,r3
	adde    r8,r8,r8
	adde    r7,r7,r7
	subfc   r0,r6,r8
	subfe.  r9,r5,r7
	blt     cr0,lab8
	mr      r8,r0
	mr      r7,r9
	addic   r0,r10,1
lab8:
	bdnz    lab7
	adde    r4,r4,r4
	adde    r3,r3,r3
	lwz     r9,8(r1)
	lwz     r10,12(r1)
	xor.    r7,r9,r10
	beq     cr0,no_adjust
	cmpwi   cr0,r9,0
	subfic  r4,r4,0
	subfze  r3,r3

no_adjust:
	b       func_end

lab9:
	li      r4,0
	li      r3,0
func_end:
	addi    r1,r1,16
	blr
}

/* Compute an unsigned two-word remainder (runtime helper copy). */
asm u64 fn_1_12900(u64 dividend, u64 divisor) {
	nofralloc
	cmpwi   cr0,r3,0
	cntlzw  r0,r3
	cntlzw  r9,r4
	bne     cr0,lab1
	addi    r0,r9,32
lab1:
	cmpwi   cr0,r5,0
	cntlzw  r9,r5
	cntlzw  r10,r6
	bne     cr0,lab2
	addi    r9,r10,32
lab2:
	cmpw    cr0,r0,r9
	subfic  r10,r0,64
	bgt     cr0,lab9
	addi    r9,r9,1
	subfic  r9,r9,64
	add     r0,r0,r9
	subf    r9,r9,r10
	mtctr   r9
	cmpwi   cr0,r9,32
	addi    r7,r9,-32
	blt     cr0,lab3
	srw     r8,r3,r7
	li      r7,0
	b       lab4
lab3:
	srw     r8,r4,r9
	subfic  r7,r9,32
	slw     r7,r3,r7
	or      r8,r8,r7
	srw     r7,r3,r9
lab4:
	cmpwi   cr0,r0,32
	addic   r9,r0,-32
	blt     cr0,lab5
	slw     r3,r4,r9
	li      r4,0
	b       lab6
lab5:
	slw     r3,r3,r0
	subfic  r9,r0,32
	srw     r9,r4,r9
	or      r3,r3,r9
	slw     r4,r4,r0
lab6:
	li      r10,-1
	addic   r7,r7,0
lab7:
	adde    r4,r4,r4
	adde    r3,r3,r3
	adde    r8,r8,r8
	adde    r7,r7,r7
	subfc   r0,r6,r8
	subfe.  r9,r5,r7
	blt     cr0,lab8
	mr      r8,r0
	mr      r7,r9
	addic   r0,r10,1
lab8:
	bdnz    lab7
	mr      r4,r8
	mr      r3,r7
	blr
lab9:
	blr
}

/* Compute a signed two-word remainder (runtime helper copy). */
asm s64 fn_1_129E4(s64 dividend, s64 divisor) {
	nofralloc

	cmpwi   cr7,r3,0
	bge     cr7,positive1
	subfic  r4,r4,0
	subfze  r3,r3
positive1:
	cmpwi   cr0,r5,0
	bge     cr0,positive2
	subfic   r6,r6,0
	subfze   r5,r5
positive2:
	cmpwi   cr0,r3,0
	cntlzw  r0,r3
	cntlzw  r9,r4
	bne     cr0,lab1
	addi    r0,r9,32
lab1:
	cmpwi   cr0,r5,0
	cntlzw  r9,r5
	cntlzw  r10,r6
	bne     cr0,lab2
	addi    r9,r10,32
lab2:
	cmpw    cr0,r0,r9
	subfic  r10,r0,64
	bgt     cr0,lab9
	addi    r9,r9,1
	subfic  r9,r9,64
	add     r0,r0,r9
	subf    r9,r9,r10
	mtctr   r9
	cmpwi   cr0,r9,32
	addi    r7,r9,-32
	blt     cr0,lab3
	srw     r8,r3,r7
	li      r7,0
	b       lab4
lab3:
	srw     r8,r4,r9
	subfic  r7,r9,32
	slw     r7,r3,r7
	or      r8,r8,r7
	srw     r7,r3,r9
lab4:
	cmpwi   cr0,r0,32
	addic   r9,r0,-32
	blt     cr0,lab5
	slw     r3,r4,r9
	li      r4,0
	b       lab6
lab5:
	slw     r3,r3,r0
	subfic  r9,r0,32
	srw     r9,r4,r9
	or      r3,r3,r9
	slw     r4,r4,r0
lab6:
	li      r10,-1
	addic   r7,r7,0
lab7:
	adde    r4,r4,r4
	adde    r3,r3,r3
	adde    r8,r8,r8
	adde    r7,r7,r7
	subfc   r0,r6,r8
	subfe.  r9,r5,r7
	blt     cr0,lab8
	mr      r8,r0
	mr      r7,r9
	addic   r0,r10,1
lab8:
	bdnz    lab7
	mr      r4,r8
	mr      r3,r7
lab9:
	bge     cr7,no_adjust
	subfic  r4,r4,0
	subfze  r3,r3
no_adjust:
	blr
}

/* Shift a two-word integer left (runtime helper copy). */
asm s64 fn_1_12AF0(s64 x, s32 n) {
	nofralloc
	subfic  r8,r5,32
	subic   r9,r5,32
	slw     r3,r3,r5
	srw     r10,r4,r8
	or      r3,r3,r10
	slw     r10,r4,r9
	or      r3,r3,r10
	slw     r4,r4,r5
	blr
}

/* Shift an unsigned two-word integer right (runtime helper copy). */
asm u64 fn_1_12B14(u64 x, s32 n) {
	nofralloc
	subfic  r8,r5,32
	subic   r9,r5,32
	srw     r4,r4,r5
	slw     r10,r3,r8
	or      r4,r4,r10
	srw     r10,r3,r9
	or      r4,r4,r10
	srw     r3,r3,r5
	blr
}

/* Shift a signed two-word integer right with sign extension; the C shift calls this assembly */
/* helper. */
asm s64 fn_1_12B38(s64 x, s32 n) {
	nofralloc
	subfic  r8, r5, 0x20
	addic.  r9, r5, -0x20
	srw     r4, r4, r5
	slw     r10, r3, r8
	or      r4, r4, r10
	sraw    r10, r3, r9
	ble     around
	or      r4, r4, r10
around:
	sraw    r3, r3, r5
	blr
}

/* Convert a signed two-word integer to double (runtime helper copy). */
asm f64 fn_1_12B60(s64 value) {
	nofralloc
	stwu     r1, -16(r1)
	rlwinm.  r5, r3, 0, 0, 0
	beq      positive
	subfic   r4, r4, 0
	subfze   r3, r3
positive:
	or.      r7, r3, r4
	li       r6, 0
	beq      zero
	cntlzw   r7, r3
	cntlzw   r8, r4
	rlwinm   r9, r7, 26, 0, 4
	srawi    r9, r9, 31
	and      r9, r9, r8
	add      r7, r7, r9
	subfic   r8, r7, 32
	subic    r9, r7, 32
	slw      r3, r3, r7
	srw      r10, r4, r8
	or       r3, r3, r10
	slw      r10, r4, r9
	or       r3, r3, r10
	slw      r4, r4, r7
	sub      r6, r6, r7
	rlwinm   r7, r4, 0, 21, 31
	cmpwi    r7, 0x400
	addi     r6, r6, 1086
	blt      noround
	bgt      round
	rlwinm.  r7, r4, 0, 20, 20
	beq      noround
round:
	addic    r4, r4, 0x800
	addze    r3, r3
	addze    r6, r6
noround:
	rlwinm   r4, r4, 21, 0, 31
	rlwimi   r4, r3, 21, 0, 10
	rlwinm   r3, r3, 21, 12, 31
	rlwinm   r6, r6, 20, 0, 11
	or       r3, r6, r3
	or       r3, r5, r3
zero:
	stw      r3, 8(r1)
	stw      r4, 12(r1)
	lfd      f1, 8(r1)
	addi     r1, r1, 16
	blr
}

/* Convert an unsigned two-word integer to double (runtime helper copy). */
asm f64 fn_1_12C10(u64 value) {
	nofralloc
	stwu     r1, -16(r1)
	or.      r7, r3, r4
	li       r6, 0
	beq      zero
	cntlzw   r7, r3
	cntlzw   r8, r4
	rlwinm   r9, r7, 26, 0, 4
	srawi    r9, r9, 31
	and      r9, r9, r8
	add      r7, r7, r9
	subfic   r8, r7, 32
	subic    r9, r7, 32
	slw      r3, r3, r7
	srw      r10, r4, r8
	or       r3, r3, r10
	slw      r10, r4, r9
	or       r3, r3, r10
	slw      r4, r4, r7
	subf     r6, r7, r6
	rlwinm   r7, r4, 0, 21, 31
	cmpwi    r7, 0x400
	addi     r6, r6, 1086
	blt      noround
	bgt      round
	rlwinm.  r7, r4, 0, 20, 20
	beq      noround
round:
	addic    r4, r4, 0x800
	addze    r3, r3
	addze    r6, r6
noround:
	rlwinm   r4, r4, 21, 0, 31
	rlwimi   r4, r3, 21, 0, 10
	rlwinm   r3, r3, 21, 12, 31
	rlwinm   r6, r6, 20, 0, 11
	or       r3, r6, r3
zero:
	stw      r3, 8(r1)
	stw      r4, 12(r1)
	lfd      f1, 8(r1)
	addi     r1, r1, 16
	blr
}

/* Convert a signed two-word integer to float (runtime helper copy). */
asm f32 fn_1_12CAC(s64 value)
{
	nofralloc
	stwu     r1, -0x10(r1)
	rlwinm. r5, r3, 0, 0, 0
	beq      magnitude
	subfic   r4, r4, 0
	subfze   r3, r3
magnitude:
	or. r7, r3, r4
	li       r6, 0
	beq      zero
	cntlzw   r7, r3
	cntlzw   r8, r4
	rlwinm   r9, r7, 0x1a, 0, 4
	srawi    r9, r9, 0x1f
	and      r9, r9, r8
	add      r7, r7, r9
	subfic   r8, r7, 0x20
	addic    r9, r7, -32
	slw      r3, r3, r7
	srw      r10, r4, r8
	or       r3, r3, r10
	slw      r10, r4, r9
	or       r3, r3, r10
	slw      r4, r4, r7
	subf     r6, r7, r6
	rlwinm   r7, r4, 0, 0x15, 0x1f
	cmpwi    r7, 0x400
	addi     r6, r6, 0x43e
	blt      noround
	bgt      round
	rlwinm. r7, r4, 0, 0x14, 0x14
	beq      noround
round:
	addic    r4, r4, 0x800
	addze    r3, r3
	addze    r6, r6
noround:
	rlwinm   r4, r4, 0x15, 0, 0x1f
	rlwimi   r4, r3, 0x15, 0, 0xa
	rlwinm   r3, r3, 0x15, 0xc, 0x1f
	rlwinm   r6, r6, 0x14, 0, 0xb
	or       r3, r6, r3
	or       r3, r5, r3
zero:
	stw      r3, 8(r1)
	stw      r4, 0xc(r1)
	lfd      f1, 8(r1)
	frsp     f1, f1
	addi     r1, r1, 0x10
	blr
}

/* Convert an unsigned two-word integer to float (runtime helper copy). */
asm f32 fn_1_12D60(u64 value) {
	nofralloc
	stwu     r1, -16(r1)
	or.      r7, r3, r4
	li       r6, 0
	beq      zero
	cntlzw   r7, r3
	cntlzw   r8, r4
	rlwinm   r9, r7, 26, 0, 4
	srawi    r9, r9, 31
	and      r9, r9, r8
	add      r7, r7, r9
	subfic   r8, r7, 32
	subic    r9, r7, 32
	slw      r3, r3, r7
	srw      r10, r4, r8
	or       r3, r3, r10
	slw      r10, r4, r9
	or       r3, r3, r10
	slw      r4, r4, r7
	subf     r6, r7, r6
	rlwinm   r7, r4, 0, 21, 31
	cmpwi    r7, 0x400
	addi     r6, r6, 1086
	blt      noround
	bgt      round
	rlwinm.  r7, r4, 0, 20, 20
	beq      noround
round:
	addic    r4, r4, 0x800
	addze    r3, r3
	addze    r6, r6
noround:
	rlwinm   r4, r4, 21, 0, 31
	rlwimi   r4, r3, 21, 0, 10
	rlwinm   r3, r3, 21, 12, 31
	rlwinm   r6, r6, 20, 0, 11
	or       r3, r6, r3
zero:
	stw      r3, 8(r1)
	stw      r4, 12(r1)
	lfd      f1, 8(r1)
	frsp     f1, f1
	addi     r1, r1, 16
	blr
}

/* Convert double to a signed two-word integer (runtime helper copy). */
asm s64 fn_1_12E00(f64 value)
{
	nofralloc
	stwu    r1,-16(r1)
	stfd    f1,8(r1)
	lwz     r3,8(r1)
	lwz     r4,12(r1)
	rlwinm  r5,r3,12,21,31
	cmpli   cr0,0,r5,1023
	bge     cr0,not_fraction
	li      r3,0
	li      r4,0
	b       func_end
not_fraction:
	mr      r6,r3
	rlwinm  r3,r3,0,12,31
	oris    r3,r3,0x0010
	addi    r5,r5,-1075
	cmpwi   cr0,r5,0
	bge     cr0,left
	neg     r5,r5
	subfic  r8,r5,32
	subic   r9,r5,32
	srw     r4,r4,r5
	slw     r10,r3,r8
	or      r4,r4,r10
	srw     r10,r3,r9
	or      r4,r4,r10
	srw     r3,r3,r5
	b       around
left:
	cmpwi   cr0,r5,10
	ble+    no_overflow
	rlwinm. r6,r6,0,0,0
	beq     cr0,max_positive
	lis     r3,0x8000
	li      r4,0
	b       func_end
max_positive:
	lis     r3,0x7FFF
	ori     r3,r3,0xFFFF
	li      r4,-1
	b       func_end
no_overflow:
	subfic  r8,r5,32
	subic   r9,r5,32
	slw     r3,r3,r5
	srw     r10,r4,r8
	or      r3,r3,r10
	slw     r10,r4,r9
	or      r3,r3,r10
	slw     r4,r4,r5
around:
	rlwinm. r6,r6,0,0,0
	beq     cr0,positive
	subfic  r4,r4,0
	subfze  r3,r3
positive:
func_end:
	addi    r1,r1,16
	blr
}
