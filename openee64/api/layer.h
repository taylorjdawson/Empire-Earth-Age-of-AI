// Age of AI on OpenEE64: what every C++ unit of the layer starts with (openee64/api/, docs/openee64.md). His C types
// are opaque here as they are in his code; a value crosses between his C type and OpenEE64's through layer::as, an
// object through layer::obj.
#ifndef AGEOFAI_OPENEE64_LAYER_H
#define AGEOFAI_OPENEE64_LAYER_H
#include <cstdint>
#include <typeinfo>
#include <cstring>
#include <type_traits>

// OpenEE64's functions the exe exports that no header of its declares (their own .cpp does: the public OpenEE64 of
// 2026-12-06), as their unit declares them
bool LobbyCheckStart();   // src/Empire Earth/UI Events/EEUIELobbyEvents.cpp (his setup_functions.lobby_check)

namespace layer {
// the object behind his opaque pointer, as OpenEE64's class
template <class C> inline C* obj(const void* inObject) { return static_cast<C*>(const_cast<void*>(inObject)); }

// a member's address for his pointer to it (his kind_x_at), without the member's const or volatile, which his C type
// does not carry (EEPhysics::mTimerRunning is a volatile bool: his physics_running_at a uint8_t *)
template <class M> inline std::remove_cv_t<M>* addr(M& inMember) { return const_cast<std::remove_cv_t<M>*>(&inMember); }

// a number his pointer may step through: not a byte (a byte pointer is a raw address, a text, a flag) nor a class
// (his opaque types, ee_unit ..., are incomplete: never asked their size)
template <class P, bool = std::is_arithmetic_v<P> || std::is_enum_v<P>> struct Number : std::false_type {};
template <class P> struct Number<P, true> : std::bool_constant<(sizeof(P) > 1)> {};
template <class P> inline constexpr bool kNumber = Number<P>::value;

// whether a class is complete here (his opaque types are not; OpenEE64's whose header is included are)
template <class X, class = void> struct Complete : std::false_type {};
template <class X> struct Complete<X, std::void_t<decltype(sizeof(X))>> : std::true_type {};

// the type of the numbers a class holds in a row: a point's coordinates (GE2DPoint, GE3DPoint, U2DPoint<long>: mX),
// a matrix's elements (GETransformation: mMatrix, 4 x 4 floats), void for any other class
template <class X, class = void> struct Coordinate { typedef void type; };
template <class X>
struct Coordinate<X, std::enable_if_t<Complete<X>::value, std::void_t<decltype(std::declval<X&>().mX)>>> {
    typedef std::remove_cv_t<std::remove_reference_t<decltype(std::declval<X&>().mX)>> type;
};
template <class X, class = void> struct Values : Coordinate<X> {};
template <class X>
struct Values<X, std::enable_if_t<Complete<X>::value, std::void_t<decltype(std::declval<X&>().mMatrix)>>> {
    typedef std::remove_reference_t<decltype(std::declval<X&>().mMatrix)> Matrix;
    typedef std::remove_cv_t<std::remove_all_extents_t<Matrix>> type;
};

// whether OpenEE64's X holds its values as his numbers P in a row: a number of P's size and kind, an array of them,
// or a point or matrix of them. Anything else (void, an object of its own, a long where his int is 4 bytes) his
// P* cannot step through
template <class P, class X> constexpr bool values_are()
{
    typedef std::remove_cv_t<X> Y;
    if constexpr (std::is_void_v<Y>)
        return false;
    else if constexpr (std::is_array_v<Y>)
        return values_are<P, std::remove_all_extents_t<Y>>();
    else if constexpr (std::is_arithmetic_v<Y> || std::is_enum_v<Y>)
        return sizeof(Y) == sizeof(P) && std::is_floating_point_v<Y> == std::is_floating_point_v<P>;
    else if constexpr (std::is_class_v<Y> && !std::is_void_v<typename Values<Y>::type>)
        return values_are<P, typename Values<Y>::type>() && sizeof(Y) % sizeof(P) == 0;
    else
        return false;
}

// whether a pointer of one side may stand for the other's: objects and bytes as the same address, his pointer to
// numbers only to values laid out as those numbers (values_are), in either direction
template <class T, class S> constexpr bool same_pointee()
{
    typedef std::remove_cv_t<std::remove_pointer_t<T>> A;
    typedef std::remove_cv_t<std::remove_pointer_t<S>> B;
    if constexpr (kNumber<A>)
        return values_are<A, B>();
    else if constexpr (kNumber<B>)
        return values_are<B, A>();
    else
        return true;
}

// a value of his C type as OpenEE64's, or back: numbers and enums by value, a pointer as the same address, one plain
// value as another of its size (his ivec2, OpenEE64's U2DPoint<long>). His pointer to numbers stands only for values
// laid out as those numbers (same_pointee): any other is a hand-written adapter's, which copies the values
template <class T, class S> inline T as(S inValue)
{
    if constexpr (std::is_same_v<T, S>) return inValue;
    else if constexpr (std::is_pointer_v<T> && std::is_pointer_v<S>) {
        static_assert(same_pointee<T, S>(), "his pointer to numbers over values of another layout: a hand-written "
                                            "adapter that copies them");
        return reinterpret_cast<T>(inValue);
    }
    else if constexpr ((std::is_arithmetic_v<T> || std::is_enum_v<T>) && (std::is_arithmetic_v<S> || std::is_enum_v<S>))
        return static_cast<T>(inValue);
    else if constexpr (std::is_class_v<T> && std::is_class_v<S> && sizeof(T) == sizeof(S)
                       && std::is_trivially_copyable_v<T> && std::is_trivially_copyable_v<S>) {
        T value;
        std::memcpy(&value, &inValue, sizeof(T));
        return value;
    }
    else { static_assert(sizeof(T) == 0, "no plain way from his type to OpenEE64's: a hand-written adapter"); }
}

// whether his pointer may stand for an object: not a text's (a string is made, not pointed at)
template <class S> inline constexpr bool kPointsAtObject = std::is_pointer_v<S>
    && !std::is_same_v<std::remove_cv_t<std::remove_pointer_t<S>>, char>
    && !std::is_same_v<std::remove_cv_t<std::remove_pointer_t<S>>, wchar_t>;

// his argument where OpenEE64's function says what it takes: a value as that value, his pointer as its object
template <class S> struct Arg {
    S mValue;
    template <class T, std::enable_if_t<!std::is_class_v<T> || !std::is_pointer_v<S>, int> = 0>
    operator T() const { return as<T, S>(mValue); }
    template <class T, std::enable_if_t<std::is_class_v<T> && kPointsAtObject<S>, int> = 0>
    operator T&() const
    {
        static_assert(same_pointee<S, T*>(), "his pointer to numbers for an object of another layout: a "
                                             "hand-written adapter that copies them");
        return *reinterpret_cast<T*>(const_cast<void*>(static_cast<const void*>(mValue)));
    }
};
template <class S> inline Arg<S> arg(S inValue) { return Arg<S>{inValue}; }

// a class's decorated name, the same in every module: Microsoft's raw_name (name() would bring the runtime's
// demangler, and its heap, into the module); Itanium's name() is already that
inline const char* class_name(const std::type_info& inType)
{
#ifdef _WIN32
    return inType.raw_name();
#else
    return inType.name();
#endif
}

// a pointer field his code does not use, read and written where his pointer can stand for OpenEE64's (same_pointee):
// NULL, and no write, where it cannot. One his code uses goes through as, which fails the build there
template <class T, class S> inline T as_or_null(S inValue)
{
    if constexpr (same_pointee<T, S>()) return as<T, S>(inValue);
    else return nullptr;
}
template <class M, class S> inline void set_if_same(M& outMember, S inValue)
{
    if constexpr (same_pointee<M, S>()) outMember = as<M, S>(inValue);
    else (void)outMember, (void)inValue;
}

// his pointer to a value of OpenEE64's (his kind_x_at): only to a value of exactly his type's size and kind - a
// pointer to the low half of a long (8 bytes on Linux and macOS) would read right only while the value fits his
// and break the first negative write, so an accessor his code uses fails the build there (the generator's
// static_assert) and one it does not is NULL
template <class F, class T> constexpr bool same_storage()
{
    if constexpr ((std::is_arithmetic_v<F> || std::is_enum_v<F>) && (std::is_arithmetic_v<T> || std::is_enum_v<T>))
        return sizeof(F) == sizeof(T) && std::is_floating_point_v<F> == std::is_floating_point_v<T>;
    else
        return sizeof(F) == sizeof(T);
}

// his array of N values of T (his kind_x_at of a fixed array) over OpenEE64's member M: an array of at least N
// elements of T's size and kind (his 12 floats of a matrix are the first three rows of OpenEE64's 4 x 4, the last
// row 0 0 0 1 his code never reads), or an object (a point, a matrix) of exactly N T's, or the first of a run of
// members of T's size (mNextEpochAdvanceTime and the five times after it). The generator asserts it for an accessor
// his code uses
template <class T, int N, class M> constexpr bool holds_array()
{
    typedef std::remove_all_extents_t<M> Element;
    if constexpr (std::is_array_v<M> && !std::is_class_v<Element>)
        return same_storage<Element, T>() && sizeof(M) >= N * sizeof(T);
    else if constexpr (std::is_array_v<M> || std::is_class_v<M>)
        return sizeof(M) == N * sizeof(T);
    else
        return same_storage<M, T>();
}

// his array of T where OpenEE64 holds those values in a row: its array of the same elements, or one object of them.
// Numbers of another size (a long, 8 bytes on Linux and macOS, for his int) his pointer cannot step through: NULL
// there (a used one fails the build: holds_array), and his element i read and written one by one (item, set_item)
template <class T, class M> inline T* first(M& inMember)
{
    typedef std::remove_all_extents_t<M> Element;
    static_assert(!std::is_class_v<Element> || sizeof(Element) % sizeof(T) == 0,
                  "his array's elements and OpenEE64's differ in size");
    if constexpr (!std::is_class_v<Element> && sizeof(Element) != sizeof(T))
        return nullptr;
    else
        return reinterpret_cast<T*>(&inMember);
}
template <class T, class M> inline T item(M& inMember, int inIndex)
{
    typedef std::remove_all_extents_t<M> Element;
    if constexpr (!std::is_class_v<Element> && sizeof(Element) != sizeof(T))
        return static_cast<T>(reinterpret_cast<Element*>(&inMember)[inIndex]);
    else
        return first<T>(inMember)[inIndex];
}
template <class T, class M> inline void set_item(M& inMember, int inIndex, T inValue)
{
    typedef std::remove_all_extents_t<M> Element;
    if constexpr (!std::is_class_v<Element> && sizeof(Element) != sizeof(T))
        reinterpret_cast<Element*>(&inMember)[inIndex] = static_cast<Element>(inValue);
    else
        first<T>(inMember)[inIndex] = inValue;
}

// OpenEE64's argument as his hook takes it: an object passed by reference as his pointer to it, the rest as layer::as.
// His pointer to numbers only over values laid out as his numbers (same_pointee): a void* or a point of longs for
// his int* is a hand-written adapter's, which copies the values in and back (openee64/api/path.cpp, attack.cpp)
template <class T, class S> inline T give(S& inValue)
{
    if constexpr (std::is_class_v<S> && std::is_pointer_v<T>) {
        static_assert(same_pointee<T, S*>(), "his pointer to numbers over an object of another layout: a "
                                             "hand-written adapter that copies them");
        return reinterpret_cast<T>(const_cast<std::remove_const_t<S>*>(&inValue));
    }
    else return as<T, S>(inValue);
}
}

extern "C" {
#include "api/gen/types.h"
#ifndef _WIN32
#include "api/gen/next.h"
#endif
}
#endif
