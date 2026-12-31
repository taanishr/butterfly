
#include <span>
#include <bit>
#include <cstddef>
#include <expected>
#include <memory_resource>
#include <utility>
#include <vector>

namespace Allocator {
    // Block struct; instead of info being kept at the bounds of an alloc, the metadata is kept in this struct
    // this is a limitation of the cpu/gpu mem split
    struct Block {
        size_t chunk_index;
        size_t offset;
        size_t size;
        unsigned int free : 1; // alloc flag

        Block* next_phys;
        Block* prev_phys;

        Block* next_free;
        Block* prev_free;
    };

    template <typename T, typename Allocator>
    struct Allocation {
        auto data() const -> std::span<std::byte>;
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
    template <typename T, size_t N, size_t M, size_t A>
    struct TLSFAllocator {
        static_assert(N > 0, "N must be not be 0");
        static_assert(std::has_single_bit(M), "M must be a non-zero power of two");
        static_assert(std::has_single_bit(A), "A must be a non-zero power of two");
        TLSFAllocator(); // initialize first block (whole space), initial T buffers, and bitmap

        enum class MallocError {
            NoSuitableBlock,
            RequestTooLarge,
            OutOfMemory
        };
        auto malloc(size_t size) -> std::expected<Allocation<T, TLSFAllocator>, MallocError>;
        void free(Allocation<T, TLSFAllocator> alloc); // doesnt take by rvalue ref bc nothing in here forces the move
    private:
        static constexpr size_t BITMAP_WIDTH = std::numeric_limits<size_t>::digits;
        static constexpr size_t SPLIT_SIZE_THRESHOLD = 128; // fixed or paramterized?
        static constexpr size_t J = std::bit_width(M) - 1;
        static constexpr size_t SMALL_BLOCK_THRESHOLD = M * A; // A = byte alignment
        static constexpr size_t LAST_FL_SIZE = size_t{1} << (N - 1);
        static constexpr size_t MAX_REQUEST = LAST_FL_SIZE + (M - 1) * (LAST_FL_SIZE / M);

        static_assert(N <= BITMAP_WIDTH, "N exceeds first-level bitmap capacity");
        static_assert(M <= BITMAP_WIDTH, "M exceeds first-level bitmap capacity");
        static_assert(A <= LAST_FL_SIZE / M, "Alignment exceeds the final subdivision width");
            
        // where the underlying data exists
        std::vector<T*> chunks{}; // chunks, where T is something like an MTL::Buffer. T needs specialization for creating a chunk and freeing it
        
        // blocks (metadata only) are created on the cpu via this allocator
        std::pmr::unsynchronized_pool_resource pool;
        std::pmr::polymorphic_allocator<Block> blocks{&pool};

        // first and second list bitmaps
        size_t fl_bitmap{};
        std::array<size_t, N> sl_bitmaps{};

        // free lists
        std::array<std::array<Block*, M>, N> free_lists{};

        // returns {fl, sl} 
        auto mapping_insert(size_t r) -> std::pair<size_t, size_t>; // exact size; used by free ops
        auto mapping_search(size_t& r) -> std::pair<size_t, size_t>; // size rounded up; used by alloc ops. modifies taken in size

        auto insert_block(Block* block, size_t fl, size_t sl) -> void;
        auto remove_block(Block* block, size_t fl, size_t sl) -> void;
        auto split(Block* block, size_t size) -> Block*; // returns the remaining block; the original block gets siphoned

        auto merge(Block* block_1, Block* block_2) -> Block*;
        auto merge_prev(Block* block) -> Block*;
        auto merge_next(Block* block) -> Block*;


        enum class FSB_Error{
            NoSuitableBlock
        };
        auto find_suitable_block(size_t fl, size_t sl) -> std::expected<Block*, FSB_Error>;
    };
}