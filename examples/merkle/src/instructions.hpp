#ifndef MERKLE_INSTRUCTIONS_HPP
#define MERKLE_INSTRUCTIONS_HPP

#include "merkle.hpp"

struct __attribute__((packed)) initialize_args_t {
    uint32_t max_depth;
    uint8_t bump;
};

#define INIT_ACCOUNTS(X) \
    X(authority, SIGNER | WRITABLE) \
    X(tree, WRITABLE) \
    X(system_program, PROGRAM)

IX(0, initialize, INIT_ACCOUNTS, initialize_args_t)

uint64_t initialize(
    initialize_accounts_t *ctx, initialize_args_t *args, Parameters *params
);

struct __attribute__((packed)) append_args_t {
    uint8_t leaf[32];
};

#define APPEND_ACCOUNTS(X) \
    X(tree, WRITABLE) \
    X(authority, SIGNER)

IX(1, append, APPEND_ACCOUNTS, append_args_t)

uint64_t
append(append_accounts_t *ctx, append_args_t *args, Parameters *params);

struct __attribute__((packed)) verify_args_t {
    uint8_t leaf[32];
    uint32_t index;
};

#define VERIFY_ACCOUNTS(X) X(tree, 0)

IX(2, verify, VERIFY_ACCOUNTS, verify_args_t)

uint64_t
verify(verify_accounts_t *ctx, verify_args_t *args, Parameters *params);

#endif /* MERKLE_INSTRUCTIONS_HPP */
