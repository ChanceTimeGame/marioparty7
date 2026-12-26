#ifndef REL_M777DLL_H
#define REL_M777DLL_H

/*
 * m777DLL: names of the functions that C++ expressions call by their mangled
 * name. The player constructor (fn_1_5340) creates its members with real
 * new / delete expressions, so operator new, operator delete and the
 * constructors and destructors it calls carry their C++ names in
 * config/dll/rels/m777DLL/symbols.txt. The C code of the module keeps the
 * address names through these defines.
 */

#define fn_1_E6E0 __nw__FUl /* operator new(u32) */
#define fn_1_E7E0 __dl__FPv /* operator delete(void *) */
#define fn_1_0 __ct__12M777ModelObjFl /* M777ModelObj::M777ModelObj(s32) */
#define fn_1_12C __ct__13M777FootModelFv /* M777FootModel::M777FootModel() */
#define fn_1_1A8 __dt__13M777FootModelFv /* M777FootModel::~M777FootModel() */
#define fn_1_1798 __ct__15M777PadInputObjFPlPlP9M777Ctx_s /* M777PadInputObj::M777PadInputObj(s32 *, s32 *, M777CTX *) */
#define fn_1_1994 __ct__15M777ComInputObjFPlPlP9M777Ctx_s /* M777ComInputObj::M777ComInputObj(s32 *, s32 *, M777CTX *) */
#define fn_1_7194 __ct__12M777FootWrapFfff /* M777FootWrap::M777FootWrap(f32, f32, f32) */
#define fn_1_20754 __ct__12M777FootBaseFll /* M777FootBase::M777FootBase(s32, s32) */
#define fn_1_207BC __dt__12M777FootBaseFv /* M777FootBase::~M777FootBase() */

#endif
