#pragma once

#include <concepts>
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

template <typename ObjectT>
class ObjectPool final
{
private:
    struct Node final
    {
        alignas(ObjectT) unsigned char storage[sizeof(ObjectT)];
        Node *next;
    };

    struct Batch final
    {
        std::size_t size;
        Node *nodes;
        Batch *next;
    };

public:
    explicit ObjectPool() noexcept
        : ObjectPool{1}
    {}

    explicit ObjectPool(std::size_t preallocations) noexcept
        : batches_{nullptr},
          unallocatedNodes_{nullptr}, capacity_{0}, allocated_{0}
    {
        initialize(*this, preallocations);
    }

    ~ObjectPool() noexcept {
        Batch * cur=batches_;
        while(cur)
        {
            Batch* nxt=cur->next;
            delete[] cur->nodes;
            delete cur;
            cur=nxt;
        }
    }


    ObjectPool(ObjectPool &&rhs) noexcept : batches_{std::exchange(rhs.batches_, nullptr)}, unallocatedNodes_{std::exchange(rhs.unallocatedNodes_, nullptr)}, capacity_{std::exchange(rhs.capacity_, 0)}, allocated_{std::exchange(rhs.allocated_, 0)}
    {
        initialize(rhs, 1);
    }
    

    ObjectPool &operator=(ObjectPool &&rhs) noexcept
    {

        ObjectPool tmp(std::move(rhs));
        using std::swap;
        swap(batches_, tmp.batches_);
        swap(batches_, tmp.batches_);
        swap(batches_, tmp.batches_);
        swap(batches_, tmp.batches_);
        return *this;
    }

    ObjectPool(const ObjectPool&)=delete;
    ObjectPool& operator=(const ObjectPool&) = delete;

    template <typename... ArgTs>
        requires std::constructible_from<ObjectT, ArgTs...>
    ObjectT &alloc(ArgTs &&...args)
    noexcept(std::is_nothrow_constructible_v<ObjectT, ArgTs...>) {
        Node &node [this]() noexcept -> Node& {
            if (unallocatedNodes_ == nullptr) {
                return allocateBatch(capacity_);
            }
            else {
                Node &nextNode = *unallocatedNodes_;
                unallocatedNodes_ = nextNode.next;
                return nextNode;
            };
        }();
        allocated_++;
        node.next = nullptr;
        return *new (node.storage) ObjectT(std::forward<ArgTs>(args)...);
    }

    void free(ObjectT &object)
    noexcept(std::is_nothrow_destructible_v<ObjectT>) {
        std::destroy_at(std::addressof(object));
        Node *node = reinterpret_cast<Node *>(std::addressof(object));
        node->next = unallocatedNodes_;
        unallocatedNodes_ = node;
        allocated_--;
    }

    std::size_t numAllocated() const noexcept {
        // this still needs to be implemented
        // should be straightforward
        // ran out of time
        // good luck!
        return allocated_;
    }

    std::size_t capacity() const noexcept {
        return capacity_;
    }

private:
    Node &allocateBatch(std::size_t batchSize) noexcept {
        Batch *batch = new Batch{.size = capacity_, .nodes = new Node[batchSize], .next = nullptr};
        batches_ = batch;
        capacity_ += batchSize;

        for (std::size_t idx = 0; idx < batchSize; ++idx) {
            batch->nodes[idx].next = unallocatedNodes_;
            unallocatedNodes_ = &batch->nodes[idx];
        }
        return batch->nodes[0];
    }
    
    static void initialize(ObjectPool &pool, std::size_t preallocations) noexcept {
        Node &firstAvailable = pool.allocateBatch(preallocations);
        firstAvailable.next = pool.unallocatedNodes_;
        pool.unallocatedNodes_ = &firstAvailable;
    }


    Batch *batches_;
    Node *unallocatedNodes_;
    std::size_t capacity_;
    std::size_t allocated_;
};

} 

