#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgdata.h"
#include "game/mgtimer.h"
#include "game/object.h"
#include "game/wipe.h"
#include "game/window.h"
#include "math.h"

#include "game/m781/m781dll.h"
#define STD_NEW OpNew
#define STD_DELETE OpDelete
#include "REL/std_views.h"

/* m781DLL second unit (0x23B68-0x25B58): shadow/light helper classes. */

/* Picks an up vector that is not parallel to dir. */
Vec *fn_1_23B68(const Vec *dir, Vec *up)
{
    if (lbl_1_rodata_8E8 == dir->x && lbl_1_rodata_8E8 == dir->z) {
        up->x = lbl_1_rodata_8E8;
        up->y = lbl_1_rodata_8E8;
        up->z = lbl_1_rodata_8EC;
    } else {
        up->x = lbl_1_rodata_8E8;
        up->y = lbl_1_rodata_8EC;
        up->z = lbl_1_rodata_8E8;
    }
    return up;
}

/* Distance along dir needed so a view of the given half extent subtends fov; writes the offset to out. */
f32 fn_1_23C04(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov)
{
    f32 dist;
    Vec *o1;
    Vec *o2;
    Vec *o3;

    dist = extent / tan(fov);
    PSVECScale(dir, out, dist);
    o1 = out;
    o2 = o1;
    o3 = o2;
    PSVECSubtract(target, o3, o3);
    return dist;
}

