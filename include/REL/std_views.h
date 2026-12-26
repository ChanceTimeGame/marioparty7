#ifndef REL_STD_VIEWS_H
#define REL_STD_VIEWS_H

/*
 * Class views of the MSL C++ library containers the minigame framework uses,
 * for functions of C++ RELs that still sit in C files.
 *
 * Reduced from the MP6 decomp's MSL headers (iirg4x/marioparty6, CC0), with
 * all members public. A library member that the REL holds out of line is
 * written as an extern "C" function in namespace std that takes the
 * container as `self`; the namespace keeps it apart from the C prototype the
 * rest of the file calls it through.
 *
 * Authored by Claude Opus 5.6 - Effort: Low
 *
 * The file defines the REL's own names first: STD_NEW and STD_DELETE (its
 * operator new and delete). The allocator's error text is a template argument,
 * because every original source file has its own copy of the string.
 */

#include "dolphin.h"

#pragma cplusplus on

namespace std {

extern "C" char __files[][0x50];
extern "C" int fprintf(void *file, const char *format, ...);
extern "C" void *memcpy(void *to, const void *from, u32 size);
extern "C" void *memmove(void *to, const void *from, u32 size);
extern "C" void fn_800F6464(void); /* abort */
extern "C" void *STD_NEW(u32 size);
extern "C" void STD_DELETE(void *p);
extern "C" char __no_text[]; /* for containers that do not allocate in the file */

inline void __msl_error(const char *text)
{
    fprintf(&__files[2], text);
    fn_800F6464();
}

} // namespace std

inline void *operator new(u32, void *at) throw() { return at; }

