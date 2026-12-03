#ifndef SYSCALL_H
#define SYSCALL_H

#include "types.h"

/*
 * Static syscalls (sbpfv3)
 *
 * Each call must carry a baked murmur32(name) imm with src reg 0 (`call <hash>`),
 * args r1-r5, and result in r0
 */
#ifdef CVL_STATIC_SYSCALLS

/* returning syscall, no args, result cast from r0 */
#define CVL_SYS_R0(ret, name, h) \
    static inline ret name(void){ register uint64_t _o __asm__("r0"); \
        __asm__ volatile("call %[__h]":"=r"(_o):[__h]"i"(h):"memory"); return (ret)_o; }
/* returning syscall, 1 arg in r1, result cast from r0 */
#define CVL_SYS_R1(ret, name, h, t1) \
    static inline ret name(t1 a1){ register uint64_t _1 __asm__("r1")=(uint64_t)(a1); \
        register uint64_t _o __asm__("r0"); \
        __asm__ volatile("call %[__h]":"=r"(_o):[__h]"i"(h),"r"(_1):"memory"); return (ret)_o; }
/* returning syscall, 2 args in r1-r2, result cast from r0 */
#define CVL_SYS_R2(ret, name, h, t1, t2) \
    static inline ret name(t1 a1, t2 a2){ register uint64_t _1 __asm__("r1")=(uint64_t)(a1); \
        register uint64_t _2 __asm__("r2")=(uint64_t)(a2); register uint64_t _o __asm__("r0"); \
        __asm__ volatile("call %[__h]":"=r"(_o):[__h]"i"(h),"r"(_1),"r"(_2):"memory"); return (ret)_o; }
/* returning syscall, 3 args in r1-r3, result cast from r0 */
#define CVL_SYS_R3(ret, name, h, t1, t2, t3) \
    static inline ret name(t1 a1, t2 a2, t3 a3){ register uint64_t _1 __asm__("r1")=(uint64_t)(a1); \
        register uint64_t _2 __asm__("r2")=(uint64_t)(a2); register uint64_t _3 __asm__("r3")=(uint64_t)(a3); \
        register uint64_t _o __asm__("r0"); \
        __asm__ volatile("call %[__h]":"=r"(_o):[__h]"i"(h),"r"(_1),"r"(_2),"r"(_3):"memory"); return (ret)_o; }
/* returning syscall, 4 args in r1-r4, result cast from r0 */
#define CVL_SYS_R4(ret, name, h, t1, t2, t3, t4) \
    static inline ret name(t1 a1, t2 a2, t3 a3, t4 a4){ register uint64_t _1 __asm__("r1")=(uint64_t)(a1); \
        register uint64_t _2 __asm__("r2")=(uint64_t)(a2); register uint64_t _3 __asm__("r3")=(uint64_t)(a3); \
        register uint64_t _4 __asm__("r4")=(uint64_t)(a4); register uint64_t _o __asm__("r0"); \
        __asm__ volatile("call %[__h]":"=r"(_o):[__h]"i"(h),"r"(_1),"r"(_2),"r"(_3),"r"(_4):"memory"); return (ret)_o; }
/* returning syscall, 5 args in r1-r5, result cast from r0 */
#define CVL_SYS_R5(ret, name, h, t1, t2, t3, t4, t5) \
    static inline ret name(t1 a1, t2 a2, t3 a3, t4 a4, t5 a5){ register uint64_t _1 __asm__("r1")=(uint64_t)(a1); \
        register uint64_t _2 __asm__("r2")=(uint64_t)(a2); register uint64_t _3 __asm__("r3")=(uint64_t)(a3); \
        register uint64_t _4 __asm__("r4")=(uint64_t)(a4); register uint64_t _5 __asm__("r5")=(uint64_t)(a5); \
        register uint64_t _o __asm__("r0"); \
        __asm__ volatile("call %[__h]":"=r"(_o):[__h]"i"(h),"r"(_1),"r"(_2),"r"(_3),"r"(_4),"r"(_5):"memory"); return (ret)_o; }
/* void syscall, no args */
#define CVL_SYS_V0(name, h) \
    static inline void name(void){ __asm__ volatile("call %[__h]"::[__h]"i"(h):"r0","memory"); }
/* void syscall, 1 arg in r1 */
#define CVL_SYS_V1(name, h, t1) \
    static inline void name(t1 a1){ register uint64_t _1 __asm__("r1")=(uint64_t)(a1); \
        __asm__ volatile("call %[__h]"::[__h]"i"(h),"r"(_1):"r0","memory"); }