/* Builds a shadow camera looking at target from along dir. */
#pragma cplusplus on
namespace std {
namespace __fn_1_23CA8 {
struct Vec {
    f32 x, y, z;
};
extern "C" double tan(double x);
extern "C" void PSVECNormalize(const Vec *in, Vec *out);
extern "C" void PSVECScale(const Vec *in, Vec *out, f32 factor);
extern "C" void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
extern "C" void Hu3DShadowMultiCreate(f32 fov, f32 nnear, f32 ffar, s16 camera);
extern "C" void Hu3DShadowMultiPosSet(const Vec *position, const Vec *up, const Vec *target, s16 camera);
extern "C" void Hu3DShadowMultiSizeSet(u16 size, s16 camera);
extern "C" void Hu3DShadowMultiTPLvlSet(f32 level, s16 camera);
inline Vec *selectShadowCameraUp(const Vec *direction, Vec *up)
{
    if (0.0f == direction->x && 0.0f == direction->z) {
        up->x = 0.0f;
        up->y = 0.0f;
        up->z = 1.0f;
    } else {
        up->x = 0.0f;
        up->y = 1.0f;
        up->z = 0.0f;
    }
    return up;
}
inline Vec &scaleVector(const Vec *source, Vec *result, const f32 &factor)
{
    PSVECScale(source, result, factor);
    return *result;
}
inline Vec &subtractFrom(const Vec *target, Vec &value)
{
    PSVECSubtract(target, &value, &value);
    return value;
}
inline f32 shadowCameraPosition(Vec *position, const Vec *direction, const Vec *target, f32 extent, f32 angle)
{
    f32 distance = extent / tan(angle);
    subtractFrom(target, scaleVector(direction, position, distance));
    return distance;
}
extern "C" void fn_1_23CA8(s32 camera, const Vec *direction, const Vec *target, f32 width, f32 depth, f32 fov)
{
    f32 angle = 3.141592653589793 * (fov / 2.0f) / 180.0;
    width *= 0.5f;
    depth *= 0.5f;
    Vec position;
    Vec normal;
    Vec up;
    PSVECNormalize(direction, &normal);
    selectShadowCameraUp(direction, &up);
    f32 distance = shadowCameraPosition(&position, &normal, target, width, angle);
    f32 nearPlane = distance - depth;
    f32 farPlane = distance + depth;
    Hu3DShadowMultiCreate(fov, nearPlane, farPlane, camera);
    Hu3DShadowMultiPosSet(&position, &up, target, camera);
    Hu3DShadowMultiSizeSet(480, camera);
    Hu3DShadowMultiTPLvlSet(0.4f, camera);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Shadow wrapper constructor. */
#pragma cplusplus on
namespace std {
namespace __fn_1_23F14 {
struct Vec {
    f32 x, y, z;
};
struct CategoryList {
    u32 capacity;
    u32 count;
    s32 *data;
    s32 *&storage_ref() { return data; }
    s32 *end() { return storage_ref() + count; }
    void clear() { count = 0; }
    void push_back(const s32 &value);
};
extern "C" void VecInsert(CategoryList *self, s32 *position, u32 number, const s32 &value);
inline void CategoryList::push_back(const s32 &value) { VecInsert(this, end(), 1, value); }
struct CameraPerspective {
    f32 width;
    f32 height;
    f32 marginLeft;
    f32 marginRight;
    f32 marginTop;
    f32 marginBottom;
    f32 fovRadians;
    f32 clip[2];
};
struct SceneShadow {
    void *link[2];
    void *vtable;
    s32 category;
    CameraPerspective perspective;
    u16 cameraMask;
    u8 collectCategories : 1;
    Vec direction;
    CategoryList categories[16];
    CategoryList spheres[16];
};
extern "C" void fn_1_1AEF0(SceneShadow *self, s32 category);
extern "C" void *lbl_1_data_133C[];
extern "C" const s32 lbl_1_data_1338;
extern "C" void fn_1_12C2C(CameraPerspective *self);
extern "C" void *fn_1_24E94(CategoryList *self);
extern "C" void *fn_1_24E00(CategoryList *self, s16 mode);
extern "C" void *fn_1_24DD0(CategoryList *self);
extern "C" void *fn_1_C28(CategoryList *self, s16 mode);
extern "C" void __construct_array(void *array, void *(*ctor)(CategoryList *), void *(*dtor)(CategoryList *, s16), u32 size, u32 count);
extern "C" void PSVECNormalize(const Vec *in, Vec *out);
extern "C" void Hu3DShadowMultiCreate(f32 fov, f32 nnear, f32 ffar, s16 camera);
extern "C" void Hu3DShadowMultiSizeSet(u16 size, s16 camera);
extern "C" void Hu3DShadowMultiTPLvlSet(f32 level, s16 camera);
extern "C" SceneShadow *fn_1_23F14(SceneShadow *self, s32 mask, const Vec *direction, f32 fov)
{
    fn_1_1AEF0(self, 1001);
    self->vtable = lbl_1_data_133C;
    fn_1_12C2C(&self->perspective);
    self->cameraMask = (u16)mask;
    self->collectCategories = true;
    __construct_array(self->categories, fn_1_24E94, fn_1_24E00, sizeof(CategoryList), 16);
    __construct_array(self->spheres, fn_1_24DD0, fn_1_C28, sizeof(CategoryList), 16);
    CameraPerspective &camera = self->perspective;
    camera.marginLeft = camera.marginRight = camera.marginTop = camera.marginBottom = 8.0f;
    camera.fovRadians = 3.141592653589793 * fov / 180.0;
    PSVECNormalize(direction, &self->direction);
    Hu3DShadowMultiCreate(180.0 * (camera.fovRadians / 3.141592653589793), 0.1f, 1.0f, mask);
    Hu3DShadowMultiSizeSet(480, mask);
    Hu3DShadowMultiTPLvlSet(0.4f, mask);
    for (s32 index = 0; index < 16; ++index) {
        self->categories[index].clear();
        if (u16(mask) & (1U << index)) {
            self->categories[index].push_back(lbl_1_data_1338);
        }
        self->spheres[index].clear();
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Shadow wrapper destructor. */
M781SHADOW *fn_1_2412C(M781SHADOW *s, s16 del)
{
    if (s != 0) {
        s->base.vtbl = (void **)lbl_1_data_133C;
        __destroy_arr(s->slotB, fn_1_C28, 0xC, 0x10);
        __destroy_arr(s->slotA, fn_1_24E00, 0xC, 0x10);
        fn_1_1AFCC(&s->base, 0);
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

void fn_1_241C0(M781SHADOW *s)
{
    s->enable = 1;
}

void fn_1_241D4(M781SHADOW *s)
{
    s->enable = 0;
}

/* Low resolution (0xF0) when lowRes is set, else 0x1E0. */
void fn_1_241E8(M781SHADOW *s, u8 lowRes)
{
    u32 size;

    if (lowRes) {
        size = 0xF0;
    } else {
        size = 0x1E0;
    }
    Hu3DShadowMultiSizeSet(size, s->camBit);
}

/* rgba: shadow color in rgb, opacity in alpha. */
void fn_1_24244(M781SHADOW *s, u8 *rgba)
{
    Hu3DShadowMultiColSet(rgba[0], rgba[1], rgba[2], s->camBit);
    Hu3DShadowMultiTPLvlSet(rgba[3] / lbl_1_rodata_918, s->camBit);
}

void fn_1_242D4(M781SHADOW *s, u8 r, u8 g, u8 b, u8 a)
{
    Hu3DShadowMultiColSet(r, g, b, s->camBit);
    Hu3DShadowMultiTPLvlSet(a / lbl_1_rodata_918, s->camBit);
}

void fn_1_24368(M781SHADOW *s, f32 tpLvl)
{
    Hu3DShadowMultiTPLvlSet(tpLvl, s->camBit);
}

void fn_1_243A4(M781SHADOW *s, Vec *dir)
{
    PSVECNormalize(dir, &s->dir);
}

/* The light lists are std::vector<s32> over the shared vector<u32> implementation: the iterators are reinterpreted
 * and a range insert reads its source through a __convert_iterator. The sphere lists (slotB) and the category lists
 * (slotA) are two instantiations, each with its own out-of-line insert. */
#pragma cplusplus on
namespace std {
namespace __shadow_lists {
extern "C" char lbl_1_data_1369[];
typedef __convert_iterator<u32, s32 *> __source;
struct __false_value {};
struct __true_value {};
/* The u32 implementation: its iterators are plain u32 pointers. */
struct __int_storage {
    /* 0x0 */ u32 capacity_;
    /* 0x4 */ u32 size_;
    /* 0x8 */ u32 *data_;
    u32 *&storage_ref() { return data_; }
    u32 *begin() { return storage_ref(); }
    u32 *end() { return storage_ref() + size_; }
    u32 &operator[](u32 index) { return storage_ref()[index]; }
    __int_storage()
    {
        __int_storage *self = this;
        self->capacity_ = 0;
        self->size_ = 0;
        self->data_ = 0;
    }
};
struct __int_list : __int_storage {
    __int_list() {}
    ~__int_list()
    {
        if (storage_ref()) {
            allocator<u32, lbl_1_data_1369>().deallocate(storage_ref(), capacity_);
        }
    }
    u32 size() const { return size_; }
    s32 *begin() { return reinterpret_cast<s32 *>(__int_storage::begin()); }
    s32 *end() { return reinterpret_cast<s32 *>(__int_storage::end()); }
    s32 &operator[](u32 index) { return reinterpret_cast<s32 &>(__int_storage::operator[](index)); }
    void clear() { size_ = 0; }
};
extern "C" void fn_1_24F50(__int_list *self, u32 *position, __source first, __source last, __forward_tag);
extern "C" void fn_1_25448(__int_list *self, u32 *position, __source first, __source last, __forward_tag);
extern "C" void fn_1_140B8(__int_list *list, s32 id);
extern "C" f32 fn_1_11CBC(M781LOOK *look, M781VPORT *viewport, __int_list *list);
struct SphereList : __int_list {
    void __insert_range(s32 *position, s32 *first, s32 *last)
    {
        fn_1_24F50(this, reinterpret_cast<u32 *>(position), __source(first), __source(last), __forward_tag());
    }
    void __insert(s32 *position, s32 *first, s32 *last, __false_value, __true_value, __false_value)
    {
        __insert_range(position, first, last);
    }
    void insert(s32 *position, s32 *first, s32 *last)
    {
        __insert(position, first, last, __false_value(), __true_value(), __false_value());
    }
};
struct CategoryList : __int_list {
    void __insert_range(s32 *position, s32 *first, s32 *last)
    {
        fn_1_25448(this, reinterpret_cast<u32 *>(position), __source(first), __source(last), __forward_tag());
    }
    void __insert(s32 *position, s32 *first, s32 *last, __false_value, __true_value, __false_value)
    {
        __insert_range(position, first, last);
    }
    void insert(s32 *position, s32 *first, s32 *last)
    {
        __insert(position, first, last, __false_value(), __true_value(), __false_value());
    }
};
struct SceneShadow {
    /* 0x00 */ M781OBJ base;
    /* 0x10 */ M781VPORT cfg;
    /* 0x34 */ u16 cameraMask;
    /* 0x36 */ u8 collectCategories : 1;
    /* 0x38 */ Vec direction;
    /* 0x44 */ CategoryList categories[16];
    /* 0x104 */ SphereList spheres[16];
};

/* Appends the range [src.begin, src.end) to the sphere list of every camera in mask. */
extern "C" void fn_1_243D8(SceneShadow *self, __int_list *source, u16 mask)
{
    u16 active = self->cameraMask & mask;
    if (active != 0) {
        for (s32 camera = 0; camera < 16; ++camera) {
            if (active & (1U << camera)) {
                SphereList &list = self->spheres[camera];
                list.insert(list.end(), source->begin(), source->end());
            }
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_24578(M781SHADOW *s, s32 val, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotB[i];
                s32 **pd;
                s32 *p;

                pd = &v->data;
                p = *pd + v->count;
                VecInsert(v, p, 1, &val);
            }
        }
    }
}

void fn_1_24628(M781SHADOW *s, s32 val, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotA[i];
                s32 **pd;
                s32 *p;

                v->count = 0;
                pd = &v->data;
                p = *pd + v->count;
                VecInsert(v, p, 1, &val);
            }
        }
    }
}

/* Replaces the slotA array of every camera in mask by a copy of src. */
void fn_1_246E0(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotA[i];

                v->count = 0;
                fn_1_25940(v, src);
            }
        }
    }
}

#pragma cplusplus on
namespace std {
namespace __fn_1_2478C {
struct Vec {
    f32 x, y, z;
};
struct CategoryList {
    u32 capacity;
    u32 count;
    s32 *data;
    s32 *&storage_ref() { return data; }
    s32 *end() { return storage_ref() + count; }
    void clear() { count = 0; }
    void push_back(const s32 &value);
};
extern "C" void VecInsert(CategoryList *self, s32 *position, u32 number, const s32 &value);
inline void CategoryList::push_back(const s32 &value) { VecInsert(this, end(), 1, value); }
struct CameraPerspective {
    f32 width;
    f32 height;
    f32 marginLeft;
    f32 marginRight;
    f32 marginTop;
    f32 marginBottom;
    f32 fovRadians;
    f32 clip[2];
};
struct SceneShadow {
    void *link[2];
    void *vtable;
    s32 category;
    CameraPerspective perspective;
    u16 cameraMask;
    u8 collectCategories : 1;
    Vec direction;
    CategoryList categories[16];
    CategoryList spheres[16];
};
extern "C" void fn_1_2478C(SceneShadow *self, s32 category, u16 mask)
{
    u16 active = self->cameraMask & mask;
    if (active != 0) {
        for (s32 camera = 0; camera < 16; ++camera) {
            if (active & (1U << camera)) {
                self->categories[camera].push_back(category);
            }
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __shadow_lists {
/* Appends the range [src.begin, src.end) to the category list of every camera in mask. */
extern "C" void fn_1_24850(SceneShadow *self, __int_list *source, u16 mask)
{
    u16 active = self->cameraMask & mask;
    if (active != 0) {
        for (s32 camera = 0; camera < 16; ++camera) {
            if (active & (1U << camera)) {
                CategoryList &list = self->categories[camera];
                list.insert(list.end(), source->begin(), source->end());
            }
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __shadow_lists {
/* Per frame: for every camera bit, gathers the flagB focus nodes of the category list and the sphere list into one
 * list, lets fn_1_11CBC solve the light position, writes the result into the shadow camera and empties the sphere
 * list. */
extern "C" void fn_1_249F0(SceneShadow *self)
{
    if (self->cameraMask == 0) {
        return;
    }
    for (s32 camera = 0; camera < 16; ++camera) {
        if (self->cameraMask & (1U << camera)) {
            CategoryList &categories = self->categories[camera];
            SphereList &spheres = self->spheres[camera];
            SphereList list;
            if (self->collectCategories) {
                s32 count = categories.size();
                for (s32 j = 0; j < count; ++j) {
                    fn_1_140B8(&list, categories[j]);
                }
            }
            list.insert(list.end(), spheres.begin(), spheres.end());
            if (list.size() == 0) {
                continue;
            }
            M781LOOK look;
            look.pos.x = lbl_1_rodata_8E8;
            look.pos.y = lbl_1_rodata_8E8;
            look.pos.z = lbl_1_rodata_8E8;
            look.target.x = self->direction.x;
            look.target.y = self->direction.y;
            look.target.z = self->direction.z;
            if (lbl_1_rodata_8E8 == self->direction.x && lbl_1_rodata_8E8 == self->direction.z) {
                look.up.x = lbl_1_rodata_8E8;
                look.up.y = lbl_1_rodata_8E8;
                look.up.z = lbl_1_rodata_8EC;
            } else {
                look.up.x = lbl_1_rodata_8E8;
                look.up.y = lbl_1_rodata_8EC;
                look.up.z = lbl_1_rodata_8E8;
            }
            f32 fov = fn_1_11CBC(&look, &self->cfg, &list);
            M781SHBUF *buf = &((M781SHBUF *)Hu3DShadowBuf)[camera];
            buf->fov = fov;
            buf->pos.x = look.pos.x;
            buf->pos.y = look.pos.y;
            buf->pos.z = look.pos.z;
            buf->target.x = look.target.x;
            buf->target.y = look.target.y;
            buf->target.z = look.target.z;
            buf->up.x = look.up.x;
            buf->up.y = look.up.y;
            buf->up.z = look.up.z;
            spheres.clear();
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_24DCC(s32 unused)
{
}

void fn_1_24DD0(M781PTR3 *thisP)
{
    M781PTR3 *self = thisP;

    self->a = 0;
    self->b = 0;
    self->c = 0;
}

M781INTVEC *fn_1_24E00(M781INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_24E94(M781PTR3 *thisP)
{
    M781PTR3 *self = thisP;

    self->a = 0;
    self->b = 0;
    self->c = 0;
}

M781INTVEC *fn_1_24EC4(M781INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* vector<s32>::insert(pos, first, last) with iterator objects (pointer first). */
#pragma cplusplus on
namespace std {
namespace __fn_1_24F50 {
extern "C" char lbl_1_data_1369[];
extern "C" char lbl_1_data_134C[];
typedef __convert_iterator<u32, s32 *> __source;
extern "C" void fn_1_24F50(__vector<u32, lbl_1_data_1369> *self, u32 *position, __source first, __source last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count == 0) {
        return;
    }
    u32 limit = self->max_size();
    if (count > limit || self->size_ > limit - count) {
        __msl_error(lbl_1_data_134C);
    }
    if (self->size_ + count <= self->capacity()) {
        u32 *finish = self->end();
        u32 tail = finish - position;
        if (tail != 0) {
            copy_backward(position, finish, finish + count);
        }
        copy(first, last, position);
        self->size_ += count;
    } else {
        u32 index = position - self->begin();
        u32 *old = self->storage_ref();
        u32 newSize = self->size_ + count;
        u32 newCapacity = self->capacity_ref() != 0 ? self->capacity_ref() : 1;
        while (newSize > newCapacity) {
            if (newCapacity < limit / 2) {
                newCapacity *= 2;
            } else {
                newCapacity = limit;
            }
        }
        self->storage_ref() = self->allocator_ref().allocate(newCapacity);
        if (old) {
            copy(old, old + index, self->storage_ref());
            copy(old + index, old + self->size_, self->storage_ref() + index + count);
            self->allocator_ref().deallocate(old, self->capacity_ref());
        }
        copy(first, last, self->storage_ref() + index);
        self->size_ = newSize;
        self->capacity_ref() = newCapacity;
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* vector<s32>::insert(pos, first, last), clone of fn_1_24F50, with iterator objects (pointer first). */
#pragma cplusplus on
namespace std {
namespace __fn_1_25448 {
extern "C" char lbl_1_data_1369[];
extern "C" char lbl_1_data_134C[];
typedef __convert_iterator<u32, s32 *> __source;
extern "C" void fn_1_25448(__vector<u32, lbl_1_data_1369> *self, u32 *position, __source first, __source last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count == 0) {
        return;
    }
    u32 limit = self->max_size();
    if (count > limit || self->size_ > limit - count) {
        __msl_error(lbl_1_data_134C);
    }
    if (self->size_ + count <= self->capacity()) {
        u32 *finish = self->end();
        u32 tail = finish - position;
        if (tail != 0) {
            copy_backward(position, finish, finish + count);
        }
        copy(first, last, position);
        self->size_ += count;
    } else {
        u32 index = position - self->begin();
        u32 *old = self->storage_ref();
        u32 newSize = self->size_ + count;
        u32 newCapacity = self->capacity_ref() != 0 ? self->capacity_ref() : 1;
        while (newSize > newCapacity) {
            if (newCapacity < limit / 2) {
                newCapacity *= 2;
            } else {
                newCapacity = limit;
            }
        }
        self->storage_ref() = self->allocator_ref().allocate(newCapacity);
        if (old) {
            copy(old, old + index, self->storage_ref());
            copy(old + index, old + self->size_, self->storage_ref() + index + count);
            self->allocator_ref().deallocate(old, self->capacity_ref());
        }
        copy(first, last, self->storage_ref() + index);
        self->size_ = newSize;
        self->capacity_ref() = newCapacity;
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* vector<s32>::assign(first, last). */
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_259BC {
extern "C" char lbl_1_data_1369[];
extern "C" char lbl_1_data_1383[];
extern "C" void fn_1_259BC(__vector<u32, lbl_1_data_1369> *self, const u32 *first, const u32 *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_1383);
        }
        self->size_ = 0;
        if (self->storage_ref()) {
            self->allocator_ref().deallocate(self->storage_ref(), self->capacity_ref());
            self->storage_ref() = 0;
            self->capacity_ref() = 0;
        }
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = count;
    }
    copy(first, last, self->storage_ref());
    self->size_ = count;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

/* vector<s32>::operator=(src). */
M781INTVEC *fn_1_25940(M781INTVEC *v, M781INTVEC *src)
{
    if (v != src) {
        u8 tag2;
        u8 tag;
        u8 *tp;
        s32 **pe;
        s32 *last;
        s32 **pb;
        s32 *first;

        tag2 = tag;
        tp = &tag2;
        pe = &src->data;
        last = *pe + src->count;
        pb = &src->data;
        first = *pb;
        fn_1_259BC(v, first, last, tp);
    }
    return v;
}
