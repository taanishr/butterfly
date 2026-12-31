#include "allocator.hpp"
#include <bit>
#include <concepts>
#include <cstddef>
#include <limits>

namespace Allocator {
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
            // allocate a new mtl buffer
            // if mtl buffer allocation fails, then return 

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
        if (size == 0 || size % A != 0 || size > LAST_FL_SIZE + (LAST_FL_SIZE - 1)) {
            return std::unexpected(ChunkError::InvalidChunkSize);
        }

        auto buffer = ops.create(size);
        if (!buffer) {
            return std::unexpected(ChunkError::BufferCreationFailed);
        }

        Block* block = nullptr;
        try {
            block = blocks.new_object<Block>();
            chunks.push_back(std::move(buffer));
        } catch (const std::bad_alloc&) {
            if (block) {
                blocks.delete_object(block);
            }
            return std::unexpected(ChunkError::MetadataAllocationFailed);
        }

        block->chunk_index = chunks.size() - 1;
        block->offset = 0;
        block->size = size;

        auto [fl, sl] = mapping_insert(size);
        insert_block(block, fl, sl);

        return block;
    }
}