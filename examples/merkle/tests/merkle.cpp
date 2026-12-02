/*
 * The Merkle tree program against a reference tree built on the host. Tests
 * are C++ too, so they can use the standard library; the program can't.
 */
#include <caravel/test.h>

#include <algorithm>
#include <string>
#include <vector>

#include "../src/instructions.hpp"
#include "sha256.hpp"

using Node = Digest;

static Node pair(const Node &left, const Node &right) {
    return Sha256()
        .update(left.data(), left.size())
        .update(right.data(), right.size())
        .digest();
}

static Node leaf(int n) {
    return Sha256().update("leaf_" + std::to_string(n)).digest();
}

/** every leaf kept, so it can build proofs */
template <uint32_t Depth> class ReferenceTree {
  public:
    void append(const Node &leaf) {
        leaves_.push_back(leaf);
    }

    Node root() const {
        return layer(Depth)[0];
    }

    std::array<Node, Depth> proof(size_t index) const {
        std::array<Node, Depth> siblings;
        for (uint32_t level = 0; level < Depth; level++, index >>= 1)
            siblings[level] = layer(level)[index ^ 1];
        return siblings;
    }

  private:
    std::vector<Node> layer(uint32_t level) const {
        std::vector<Node> nodes(size_t{1} << Depth, Node{});
        std::copy(leaves_.begin(), leaves_.end(), nodes.begin());
        for (uint32_t l = 0; l < level; l++) {
            for (size_t i = 0; i < nodes.size() / 2; i++)
                nodes[i] = pair(nodes[2 * i], nodes[2 * i + 1]);
            nodes.resize(nodes.size() / 2);
        }
        return nodes;
    }

    std::vector<Node> leaves_;
};

static bool same(const uint8_t (&bytes)[32], const Node &node) {
    return std::equal(node.begin(), node.end(), bytes);
}

static Ix
initialize_ix(const Keypair &authority, const Pubkey &tree, uint32_t depth) {
    uint8_t bump;
    FIND_PDA(
        &PROGRAM_ID, &bump, SEED_STR("merkle"), SEED_PUBKEY(&authority.pubkey)
    );
    Ix ix = MAKE_IX(
        initialize, .authority = authority.pubkey, .tree = tree,
        .system_program = SYSTEM_PROGRAM_ID
    );
    IX_ARGS(&ix, initialize, .max_depth = depth, .bump = bump);
    return ix;
}

static Ix
append_ix(const Keypair &authority, const Pubkey &tree, const Node &leaf) {
    Ix ix = MAKE_IX(append, .tree = tree, .authority = authority.pubkey);
    append_args_t args;
    std::copy(leaf.begin(), leaf.end(), args.leaf);
    ix_data(&ix, &args, sizeof args);
    return ix;
}

template <size_t N>
static Ix verify_ix(
    const Pubkey &tree,
    const Node &leaf,
    uint32_t index,
    const std::array<Node, N> &proof
) {
    Ix ix = MAKE_IX(verify, .tree = tree);
    verify_args_t args;
    std::copy(leaf.begin(), leaf.end(), args.leaf);
    args.index = index;
    ix_data(&ix, &args, sizeof args);
    for (const Node &sibling : proof) ix_data(&ix, sibling.data(), 32);
    return ix;
}

static Pubkey tree_of(const Keypair &authority) {
    return FIND_PDA(
        &PROGRAM_ID, NULL, SEED_STR("merkle"), SEED_PUBKEY(&authority.pubkey)
    );
}

constexpr uint32_t DEPTH = 3;

static Keypair authority;
static Pubkey tree;
static ReferenceTree<DEPTH> reference;

SETUP {
    authority = keypair(1);
    tree      = tree_of(authority);
    svm_airdrop(svm, &authority.pubkey, SOL(10));
}

TEST(initializes_a_tree) {
    Ix ix      = initialize_ix(authority, tree, DEPTH);
    TxResult r = SEND(svm, ix, &authority);
    ASSERT_OK(r);
    report_cu("initialize", r);

    auto header = READ_ACCOUNT(svm, &tree, merkle::TreeHeader);
    ASSERT_EQ(header.max_depth, DEPTH);
    ASSERT_EQ(header.next_index, 0);
    ASSERT_KEY_EQ(&header.authority, &authority.pubkey);
    ASSERT(same(header.root, reference.root()));
    ASSERT_EQ(
        svm_lamports(svm, &tree),
        svm_rent_exempt(svm, merkle::Tree::size(DEPTH))
    );
}

