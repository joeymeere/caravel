#include "cli.h"
#include "config.h"
#include <ctype.h>

typedef enum {
    TOOLCHAIN_PLATFORM_TOOLS,
    TOOLCHAIN_UPSTREAM,
} Toolchain;

typedef enum {
    SBF_V0 = 0,
    SBF_V1 = 1,
    SBF_V2 = 2,
    SBF_V3 = 3,
} SbfVersion;

#define SBF_V3_MIN_PT_VERSION 153

static int pt_ver(const char *path) {
    const char *marker = strstr(path, "/solana/v");
    if (!marker) return -1;
    const char *p = marker + strlen("/solana/v");

    if (!isdigit((unsigned char)*p)) return -1;
    errno = 0;
    char *end;
    unsigned long maj = strtoul(p, &end, 10);
    if (errno != 0 || *end != '.') return -1;

    p = end + 1;
    if (!isdigit((unsigned char)*p)) return -1;
    errno             = 0;
    unsigned long min = strtoul(p, &end, 10);
    if (errno != 0) return -1;
    if (*end != '\0' && *end != '/') return -1;

    if (maj > 999 || min > 99) return -1;
    return (int)(maj * 100 + min);
}

static int collect_sources(
    const char *base, const char *rel, char out[][CVL_MAX_PATH], int max, int n
) {
    char dir[CVL_MAX_PATH];
    if (rel[0] ? cvl_fmt(dir, sizeof(dir), "%s/%s", base, rel)
               : cvl_fmt(dir, sizeof(dir), "%s", base))
        return -1;

    DIR *dp = opendir(dir);
    if (!dp) {
        fprintf(
            stderr, "err: cannot open source directory '%s': %s\n", dir,
            strerror(errno)
        );
        return -1;
    }

    struct dirent *ent;
    while ((ent = readdir(dp)) != NULL) {
        if (ent->d_name[0] == '.') continue;

        char full[CVL_MAX_PATH];
        if (cvl_fmt(full, sizeof(full), "%s/%s", dir, ent->d_name)) {
            closedir(dp);
            return -1;
        }

        struct stat st;
        if (stat(full, &st) != 0) continue;

        if (S_ISDIR(st.st_mode)) {
            char subrel[CVL_MAX_PATH];
            if (rel[0]
                    ? cvl_fmt(subrel, sizeof(subrel), "%s/%s", rel, ent->d_name)
                    : cvl_fmt(subrel, sizeof(subrel), "%s", ent->d_name)) {
                closedir(dp);
                return -1;
            }
            n = collect_sources(base, subrel, out, max, n);
            if (n < 0) {
                closedir(dp);
                return -1;
            }
        } else if (S_ISREG(st.st_mode)) {
            if (cvl_source_lang(ent->d_name) != CVL_LANG_NONE) {
                if (n >= max) {
                    fprintf(stderr, "err: more than %d source files\n", max);
                    closedir(dp);
                    return -1;
                }
                if (rel[0] ? cvl_fmt(
                                 out[n], CVL_MAX_PATH, "%s/%s", rel, ent->d_name
                             )
                           : cvl_fmt(out[n], CVL_MAX_PATH, "%s", ent->d_name)) {
                    closedir(dp);
                    return -1;
                }
                n++;
            }
        }
    }
    closedir(dp);
    return n;
}

static int version_cmp(const char *a, const char *b) {
    if (*a == 'v') a++;
    if (*b == 'v') b++;

    while (*a && *b) {
        long va = strtol(a, (char **)&a, 10);
        long vb = strtol(b, (char **)&b, 10);
        if (va != vb) return (va > vb) ? 1 : -1;
        if (*a == '.') a++;
        if (*b == '.') b++;
    }
    if (*a) return 1;
    if (*b) return -1;
    return 0;
}

