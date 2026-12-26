/* REL entry and exit points. This module runs the ctor/dtor tables through a shared helper. */
typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

extern void ObjectSetup(void);

void RunStaticFuncs(const VoidFunc *funcs);

void _prolog(void)
{
    RunStaticFuncs(_ctors);
    ObjectSetup();
}

void _epilog(void)
{
    RunStaticFuncs(_dtors);
}

void RunStaticFuncs(const VoidFunc *funcs)
{
    VoidFunc func;

    while ((func = *funcs++) != 0) {
        func();
    }
}
