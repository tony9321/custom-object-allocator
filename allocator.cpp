Custom Object allocator 
#pragma once

#include <concepts>
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>


template <typename ObjectT>
class ObjectPool final {
private:
    struct Node final {
        alignas(ObjectT) unsigned char storage[sizeof(ObjectT)];
        Node* next;
    };

    struct Batch final {
        std::size_t size;
        Node* nodes;
        Batch* next;
    };

public:
    explicit ObjectPool() noexcept : ObjectPool{1} {}

    explicit ObjectPool(std::size_t preallocations) noexcept
        : batches_{nullptr}, unallocatedNodes_{nullptr}, capacity_{0}, allocated_{0} {
        allocateBatch(preallocations);
    }

    ~ObjectPool() noexcept {
        Batch* cur = batches_;
        while (cur) {
            Batch* nxt = cur->next;
            delete[] cur->nodes;
            delete cur;
            cur = nxt;
        }
    }

    ObjectPool(ObjectPool&& rhs) noexcept
        : batches_{rhs.batches_},
          unallocatedNodes_{rhs.unallocatedNodes_},
          capacity_{rhs.capacity_},
          allocated_{rhs.allocated_} {
        rhs.batches_ = nullptr;
        rhs.unallocatedNodes_ = nullptr;
        rhs.capacity_ = 0;
        rhs.allocated_ = 0;
    }

    ObjectPool& operator=(ObjectPool&& rhs) noexcept {
        if (this == &rhs) return *this;

        this->~ObjectPool();

        batches_ = rhs.batches_;
        unallocatedNodes_ = rhs.unallocatedNodes_;
        capacity_ = rhs.capacity_;
        allocated_ = rhs.allocated_;

        rhs.batches_ = nullptr;
        rhs.unallocatedNodes_ = nullptr;
        rhs.capacity_ = 0;
        rhs.allocated_ = 0;

        return *this;
    }

    ObjectPool(const ObjectPool&) = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;

    template <typename... ArgTs>
        requires std::constructible_from<ObjectT, ArgTs...>
    ObjectT& alloc(ArgTs&&... args)
        noexcept(std::is_nothrow_constructible_v<ObjectT, ArgTs...>) {
        Node& n = getNode();
        ObjectT* obj = std::construct_at(reinterpret_cast<ObjectT*>(n.storage),
                                         std::forward<ArgTs>(args)...);
        ++allocated_;
        return *obj;
    }

    void free(ObjectT& object) noexcept(std::is_nothrow_destructible_v<ObjectT>) {
        std::destroy_at(std::addressof(object));
        Node* n = reinterpret_cast<Node*>(std::addressof(object));
        n->next = unallocatedNodes_;
        unallocatedNodes_ = n;
        --allocated_;
    }

    std::size_t numAllocated() const noexcept { return allocated_; }

    std::size_t capacity() const noexcept { return capacity_; }

private:
    Node& getNode() noexcept {
        if (!unallocatedNodes_) {
            allocateBatch(capacity_);
        }
        Node& n = *unallocatedNodes_;
        unallocatedNodes_ = n.next;
        return n;
    }

    void allocateBatch(std::size_t batchSize) noexcept {
        Batch* b = new Batch{batchSize, new Node[batchSize], batches_};
        batches_ = b;

        for (std::size_t i = 0; i < batchSize; ++i) {
            b->nodes[i].next = unallocatedNodes_;
            unallocatedNodes_ = &b->nodes[i];
        }

        capacity_ += batchSize;
    }

    Batch* batches_;
    Node* unallocatedNodes_;
    std::size_t capacity_;
    std::size_t allocated_;
};

