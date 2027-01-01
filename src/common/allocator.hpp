#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <memory_resource>
#include <span>
#include <utility>
#include <vector>

namespace Allocator {
    using size_type = std::size_t;
    using bitmap_type = std::uint64_t;

    template <typename T>
    struct BufferOps;

    // Block struct; instead of info being kept at the bounds of an alloc, the metadata is kept in this struct
    // this is a limitation of the cpu/gpu mem split
    struct Block {
        std::size_t chunk_index;
        size_type offset;
        size_type size;
        unsigned int free : 1; // alloc flag

        Block* next_phys;
        Block* prev_phys;

        Block* next_free;
        Block* prev_free;
    };

    template <typename T, typename Allocator>
    struct Allocation {
        auto data() const -> std::span<std::byte> {
            if (!block) {
                return {};
            }
            return BufferOps<T>::contents(buffer).subspan(block->offset, block->size);
        }

        auto get() const -> T* {
            return buffer;
        }

        auto offset() const -> size_type {
            return block ? block->offset : 0;
        }

        auto capacity() const -> size_type {
            return block ? block->size : 0;
        }

        Allocation(const Allocation&) = delete;
        Allocation& operator=(const Allocation&) = delete;

        Allocation(Allocation&& other) noexcept:
            buffer{std::exchange(other.buffer, nullptr)},
            block{std::exchange(other.block, nullptr)}
        {}

        Allocation& operator=(Allocation&& other) noexcept {
            if (this != &other) {
                buffer = std::exchange(other.buffer, nullptr);
                block = std::exchange(other.block, nullptr);
            }
            return *this;
        }
    private:
        friend Allocator;
        Allocation(T* buf, Block* bl):
            buffer{buf}, block{bl}
        {};

        T* buffer;
        Block* block;
    };

    /*
    An implementation of TLSF
    https://www.wide-dot.com/tlsf/paper/spe_2008.pdf
    */
    template <typename T, size_type N, size_type M, size_type A, size_type MinRemainder = A>
    struct TLSFAllocator {
        static_assert(N > 0, "N must be not be 0");
        static_assert(std::has_single_bit(M), "M must be a non-zero power of two");
        static_assert(std::has_single_bit(A), "A must be a non-zero power of two");
        static_assert(MinRemainder >= A, "MinRemainder must be at least A");

        struct Options {
            size_type chunk_size;
        };

        TLSFAllocator(BufferOps<T> ops, Options options):
            ops{std::move(ops)}, options{options}
        {
            add_chunk(options.chunk_size).value();
        }

        enum class MallocError {
            RequestTooLarge,
            OutOfMemory
        };
        enum class ChunkError {
            BufferCreationFailed,
            MetadataAllocationFailed,
            InvalidChunkSize
        };
        auto malloc(size_type size) -> std::expected<Allocation<T, TLSFAllocator>, MallocError>;
        void free(Allocation<T, TLSFAllocator> alloc); // doesnt take by rvalue ref bc nothing in here forces the move
    private:
        static constexpr std::size_t BITMAP_WIDTH = std::numeric_limits<bitmap_type>::digits;
        static constexpr std::size_t J = std::bit_width(M) - 1;
        static constexpr size_type SMALL_BLOCK_THRESHOLD = M * A; // A = byte alignment
        static constexpr size_type LAST_FL_SIZE = size_type{1} << (N - 1);
        static constexpr size_type MAX_REQUEST = LAST_FL_SIZE + (M - 1) * (LAST_FL_SIZE / M);

        static_assert(N <= BITMAP_WIDTH, "N exceeds first-level bitmap capacity");
        static_assert(M <= BITMAP_WIDTH, "M exceeds first-level bitmap capacity");
        static_assert(A <= LAST_FL_SIZE / M, "Alignment exceeds the final subdivision width");
            
        BufferOps<T> ops;
        Options options;
        std::vector<typename BufferOps<T>::owner_type> chunks{};
        