TEST(appends_a_leaf) {
    reference.append(leaf(0));
    Ix ix      = append_ix(authority, tree, leaf(0));
    TxResult r = SEND(svm, ix, &authority);
    ASSERT_OK(r);
    report_cu("append", r);

    auto header = READ_ACCOUNT(svm, &tree, merkle::TreeHeader);
    ASSERT_EQ(header.next_index, 1);
    ASSERT(same(header.root, reference.root()));
}

TEST(appends_more_leaves) {
    for (int i = 1; i < 5; i++) {
        reference.append(leaf(i));
        Ix ix = append_ix(authority, tree, leaf(i));
        ASSERT_OK(SEND(svm, ix, &authority));

        auto header = READ_ACCOUNT(svm, &tree, merkle::TreeHeader);
        ASSERT_EQ(header.next_index, (uint32_t)i + 1);
        ASSERT(same(header.root, reference.root()));
    }
}

TEST(verifies_a_proof) {
    Ix ix      = verify_ix(tree, leaf(2), 2, reference.proof(2));
    TxResult r = SEND(svm, ix, &authority);
    ASSERT_OK(r);
    report_cu("verify", r);
}

TEST(rejects_a_proof_with_a_wrong_sibling) {
    auto proof = reference.proof(0);
    proof[0].fill(0xff);
    Ix ix = verify_ix(tree, leaf(0), 0, proof);
    ASSERT_ERR(SEND(svm, ix, &authority), ERROR_INVALID_PROOF);
}

TEST(rejects_a_proof_for_another_index) {
    Ix ix = verify_ix(tree, leaf(2), 3, reference.proof(2));
    ASSERT_ERR(SEND(svm, ix, &authority), ERROR_INVALID_PROOF);
}

TEST(rejects_a_short_proof) {
    auto full = reference.proof(2);
    std::array<Node, DEPTH - 1> proof;
    std::copy_n(full.begin(), proof.size(), proof.begin());
    Ix ix = verify_ix(tree, leaf(2), 2, proof);
    ASSERT_ERR(SEND(svm, ix, &authority), ERROR_INVALID_PROOF);
}

TEST(rejects_an_append_from_another_authority) {
    Keypair other = keypair(2);
    svm_airdrop(svm, &other.pubkey, SOL(1));
    Ix ix = append_ix(other, tree, leaf(99));
    ASSERT_ERR(SEND(svm, ix, &other), ERROR_INVALID_ARGUMENT);
}

TEST(rejects_an_append_to_a_full_tree) {
    Keypair owner = keypair(3);
    Pubkey small  = tree_of(owner);
    svm_airdrop(svm, &owner.pubkey, SOL(10));
    Ix init = initialize_ix(owner, small, 2);
    ASSERT_OK(SEND(svm, init, &owner));

    for (int i = 0; i < 4; i++) {
        Ix ix = append_ix(owner, small, leaf(100 + i));
        ASSERT_OK(SEND(svm, ix, &owner));
    }
    Ix ix = append_ix(owner, small, leaf(104));
    ASSERT_ERR(SEND(svm, ix, &owner), ERROR_TREE_FULL);
}

TEST(rejects_an_invalid_depth) {
    Keypair owner = keypair(4);
    svm_airdrop(svm, &owner.pubkey, SOL(10));
    for (uint32_t depth : {0u, merkle::MAX_DEPTH + 1}) {
        Ix ix = initialize_ix(owner, tree_of(owner), depth);
        ASSERT_ERR(SEND(svm, ix, &owner), ERROR_INVALID_DEPTH);
    }
}

TEST(rejects_a_tree_at_another_address) {
    Keypair owner = keypair(5);
    svm_airdrop(svm, &owner.pubkey, SOL(10));
    Ix ix = initialize_ix(owner, tree_of(authority), DEPTH);
    ASSERT_ERR(SEND(svm, ix, &owner), ERROR_INVALID_PDA);
}
