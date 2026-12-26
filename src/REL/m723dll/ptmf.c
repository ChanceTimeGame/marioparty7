/* Pointer to member function helpers of the C++ runtime. A pointer to member function is { this
 * adjust, vtable index or -1, function or vtable offset }. */

typedef struct PTMF {
    /* 0x0 */ long this_delta;
    /* 0x4 */ long v_offset; /* -1 for a direct function */
    /* 0x8 */ union {
        void *f_addr;
        long ve_offset;
    } f_data;
} PTMF;

const PTMF __ptmf_null = { 0, 0, 0 };

/* Is the pointer set? */
asm long __ptmf_test(PTMF *ptmf)
{
    nofralloc
    lwz r5, 0(r3)
    lwz r6, 4(r3)
    lwz r7, 8(r3)
    li r3, 1
    cmpwi r5, 0
    cmpwi cr6, r6, 0
    cmpwi cr7, r7, 0
    bnelr
    bnelr cr6
    bnelr cr7
    li r3, 0
    blr
}

/* Do the pointers differ? */
asm long __ptmf_cmpr(PTMF *lhs, PTMF *rhs)
{
    nofralloc
    lwz r5, 0(r3)
    lwz r6, 0(r4)
    lwz r7, 4(r3)
    lwz r8, 4(r4)
    lwz r9, 8(r3)
    lwz r10, 8(r4)
    li r3, 1
    cmpw r5, r6
    cmpw cr6, r7, r8
    cmpw cr7, r9, r10
    bnelr
    bnelr cr6
    bnelr cr7
    li r3, 0
    blr
}

asm void __ptmf_call(...)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt direct
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
direct:
    mtctr r12
    bctr
}

asm void __ptmf_call4(...)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt direct
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
direct:
    mtctr r12
    bctr
}

asm void __ptmf_scall(...)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt direct
    lwzx r12, r3, r12
    lwzx r12, r12, r11
direct:
    mtctr r12
    bctr
}

asm void __ptmf_scall4(...)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt direct
    lwzx r12, r4, r12
    lwzx r12, r12, r11
direct:
    mtctr r12
    bctr
}

/* Copy a pointer with its this adjust changed by `offset`. */
PTMF *__ptmf_cast(long offset, const PTMF *ptmf, PTMF *copy)
{
    copy->this_delta = ptmf->this_delta + offset;
    copy->v_offset = ptmf->v_offset;
    copy->f_data = ptmf->f_data;
    return copy;
}
