#ifndef MERKLE_HPP
#define MERKLE_HPP

#include <caravel.h>

#define ERROR_TREE_FULL     ERROR_CUSTOM(10)
#define ERROR_INVALID_PROOF ERROR_CUSTOM(11)
#define ERROR_INVALID_DEPTH ERROR_CUSTOM(12)

namespace merkle {
    constexpr uint32_t MAX_DEPTH = 20;

    struct Hash {
        uint8_t bytes[32];

        static const Hash &at(const uint8_t *p) 
        {
            return *reinterpret_cast<const Hash *>(p);
        }

        static Hash pair(const Hash &left, const Hash &right) 
        {
            const SignerSeed parts[] = {
                {.addr = left.bytes, .len = 32},
                {.addr = right.bytes, .len = 32},
            };

            Hash out;
            sol_sha256(parts, 2, out.bytes);

            return out;
        }

        bool operator==(const Hash &other) const 
        {
            return pubkey_eq(
                reinterpret_cast<const Pubkey *>(bytes),
                reinterpret_cast<const Pubkey *>(other.bytes)
            );
        }
    };

    static_assert(sizeof(Hash) == 32 && alignof(Hash) == 1);

    STATE(TreeHeader)
    struct __attribute__((packed)) TreeHeader {
        uint32_t max_depth;
        uint32_t next_index;
        uint8_t bump;
        Pubkey authority;
        uint8_t root[32];
    };

    class Tree {
    public:
        explicit Tree(uint8_t *data)
            : header_(*reinterpret_cast<TreeHeader *>(data)) {}

        static constexpr uint64_t size(uint32_t depth) 
        {
            return sizeof(TreeHeader) + uint64_t{depth} * 2 * sizeof(Hash);
        }

        TreeHeader &header() const 
        {
            return header_;
        }

        Hash &root() const 
        {
            return *reinterpret_cast<Hash *>(header_.root);
        }

        void init(uint32_t depth, uint8_t bump, const Pubkey &authority);

        uint64_t append(const Hash &leaf);

        bool verify(
            const Hash &leaf, uint32_t index, const Hash *proof, uint64_t len
        ) const;

    private:
        Hash *filled() const 
        {
            return reinterpret_cast<Hash *>(&header_ + 1);
        }
        Hash *zeros() const 
        {
            return filled() + header_.max_depth;
        }

        TreeHeader &header_;
    };
} // namespace merkle

#endif /* MERKLE_HPP */
