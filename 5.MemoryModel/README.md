# C++ Allocators: A Practical Guide

This guide uses C++20 terminology. It builds from the memory model behind
containers to allocator-aware moves, `std::pmr`, real-time considerations, and
common interview scenarios.

## 1. The mental model: storage is not an object

An allocator obtains and releases **storage**. A container controls when
objects begin and end their lifetimes inside that storage.

```text
container asks allocator for storage
    allocate(n)             -> raw storage for n T objects
container creates objects
    construct(...)          -> live T objects in that storage
container removes objects
    destroy(...)            -> end those object lifetimes
container releases storage
    deallocate(pointer, n)  -> return the storage
```

`allocate(n)` is measured in objects, not bytes, and does not by itself
construct `n` objects. For `T`, the allocator must provide enough storage and
alignment for `n` `T` objects. The container then constructs only the elements
that are actually in its `size()`.

This distinction explains `std::vector`'s `size()` and `capacity()`:

- `size()` is the number of live elements.
- `capacity()` is how many elements fit in the currently allocated storage.
- `reserve(n)` may obtain storage for at least `n` elements, but does not add
  elements or change `size()`.
- `clear()` destroys the elements but normally keeps the storage; it does not
  promise to reduce `capacity()`.
- When a vector grows beyond its capacity, it obtains new storage, constructs
  the elements there, and eventually destroys the old elements and releases
  the old storage. Reallocation invalidates pointers, references, and iterators
  to the old elements.

The standard does not require that storage come from a physical "heap." The
default allocator usually uses the implementation's global allocation
functions, while a custom allocator may use a pool, arena, shared-memory
region, or another source.

## 2. What an allocator does—and does not do

An allocator is a policy object used by an allocator-aware container. It
provides allocation behavior and, for stateful allocators, can carry the
resource or state that should be used.

An allocator:

- supplies storage with the required size and alignment;
- releases storage it previously allocated;
- can customize where/how allocations happen.

An allocator does **not**:

- decide a container's growth strategy or layout;
- make two containers share elements or storage;
- replace constructors, destructors, or the container's lifetime rules;
- guarantee faster or real-time allocation just because it is custom.

The default allocator is `std::allocator<T>`. It is appropriate for most
containers. Prefer composition/delegation over inheriting from
`std::allocator`; allocator requirements are an interface, not a reason to
derive from the standard allocator.

## 3. C++20 interface: `allocator_traits`

Containers generally interact with allocators through
`std::allocator_traits<Alloc>`. This supplies defaults and adapts allocator
types to the interface containers need.

The central operations are:

- `allocator_traits<Alloc>::allocate(a, n)` and `deallocate(a, p, n)`;
- `allocator_traits<Alloc>::construct(a, p, args...)` and `destroy(a, p)`;
- traits such as `rebind_alloc`, propagation properties, and
  `is_always_equal`.

In C++20, `std::allocator` no longer has the old member `construct` and
`destroy` functions. `allocator_traits` provides construction/destruction
behavior, falling back to `std::construct_at` and `std::destroy_at` when the
allocator doesn't define custom versions. Older allocator examples that
implement `construct`, `destroy`, or a nested `rebind` may be teaching a
pre-C++20 interface; those members are not usually needed for a simple
allocator template in modern C++.

A minimal stateless logging allocator can look like this:

```cpp
#include <cstddef>
#include <iostream>
#include <memory>

template<class T>
struct LoggingAllocator {
    using value_type = T;

    LoggingAllocator() noexcept = default;

    template<class U>
    LoggingAllocator(const LoggingAllocator<U>&) noexcept {}

    [[nodiscard]] T* allocate(std::size_t n) {
        std::cout << "Allocating " << n << " objects\n";
        return std::allocator<T>{}.allocate(n);
    }

    void deallocate(T* p, std::size_t n) noexcept {
        std::cout << "Deallocating " << n << " objects\n";
        std::allocator<T>{}.deallocate(p, n);
    }
};

template<class T, class U>
bool operator==(const LoggingAllocator<T>&,
                const LoggingAllocator<U>&) noexcept {
    return true;
}
```