const char *cvl_find_tool(
    const char *env_var, const char *tool_name, char *buf, size_t bufsz
) {
    const char *val = getenv(env_var);
    if (val) return val;

    const char *home = getenv("HOME");
    if (!home) return tool_name;

    char cache_dir[CVL_MAX_PATH];
    if (cvl_fmt(cache_dir, sizeof(cache_dir), "%s/.cache/solana", home))
        return tool_name;

    DIR *dp = opendir(cache_dir);
    if (!dp) return tool_name;

    char best_ver[64] = "";
    struct dirent *ent;
    while ((ent = readdir(dp)) != NULL) {
        if (ent->d_name[0] != 'v') continue;

        char candidate[CVL_MAX_PATH];
        if (strlen(ent->d_name) >= sizeof(best_ver)) continue;
        if (cvl_fmt(
                candidate, sizeof(candidate),
                "%s/%s/platform-tools/llvm/bin/%s", cache_dir, ent->d_name,
                tool_name
            ))
            continue;

        if (cvl_file_exists(candidate) &&
            version_cmp(ent->d_name, best_ver) > 0)
            cvl_copy(best_ver, sizeof(best_ver), ent->d_name);
    }
    closedir(dp);

    if (best_ver[0] && cvl_fmt(
                           buf, bufsz, "%s/%s/platform-tools/llvm/bin/%s",
                           cache_dir, best_ver, tool_name
                       ) == 0)
        return buf;

    return tool_name; /* fall back to PATH */
}

static int
collect_syscalls(const char *ll_path, char out[][CVL_MAX_NAME], int max) {
    FILE *f = fopen(ll_path, "r");
    if (!f) {
        fprintf(stderr, "err: cannot open %s\n", ll_path);
        return -1;
    }

    int n = 0;
    char line[4096];
    while (fgets(line, sizeof(line), f) && n < max) {
        if (strncmp(line, "declare", 7) != 0) continue;
        char *at = strstr(line, "@sol_");
        if (!at) continue;
        at++; /* skip @ */
        char *end = at;
        while (*end && *end != '(' && *end != ' ') end++;
        size_t len = (size_t)(end - at);
        if (len > 0 && len < CVL_MAX_NAME) {
            memcpy(out[n], at, len);
            out[n][len] = '\0';
            n++;
        }
    }

    fclose(f);
    return n;
}

/* "<build_dir>/<source minus its extension><ext>", creating its directory */
static int object_path(
    const char *build_dir, const char *source, const char *ext, char *out
) {
    const char *dot  = strrchr(source, '.');
    const char *base = strrchr(source, '/');
    int stem = (int)(dot && (!base || dot > base) ? (size_t)(dot - source)
                                                  : strlen(source));
    if (cvl_fmt(out, CVL_MAX_PATH, "%s/%.*s%s", build_dir, stem, source, ext))
        return -1;

    char dir[CVL_MAX_PATH];
    cvl_copy(dir, sizeof(dir), out);
    char *slash = strrchr(dir, '/');
    if (slash) {
        *slash = '\0';
        cvl_mkdir_p(dir);
    }
    return 0;
}

static int compile_platform_tools(
    const char *clang,
    const char *opt_level,
    const char *debug_flags,
    const char *arch_flags,
    const char *inc,
    const char *src_dir,
    const char *source,
    const char *build_dir,
    char *obj_out
) {
    if (object_path(build_dir, source, ".o", obj_out)) return -1;

    CvlLang lang = cvl_source_lang(source);
    int is_asm   = lang == CVL_LANG_ASM;

    CvlCmd cmd;
    cvl_cmd_init(&cmd, clang);
    cvl_cmd_arg(&cmd, "--target=sbf");
    cvl_cmd_args(&cmd, arch_flags);
    if (lang == CVL_LANG_CXX) cvl_cmd_args(&cmd, CVL_CXX_SBF_FLAGS);
    if (!is_asm) {
        cvl_cmd_arg(&cmd, "-fPIC");
        cvl_cmd_arg(&cmd, opt_level);
        cvl_cmd_arg(&cmd, "-fno-builtin");
        cvl_cmd_arg(&cmd, "-ffreestanding");
        cvl_cmd_arg(&cmd, "-nostdlibinc");
        cvl_cmd_arg(&cmd, "-fdata-sections");
        cvl_cmd_args(&cmd, debug_flags);
        cvl_cmd_argf(&cmd, "-I%s", inc);
        cvl_cmd_argf(&cmd, "-I%s", src_dir);
    }
    cvl_cmd_arg(&cmd, "-c");
    cvl_cmd_argf(&cmd, "%s/%s", src_dir, source);
    cvl_cmd_arg(&cmd, "-o");
    cvl_cmd_arg(&cmd, obj_out);

    printf(
        "  [%s] %s/%s\n",
        is_asm                 ? "AS"
        : lang == CVL_LANG_CXX ? "CXX"
                               : "CC",
        src_dir, source
    );
    int rc = cvl_cmd_run(&cmd, NULL, NULL);
    if (rc != 0)
        fprintf(
            stderr, "\nerr: compilation failed for %s (exit %d)\n", source, rc
        );
    return rc;
}

