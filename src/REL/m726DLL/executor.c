/* REL entry and exit points: run static constructors/destructors, then the module's setup. */
typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

extern void ObjectSetup(void);
void RunStaticInit(const VoidFunc *list);

void _prolog(void)
{
    RunStaticInit(_ctors);
    ObjectSetup();
}

void _epilog(void)
{
    RunStaticInit(_dtors);
}

void RunStaticInit(const VoidFunc *list)
{
    VoidFunc func;

    while ((func = *list++) != 0) {
        func();
    }
}