        // blocks (metadata only) are created on the cpu via this allocator
        std::pmr::unsynchronized_pool_resource pool;
        std::pmr::polymorphic_allocator<Block> blocks{&pool};

        // first and second list bitmaps
        bitmap_type fl_bitmap{};
        std::array<bitmap_type, N> sl_bitmaps{};

        // free lists
        std::array<std::array<Block*, M>, N> free_lists{};

        // returns {fl, sl} 
        auto mapping_insert(size_type r) -> std::pair<std::size_t, std::size_t>; // exact size; used by free ops
        auto mapping_search(size_type& r) -> std::pair<std::size_t, std::size_t>; // size rounded up; used by alloc ops. modifies taken in size

        auto insert_block(Block* block, std::size_t fl, std::size_t sl) -> void;
        auto remove_block(Block* block, std::size_t fl, std::size_t sl) -> void;
        auto split(Block* block, size_type size) -> Block*; // returns the remaining block; the original block gets siphoned

        auto merge(Block* block_1, Block* block_2) -> Block*;
        auto merge_prev(Block* block) -> Block*;
        auto merge_next(Block* block) -> Block*;

        auto find_suitable_block(std::size_t fl, std::size_t sl) -> Block*;
        auto add_chunk(size_type size) -> std::expected<Block*, ChunkError>;
        static auto to_malloc_error(ChunkError error) -> MallocError;
    };

    // find first (bit) set, 0 indexed (unlike real ffs impls)
    template <std::unsigned_integral U>
    constexpr std::size_t ffs(U n) {
        return n ? std::countr_zero(n) : 0;
    }


    // find last (bit) set, 0 indexed (unlike real fls impls)
    template <std::unsigned_integral U>
    constexpr std::size_t fls(U n) {
        return std::bit_width(n) - 1;
    }


    template <typename T, size_type N, size_type M, size_type A, size_type MinRemainder>
    auto TLSFAllocator<T,N,M,A,MinRemainder>::malloc(size_type size) -> std::expected<Allocation<T, TLSFAllocator>, MallocError> {
        if (size > MAX_REQUEST) {
            return std::unexpected(MallocError::RequestTooLarge);
        }

        // align size to M byte boundary
        size = (size + (A - 1)) & ~(A - 1);

        auto [fl, sl] = mapping_search(size);
        Block* free_block = nullptr;
        auto maybe_free_block = find_suitable_block(fl, sl);
        if (!maybe_free_block) {
            auto new_block = add_chunk(std::max(size, options.chunk_size));
            if (!new_block) {
                return std::unexpected(to_malloc_error(new_block.error()));
            }
            free_block = *new_block;
        }else {
            free_block = maybe_free_block;
        }

        auto [actual_fl, actual_sl] = mapping_insert(free_block->size);
        remove_block(free_block, actual_fl, actual_sl);

        if (free_block->size - size >= MinRemainder) {
            Block* remaining_block = nullptr;
            try {
                remaining_block = split(free_block, size);
            } catch (const std::bad_alloc&) {
                insert_block(free_block, actual_fl, actual_sl);
                return std::unexpected(MallocError::OutOfMemory);
            }
            auto [remaining_fl, remaining_sl] = mapping_insert(remaining_block->size);
            insert_block(remaining_block, remaining_fl, remaining_sl);
        }

        return Allocation<T, TLSFAllocator>{chunks[free_block->chunk_index].get(), free_block};
    }

    template <typename T, size_type N, size_type M, size_type A, size_type MinRemainder>
    auto TLSFAllocator<T,N,M,A,MinRemainder>::free(Allocation<T, TLSFAllocator> alloc) -> void {
        auto merged_block = merge_prev(alloc.block);
        merged_block = merge_next(merged_block);

        // free chunks if they're empty
        if (!merged_block->prev_phys && !merged_block->next_phys && merged_block->chunk_index != 0) {
            chunks[merged_block->chunk_index] = {};
            blocks.delete_object(merged_block);
            return;
        }

        auto [fl, sl] = mapping_insert(merged_block->size);
        insert_block(merged_block, fl, sl);
    }