static int compile_upstream(
    const char *clang,
    const char *opt_level,
    const char *debug_flags,
    const char *inc,
    const char *src_dir,
    const char *source,
    const char *build_dir,
    char *bc_out,
    char exports[][CVL_MAX_NAME],
    int *nexports
) {
    char ll_path[CVL_MAX_PATH];
    if (object_path(build_dir, source, ".bc", bc_out)) return -1;
    if (object_path(build_dir, source, ".ll", ll_path)) return -1;

    CvlCmd cmd;
    cvl_cmd_init(&cmd, clang);
    cvl_cmd_arg(&cmd, "-target");
    cvl_cmd_arg(&cmd, "bpfel");
    if (cvl_source_lang(source) == CVL_LANG_CXX)
        cvl_cmd_args(&cmd, CVL_CXX_SBF_FLAGS);
    cvl_cmd_arg(&cmd, opt_level);
    cvl_cmd_arg(&cmd, "-fno-builtin");
    cvl_cmd_arg(&cmd, "-ffreestanding");
    cvl_cmd_arg(&cmd, "-nostdlibinc");
    cvl_cmd_arg(&cmd, "-fdata-sections");
    cvl_cmd_args(&cmd, debug_flags);
    cvl_cmd_arg(&cmd, "-emit-llvm");
    cvl_cmd_arg(&cmd, "-S");
    cvl_cmd_argf(&cmd, "-I%s", inc);
    cvl_cmd_arg(&cmd, "-o");
    cvl_cmd_arg(&cmd, ll_path);
    cvl_cmd_argf(&cmd, "%s/%s", src_dir, source);

    printf("  [CC] %s/%s\n", src_dir, source);
    int rc = cvl_cmd_run(&cmd, NULL, NULL);
    if (rc != 0) {
        fprintf(
            stderr, "\nerr: compilation failed for %s (exit %d)\n", source, rc
        );
        return rc;
    }

    char syscalls[64][CVL_MAX_NAME];
    int nsys = collect_syscalls(ll_path, syscalls, 64);
    if (nsys < 0) return -1;

    for (int s = 0; s < nsys && *nexports < 64; s++) {
        int dup = 0;
        for (int e = 0; e < *nexports; e++) {
            if (strcmp(exports[e], syscalls[s]) == 0) {
                dup = 1;
                break;
            }
        }
        if (!dup) {
            cvl_copy(exports[*nexports], CVL_MAX_NAME, syscalls[s]);
            (*nexports)++;
        }
    }

    /* .ll → .bc */
    cvl_cmd_init(&cmd, "llvm-as");
    cvl_cmd_arg(&cmd, ll_path);
    cvl_cmd_arg(&cmd, "-o");
    cvl_cmd_arg(&cmd, bc_out);
    rc = cvl_cmd_run(&cmd, NULL, NULL);
    if (rc != 0)
        fprintf(
            stderr, "\nerr: llvm-as failed for %s (exit %d)\n", ll_path, rc
        );
    return rc;
}

typedef struct {
    char **names;
    int len, cap;
} NameList;