/* void syscall, 2 args in r1-r2 */
#define CVL_SYS_V2(name, h, t1, t2) \
    static inline void name(t1 a1, t2 a2){ register uint64_t _1 __asm__("r1")=(uint64_t)(a1); \
        register uint64_t _2 __asm__("r2")=(uint64_t)(a2); \
        __asm__ volatile("call %[__h]"::[__h]"i"(h),"r"(_1),"r"(_2):"r0","memory"); }
/* void syscall, 3 args in r1-r3 */
#define CVL_SYS_V3(name, h, t1, t2, t3) \
    static inline void name(t1 a1, t2 a2, t3 a3){ register uint64_t _1 __asm__("r1")=(uint64_t)(a1); \
        register uint64_t _2 __asm__("r2")=(uint64_t)(a2); register uint64_t _3 __asm__("r3")=(uint64_t)(a3); \
        __asm__ volatile("call %[__h]"::[__h]"i"(h),"r"(_1),"r"(_2),"r"(_3):"r0","memory"); }
/* void syscall, 4 args in r1-r4 */
#define CVL_SYS_V4(name, h, t1, t2, t3, t4) \
    static inline void name(t1 a1, t2 a2, t3 a3, t4 a4){ register uint64_t _1 __asm__("r1")=(uint64_t)(a1); \
        register uint64_t _2 __asm__("r2")=(uint64_t)(a2); register uint64_t _3 __asm__("r3")=(uint64_t)(a3); \
        register uint64_t _4 __asm__("r4")=(uint64_t)(a4); \
        __asm__ volatile("call %[__h]"::[__h]"i"(h),"r"(_1),"r"(_2),"r"(_3),"r"(_4):"r0","memory"); }
/* void syscall, 5 args in r1-r5 */
#define CVL_SYS_V5(name, h, t1, t2, t3, t4, t5) \
    static inline void name(t1 a1, t2 a2, t3 a3, t4 a4, t5 a5){ register uint64_t _1 __asm__("r1")=(uint64_t)(a1); \
        register uint64_t _2 __asm__("r2")=(uint64_t)(a2); register uint64_t _3 __asm__("r3")=(uint64_t)(a3); \
        register uint64_t _4 __asm__("r4")=(uint64_t)(a4); register uint64_t _5 __asm__("r5")=(uint64_t)(a5); \
        __asm__ volatile("call %[__h]"::[__h]"i"(h),"r"(_1),"r"(_2),"r"(_3),"r"(_4),"r"(_5):"r0","memory"); }