    template <typename T, size_type N, size_type M, size_type A, size_type MinRemainder>
    auto TLSFAllocator<T,N,M,A,MinRemainder>::mapping_insert(size_type r) -> std::pair<std::size_t, std::size_t> {
        if (r < SMALL_BLOCK_THRESHOLD) {
            return {0, r / A};
        }
        auto fl = fls(r);
        // equiv to (r - 2^fl) / 2^(fl - J).
        // numerator removes the base of the range, denom is the width of each subdiv
        auto sl = (r >> (fl - J)) - (size_type{1} << J);
        return {fl, sl};
    }
    
    template <typename T, size_type N, size_type M, size_type A, size_type MinRemainder>
    auto TLSFAllocator<T,N,M,A,MinRemainder>::mapping_search(size_type& r) -> std::pair<std::size_t, std::size_t> {
        if (r < SMALL_BLOCK_THRESHOLD) {            
            return {0, r / A};
        }
        // round up to start of subdivision
        auto sdw = (size_type{1} << (fls(r) - J));
        r = ((r + sdw - 1) / sdw) * sdw;
        auto fl = fls(r);
        auto sl = (r >> (fl - J)) - (size_type{1} << J);
        return {fl, sl};
    }

    template <typename T, size_type N, size_type M, size_type A, size_type MinRemainder>
    auto TLSFAllocator<T,N,M,A,MinRemainder>::insert_block(Block* block, std::size_t fl, std::size_t sl) -> void {
        auto& head = free_lists[fl][sl];

        block->prev_free = nullptr;
        block->next_free = head;
        block->free = true;

        if (head) {
            head->prev_free = block;
        }

        head = block;

        fl_bitmap |= bitmap_type{1} << fl;
        sl_bitmaps[fl] |= bitmap_type{1} << sl;
    }

    template <typename T, size_type N, size_type M, size_type A, size_type MinRemainder>
    auto TLSFAllocator<T,N,M,A,MinRemainder>::remove_block(Block* block, std::size_t fl, std::size_t sl) -> void {
        if (!block->prev_free && !block->next_free) {
            free_lists[fl][sl] = nullptr;
            sl_bitmaps[fl] &= ~(bitmap_type{1} << sl);
            if (sl_bitmaps[fl] == 0) {
                fl_bitmap &= ~(bitmap_type{1} << fl);
            }
        }else {
            auto prev_block = block->prev_free;
            if (prev_block) {
                prev_block->next_free = block->next_free;
            }

            auto next_block = block->next_free;
            if (next_block) {
                next_block->prev_free = prev_block;
            }

            // update head if block was head
            if (!prev_block) {
                free_lists[fl][sl] = next_block;
            }
        }

        block->prev_free = nullptr;
        block->next_free = nullptr;
        block->free = false;
    }

    template <typename T, size_type N, size_type M, size_type A, size_type MinRemainder>
    auto TLSFAllocator<T,N,M,A,MinRemainder>::split(Block* block, size_type size) -> Block* {
        // create new block
        auto new_block =blocks.new_object<Block>();
        new_block->size = block->size - size;
        new_block->chunk_index = block->chunk_index;
        new_block->offset = block->offset + size;
        new_block->free = true;
        new_block->prev_phys = block;

        auto next_block = block->next_phys;
        if (next_block) {
            next_block->prev_phys = new_block;
            new_block->next_phys = next_block;
        }

        // update old block metadata
        block->size = size;
        block->next_phys = new_block;

        return new_block;
    }


    template <typename T, size_type N, size_type M, size_type A, size_type MinRemainder>
    auto TLSFAllocator<T,N,M,A,MinRemainder>::merge(Block* block_1, Block* block_2) -> Block* {
        block_1->size = block_1->size + block_2->size;
        block_1->next_phys = block_2->next_phys;
        if (block_2->next_phys) {
            block_2->next_phys->prev_phys = block_1;
        }
        blocks.delete_object(block_2);
        return block_1;
    }
    