static void names_add(NameList *l, const char *name) {
    for (int i = 0; i < l->len; i++)
        if (strcmp(l->names[i], name) == 0) return;
    if (l->len == l->cap) {
        l->cap   = l->cap ? l->cap * 2 : 64;
        l->names = realloc(l->names, (size_t)l->cap * sizeof *l->names);
    }
    size_t n         = strlen(name) + 1;
    l->names[l->len] = malloc(n);
    memcpy(l->names[l->len++], name, n);
}

static int names_has(const NameList *l, const char *name) {
    for (int i = 0; i < l->len; i++)
        if (strcmp(l->names[i], name) == 0) return 1;
    return 0;
}

static void names_free(NameList *l) {
    for (int i = 0; i < l->len; i++) free(l->names[i]);
    free(l->names);
}

static uint64_t le(const uint8_t *p, int n) {
    uint64_t v = 0;
    for (int i = n - 1; i >= 0; i--) v = v << 8 | p[i];
    return v;
}

static int scan_object(const char *path, NameList *defined, NameList *undef) {
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *b = size > 64 ? malloc((size_t)size) : NULL;
    if (!b || fread(b, 1, (size_t)size, f) != (size_t)size ||
        memcmp(
            b,
            "\x7f"
            "ELF\x02\x01",
            6
        ) != 0) {
        free(b);
        fclose(f);
        return -1;
    }
    fclose(f);

    uint64_t shoff = le(b + 0x28, 8);
    uint64_t shent = le(b + 0x3a, 2), shnum = le(b + 0x3c, 2);
    int ctors = 0;
    if (shent < 0x40 || shoff + shent * shnum > (uint64_t)size) goto out;

    for (uint64_t i = 0; i < shnum; i++) {
        const uint8_t *sh = b + shoff + i * shent;
        uint32_t type     = (uint32_t)le(sh + 4, 4);
        uint64_t off = le(sh + 0x18, 8), len = le(sh + 0x20, 8);
        if (type == 14 /* SHT_INIT_ARRAY */ && len) ctors = 1;
        if (type != 2 /* SHT_SYMTAB */ || off + len > (uint64_t)size) continue;

        uint64_t link = le(sh + 0x28, 4);
        if (link >= shnum) continue;
        const uint8_t *str_sh = b + shoff + link * shent;
        uint64_t str_off = le(str_sh + 0x18, 8), str_len = le(str_sh + 0x20, 8);
        if (str_off + str_len > (uint64_t)size) continue;

        for (uint64_t s = 24; s + 24 <= len; s += 24) { /* skip the null */
            const uint8_t *sym = b + off + s;
            uint64_t name      = le(sym, 4);
            int bind           = sym[4] >> 4;
            uint64_t shndx     = le(sym + 6, 2);
            if (bind == 0 /* local */ || name >= str_len) continue;
            const char *n = (const char *)b + str_off + name;
            if (!memchr(n, 0, str_len - name)) continue;
            names_add(shndx ? defined : undef, n);
        }
    }
out:
    free(b);
    return ctors;
}

static const char *cxx_hint(const char *sym) {
    if (strncmp(sym, "_Znw", 4) == 0 || strncmp(sym, "_Zna", 4) == 0 ||
        strncmp(sym, "_Zdl", 4) == 0 || strncmp(sym, "_Zda", 4) == 0)
        return "operator new/delete: there is no C++ heap on-chain; use "
               "placement new into a buffer or caravel's alloc()";
    if (strcmp(sym, "__cxa_pure_virtual") == 0)
        return "a pure virtual function: give it a body, or define "
               "extern \"C\" void __cxa_pure_virtual() { abort(); }";
    if (strcmp(sym, "__cxa_atexit") == 0 || strcmp(sym, "__dso_handle") == 0)
        return "a static object with a destructor: nothing runs it";
    if (strncmp(sym, "_Z", 2) == 0)
        return "no definition in the program; if it is written in C or "
               "assembly, declare it extern \"C\"";
    return "C++ runtime support, which programs don't have";
}

static int is_cxx_runtime(const char *sym) {
    return strncmp(sym, "_Z", 2) == 0 || strncmp(sym, "__cxa_", 6) == 0 ||
           strncmp(sym, "__gxx_", 6) == 0 || strncmp(sym, "_Unwind_", 8) == 0 ||
           strcmp(sym, "__dso_handle") == 0;
}