CVL_SYS_V2(sol_log_,                          0x207559bd, const char *, uint64_t)
CVL_SYS_V5(sol_log_64_,                       0x5c2a3178, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)
CVL_SYS_V1(sol_log_pubkey,                    0x7ef088ca, const Pubkey *)
CVL_SYS_V0(sol_log_compute_units_,            0x52ba5096)
CVL_SYS_V2(sol_log_data,                      0x7317b434, const SignerSeed *, uint64_t)
CVL_SYS_R3(void *, sol_memcpy_,               0x717cc4a3, void *, const void *, uint64_t)
CVL_SYS_R3(void *, sol_memmove_,              0x434371f8, void *, const void *, uint64_t)
CVL_SYS_R3(void *, sol_memset_,               0x3770fb22, void *, uint8_t, uint64_t)
CVL_SYS_R4(int, sol_memcmp_,                  0x5fdcde31, const void *, const void *, uint64_t, int *)
CVL_SYS_R5(uint64_t, sol_invoke_signed_c,     0xa22b9c85, const Instruction *, const AccountInfo *, int, const SignerSeeds *, int)
CVL_SYS_R4(uint64_t, sol_create_program_address,   0x9377323c, const SignerSeed *, int, const Pubkey *, Pubkey *)
CVL_SYS_R5(uint64_t, sol_try_find_program_address, 0x48504a38, const SignerSeed *, int, const Pubkey *, Pubkey *, uint8_t *)
CVL_SYS_R3(uint64_t, sol_sha256,              0x11f49d86, const SignerSeed *, uint64_t, uint8_t *)
CVL_SYS_R3(uint64_t, sol_keccak256,           0xd7793abb, const SignerSeed *, uint64_t, uint8_t *)
CVL_SYS_R1(uint64_t, sol_get_clock_sysvar,    0xd56b5fe9, void *)
CVL_SYS_R1(uint64_t, sol_get_rent_sysvar,     0xbf7188f6, void *)
CVL_SYS_R3(uint64_t, sol_get_return_data,     0x5d2245e4, uint8_t *, uint64_t, Pubkey *)
CVL_SYS_V2(sol_set_return_data,               0xa226d3eb, const uint8_t *, uint64_t)
CVL_SYS_R0(uint64_t, sol_get_stack_height,    0x85532d94)
CVL_SYS_R0(uint64_t, sol_remaining_compute_units, 0xedef5aee)
CVL_SYS_R3(uint64_t, sol_blake3,              0x174c5122, const SignerSeed *, uint64_t, uint8_t *)
CVL_SYS_R5(uint64_t, sol_poseidon,            0xc4947c21, uint64_t, uint64_t, const SignerSeed *, uint64_t, uint8_t *)
CVL_SYS_R4(uint64_t, sol_secp256k1_recover,   0x17e40350, const uint8_t *, uint64_t, const uint8_t *, uint8_t *)
CVL_SYS_R3(uint64_t, sol_curve_validate_point,     0xaa2607ca, uint64_t, const uint8_t *, uint8_t *)
CVL_SYS_R5(uint64_t, sol_curve_group_op,      0xdd1c41a6, uint64_t, uint64_t, const uint8_t *, const uint8_t *, uint8_t *)
CVL_SYS_R5(uint64_t, sol_curve_multiscalar_mul,    0x60a40880, uint64_t, const uint8_t *, const uint8_t *, uint64_t, uint8_t *)
CVL_SYS_R4(uint64_t, sol_alt_bn128_group_op,  0xae0c318b, uint64_t, const uint8_t *, uint64_t, uint8_t *)
CVL_SYS_R4(uint64_t, sol_alt_bn128_compression,    0x334fd5ed, uint64_t, const uint8_t *, uint64_t, uint8_t *)
CVL_SYS_R2(uint64_t, sol_big_mod_exp,         0x780e4c15, const uint8_t *, uint8_t *)
CVL_SYS_R1(uint64_t, sol_get_epoch_schedule_sysvar, 0x23a29a61, void *)
CVL_SYS_R1(uint64_t, sol_get_epoch_rewards_sysvar,  0xfdba2b3b, void *)
CVL_SYS_R1(uint64_t, sol_get_last_restart_slot,     0x188a0031, void *)
CVL_SYS_R4(uint64_t, sol_get_sysvar,          0x13c1b505, const Pubkey *, uint8_t *, uint64_t, uint64_t)
CVL_SYS_R5(uint64_t, sol_get_processed_sibling_instruction, 0xadb8efc8, uint64_t, void *, Pubkey *, uint8_t *, void *)
CVL_SYS_R1(uint64_t, sol_get_epoch_stake,     0x5be92f4a, const Pubkey *)
CVL_SYS_V0(abort,                             0xb6fc1a11)
CVL_SYS_V4(sol_panic_,                        0x686093bb, const char *, uint64_t, uint64_t, uint64_t)

#else

/**
 * Prints a string to stdout
 */
extern void sol_log_(const char *message, uint64_t len);

/**
 * Prints 64 bit values represented in hexadecimal to stdout
 */
extern void sol_log_64_(uint64_t arg1, uint64_t arg2, uint64_t arg3,
                        uint64_t arg4, uint64_t arg5);

/**
 * Prints the hexadecimal representation of a public key
 *
 * @param key The public key to print
 */
extern void sol_log_pubkey(const Pubkey *pubkey);

/**
 * Prints the current compute unit consumption to stdout
 */
extern void sol_log_compute_units_();

/**
 * Print the base64 representation of some arrays.
 *
 * @param data Array of {addr, len} pairs (same layout as SignerSeed)
 * @param data_len Number of pairs
 */
extern void sol_log_data(const SignerSeed *data, uint64_t data_len);

/**
 * Copies memory
 */
extern void *sol_memcpy_(void *dest, const void *src, uint64_t n);

/**
 * Moves memory
 */
extern void *sol_memmove_(void *dest, const void *src, uint64_t n);

/**
 * Fill a byte string with a byte value
 */
extern void *sol_memset_(void *dest, uint8_t val, uint64_t n);

/**
 * Compares memory
 */
extern int   sol_memcmp_(const void *a, const void *b, uint64_t n, int *result);

/**
 * Invoke another program and sign for some of the keys
 *
 * @note For `sol_invoke`, call this fn with empty seeds
 *
 * @param instruction Instruction to process
 * @param account_infos Accounts used by instruction
 * @param account_infos_len Length of account_infos array
 * @param seeds Seed bytes used to sign program accounts
 * @param seeds_len Length of the seeds array
 */
extern uint64_t sol_invoke_signed_c(
    const Instruction   *instruction,
    const AccountInfo   *account_infos,
    int                     account_infos_len,
    const SignerSeeds   *signer_seeds,
    int                     signer_seeds_len
);

