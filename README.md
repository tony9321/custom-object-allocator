# Custom Object Allocator

A minimal, high-performance, batch-based object pool allocator implemented in C++20.

This allocator reduces heap allocations by preallocating memory in batches and recycling objects through a free list. It is designed for low-latency and high-throughput systems where allocation overhead and memory fragmentation must be minimized.

---

## Overview

`ObjectPool<T>` provides:

- Batch-based memory preallocation  
- O(1) allocation and deallocation  
- In-place construction using placement new  
- Explicit destruction using `std::destroy_at`  
- Automatic geometric growth  
- Move-only semantics  
- Alignment-safe storage  

Objects are constructed directly into aligned raw storage and returned by reference.

---

## Design

### Memory Layout

Each batch contains:

- A dynamically allocated array of `Node`
- A pointer to the next batch (for cleanup)
- A singly linked free list of available nodes

Each node stores aligned raw memory:

```cpp
struct Node {
    alignas(ObjectT) unsigned char storage[sizeof(ObjectT)];
    Node* next;
};
```

Objects are constructed in-place:

```cpp
std::construct_at(reinterpret_cast<ObjectT*>(storage), args...);
```

Objects are destroyed explicitly:

```cpp
std::destroy_at(std::addressof(object));
```

---

## Usage

### Basic Example

```cpp
#include "ObjectPool.hpp"

struct Foo {
    int x;
    Foo(int v) : x(v) {}
};

int main() {
    ObjectPool<Foo> pool(16);

    Foo& f = pool.alloc(42);
    pool.free(f);
}
```

---

## API

### Constructor

```cpp
explicit ObjectPool(std::size_t preallocations = 1);
```

Preallocates an initial batch of nodes.

---

### Allocation

```cpp
template <typename... Args>
ObjectT& alloc(Args&&... args);
```

- Constructs object in-place  
- Expands pool automatically if exhausted  
- Time complexity: O(1)  

---

### Deallocation

```cpp
void free(ObjectT& object);
```

- Calls destructor  
- Returns node to free list  
- Time complexity: O(1)  

---

### Introspection

```cpp
std::size_t numAllocated() const noexcept;
std::size_t capacity() const noexcept;
```

---

## Characteristics

| Property         | Value |
|------------------|--------|
| Allocation       | O(1) |
| Deallocation     | O(1) |
| Growth           | Geometric (batch-based) |
| Thread Safe      | No |
| Copyable         | No |
| Movable          | Yes |
| Alignment Safe   | Yes |

---

## Growth Strategy

When no free nodes remain:

```cpp
allocateBatch(capacity_);
```

Capacity increases geometrically, reducing future allocation overhead.

---

## When To Use

- Low-latency systems  
- High-frequency object churn  
- Matching engines  
- Game engines  
- Real-time systems  

Avoid when:

- Thread safety is required  
- Objects require polymorphic deletion  
- External lifetime management is necessary  

---

## Requirements

- C++20  
- `<concepts>`  
- `<memory>`  
- `<type_traits>`  

---

## Safety Notes

- Not thread-safe  
- `free()` must only be called on objects allocated from this pool  
- Double-free results in undefined behavior  
- All allocated objects must be freed before pool destruction  