static int check_objects(char objs[][CVL_MAX_PATH], int nobj) {
    NameList defined = {0}, undef = {0};
    int bad = 0;
    for (int i = 0; i < nobj; i++) {
        if (scan_object(objs[i], &defined, &undef) == 1) {
            fprintf(
                stderr,
                "err: %s has global constructors (a global with a "
                "non-constexpr initializer or constructor); nothing runs "
                "them on-chain\n",
                objs[i]
            );
            bad = 1;
        }
    }
    for (int i = 0; i < undef.len; i++) {
        const char *sym = undef.names[i];
        if (names_has(&defined, sym) || !is_cxx_runtime(sym)) continue;
        fprintf(stderr, "err: unresolved %s\n     %s\n", sym, cxx_hint(sym));
        bad = 1;
    }
    names_free(&defined);
    names_free(&undef);
    return bad ? -1 : 0;
}

static int link_platform_tools(
    const char *lld,
    const char *inc,
    const char *build_dir,
    const char *link_script,
    const char *link_extra,
    char objs[][CVL_MAX_PATH],
    int nobj
) {
    CvlCmd cmd;
    cvl_cmd_init(&cmd, lld);
    cvl_cmd_args(&cmd, "-z notext -shared --Bdynamic --gc-sections");
    cvl_cmd_args(&cmd, link_extra);
    cvl_cmd_argf(&cmd, "%s/%s", inc, link_script);
    cvl_cmd_args(&cmd, "--entry entrypoint -o");
    cvl_cmd_argf(&cmd, "%s/program.so", build_dir);
    for (int i = 0; i < nobj; i++) cvl_cmd_arg(&cmd, objs[i]);
    return cvl_cmd_run(&cmd, NULL, NULL);
}

static int link_upstream(
    const char *linker,
    const char *cpu_name,
    const char *build_dir,
    char objs[][CVL_MAX_PATH],
    int nobj,
    char exports[][CVL_MAX_NAME],
    int nexports
) {
    CvlCmd cmd;
    cvl_cmd_init(&cmd, linker);
    cvl_cmd_arg(&cmd, "--cpu");
    cvl_cmd_arg(&cmd, cpu_name);
    cvl_cmd_args(&cmd, "--export entrypoint");
    for (int i = 0; i < nexports; i++) {
        cvl_cmd_arg(&cmd, "--export");
        cvl_cmd_arg(&cmd, exports[i]);
    }
    cvl_cmd_args(
        &cmd, "--cpu-features +allows-misaligned-mem-access "
              "--disable-expand-memcpy-in-order "
              "-O 1 "
              "--llvm-args=-bpf-stack-size=4096 "
              "--llvm-args=-inline-threshold=10000 "
              "-o"
    );
    cvl_cmd_argf(&cmd, "%s/program.so", build_dir);
    for (int i = 0; i < nobj; i++) cvl_cmd_arg(&cmd, objs[i]);
    return cvl_cmd_run(&cmd, NULL, NULL);
}