    template <typename T, size_type N, size_type M, size_type A, size_type MinRemainder>
    auto TLSFAllocator<T,N,M,A,MinRemainder>::merge_prev(Block* block) -> Block* {
        auto new_block = block;
        auto prev_block = block->prev_phys;
        if (prev_block && prev_block->free) {
            auto [fl, sl] = mapping_insert(prev_block->size);
            remove_block(prev_block, fl, sl);
            new_block = merge(prev_block, block);
        }
        return new_block;
    }

    template <typename T, size_type N, size_type M, size_type A, size_type MinRemainder>
    auto TLSFAllocator<T,N,M,A,MinRemainder>::merge_next(Block* block) -> Block* {
        auto new_block = block;
        auto next_block = block->next_phys;
        if (next_block && next_block->free) {
            auto [fl,sl] = mapping_insert(next_block->size);
            remove_block(next_block, fl, sl);
            new_block = merge(block, next_block);
        }
        return new_block;
    }

    template <typename T, size_type N, size_type M, size_type A, size_type MinRemainder>
    auto TLSFAllocator<T,N,M,A,MinRemainder>::find_suitable_block(std::size_t fl, std::size_t sl) -> Block* {
        std::size_t non_empty_fl = 0;
        std::size_t non_empty_sl = 0;

        auto tmp_sl_bitmap = sl_bitmaps[fl] & (std::numeric_limits<bitmap_type>::max() << sl);
        if (tmp_sl_bitmap != 0) {
            non_empty_sl = ffs(tmp_sl_bitmap);
            non_empty_fl = fl;
        }else {
            if (fl == N - 1) {
                return nullptr;
            }

            auto tmp_fl_bitmap = fl_bitmap & (std::numeric_limits<bitmap_type>::max() << (fl + 1));

            if (tmp_fl_bitmap == 0) {
                return nullptr;
            }

            non_empty_fl = ffs(tmp_fl_bitmap);
            non_empty_sl = ffs(sl_bitmaps[non_empty_fl]);
        }
        return free_lists[non_empty_fl][non_empty_sl];
    }

    template <typename T, size_type N, size_type M, size_type A, size_type MinRemainder>
    auto TLSFAllocator<T,N,M,A,MinRemainder>::add_chunk(size_type size) -> std::expected<Block*, ChunkError> {
        if (size == 0 || size % A != 0 || size > LAST_FL_SIZE + (LAST_FL_SIZE - 1) || size > ops.max_size()) {
            return std::unexpected(ChunkError::InvalidChunkSize);
        }

        auto buffer = ops.create(size);
        if (!buffer) {
            return std::unexpected(ChunkError::BufferCreationFailed);
        }

        // search for first available chunk slot, or push one if all slots have a valid chunk
        auto slot = std::ranges::find_if(chunks, [](const auto& chunk) { return !chunk; });
        const auto chunk_index = static_cast<std::size_t>(slot - chunks.begin());

        Block* block = nullptr;
        try {
            block = blocks.new_object<Block>();
            if (slot != chunks.end()) {
                *slot = std::move(buffer);
            } else {
                chunks.push_back(std::move(buffer));
            }
        } catch (const std::bad_alloc&) {
            if (block) {
                blocks.delete_object(block);
            }
            return std::unexpected(ChunkError::MetadataAllocationFailed);
        }

        block->chunk_index = chunk_index;
        block->offset = 0;
        block->size = size;

        auto [fl, sl] = mapping_insert(size);
        insert_block(block, fl, sl);

        return block;
    }

    template <typename T, size_type N, size_type M, size_type A, size_type MinRemainder>
    auto TLSFAllocator<T,N,M,A,MinRemainder>::to_malloc_error(ChunkError error) -> MallocError {
        switch (error) {
            case ChunkError::BufferCreationFailed:
            case ChunkError::MetadataAllocationFailed:
                return MallocError::OutOfMemory;
            case ChunkError::InvalidChunkSize:
                return MallocError::RequestTooLarge;
        }
        std::unreachable();
    }
}
