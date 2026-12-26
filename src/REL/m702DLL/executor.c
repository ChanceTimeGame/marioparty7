/* REL entry and exit points: run static constructors/destructors, then the module's setup. */
typedef void (*VoidFunc)(void);
extern const VoidFunc _ctors[];
extern const VoidFunc _dtors[];

extern void ObjectSetup(void);
void fn_1_21C08(const VoidFunc *list);

void _prolog(void)
{
    fn_1_21C08(_ctors);
    ObjectSetup();
}

void _epilog(void)
{
    fn_1_21C08(_dtors);
}