int cmd_build(int argc, char **argv) {
    const char *opt_level   = "-Oz";
    const char *debug_flags = "";
    const char *mode_label  = "release";
    Toolchain toolchain     = TOOLCHAIN_PLATFORM_TOOLS;
    SbfVersion sbf_ver      = SBF_V0;

    for (int i = 0; i < argc; i++) {
        if (strncmp(argv[i], "--sbf-ver=", 10) == 0) {
            const char *v = argv[i] + 10;
            if (v[0] == 'v' || v[0] == 'V') v++;
            if (strcmp(v, "0") == 0)
                sbf_ver = SBF_V0;
            else if (strcmp(v, "1") == 0)
                sbf_ver = SBF_V1;
            else if (strcmp(v, "2") == 0)
                sbf_ver = SBF_V2;
            else if (strcmp(v, "3") == 0)
                sbf_ver = SBF_V3;
            else {
                fprintf(
                    stderr,
                    "err: unknown sbf version '%s' "
                    "(expected v0, v1, v2, or v3)\n",
                    argv[i] + 10
                );
                return 1;
            }
        } else if (strcmp(argv[i], "--debug") == 0) {
            opt_level   = "-O1";
            debug_flags = " -g";
            mode_label  = "debug";
        } else if (strcmp(argv[i], "--fast") == 0) {
            opt_level   = "-O1";
            debug_flags = "";
            mode_label  = "fast";
        } else if (strncmp(argv[i], "--toolchain=", 12) == 0) {
            const char *name = argv[i] + 12;
            if (strcmp(name, "platform-tools") == 0)
                toolchain = TOOLCHAIN_PLATFORM_TOOLS;
            else if (strcmp(name, "upstream") == 0)
                toolchain = TOOLCHAIN_UPSTREAM;
            else {
                fprintf(stderr, "err: unknown toolchain '%s'\n", name);
                return 1;
            }
        }
    }

    /*
     * -Bsymbolic binds calls between a program's own files at link time.
     * Left to the loader they resolve by symbol name, which is capped at 64
     * bytes (C++ mangled names run past that), and v3 has no loader-time
     * relocations at all.
     */
    const char *arch_flags;
    const char *cpu_name;
    const char *link_script;
    const char *link_extra;
    const char *ver_label;
    switch (sbf_ver) {
    case SBF_V1:
        arch_flags  = " -mcpu=v1";
        cpu_name    = "v1";
        link_script = "bpf.ld";
        link_extra  = " -Bsymbolic";
        ver_label   = "sbfv1";
        break;
    case SBF_V2:
        arch_flags  = " -mcpu=v2";
        cpu_name    = "v2";
        link_script = "bpf.ld";
        link_extra  = " -Bsymbolic";
        ver_label   = "sbfv2";
        break;
    case SBF_V3:
        arch_flags  = " -mcpu=v3 -DCVL_STATIC_SYSCALLS";
        cpu_name    = "v3";
        link_script = "sbpfv3.ld";
        link_extra  = " --strip-all -Bsymbolic";
        ver_label   = "sbfv3";
        break;
    case SBF_V0:
    default:
        arch_flags  = "";
        cpu_name    = "generic";
        link_script = "bpf.ld";
        link_extra  = " -Bsymbolic";
        ver_label   = "sbfv0";
        break;
    }

    CvlConfig cfg;
    if (cvl_config_load("Caravel.toml", &cfg) != 0) {
        fprintf(stderr, "err: Caravel.toml not found\n");
        return 1;
    }

    const char *toolchain_label =
        (toolchain == TOOLCHAIN_UPSTREAM) ? "upstream" : "platform-tools";
    printf(
        "\n  Building %s v%s (%s, %s, %s)\n\n", cfg.name, cfg.version,
        mode_label, toolchain_label, ver_label
    );

    cvl_mkdir_p(cfg.build_dir);

    {
        char marker[CVL_MAX_PATH];
        if (cvl_fmt(marker, sizeof(marker), "%s/.toolchain", cfg.build_dir))
            return 1;
        FILE *mf = fopen(marker, "r");
        if (mf) {
            char prev[64] = "";
            if (fgets(prev, sizeof(prev), mf)) {
                size_t plen = strlen(prev);
                while (plen > 0 &&
                       (prev[plen - 1] == '\n' || prev[plen - 1] == '\r'))
                    prev[--plen] = '\0';
            }
            fclose(mf);
            if (prev[0] && strcmp(prev, toolchain_label) != 0) {
                printf(
                    "  Toolchain changed (%s -> %s), cleaning build dir...\n\n",
                    prev, toolchain_label
                );
                cmd_clean(0, NULL);
                cvl_mkdir_p(cfg.build_dir);
            }
        }
        mf = fopen(marker, "w");
        if (mf) {
            fprintf(mf, "%s\n", toolchain_label);
            fclose(mf);
        }
    }

    char sources[128][CVL_MAX_PATH];
    int nsrc = collect_sources(cfg.src_dir, "", sources, 128, 0);
    if (nsrc < 0) return 1;
    if (nsrc == 0) {
        fprintf(stderr, "err: no source files found in '%s/'\n", cfg.src_dir);
        return 1;
    }
    printf("  Found %d source file(s)\n\n", nsrc);

    char clang_buf[CVL_MAX_PATH], lld_buf[CVL_MAX_PATH];
    const char *clang;
    const char *lld    = NULL;
    const char *linker = NULL;

    if (toolchain == TOOLCHAIN_UPSTREAM) {
        clang = getenv("CVL_CLANG");
        if (!clang) clang = "clang";
        linker = getenv("CVL_SBPF_LINKER");
        if (!linker) linker = "sbpf-linker";
    } else {
        clang = cvl_find_tool(
            "SOLANA_CLANG", "clang", clang_buf, sizeof(clang_buf)
        );
        lld = cvl_find_tool("SOLANA_LLD", "ld.lld", lld_buf, sizeof(lld_buf));
    }

    if (sbf_ver == SBF_V3 && toolchain == TOOLCHAIN_PLATFORM_TOOLS) {
        int ptv = pt_ver(clang);
        if (ptv >= 0 && ptv < SBF_V3_MIN_PT_VERSION) {
            fprintf(
                stderr,
                "err: --sbf-ver=v3 requires platform-tools >= v1.53 "
                "(found v%d.%d).\n"
                "     Install a newer release, e.g. `agave-install init` a "
                "version bundling platform-tools v1.57.\n",
                ptv / 100, ptv % 100
            );
            return 1;
        }
        if (ptv < 0)
            fprintf(
                stderr,
                "warn: could not determine platform-tools version for v3 "
                "(custom clang path); ensure it is >= v1.53.\n"
            );
    }

    const char *inc = getenv("CARAVEL_INCLUDE");
    char inc_buf[CVL_MAX_PATH];
    if (!inc) {
        inc = cvl_find_include(inc_buf, sizeof(inc_buf));
        if (!inc) {
            fprintf(
                stderr, "err: cannot locate SDK headers; "
                        "set CARAVEL_INCLUDE or run 'make install' "
                        "from the caravel repository root\n"
            );
            return 1;
        }
    }

    char obj_files[128][CVL_MAX_PATH];
    char exports[64][CVL_MAX_NAME];
    int nobj = 0, nexports = 0;

    for (int i = 0; i < nsrc; i++) {
        int is_asm = cvl_source_lang(sources[i]) == CVL_LANG_ASM;

        int rc;
        if (toolchain == TOOLCHAIN_UPSTREAM) {
            if (is_asm) {
                printf(
                    "  [--] %s/%s (skipped, upstream uses LLVM IR)\n",
                    cfg.src_dir, sources[i]
                );
                continue;
            }
            rc = compile_upstream(
                clang, opt_level, debug_flags, inc, cfg.src_dir, sources[i],
                cfg.build_dir, obj_files[nobj], exports, &nexports
            );
        } else {
            rc = compile_platform_tools(
                clang, opt_level, debug_flags, arch_flags, inc, cfg.src_dir,
                sources[i], cfg.build_dir, obj_files[nobj]
            );
        }
        if (rc != 0) return 1;
        nobj++;
    }

    if (toolchain == TOOLCHAIN_PLATFORM_TOOLS &&
        check_objects(obj_files, nobj) != 0) {
        fprintf(stderr, "\nerr: the program can't be loaded as written\n");
        return 1;
    }

    printf("\n  [LD] %s/program.so\n", cfg.build_dir);

    int rc;
    if (toolchain == TOOLCHAIN_UPSTREAM)
        rc = link_upstream(
            linker, cpu_name, cfg.build_dir, obj_files, nobj, exports, nexports
        );
    else
        rc = link_platform_tools(
            lld, inc, cfg.build_dir, link_script, link_extra, obj_files, nobj
        );

    if (rc != 0) {
        fprintf(stderr, "\nerr: linking failed (exit %d)\n", rc);
        return 1;
    }

    printf("\n  Build complete: %s/program.so\n", cfg.build_dir);

    printf("\n  Generating IDL...\n");
    cmd_idl(0, NULL);

    printf("\n");
    return 0;
}
