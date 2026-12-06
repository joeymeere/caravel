#include "merkle.hpp"

namespace merkle {
    void Tree::init(uint32_t depth, uint8_t bump, const Pubkey &authority) 
    {
        header_.max_depth  = depth;
        header_.next_index = 0;
        header_.bump       = bump;
        header_.authority  = authority;

        Hash *zero = zeros(), *fill = filled();
        zero[0] = Hash{};
        for (uint32_t i = 1; i < depth; i++)
            zero[i] = Hash::pair(zero[i - 1], zero[i - 1]);
        for (uint32_t i = 0; i < depth; i++) fill[i] = zero[i];
        root() = Hash::pair(zero[depth - 1], zero[depth - 1]);
    }

    uint64_t Tree::append(const Hash &leaf) 
    {
        uint32_t depth = header_.max_depth;
        if (UNLIKELY(header_.next_index >= 1u << depth)) return ERROR_TREE_FULL;

        Hash *fill       = filled();
        const Hash *zero = zeros();
        Hash node        = leaf;
        uint32_t index   = header_.next_index;
        for (uint32_t level = 0; level < depth; level++, index >>= 1) {
            if (index & 1) {
                node = Hash::pair(fill[level], node);
            } else {
                fill[level] = node;
                node        = Hash::pair(node, zero[level]);
            }
        }
        root() = node;
        header_.next_index++;
        return SUCCESS;
    }

    bool Tree::verify(
        const Hash &leaf, uint32_t index, const Hash *proof, uint64_t len
    ) const 
    {
        uint32_t depth = header_.max_depth;
        if (len != depth || index >= 1u << depth) return false;

        Hash node = leaf;
        for (uint32_t level = 0; level < depth; level++, index >>= 1)
            node = index & 1 ? Hash::pair(proof[level], node)
                            : Hash::pair(node, proof[level]);
        return node == root();
    }
}
