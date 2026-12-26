/* A ptmf is { s32 adj; s32 vtIdx; void *fn } (vtIdx < 0: fn is a plain function, otherwise fn is
 * the vtable offset inside the object). The call helpers use a private convention. */

/* Test a ptmf for non-null. */
asm int __ptmf_test(void)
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

/* Compare two ptmfs. */
asm int fn_1_FC7C(void)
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

asm void fn_1_FCB8(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt L_end
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
L_end:
    mtctr r12
    bctr
}

asm void fn_1_FCEC(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt L_end
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
L_end:
    mtctr r12
    bctr
}

asm void __ptmf_scall(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt L_end
    lwzx r12, r3, r12
    lwzx r12, r12, r11
L_end:
    mtctr r12
    bctr
}

asm void fn_1_FD48(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt L_end
    lwzx r12, r4, r12
    lwzx r12, r12, r11
L_end:
    mtctr r12
    bctr
}

/* Add an offset to a ptmf: out = { in.adj + off, in.vtIdx, in.fn }. */
asm void *fn_1_FD70(void)
{
    nofralloc
    lwz r0, 0(r4)
    add r0, r0, r3
    stw r0, 0(r5)
    lwz r0, 4(r4)
    stw r0, 4(r5)
    lwz r0, 8(r4)
    stw r0, 8(r5)
    mr r3, r5
    blr
}