This allocator is stateless: all its instances use the same allocation
mechanism, so they are interchangeable. C++20 can derive `!=` from `==` when
no separate `!=` overload is supplied. Real custom allocators must also obey
the allocation requirements, including valid alignment, matching
allocation/deallocation, and appropriate error behavior. Do not copy this
logging pattern into latency-sensitive code: writing to a stream can itself
be expensive and synchronized.

`std::vector<T, Alloc>` requires the allocator's `value_type` to be `T`.
`allocator_traits` can infer a rebound allocator for common
`Allocator<T>` templates. A map's allocator, for example, allocates its
`pair<const Key, Value>` value type, not just `Value`.

## 4. Stateless and stateful allocators

A **stateless allocator** has no per-instance resource identity or state.
Instances can usually be interchangeable. The logging allocator above is an
example.

A **stateful allocator** carries information such as a pointer to a memory
pool, arena, heap, or device. Two allocator objects of the same C++ type can
then refer to different resources.

Allocator equality means **interchangeability**, not object identity:

> If `a == b`, storage allocated by either allocator can be deallocated by
> the other, as required by the allocator contract.

It does not mean that two vectors have the same elements or the same buffer.
Compare element-storage addresses with `v1.data() == v2.data()` when that is
the question; compare vector contents with `v1 == v2`.

For a stateful allocator, equality must reflect whether the resources can
cross-deallocate each other's storage. Returning `true` merely to enable a
fast move is incorrect if the resources cannot safely free each other's
allocations. Returning `false` for interchangeable resources is also
incorrectly restrictive and can prevent optimizations.

`allocator_traits<Alloc>::is_always_equal` expresses that every instance of
the allocator type is interchangeable. If an allocator has no such member,
the trait defaults based on whether the allocator type is empty.

## 5. Allocator behavior in `std::vector`

For a vector with `size() == 3` and `capacity() == 8`, the allocator has
provided storage for eight elements, but only three elements are alive.
Operations conceptually behave like this:

| Operation | Typical allocator/lifetime effect |
|---|---|
| Construct an empty vector | Usually no element storage yet |
| `reserve(8)` | May allocate storage; size stays unchanged |
| `emplace_back(args...)` with spare capacity | Constructs one object in existing storage |
| `emplace_back(args...)` when full | Allocates a larger block and relocates elements |
| `pop_back()` | Destroys the last element; capacity is retained |
| `clear()` | Destroys all elements; capacity is retained |
| Destroy the vector | Destroys live elements and releases its storage |

Exact growth factors and allocation counts are implementation details.
Reserve when a useful size estimate is available to reduce reallocations, but
do not assume that `reserve(n)` makes capacity exactly `n`.

`std::vector` stores elements contiguously. `std::list` and many tree-based
containers allocate nodes separately, so a custom allocator can have a very
different performance effect for those containers.

## 6. Allocator propagation: the key move/swap rules

Allocator traits control whether an allocator follows a container during
assignment or swap. Unless an allocator provides these traits, their defaults
are generally `false`.

| Trait | What it controls |
|---|---|
| `propagate_on_container_copy_assignment` | Whether copy assignment replaces the destination allocator with the source allocator |
| `propagate_on_container_move_assignment` | Whether move assignment replaces the destination allocator with the source allocator |
| `propagate_on_container_swap` | Whether swapping containers also swaps their allocators |
| `is_always_equal` | Whether all allocator instances of this type are interchangeable |

For vector move assignment, use this reasoning:

1. If `propagate_on_container_move_assignment` is true, the allocator can be
   propagated with the source storage.
2. Otherwise, if source and destination allocators compare equal, their
   storage is interchangeable, so the vector can transfer it.
3. If propagation is false and the allocators compare unequal, the destination
   cannot simply take ownership of the source's allocation. Elements must be
   moved into storage compatible with the destination allocator; this can
   require allocation and is linear in the number of elements.

Therefore, `destination = std::move(source)` does not always mean "steal the
source pointer." Check the allocator traits and equality before reasoning
about storage transfer. A moved-from vector remains valid, but its state is
unspecified; don't use its post-move `data()` value as proof of what happened.

For `swap`, if `propagate_on_container_swap` is false, standard containers
require the allocators to compare equal; swapping containers with unequal,
non-propagating allocators violates the operation's precondition. Do not
assume swapping allocator objects is always part of container `swap`.

Copy construction has a related trait,
`select_on_container_copy_construction`, which lets an allocator choose the
allocator for a newly copy-constructed container.