/**
 * Create a program address
 *
 * @param seeds Seed bytes used to sign program accounts
 * @param seeds_len Length of the seeds array
 * @param program_id Program id of the signer
 * @param program_address Program address created, filled on return
 */
extern uint64_t sol_create_program_address(
    const SignerSeed *seeds,
    int                  seeds_len,
    const Pubkey     *program_id,
    Pubkey           *address
);

/**
 * Try to find a program address and return corresponding bump seed
 *
 * @param seeds Seed bytes used to sign program accounts
 * @param seeds_len Length of the seeds array
 * @param program_id Program id of the signer
 * @param program_address Program address created, filled on return
 * @param bump_seed Bump seed required to create a valid program address
 */
extern uint64_t sol_try_find_program_address(
    const SignerSeed *seeds,
    int                  seeds_len,
    const Pubkey     *program_id,
    Pubkey           *address,
    uint8_t             *bump_seed
);

/**
 * Sha256
 *
 * @param vals Array of {addr, len} pairs (same layout as SignerSeed)
 * @param vals_len Number of pairs
 * @param result 32 byte array to hold the result
 */
extern uint64_t sol_sha256(
    const SignerSeed *vals,
    uint64_t              vals_len,
    uint8_t               result[32]
);

/**
 * Keccak256
 *
 * @param vals Array of {addr, len} pairs (same layout as SignerSeed)
 * @param vals_len Number of pairs
 * @param result 32 byte array to hold the result
 */
extern uint64_t sol_keccak256(
    const SignerSeed *vals,
    uint64_t              vals_len,
    uint8_t               result[32]
);

/**
 * Get the clock sysvar
 *
 * @param clock Pointer to a Clock struct to fill
 * @return SUCCESS on success
 */
extern uint64_t sol_get_clock_sysvar(void *clock);

/**
 * Get the rent sysvar
 *
 * @param rent Pointer to a Rent struct to fill
 * @return SUCCESS on success
 */
extern uint64_t sol_get_rent_sysvar(void *rent);

/**
 * Get the return data
 *
 * @param data Pointer to a uint8_t array to fill
 * @param data_len Length of the data array
 * @param program_id Program id of the signer
 * @return SUCCESS on success
 */
extern uint64_t sol_get_return_data(
    uint8_t   *data,
    uint64_t   data_len,
    Pubkey *program_id
);

/**
 * Set the return data
 *
 * @param data Pointer to a uint8_t array to set
 * @param data_len Length of the data array
 */
extern void sol_set_return_data(
    const uint8_t *data,
    uint64_t       data_len
);

/**
 * Get the stack height
 *
 * @return The stack height
 */
extern uint64_t sol_get_stack_height(void);

/**
 * Get remaining compute units in the current transaction
 */
extern uint64_t sol_remaining_compute_units(void);

/**
 * Blake3
 *
 * @param vals Array of {addr, len} pairs (same layout as SignerSeed)
 * @param vals_len Number of pairs
 * @param result 32 byte array to hold the result
 */
extern uint64_t sol_blake3(
    const SignerSeed *vals,
    uint64_t              vals_len,
    uint8_t               result[32]
);

/**
 * Poseidon hash (ZK-friendly)
 *
 * @param parameters Hash parameters (1 = Bn254X5)
 * @param endianness 0 = big-endian, 1 = little-endian
 * @param vals Array of {addr, len} pairs (same layout as SignerSeed)
 * @param vals_len Number of pairs
 * @param result 32 byte array to hold the result
 */
extern uint64_t sol_poseidon(
    uint64_t              parameters,
    uint64_t              endianness,
    const SignerSeed *vals,
    uint64_t              vals_len,
    uint8_t               result[32]
);

/**
 * Recover a secp256k1 public key from a signed message hash
 *
 * @param hash 32-byte message hash
 * @param recovery_id Recovery ID (0–3)
 * @param signature 64-byte signature (r, s)
 * @param result 64-byte recovered public key (x, y)
 * @return 0 on success
 */
extern uint64_t sol_secp256k1_recover(
    const uint8_t *hash,
    uint64_t       recovery_id,
    const uint8_t *signature,
    uint8_t       *result
);

/**
 * Validate a point on an elliptic curve
 *
 * @param curve_id 0 = Ed25519, 1 = Ristretto
 * @param point Compressed point bytes
 * @param result Unused (pass NULL)
 * @return 0 if valid
 */
extern uint64_t sol_curve_validate_point(
    uint64_t       curve_id,
    const uint8_t *point,
    uint8_t       *result
);