namespace std {

struct __max_u32 {
    static u32 max() throw() { return 0xFFFFFFFF; }
};

template <class T> struct less {
    bool operator()(const T &a, const T &b) const { return bool(a < b); }
};

template <class T> inline void swap(T &a, T &b)
{
    T saved = a;
    a = b;
    b = saved;
}

/* An empty allocator or comparison and the value stored beside it. */
template <class First, class Second> class __pair_base : private First {
public:
    Second second_;
    explicit __pair_base(const First &a) : First(a), second_() {}
    First &first() { return *this; }
    const First &first() const { return *this; }
    Second &second() { return second_; }
    const Second &second() const { return second_; }
    void swap(__pair_base &other) { std::swap(second_, other.second_); }
};

template <class First, class Second> class compressed_pair : public __pair_base<First, Second> {
public:
    explicit compressed_pair(const First &a) : __pair_base<First, Second>(a) {}
    void swap(compressed_pair &other) { __pair_base<First, Second>::swap(other); }
};

template <class First, class Second>
inline void swap(compressed_pair<First, Second> &a, compressed_pair<First, Second> &b)
{
    a.swap(b);
}

template <class T, char *Text = __no_text> class allocator {
public:
    allocator() throw() {}
    allocator(const allocator &) throw() {}
    T *allocate(u32 count, const void * = 0)
    {
        T *storage = static_cast<T *>(STD_NEW(count * sizeof(T)));
        if (!storage) {
            __msl_error(Text);
        }
        return storage;
    }
    void deallocate(T *storage, u32) { STD_DELETE(storage); }
    u32 max_size() const throw() { return __max_u32::max() / sizeof(T); }
    void construct(T *storage, const T &value) { ::new (static_cast<void *>(storage)) T(value); }
    void destroy(T *element) { element->~T(); }
};

/* A node address with the red/black color in its low bit. */
template <class T> class __pointer_plus_bit {
public:
    T *bits;
    operator T *() const { return reinterpret_cast<T *>(reinterpret_cast<u32>(bits) & ~1UL); }
    T *operator->() const { return reinterpret_cast<T *>(reinterpret_cast<u32>(bits) & ~1UL); }
    __pointer_plus_bit &operator=(T *p)
    {
        bits = reinterpret_cast<T *>(reinterpret_cast<u32>(p) | (reinterpret_cast<u32>(bits) & 1UL));
        return *this;
    }
    __pointer_plus_bit &operator=(const __pointer_plus_bit &p)
    {
        bits = reinterpret_cast<T *>((reinterpret_cast<u32>(p.bits) & ~1UL) | (reinterpret_cast<u32>(bits) & 1UL));
        return *this;
    }
    bool bit() const { return reinterpret_cast<u32>(bits) & 1UL; }
    void bit(bool value)
    {
        if (value) {
            bits = reinterpret_cast<T *>(reinterpret_cast<u32>(bits) | 1UL);
        } else {
            bits = reinterpret_cast<T *>(reinterpret_cast<u32>(bits) & ~1UL);
        }
    }
};

#pragma enumsalwaysint off
enum __color { black = 0, red = 1 };
#pragma enumsalwaysint reset

struct __node_base {
    __node_base *left;
    __node_base *right;
    __pointer_plus_bit<__node_base> parent;
    __color color() const { return static_cast<__color>(parent.bit()); }
    void set_color(__color value) { parent.bit(value); }
};

struct __anchor {
    __node_base *left;
};

inline __node_base *__leftmost(__node_base *p)
{
    while (p->left) {
        p = p->left;
    }
    return p;
}

inline void __increment(const __node_base *&p)
{
    if (p->right) {
        p = __leftmost(p->right);
    } else {
        while (p != p->parent->left) {
            p = p->parent;
        }
        p = p->parent;
    }
}

inline void __rotate_left(__node_base *p, __node_base *&root)
{
    __node_base *q = p->right;
    if (root == p) {
        root = q;
    }
    p->right = q->left;
    if (q->left) {
        q->left->parent = p;
    }
    q->parent = p->parent;
    if (p == p->parent->left) {
        p->parent->left = q;
    } else {
        p->parent->right = q;
    }
    q->left = p;
    p->parent = q;
}

inline void __rotate_right(__node_base *p, __node_base *&root)
{
    __node_base *q = p->left;
    if (root == p) {
        root = q;
    }
    p->left = q->right;
    if (q->right) {
        q->right->parent = p;
    }
    q->parent = p->parent;
    if (p == p->parent->left) {
        p->parent->left = q;
    } else {
        p->parent->right = q;
    }
    q->right = p;
    p->parent = q;
}

struct __iterator {
    const __node_base *position;
    __iterator(const __node_base *p = 0) : position(p) {}
    __iterator &operator++()
    {
        __increment(position);
        return *this;
    }
};

inline bool operator==(const __iterator &a, const __iterator &b) { return a.position == b.position; }

template <class T, class U> struct pair {
    T first;
    U second;
    pair(const T &a, const U &b) : first(a), second(b) {}
    template <class V, class W> pair(const pair<V, W> &p) : first(p.first), second(p.second) {}
};

/* The comparison std::map keeps: pairs and keys by key. */
template <class Key, class Value> class __map_compare {
public:
    less<Key> ordering;
    bool operator()(const Value &a, const Value &b) const { return ordering(a.first, b.first); }
    bool operator()(const Key &a, const Value &b) const { return ordering(a, b.first); }
    bool operator()(const Value &a, const Key &b) const { return ordering(a.first, b); }
};

template <class T, class Compare, char *Text = __no_text> class __tree {
public:
    struct node : __node_base {
        T value;
    };
    typedef node *node_ptr;
    typedef __iterator iterator;
    typedef T value_type;
    compressed_pair<allocator<T, Text>, u32> allocation_count;
    compressed_pair<allocator<node, Text>, __anchor> node_root;
    compressed_pair<Compare, node *> ordering_first;
    __anchor &tail() { return node_root.second(); }
    node *&root() { return reinterpret_cast<node_ptr &>(tail().left); }
    const __anchor &tail() const { return node_root.second(); }
    const node *root() const { return static_cast<const node *>(node_root.second().left); }
    node *&front() { return ordering_first.second(); }
    u32 &sz() { return allocation_count.second(); }
    Compare &comp() { return ordering_first.first(); }
    allocator<T, Text> &alloc() { return allocation_count.first(); }
    allocator<node, Text> &node_alloc() { return node_root.first(); }
    iterator begin() { return front(); }
    iterator end() { return reinterpret_cast<__node_base *>(&node_root.second()); }
    bool empty() const { return allocation_count.second() == 0; }
    u32 size() const { return allocation_count.second(); }
    u32 max_size() const { return __max_u32::max(); }
};

typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> > > __int_map;

typedef pair<s32, void *> __int_pair;
typedef __tree<u32, less<u32> > __ptr_set; /* pointers compare unsigned */

struct __input_tag {};
struct __forward_tag : __input_tag {};
struct __bidirectional_tag : __forward_tag {};
struct __random_tag : __bidirectional_tag {};

template <class T> inline T *__pointer_copy(T *first, T *last, T *result)
{
    while (first < last) {
        *result = *first;
        ++first;
        ++result;
    }
    return result;
}

template <> inline u16 *__pointer_copy<u16>(u16 *first, u16 *last, u16 *result)
{
    s32 count = last - first;
    memcpy(result, first, count * sizeof(u16));
    return result + count;
}

template <> inline u8 *__pointer_copy<u8>(u8 *first, u8 *last, u8 *result)
{
    s32 count = last - first;
    memcpy(result, first, count * sizeof(u8));
    return result + count;
}

template <class T> inline T *copy(T *first, T *last, T *result) { return __pointer_copy(first, last, result); }

template <class T> inline T *copy(const T *first, const T *last, T *result)
{
    return __pointer_copy(const_cast<T *>(first), const_cast<T *>(last), result);
}

template <class T> inline T *__pointer_copy_backward(T *first, T *last, T *result)
{
    while (last > first) {
        *--result = *--last;
    }
    return result;
}

template <> inline u16 *__pointer_copy_backward<u16>(u16 *first, u16 *last, u16 *result)
{
    s32 count = last - first;
    result -= count;
    memmove(result, first, count * sizeof(u16));
    return result;
}

template <> inline u8 *__pointer_copy_backward<u8>(u8 *first, u8 *last, u8 *result)
{
    s32 count = last - first;
    result -= count;
    memmove(result, first, count * sizeof(u8));
    return result;
}

template <class T> inline T *copy_backward(T *first, T *last, T *result)
{
    return __pointer_copy_backward(first, last, result);
}

template <class T> inline void fill_n(T *first, u32 count, const T &value)
{
    for (; count > 0; ++first, --count) {
        *first = value;
    }
}

template <class I> inline s32 __distance(I first, I last, __random_tag) { return last - first; }
template <class I> inline s32 distance(I first, I last) { return __distance(first, last, __random_tag()); }

/* An iterator that reads its elements as another type of the same size. */
template <class Result, class Input> struct __reinterpret_convert {
    Result operator()(Input position) const { return *reinterpret_cast<Result *>(&*position); }
};
template <class Result, class Input> class __convert_iterator {
public:
    Input input_position;
    __reinterpret_convert<Result, Input> conversion;
    explicit __convert_iterator(const Input &position) : input_position(position) {}
    /* The conversion is passed by value: a byte element then goes through three plain copies. */
    Result __converted(__reinterpret_convert<Result, Input> convert) const { return convert(input_position); }
    Result operator*() const { return __converted(__reinterpret_convert<Result, Input>()); }
    __convert_iterator &operator++()
    {
        ++input_position;
        return *this;
    }
    bool operator==(const __convert_iterator &other) const { return input_position == other.input_position; }
    bool operator!=(const __convert_iterator &other) const { return !(*this == other); }
    s32 operator-(const __convert_iterator &other) const { return input_position - other.input_position; }
};

template <class I, class Result> inline Result *copy(I first, I last, Result *result)
{
    for (; first != last; ++first, ++result) {
        *result = *first;
    }
    return result;
}

template <class T, char *Text> class __vector;
template <class T, char *Text>
inline void swap(__vector<T, Text> &first, __vector<T, Text> &second);

/* Element types by size; the library destroys and copies them as classes. */
struct __vec3 {
    f32 x, y, z;
};
template <int Words> struct __words {
    s32 w[Words];
};

template <class I, class Function> inline Function for_each(I first, I last, Function function)
{
    for (; first != last; ++first) {
        function(*first);
    }
    return function;
}

template <class First, class Second, class Result> class pointer_to_binary_function {
public:
    Result (*call_target_)(First, Second);
    explicit pointer_to_binary_function(Result (*function)(First, Second)) : call_target_(function) {}
    Result operator()(First first, Second second) const { return call_target_(first, second); }
};
template <class First, class Second, class Result>
inline pointer_to_binary_function<First, Second, Result> ptr_fun(Result (*function)(First, Second))
{
    return pointer_to_binary_function<First, Second, Result>(function);
}

template <class First, class Second, class Result> class binder2nd {
public:
    pointer_to_binary_function<First, Second, Result> op;
    Second value;
    binder2nd(const pointer_to_binary_function<First, Second, Result> &operation, const Second second)
        : op(operation), value(second) {}
    Result operator()(const First &first) const { return op(first, value); }
};
template <class First, class Second, class Result, class T>
inline binder2nd<First, Second, Result> bind2nd(
    const pointer_to_binary_function<First, Second, Result> &operation, const T &second)
{
    return binder2nd<First, Second, Result>(operation, second);
}

/* The framework's event queue entry (MP6 framework/event.cpp): a packet and its delivery time. */
struct EventPacket {
    s32 channel;
    u32 type;
    void *context;
};
struct EventEntry : EventPacket {
    f32 scheduled_time;
    EventEntry(const EventPacket &packet, f32 time) : EventPacket(packet), scheduled_time(time) {}
    EventEntry(const EventEntry &other) : EventPacket(other), scheduled_time(other.scheduled_time) {}
    EventEntry &operator=(const EventEntry &other)
    {
        channel = other.channel;
        type = other.type;
        context = other.context;
        scheduled_time = other.scheduled_time;
        return *this;
    }
};
inline bool operator<(const EventEntry &left, const EventEntry &right)
{
    return left.scheduled_time > right.scheduled_time;
}

template <class T, char *Text = __no_text> class __vector {
public:
    explicit __vector(const allocator<T, Text> &a) : allocation_count(a), size_(0), data_(0) {}
    ~__vector()
    {
        clear();
        if (storage_ref()) {
            allocator_ref().deallocate(storage_ref(), capacity_ref());
        }
    }
    void swap(__vector &other) { std::swap(*this, other); }
    void pop_back() { allocator_ref().destroy(storage_ref() + --size_); }
    compressed_pair<allocator<T, Text>, u32> allocation_count;
    u32 size_;
    T *data_;
    allocator<T, Text> &allocator_ref() { return allocation_count.first(); }
    const allocator<T, Text> &allocator_ref() const { return allocation_count.first(); }
    u32 &capacity_ref() { return allocation_count.second(); }
    const u32 &capacity_ref() const { return allocation_count.second(); }
    T *&storage_ref() { return data_; }
    T *const &storage_ref() const { return data_; }
    u32 max_size() const { return allocator_ref().max_size(); }
    u32 capacity() const { return capacity_ref(); }
    T *begin() { return storage_ref(); }
    T *end() { return storage_ref() + size_; }
    void clear()
    {
        T *first = storage_ref();
        T *last = first + size_;
        while (last > first) {
            allocator_ref().destroy(--last);
        }
        size_ = 0;
    }
};

template <class T, char *Text>
inline void swap(__vector<T, Text> &first, __vector<T, Text> &second)
{
    if (&first != &second) {
        swap(first.allocation_count, second.allocation_count);
        std::swap(first.data_, second.data_);
        std::swap(first.size_, second.size_);
    }
}

} // namespace std

#pragma cplusplus reset

#endif