## 7. `std::pmr`: runtime-selectable memory resources

The polymorphic memory resource library (`<memory_resource>`) separates the
container's allocator type from the resource selected at runtime:

- `std::pmr::memory_resource` is the resource interface;
- `std::pmr::polymorphic_allocator<T>` adapts a resource for containers;
- `std::pmr::vector<T>` is shorthand for a vector using that allocator.

For example:

```cpp
#include <cstddef>
#include <memory_resource>
#include <vector>

int main() {
    std::byte buffer[4096];
    std::pmr::monotonic_buffer_resource arena{
        buffer, sizeof buffer, std::pmr::null_memory_resource()
    };
    std::pmr::vector<int> values{&arena};

    values.emplace_back(10);
    values.emplace_back(20);
}
```

The vector is destroyed before `arena` because it was declared after the
resource. A resource must outlive every container and object that uses it.
This example uses a fixed buffer and `null_memory_resource` as the upstream
resource, so allocation fails with `std::bad_alloc` if the buffer is
exhausted. Without that upstream choice, a monotonic resource can request
additional blocks from its upstream resource.

Common resources:

- `monotonic_buffer_resource`: very fast allocation; individual deallocations
  do not reclaim space. Release the resource in bulk when the whole phase or
  arena is finished.
- `unsynchronized_pool_resource`: reuses blocks and is intended for use
  without concurrent access.
- `synchronized_pool_resource`: pool resource with synchronization for
  concurrent use.

Resources compare equal when storage allocated through either can be
deallocated through the other. Do not assume that two distinct resource
pointers compare equal. Also remember that a PMR container's resource is
non-owning: the resource's lifetime is the caller's responsibility.

Use PMR when many objects should share a chosen allocation strategy—for
example, a request-scoped arena, a parser's temporary data, or a pool of
short-lived nodes—without making every containing type a new allocator
template parameter.

## 8. Real-time and production considerations

A custom allocator is useful when it solves a measured or required problem:

- reduce repeated general-purpose allocation by pooling similarly sized
  objects;
- allocate a group of short-lived objects from an arena and release them
  together;
- enforce a memory budget or isolate allocations by request/component;
- provide storage from a specialized region, such as shared memory.

For hard or firm real-time work, the important properties are bounded latency,
predictable failure behavior, bounded memory use, and suitable synchronization.
A general-purpose allocator or an arena that silently falls back to the
general heap may not meet those requirements. Preallocation and an explicit
failure policy are often as important as the allocator implementation.

Measure before replacing the default allocator. A custom allocator adds
complexity and must correctly handle alignment, object lifetime, deallocation,
resource lifetime, and container propagation.

## 9. Scenario-based interview checks

**Two vectors have equal allocators. Do they share memory?**

No. Allocator equality means their allocators are interchangeable. Compare
their `data()` pointers to ask whether their non-empty element storage starts
at the same address.

**Two vectors have the same elements. Are their allocators equal?**

Not necessarily. `vector::operator==` compares elements; it does not compare
allocators.

**Will move assignment always be constant time?**

No. It can transfer storage when allocator propagation permits it or the
allocators compare equal. With unequal, non-propagating allocators, elements
must be moved into destination-compatible storage.

**Does `clear()` return the vector's memory to the allocator?**

It destroys the elements, but normally retains the capacity. The vector
releases its allocation when it is destroyed or when a later operation
replaces that storage.

**Can I swap vectors with different stateful allocators?**

Only if the allocator propagation/equality rules make the swap valid. With
non-propagating unequal allocators, standard container `swap` has an unmet
precondition.

**Does allocating memory construct objects?**

No. Allocation obtains storage; construction begins object lifetimes.
Destruction ends object lifetimes; deallocation releases storage.

## 10. A checklist for allocator questions

When reasoning about a container operation, ask:

1. Which allocator/resource owns the current storage?
2. Are there live objects in that storage, and how many?
3. Does this operation allocate, construct, destroy, or deallocate?
4. Can storage be transferred under the propagation and equality rules?
5. Who owns the resource, and does it outlive every user?
6. What happens when capacity or the resource's memory budget is exhausted?

These questions are more reliable than memorizing that a particular
operation "always steals" or "always allocates."