/**
 * Elliptic curve group operation (add / subtract / multiply)
 *
 * @param curve_id 0 = Ed25519, 1 = Ristretto
 * @param group_op 0 = add, 1 = subtract, 2 = multiply
 * @param left Left input point
 * @param right Right input point (or scalar for multiply)
 * @param result Result point
 */
extern uint64_t sol_curve_group_op(
    uint64_t       curve_id,
    uint64_t       group_op,
    const uint8_t *left,
    const uint8_t *right,
    uint8_t       *result
);

/**
 * Elliptic curve multi-scalar multiplication
 *
 * @param curve_id 0 = Ed25519, 1 = Ristretto
 * @param scalars Packed scalar bytes
 * @param points Packed point bytes
 * @param points_len Number of point/scalar pairs
 * @param result Result point
 */
extern uint64_t sol_curve_multiscalar_mul(
    uint64_t       curve_id,
    const uint8_t *scalars,
    const uint8_t *points,
    uint64_t       points_len,
    uint8_t       *result
);

/**
 * Alt_bn128 group operation (EVM-compatible)
 *
 * @param group_op 0 = add, 1 = multiply, 2 = pairing
 * @param input Serialized input
 * @param input_size Input size in bytes
 * @param result Result buffer (64 bytes for add/mul, 32 for pairing)
 */
extern uint64_t sol_alt_bn128_group_op(
    uint64_t       group_op,
    const uint8_t *input,
    uint64_t       input_size,
    uint8_t       *result
);

/**
 * Alt_bn128 point compression / decompression
 *
 * @param op 0 = compress G1, 1 = decompress G1, 2 = compress G2, 3 = decompress G2
 * @param input Input point bytes
 * @param input_size Input size in bytes
 * @param result Output buffer
 */
extern uint64_t sol_alt_bn128_compression(
    uint64_t       op,
    const uint8_t *input,
    uint64_t       input_size,
    uint8_t       *result
);

/**
 * Big integer modular exponentiation
 *
 * @param params Serialized {base_len(32), exp_len(32), mod_len(32), base, exp, mod}
 * @param result Output buffer (mod_len bytes)
 */
extern uint64_t sol_big_mod_exp(
    const uint8_t *params,
    uint8_t       *result
);

/**
 * Get the epoch schedule sysvar
 */
extern uint64_t sol_get_epoch_schedule_sysvar(void *epoch_schedule);

/**
 * Get the epoch rewards sysvar
 */
extern uint64_t sol_get_epoch_rewards_sysvar(void *epoch_rewards);

/**
 * Get the last restart slot
 *
 * @param slot Pointer to a uint64_t to fill
 */
extern uint64_t sol_get_last_restart_slot(void *slot);

/**
 * Generic sysvar accessor — read arbitrary byte ranges from any sysvar
 *
 * @param sysvar_id 32-byte sysvar public key
 * @param result Buffer to receive data
 * @param offset Byte offset into the sysvar
 * @param length Number of bytes to read
 */
extern uint64_t sol_get_sysvar(
    const Pubkey *sysvar_id,
    uint8_t         *result,
    uint64_t         offset,
    uint64_t         length
);

/**
 * Get a processed sibling instruction from the current transaction
 *
 * @param index Instruction index (0 = most recent before current)
 * @param meta Pointer to {uint64_t data_len; uint64_t accounts_len;} — filled by runtime;
 *             set data_len/accounts_len to your buffer capacities before calling
 * @param program_id Filled with the instruction's program ID
 * @param data Buffer to receive instruction data
 * @param accounts Buffer to receive account metas ({pubkey[32], is_signer, is_writable} each)
 * @return 1 if found, 0 if index out of range
 */
extern uint64_t sol_get_processed_sibling_instruction(
    uint64_t   index,
    void      *meta,
    Pubkey *program_id,
    uint8_t   *data,
    void      *accounts
);

/**
 * Get total active stake for a vote account (or the entire cluster)
 *
 * @param vote_address Vote account pubkey, or NULL for total cluster stake
 * @return Active stake in lamports
 */
extern uint64_t sol_get_epoch_stake(const Pubkey *vote_address);

/**
 * Abort the program immediately
 */
extern void abort(void);

/**
 * Panic with a message, source location
 *
 * @param message Error message string
 * @param len Message length
 * @param line Source line number
 * @param column Source column number
 */
extern void sol_panic_(const char *message, uint64_t len,
                       uint64_t line, uint64_t column);

#endif /* CVL_STATIC_SYSCALLS */

#endif /* SYSCALL_H */
