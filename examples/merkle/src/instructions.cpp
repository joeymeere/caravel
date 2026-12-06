#include "instructions.hpp"

using merkle::Hash;
using merkle::Tree;

static bool is_tree_address(
    const AccountInfo *tree,
    const Pubkey *authority,
    const uint8_t *bump,
    const Pubkey *program_id
) {
    const SignerSeed seeds[] = {
        SEED_STR("merkle"),
        SEED_PUBKEY(authority),
        SEED_U8(bump),
    };
    Pubkey expected;
    derive_address(seeds, 3, program_id, &expected);
    return pubkey_eq(tree->key, &expected);
}

uint64_t initialize(
    initialize_accounts_t *ctx, initialize_args_t *args, Parameters *params
) 
{
    uint32_t depth = args->max_depth;

    if (UNLIKELY(depth == 0 || depth > merkle::MAX_DEPTH))
        return ERROR_INVALID_DEPTH;

    if (UNLIKELY(!is_tree_address(
            ctx->tree, ctx->authority->key, &args->bump, params->program_id
        )))
        return ERROR_INVALID_PDA;

    uint64_t space = Tree::size(depth);

    Rent rent;
    get_rent(&rent);

    SignerSeed seeds[] = {
        SEED_STR("merkle"),
        SEED_PUBKEY(ctx->authority->key),
        SEED_U8(&args->bump),
    };
    SignerSeeds signer = {.seeds = seeds, .len = 3};

    system_create_account_signed(
        ctx->authority, ctx->tree, minimum_balance(&rent, space), space,
        params->program_id, params->accounts, (int)params->accounts_len,
        &signer, 1
    );

    Tree(ctx->tree->data).init(depth, args->bump, *ctx->authority->key);
    
    return SUCCESS;
}

uint64_t append(append_accounts_t *ctx, append_args_t *args, Parameters *params) 
{
    ASSERT_OWNER(ctx->tree, params->program_id);

    Tree tree(ctx->tree->data);
    merkle::TreeHeader &header = tree.header();

    if (UNLIKELY(!pubkey_eq(&header.authority, ctx->authority->key)))
        return ERROR_INVALID_ARGUMENT;

    if (UNLIKELY(!is_tree_address(
            ctx->tree, ctx->authority->key, &header.bump, params->program_id
        )))
        return ERROR_INVALID_PDA;

    return tree.append(Hash::at(args->leaf));
}

uint64_t verify(verify_accounts_t *ctx, verify_args_t *args, Parameters *params) 
{
    ASSERT_OWNER(ctx->tree, params->program_id);

    const Hash *proof = reinterpret_cast<const Hash *>(args + 1);
    uint64_t len      = (IX_DATA_LEN(params) - sizeof *args) / sizeof(Hash);

    Tree tree(ctx->tree->data);

    bool valid = tree.verify(Hash::at(args->leaf), args->index, proof, len);
    return valid ? SUCCESS : ERROR_INVALID_PROOF;
}
