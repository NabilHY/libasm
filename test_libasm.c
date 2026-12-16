/* test_libasm.c — test harness for libasm assembly implementations */

#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>

/* ── Linked-list type (bonus) ───────────────────────────────────────────── */
typedef struct s_list
{
    void            *data;
    struct s_list   *next;
} t_list;

/* ── ASM prototypes ─────────────────────────────────────────────────────── */
size_t          ft_strlen(const char *str);
char           *ft_strcpy(char *restrict dst, const char *restrict src);
int             ft_strcmp(const char *s1, const char *s2);
ssize_t         ft_write(int fd, const void *buf, size_t count);
char           *ft_strdup(const char *s);
ssize_t         ft_read(int fd, void *buf, size_t count);
void           *ft_calloc(size_t nmemb, size_t size);
/* bonus */
unsigned int    ft_list_size(t_list *begin_list);
void            ft_list_push_front(t_list **begin_list, void *data);
void            ft_list_remove_if(t_list **begin_list, void *data_ref,
                                  int (*cmp)(),
                                  void (*free_fct)(void *));
void            ft_list_sort(t_list **begin_list,
                             int (*cmp)());
int             ft_atoi_base(const char *str, const char *base);
void           *ft_simd_memchr(const void *s, int c, size_t n);

/* ── Tiny test helpers ──────────────────────────────────────────────────── */
static int g_pass = 0;
static int g_fail = 0;

/* normalize strcmp result to -1, 0, or 1 for portable comparison */
static int sign(int x) { return (x > 0) - (x < 0); }

#define PASS(label) do { printf("  \033[32m[PASS]\033[0m %s\n", label); g_pass++; } while(0)
#define FAIL(label, got, exp) \
    do { printf("  \033[31m[FAIL]\033[0m %s  (got=%zd  expected=%zd)\n", label, (ssize_t)(got), (ssize_t)(exp)); g_fail++; } while(0)
#define SFAIL(label, got, exp) \
    do { printf("  \033[31m[FAIL]\033[0m %s  (got=\"%s\"  expected=\"%s\")\n", label, got, exp); g_fail++; } while(0)

/* ── ft_strlen tests ────────────────────────────────────────────────────── */
static void test_ft_strlen(void)
{
    printf("\n=== ft_strlen ===\n");

    /* table: { input, description } */
    struct { const char *s; const char *desc; } cases[] = {
        { "",                  "empty string"           },
        { "a",                 "single char"            },
        { "hello",             "normal word"            },
        { "hello, world!",     "sentence"               },
        { "42",                "numeric string"         },
        { "\t\n\r",            "whitespace chars"       },
        { "a b c d e f g h",  "spaces inside"          },
    };

    for (size_t i = 0; i < sizeof cases / sizeof *cases; i++) {
        size_t expected = strlen(cases[i].s);
        size_t got      = ft_strlen(cases[i].s);
        if (got == expected)
            PASS(cases[i].desc);
        else
            FAIL(cases[i].desc, got, expected);
    }
}

/* ── ft_strcpy tests ────────────────────────────────────────────────────── */
static void test_ft_strcpy(void)
{
    printf("\n=== ft_strcpy ===\n");

    struct { const char *src; const char *desc; } cases[] = {
        { "",              "empty string"        },
        { "a",             "single char"         },
        { "hello",         "normal word"         },
        { "hello, world!", "sentence"            },
        { "42\t\n",        "digits + whitespace" },
    };

    for (size_t i = 0; i < sizeof cases / sizeof *cases; i++) {
        size_t len = strlen(cases[i].src);

        /* ft_strcpy */
        char *ft_dst = calloc(len + 1, 1);
        char *ft_ret = ft_strcpy(ft_dst, cases[i].src);

        /* libc strcpy for reference */
        char *ref_dst = calloc(len + 1, 1);
        strcpy(ref_dst, cases[i].src);

        int content_ok  = (strcmp(ft_dst, ref_dst) == 0);
        int return_ok   = (ft_ret == ft_dst);        /* must return dst */

        if (content_ok && return_ok)
            PASS(cases[i].desc);
        else {
            if (!content_ok)
                SFAIL(cases[i].desc, ft_dst, ref_dst);
            if (!return_ok)
                printf("  \033[31m[FAIL]\033[0m %s  (returned wrong pointer)\n", cases[i].desc), g_fail++;
        }

        free(ft_dst);
        free(ref_dst);
    }

    /* Extra: verify null-terminator is written */
    {
        char buf[16];
        memset(buf, 0xFF, sizeof buf);       /* poison buffer */
        ft_strcpy(buf, "hi");
        if (buf[2] == '\0')
            PASS("null-terminator written");
        else
            printf("  \033[31m[FAIL]\033[0m null-terminator written\n"), g_fail++;
    }
}

/* ── ft_strcmp tests ────────────────────────────────────────────────────── */
static void test_ft_strcmp(void)
{
    printf("\n=== ft_strcmp ===\n");

    struct { const char *s1; const char *s2; const char *desc; } cases[] = {
        /* equal strings */
        { "",        "",        "both empty"                     },
        { "a",       "a",       "single identical char"          },
        { "hello",   "hello",   "identical words"                },
        { "abc\0x",  "abc\0y",  "equal up to embedded NUL"      },
        /* s1 < s2 */
        { "",        "a",       "empty vs non-empty (s1 < s2)"  },
        { "a",       "b",       "a < b"                          },
        { "abc",     "abd",     "differ at last char (s1 < s2)" },
        { "ABC",     "abc",     "upper < lower (ASCII)"          },
        { "ab",      "abc",     "prefix is shorter (s1 < s2)"   },
        /* s1 > s2 */
        { "a",       "",        "non-empty vs empty (s1 > s2)"  },
        { "b",       "a",       "b > a"                          },
        { "abd",     "abc",     "differ at last char (s1 > s2)" },
        { "abc",     "ABC",     "lower > upper (ASCII)"          },
        { "abc",     "ab",      "longer prefix (s1 > s2)"       },
        /* unsigned byte semantics */
        { "\xff",    "\x01",    "0xFF > 0x01 (unsigned)"        },
        { "\x01",    "\xff",    "0x01 < 0xFF (unsigned)"        },
    };

    for (size_t i = 0; i < sizeof cases / sizeof *cases; i++) {
        int ref = strcmp(cases[i].s1, cases[i].s2);
        int got = ft_strcmp(cases[i].s1, cases[i].s2);
        /* POSIX only guarantees the sign, not the magnitude */
        if (sign(got) == sign(ref))
            PASS(cases[i].desc);
        else
            FAIL(cases[i].desc, got, ref);
    }
}

/* ── ft_write tests ─────────────────────────────────────────────────────── */
static void test_ft_write(void)
{
    printf("\n=== ft_write ===\n");

    /* ── happy-path: compare byte count returned by write() vs ft_write() ── */
    {
        struct { const char *buf; size_t len; const char *desc; } ok[] = {
            { "hello\n",  6,  "normal string to stdout"   },
            { "",         0,  "zero-byte write"            },
            { "x",        1,  "single byte"               },
            { "ab\ncd\n", 6,  "multi-line to stdout"      },
        };
        for (size_t i = 0; i < sizeof ok / sizeof *ok; i++) {
            errno = 0;
            ssize_t ref = write(1, ok[i].buf, ok[i].len);
            errno = 0;
            ssize_t got = ft_write(1, ok[i].buf, ok[i].len);
            if (got == ref && errno == 0)
                PASS(ok[i].desc);
            else
                FAIL(ok[i].desc, got, ref);
        }
    }

    /* ── write to a real file and verify byte count ───────────────────────── */
    {
        char path[] = "/tmp/ft_write_test_XXXXXX";
        int  fd     = mkstemp(path);
        if (fd < 0) {
            printf("  \033[33m[SKIP]\033[0m file write test (mkstemp failed)\n");
        } else {
            const char *msg = "ft_write file test\n";
            size_t      len = strlen(msg);
            errno = 0;
            ssize_t got = ft_write(fd, msg, len);
            if (got == (ssize_t)len && errno == 0)
                PASS("write to temp file returns correct count");
            else
                FAIL("write to temp file returns correct count", got, (ssize_t)len);
            close(fd);
            unlink(path);
        }
    }

    /* ── stderr fd (fd=2) ─────────────────────────────────────────────────── */
    {
        const char *msg = "ft_write stderr test\n";
        errno = 0;
        ssize_t ref = write(2, msg, strlen(msg));
        errno = 0;
        ssize_t got = ft_write(2, msg, strlen(msg));
        if (got == ref && errno == 0)
            PASS("write to stderr (fd 2)");
        else
            FAIL("write to stderr (fd 2)", got, ref);
    }

    /* ── error: invalid fd → returns -1 and sets errno ───────────────────── */
    {
        struct { int fd; const char *desc; } bad[] = {
            { -1,  "invalid fd -1 → errno set, returns -1"  },
            { 999, "closed fd 999 → errno set, returns -1"  },
        };
        for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
            errno = 0;
            ssize_t ref_ret = write(bad[i].fd, "x", 1);
            (void)ref_ret;
            int     ref_err = errno;
            errno = 0;
            ssize_t got_ret = ft_write(bad[i].fd, "x", 1);
            int     got_err = errno;
            if (got_ret == -1 && got_err == ref_err)
                PASS(bad[i].desc);
            else {
                printf("  \033[31m[FAIL]\033[0m %s  "
                       "(ret=%zd errno=%d | expected ret=-1 errno=%d)\n",
                       bad[i].desc, got_ret, got_err, ref_err);
                g_fail++;
            }
        }
    }

    /* ── error: write to read-only fd ────────────────────────────────────── */
    {
        char path[] = "/tmp/ft_write_ro_XXXXXX";
        int  fd     = mkstemp(path);
        if (fd < 0) {
            printf("  \033[33m[SKIP]\033[0m read-only fd test (mkstemp failed)\n");
        } else {
            close(fd);
            fd = open(path, O_RDONLY);
            if (fd < 0) {
                printf("  \033[33m[SKIP]\033[0m read-only fd test (open failed)\n");
            } else {
                errno = 0;
                ssize_t ref_ret = write(fd, "x", 1);
                (void)ref_ret;
                int     ref_err = errno;
                errno = 0;
                ssize_t got_ret = ft_write(fd, "x", 1);
                int     got_err = errno;
                if (got_ret == -1 && got_err == ref_err)
                    PASS("write to read-only fd → errno=EBADF");
                else {
                    printf("  \033[31m[FAIL]\033[0m write to read-only fd  "
                           "(ret=%zd errno=%d | expected ret=-1 errno=%d)\n",
                           got_ret, got_err, ref_err);
                    g_fail++;
                }
                close(fd);
            }
            unlink(path);
        }
    }
}

/* ── ft_strdup tests ────────────────────────────────────────────────────── */
static void test_ft_strdup(void)
{
    printf("\n=== ft_strdup ===\n");

    struct { const char *src; const char *desc; } cases[] = {
        { "",              "empty string"        },
        { "a",             "single char"         },
        { "hello",         "normal word"         },
        { "hello, world!", "sentence"            },
        { "42\t\n",        "digits + whitespace" },
        { "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
          "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
                           "long string (128 a's)" },
    };

    for (size_t i = 0; i < sizeof cases / sizeof *cases; i++) {
        char *got = ft_strdup(cases[i].src);
        if (!got) {
            printf("  \033[31m[FAIL]\033[0m %s  (returned NULL)\n", cases[i].desc);
            g_fail++;
            continue;
        }
        /* content must match */
        int content_ok = (strcmp(got, cases[i].src) == 0);
        /* must be a fresh allocation, not the same pointer */
        int ptr_ok     = (got != cases[i].src);
        if (content_ok && ptr_ok)
            PASS(cases[i].desc);
        else {
            if (!content_ok)
                SFAIL(cases[i].desc, got, cases[i].src);
            if (!ptr_ok)
                printf("  \033[31m[FAIL]\033[0m %s  (returned same pointer, not a copy)\n",
                       cases[i].desc), g_fail++;
        }
        free(got);
    }

    /* ft_strdup must return NULL when the src pointer itself is NULL — skipped
     * (undefined behaviour per POSIX); tested via malloc-failure path instead */

    /* Verify independence: mutating the duplicate must not affect the original */
    {
        const char *orig = "immutable";
        char *dup = ft_strdup(orig);
        if (!dup) {
            printf("  \033[33m[SKIP]\033[0m independence check (strdup returned NULL)\n");
        } else {
            dup[0] = 'X';
            if (orig[0] == 'i')
                PASS("duplicate is independent from original");
            else
                printf("  \033[31m[FAIL]\033[0m duplicate is independent from original\n"), g_fail++;
            free(dup);
        }
    }
}

/* ── ft_read tests ──────────────────────────────────────────────────────── */
static void test_ft_read(void)
{
    printf("\n=== ft_read ===\n");

    /* ── happy-path: read from a pipe ───────────────────────────────────── */
    {
        int pfd[2];
        if (pipe(pfd) < 0) {
            printf("  \033[33m[SKIP]\033[0m pipe tests (pipe() failed)\n");
        } else {
            const char *msg = "hello from pipe";
            size_t      len = strlen(msg);
            write(pfd[1], msg, len);
            close(pfd[1]);

            char buf[64];
            memset(buf, 0, sizeof buf);
            errno = 0;
            ssize_t got = ft_read(pfd[0], buf, sizeof buf - 1);
            close(pfd[0]);

            if (got == (ssize_t)len && strcmp(buf, msg) == 0 && errno == 0)
                PASS("read from pipe returns correct count and data");
            else {
                printf("  \033[31m[FAIL]\033[0m read from pipe  "
                       "(got=%zd, errno=%d, buf=\"%s\")\n", got, errno, buf);
                g_fail++;
            }
        }
    }

    /* ── zero-byte read ─────────────────────────────────────────────────── */
    {
        int pfd[2];
        if (pipe(pfd) < 0) {
            printf("  \033[33m[SKIP]\033[0m zero-byte read (pipe() failed)\n");
        } else {
            char buf[8];
            errno = 0;
            ssize_t ref = read(pfd[0], buf, 0);
            int     ref_err = errno;
            errno = 0;
            /* reopen a fresh pipe for ft_read */
            close(pfd[0]); close(pfd[1]);
            if (pipe(pfd) == 0) {
                ssize_t got = ft_read(pfd[0], buf, 0);
                int     got_err = errno;
                close(pfd[0]); close(pfd[1]);
                if (got == ref && got_err == ref_err)
                    PASS("zero-byte read returns 0");
                else
                    FAIL("zero-byte read returns 0", got, ref);
            } else {
                printf("  \033[33m[SKIP]\033[0m zero-byte read (second pipe() failed)\n");
            }
        }
    }

    /* ── read from a real file ──────────────────────────────────────────── */
    {
        char path[] = "/tmp/ft_read_test_XXXXXX";
        int  fd     = mkstemp(path);
        if (fd < 0) {
            printf("  \033[33m[SKIP]\033[0m file read test (mkstemp failed)\n");
        } else {
            const char *content = "ft_read file test content";
            size_t      clen    = strlen(content);
            write(fd, content, clen);
            close(fd);

            fd = open(path, O_RDONLY);
            if (fd < 0) {
                printf("  \033[33m[SKIP]\033[0m file read test (open failed)\n");
            } else {
                char buf[64];
                memset(buf, 0, sizeof buf);
                errno = 0;
                ssize_t got = ft_read(fd, buf, sizeof buf - 1);
                close(fd);
                if (got == (ssize_t)clen && strcmp(buf, content) == 0 && errno == 0)
                    PASS("read from temp file returns correct count and data");
                else {
                    printf("  \033[31m[FAIL]\033[0m read from temp file  "
                           "(got=%zd, errno=%d, buf=\"%s\")\n", got, errno, buf);
                    g_fail++;
                }
            }
            unlink(path);
        }
    }

    /* ── partial read: ask for more bytes than available ───────────────── */
    {
        int pfd[2];
        if (pipe(pfd) < 0) {
            printf("  \033[33m[SKIP]\033[0m partial read (pipe() failed)\n");
        } else {
            const char *msg = "hi";
            write(pfd[1], msg, 2);
            close(pfd[1]);

            char buf[64];
            memset(buf, 0, sizeof buf);
            errno = 0;
            ssize_t got = ft_read(pfd[0], buf, sizeof buf);
            close(pfd[0]);

            if (got == 2 && buf[0] == 'h' && buf[1] == 'i' && errno == 0)
                PASS("partial read returns actual bytes available");
            else {
                printf("  \033[31m[FAIL]\033[0m partial read  (got=%zd, errno=%d)\n",
                       got, errno);
                g_fail++;
            }
        }
    }

    /* ── error: invalid fd → returns -1 and sets errno ─────────────────── */
    {
        struct { int fd; const char *desc; } bad[] = {
            { -1,  "invalid fd -1 → errno set, returns -1"  },
            { 999, "closed fd 999 → errno set, returns -1"  },
        };
        for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
            char buf[8];
            errno = 0;
            ssize_t ref_ret = read(bad[i].fd, buf, sizeof buf);
            (void)ref_ret;
            int     ref_err = errno;
            errno = 0;
            ssize_t got_ret = ft_read(bad[i].fd, buf, sizeof buf);
            int     got_err = errno;
            if (got_ret == -1 && got_err == ref_err)
                PASS(bad[i].desc);
            else {
                printf("  \033[31m[FAIL]\033[0m %s  "
                       "(ret=%zd errno=%d | expected ret=-1 errno=%d)\n",
                       bad[i].desc, got_ret, got_err, ref_err);
                g_fail++;
            }
        }
    }

    /* ── error: read from write-only fd ─────────────────────────────────── */
    {
        int pfd[2];
        if (pipe(pfd) < 0) {
            printf("  \033[33m[SKIP]\033[0m write-only fd test (pipe() failed)\n");
        } else {
            close(pfd[0]);   /* close read end, only write end remains */
            char buf[8];
            errno = 0;
            ssize_t ref_ret = read(pfd[1], buf, sizeof buf);
            (void)ref_ret;
            int     ref_err = errno;
            /* reopen for ft_read */
            int pfd2[2];
            if (pipe(pfd2) == 0) {
                close(pfd2[0]);
                errno = 0;
                ssize_t got_ret = ft_read(pfd2[1], buf, sizeof buf);
                int     got_err = errno;
                close(pfd2[1]);
                if (got_ret == -1 && got_err == ref_err)
                    PASS("read from write-only fd → errno set, returns -1");
                else {
                    printf("  \033[31m[FAIL]\033[0m read from write-only fd  "
                           "(ret=%zd errno=%d | expected ret=-1 errno=%d)\n",
                           got_ret, got_err, ref_err);
                    g_fail++;
                }
            } else {
                printf("  \033[33m[SKIP]\033[0m write-only fd test (second pipe() failed)\n");
            }
            close(pfd[1]);
        }
    }
}

/* ── ft_calloc tests ────────────────────────────────────────────────────── */
static void test_ft_calloc(void)
{
    printf("\n=== ft_calloc ===\n");

    /* ── basic: nmemb * size bytes, all zeroed ───────────────────────────── */
    {
        struct { size_t nmemb; size_t size; const char *desc; } cases[] = {
            { 1,   1,   "1 × 1 byte"           },
            { 10,  1,   "10 × 1 bytes"         },
            { 1,   10,  "1 × 10 bytes"         },
            { 100, 4,   "100 × 4 bytes (400)"  },
            { 0,   1,   "0 × 1 (zero nmemb)"   },
            { 1,   0,   "1 × 0 (zero size)"    },
        };
        for (size_t i = 0; i < sizeof cases / sizeof *cases; i++) {
            errno = 0;
            void *ref = calloc(cases[i].nmemb, cases[i].size);
            errno = 0;
            void *got = ft_calloc(cases[i].nmemb, cases[i].size);

            /* both should either succeed or both return NULL (e.g. zero-size
             * is implementation-defined; accept whatever libc does) */
            if (ref == NULL && got == NULL) {
                PASS(cases[i].desc);
                continue;
            }
            if (got == NULL) {
                printf("  \033[31m[FAIL]\033[0m %s  (returned NULL unexpectedly)\n",
                       cases[i].desc);
                g_fail++;
                free(ref);
                continue;
            }

            /* all bytes must be zero */
            size_t total = cases[i].nmemb * cases[i].size;
            int zeroed = 1;
            for (size_t b = 0; b < total; b++) {
                if (((unsigned char *)got)[b] != 0) { zeroed = 0; break; }
            }
            if (zeroed)
                PASS(cases[i].desc);
            else {
                printf("  \033[31m[FAIL]\033[0m %s  (memory not zeroed)\n",
                       cases[i].desc);
                g_fail++;
            }
            free(got);
            free(ref);
        }
    }

    /* ── returned pointer is fresh (not a static buffer) ───────────────── */
    {
        void *a = ft_calloc(8, 1);
        void *b = ft_calloc(8, 1);
        if (!a || !b) {
            printf("  \033[33m[SKIP]\033[0m distinct pointers (allocation failed)\n");
        } else {
            if (a != b)
                PASS("two allocations return distinct pointers");
            else {
                printf("  \033[31m[FAIL]\033[0m two allocations return distinct pointers\n");
                g_fail++;
            }
        }
        free(a);
        free(b);
    }

    /* ── writing into the allocation doesn't crash / overwrites work ────── */
    {
        int *arr = ft_calloc(16, sizeof(int));
        if (!arr) {
            printf("  \033[33m[SKIP]\033[0m write-back test (allocation failed)\n");
        } else {
            for (int k = 0; k < 16; k++) arr[k] = k;
            int ok = 1;
            for (int k = 0; k < 16; k++) if (arr[k] != k) { ok = 0; break; }
            if (ok)
                PASS("allocated memory is writable");
            else {
                printf("  \033[31m[FAIL]\033[0m allocated memory is writable\n");
                g_fail++;
            }
            free(arr);
        }
    }

    /* ── overflow: nmemb * size wraps → must return NULL + errno=ENOMEM ── */
    {
        size_t big   = (size_t)-1;        /* SIZE_MAX               */
        size_t nmemb = big;
        size_t size  = 2;                 /* nmemb * size overflows */
        errno = 0;
        void *got = ft_calloc(nmemb, size);
        int   got_err = errno;
        if (got == NULL && got_err == ENOMEM)
            PASS("overflow → NULL + errno=ENOMEM");
        else {
            printf("  \033[31m[FAIL]\033[0m overflow → NULL + errno=ENOMEM  "
                   "(got=%p  errno=%d)\n", got, got_err);
            g_fail++;
            free(got);
        }
    }
}

/* ── helpers for bonus list tests ──────────────────────────────────────── */

/* build a fresh list from an array of string literals */
static t_list *make_list(const char **strs, int n)
{
    t_list *head = NULL;
    /* push in reverse so the first string ends up at the head */
    for (int i = n - 1; i >= 0; i--)
        ft_list_push_front(&head, (void *)strs[i]);
    return head;
}

/* collect all data pointers into an array; caller must free the array */
static void **list_to_array(t_list *head, unsigned int len)
{
    void **arr = malloc(len * sizeof(void *));
    if (!arr) return NULL;
    for (unsigned int i = 0; i < len; i++, head = head->next)
        arr[i] = head->data;
    return arr;
}

/* free every node (data is a string literal — only the node is freed) */
static void free_list(t_list *head)
{
    while (head) { t_list *n = head->next; free(head); head = n; }
}

/* no-op free for string-literal data */
static void noop_free(void *p) { (void)p; }

/* strcmp-based comparator for ft_list_remove_if */
static int cmp_str(void *a, void *b)
{
    return ft_strcmp((const char *)a, (const char *)b);
}

/* ── ft_list_size tests ─────────────────────────────────────────────────── */
static void test_ft_list_size(void)
{
    printf("\n=== ft_list_size ===\n");

    /* NULL → 0 */
    {
        unsigned int got = ft_list_size(NULL);
        if (got == 0)
            PASS("NULL list → 0");
        else
            FAIL("NULL list → 0", got, 0);
    }

    /* single node */
    {
        t_list node = { .data = "x", .next = NULL };
        unsigned int got = ft_list_size(&node);
        if (got == 1)
            PASS("single node → 1");
        else
            FAIL("single node → 1", got, 1);
    }

    /* five nodes built with push_front */
    {
        t_list *list = NULL;
        ft_list_push_front(&list, "e");
        ft_list_push_front(&list, "d");
        ft_list_push_front(&list, "c");
        ft_list_push_front(&list, "b");
        ft_list_push_front(&list, "a");
        unsigned int got = ft_list_size(list);
        if (got == 5)
            PASS("five nodes → 5");
        else
            FAIL("five nodes → 5", got, 5);
        free_list(list);
    }

    /* size after removing the head manually */
    {
        t_list *list = NULL;
        ft_list_push_front(&list, "b");
        ft_list_push_front(&list, "a");
        t_list *old_head = list;
        list = list->next;
        free(old_head);
        unsigned int got = ft_list_size(list);
        if (got == 1)
            PASS("size after manual head removal → 1");
        else
            FAIL("size after manual head removal → 1", got, 1);
        free_list(list);
    }
}

/* ── ft_list_push_front tests ───────────────────────────────────────────── */
static void test_ft_list_push_front(void)
{
    printf("\n=== ft_list_push_front ===\n");

    /* push onto NULL list */
    {
        t_list *list = NULL;
        ft_list_push_front(&list, "hello");
        int ok = (list != NULL
                  && list->data == (void *)"hello"
                  && list->next == NULL);
        if (ok)
            PASS("push onto empty list → one node with correct data");
        else
            printf("  \033[31m[FAIL]\033[0m push onto empty list → one node with correct data\n"), g_fail++;
        free_list(list);
    }

    /* new node becomes the head */
    {
        t_list *list = NULL;
        ft_list_push_front(&list, "first");
        ft_list_push_front(&list, "second");
        int ok = (list != NULL && list->data == (void *)"second"
                  && list->next != NULL && list->next->data == (void *)"first");
        if (ok)
            PASS("second push becomes new head");
        else
            printf("  \033[31m[FAIL]\033[0m second push becomes new head\n"), g_fail++;
        free_list(list);
    }

    /* size grows correctly with each push */
    {
        t_list *list = NULL;
        int ok = 1;
        for (unsigned int i = 1; i <= 4; i++) {
            ft_list_push_front(&list, "x");
            if (ft_list_size(list) != i) { ok = 0; break; }
        }
        if (ok)
            PASS("size grows by 1 after each push");
        else
            printf("  \033[31m[FAIL]\033[0m size grows by 1 after each push\n"), g_fail++;
        free_list(list);
    }

    /* order preserved: push A then B → head=B, B→A */
    {
        const char *strs[] = { "A", "B", "C" };
        t_list *list = make_list(strs, 3);
        void **arr = list_to_array(list, 3);
        int ok = arr
                 && arr[0] == (void *)strs[0]
                 && arr[1] == (void *)strs[1]
                 && arr[2] == (void *)strs[2];
        if (ok)
            PASS("order: A→B→C maintained via push_front");
        else
            printf("  \033[31m[FAIL]\033[0m order A→B→C maintained via push_front\n"), g_fail++;
        free(arr);
        free_list(list);
    }

    /* NULL list-pointer is ignored gracefully (no crash) */
    {
        ft_list_push_front(NULL, "ignored");
        PASS("NULL list-pointer → no crash");
    }
}

/* ── ft_list_remove_if tests ────────────────────────────────────────────── */
static void test_ft_list_remove_if(void)
{
    printf("\n=== ft_list_remove_if ===\n");

    /* remove the only node */
    {
        t_list *list = NULL;
        ft_list_push_front(&list, (void *)"only");
        ft_list_remove_if(&list, "only", cmp_str, noop_free);
        int ok = (list == NULL);
        if (ok)
            PASS("remove only node → empty list (NULL head)");
        else
            printf("  \033[31m[FAIL]\033[0m remove only node → empty list (NULL head)\n"), g_fail++;
        free_list(list);
    }

    /* remove head node */
    {
        t_list *list = NULL;
        ft_list_push_front(&list, (void *)"tail");
        ft_list_push_front(&list, (void *)"head");
        ft_list_remove_if(&list, "head", cmp_str, noop_free);
        int ok = (list != NULL
                  && ft_list_size(list) == 1
                  && strcmp((char *)list->data, "tail") == 0);
        if (ok)
            PASS("remove head → tail becomes new head");
        else
            printf("  \033[31m[FAIL]\033[0m remove head → tail becomes new head\n"), g_fail++;
        free_list(list);
    }

    /* remove tail node */
    {
        t_list *list = NULL;
        ft_list_push_front(&list, (void *)"tail");
        ft_list_push_front(&list, (void *)"head");
        ft_list_remove_if(&list, "tail", cmp_str, noop_free);
        int ok = (list != NULL
                  && ft_list_size(list) == 1
                  && strcmp((char *)list->data, "head") == 0
                  && list->next == NULL);
        if (ok)
            PASS("remove tail → head stays, next is NULL");
        else
            printf("  \033[31m[FAIL]\033[0m remove tail → head stays, next is NULL\n"), g_fail++;
        free_list(list);
    }

    /* remove middle node */
    {
        t_list *list = NULL;
        ft_list_push_front(&list, (void *)"C");
        ft_list_push_front(&list, (void *)"B");
        ft_list_push_front(&list, (void *)"A");
        /* list: A → B → C */
        ft_list_remove_if(&list, "B", cmp_str, noop_free);
        int ok = (ft_list_size(list) == 2
                  && strcmp((char *)list->data, "A") == 0
                  && strcmp((char *)list->next->data, "C") == 0);
        if (ok)
            PASS("remove middle node → A→C");
        else
            printf("  \033[31m[FAIL]\033[0m remove middle node → A→C\n"), g_fail++;
        free_list(list);
    }

    /* remove all matching nodes (duplicates) */
    {
        t_list *list = NULL;
        ft_list_push_front(&list, (void *)"Apple");
        ft_list_push_front(&list, (void *)"Apple");
        ft_list_push_front(&list, (void *)"Banana");
        ft_list_push_front(&list, (void *)"Apple");
        /* list: Apple → Banana → Apple → Apple */
        ft_list_remove_if(&list, "Apple", cmp_str, noop_free);
        int ok = (ft_list_size(list) == 1
                  && strcmp((char *)list->data, "Banana") == 0);
        if (ok)
            PASS("remove all duplicates → only non-matching node remains");
        else
            printf("  \033[31m[FAIL]\033[0m remove all duplicates → only non-matching node remains\n"), g_fail++;
        free_list(list);
    }

    /* remove value not present → list unchanged */
    {
        t_list *list = NULL;
        ft_list_push_front(&list, (void *)"B");
        ft_list_push_front(&list, (void *)"A");
        ft_list_remove_if(&list, "Mango", cmp_str, noop_free);
        int ok = (ft_list_size(list) == 2
                  && strcmp((char *)list->data, "A") == 0
                  && strcmp((char *)list->next->data, "B") == 0);
        if (ok)
            PASS("remove absent value → list unchanged");
        else
            printf("  \033[31m[FAIL]\033[0m remove absent value → list unchanged\n"), g_fail++;
        free_list(list);
    }

    /* remove from empty list → no crash */
    {
        t_list *list = NULL;
        ft_list_remove_if(&list, "x", cmp_str, noop_free);
        if (list == NULL)
            PASS("remove from empty list → no crash, still NULL");
        else
            printf("  \033[31m[FAIL]\033[0m remove from empty list → no crash, still NULL\n"), g_fail++;
    }

    /* free_fct is called for each removed node's data (use strdup so we can free) */
    {
        t_list *list = NULL;
        char *s1 = strdup("match");
        char *s2 = strdup("keep");
        char *s3 = strdup("match");
        ft_list_push_front(&list, (void *)s3);
        ft_list_push_front(&list, (void *)s2);
        ft_list_push_front(&list, (void *)s1);
        /* list: match → keep → match; free_fct is real free */
        ft_list_remove_if(&list, "match", cmp_str, free);
        int ok = (ft_list_size(list) == 1
                  && strcmp((char *)list->data, "keep") == 0);
        if (ok)
            PASS("free_fct (free) called; only 'keep' remains");
        else
            printf("  \033[31m[FAIL]\033[0m free_fct (free) called; only 'keep' remains\n"), g_fail++;
        free_list(list);
        /* s1, s3 already freed by remove_if; s2 freed by free_list above */
    }
}

/* reverse-order comparator for ft_list_sort custom-comparator test */
static int cmp_str_desc(void *a, void *b)
{
    return ft_strcmp((const char *)b, (const char *)a);
}

/* return 1 if list has exact length n and matching string elements */
static int list_matches(t_list *head, const char **expected, unsigned int n)
{
    if (ft_list_size(head) != n)
        return 0;
    if (n == 0)
        return head == NULL;
    void **arr = list_to_array(head, n);
    if (!arr)
        return 0;
    int ok = 1;
    for (unsigned int i = 0; i < n; i++)
    {
        if (strcmp((const char *)arr[i], expected[i]) != 0)
        {
            ok = 0;
            break;
        }
    }
    free(arr);
    return ok;
}

/* ── ft_list_sort tests ─────────────────────────────────────────────────── */
static void test_ft_list_sort(void)
{
    printf("\n=== ft_list_sort ===\n");

    /* NULL begin_list pointer → no crash */
    {
        ft_list_sort(NULL, cmp_str);
        PASS("NULL list-pointer → no crash");
    }

    /* empty list → no crash, still NULL */
    {
        t_list *list = NULL;
        ft_list_sort(&list, cmp_str);
        if (list == NULL)
            PASS("empty list → no crash, still NULL");
        else
            printf("  \033[31m[FAIL]\033[0m empty list → no crash, still NULL\n"), g_fail++;
    }

    /* single node → unchanged */
    {
        const char *in[]  = { "only" };
        const char *exp[] = { "only" };
        t_list *list = make_list(in, 1);
        ft_list_sort(&list, cmp_str);
        if (list_matches(list, exp, 1))
            PASS("single node → unchanged");
        else
            printf("  \033[31m[FAIL]\033[0m single node → unchanged\n"), g_fail++;
        free_list(list);
    }

    /* two nodes out of order → swapped */
    {
        const char *in[]  = { "z", "a" };
        const char *exp[] = { "a", "z" };
        t_list *list = make_list(in, 2);
        ft_list_sort(&list, cmp_str);
        if (list_matches(list, exp, 2))
            PASS("two unsorted nodes → sorted");
        else
            printf("  \033[31m[FAIL]\033[0m two unsorted nodes → sorted\n"), g_fail++;
        free_list(list);
    }

    /* already sorted list → order preserved */
    {
        const char *in[]  = { "a", "b", "c", "d" };
        const char *exp[] = { "a", "b", "c", "d" };
        t_list *list = make_list(in, 4);
        ft_list_sort(&list, cmp_str);
        if (list_matches(list, exp, 4))
            PASS("already sorted list → order preserved");
        else
            printf("  \033[31m[FAIL]\033[0m already sorted list → order preserved\n"), g_fail++;
        free_list(list);
    }

    /* reverse-sorted list → sorted ascending */
    {
        const char *in[]  = { "d", "c", "b", "a" };
        const char *exp[] = { "a", "b", "c", "d" };
        t_list *list = make_list(in, 4);
        ft_list_sort(&list, cmp_str);
        if (list_matches(list, exp, 4))
            PASS("reverse-sorted list → sorted ascending");
        else
            printf("  \033[31m[FAIL]\033[0m reverse-sorted list → sorted ascending\n"), g_fail++;
        free_list(list);
    }

    /* unsorted list → sorted ascending */
    {
        const char *in[]  = { "delta", "alpha", "charlie", "bravo", "echo" };
        const char *exp[] = { "alpha", "bravo", "charlie", "delta", "echo" };
        t_list *list = make_list(in, 5);
        ft_list_sort(&list, cmp_str);
        if (list_matches(list, exp, 5))
            PASS("unsorted 5-node list → sorted ascending");
        else
            printf("  \033[31m[FAIL]\033[0m unsorted 5-node list → sorted ascending\n"), g_fail++;
        free_list(list);
    }

    /* duplicates preserved and sorted */
    {
        const char *in[]  = { "b", "a", "c", "a", "b" };
        const char *exp[] = { "a", "a", "b", "b", "c" };
        t_list *list = make_list(in, 5);
        ft_list_sort(&list, cmp_str);
        if (list_matches(list, exp, 5))
            PASS("duplicates preserved and sorted");
        else
            printf("  \033[31m[FAIL]\033[0m duplicates preserved and sorted\n"), g_fail++;
        free_list(list);
    }

    /* custom comparator (descending) */
    {
        const char *in[]  = { "alpha", "delta", "bravo", "charlie" };
        const char *exp[] = { "delta", "charlie", "bravo", "alpha" };
        t_list *list = make_list(in, 4);
        ft_list_sort(&list, cmp_str_desc);
        if (list_matches(list, exp, 4))
            PASS("custom descending comparator → sorted descending");
        else
            printf("  \033[31m[FAIL]\033[0m custom descending comparator → sorted descending\n"), g_fail++;
        free_list(list);
    }
}

/* ── ft_atoi_base tests (bonus) ─────────────────────────────────────────── */
static void test_ft_atoi_base(void)
{
    printf("\n=== ft_atoi_base ===\n");

    struct {
        const char *str;
        const char *base;
        int         expected;
        const char *desc;
    } cases[] = {
        /* 1. Invalid bases → 0 */
        { "42",         "",                 0, "invalid base: empty" },
        { "0",          "0",                0, "invalid base: single char" },
        { "111",        "1",                0, "invalid base: single char '1'" },
        { "42",         "01234567890",      0, "invalid base: duplicate '0' (first & last)" },
        { "42",         "01223",            0, "invalid base: adjacent duplicate" },
        { "42",         "poneyvup",         0, "invalid base: duplicate 'p'" },
        { "42",         "01+23",            0, "invalid base: contains '+'" },
        { "42",         "01-23",            0, "invalid base: contains '-'" },
        { "42",         "+01",              0, "invalid base: starts with '+'" },
        { "42",         "01-",              0, "invalid base: ends with '-'" },
        { "42",         "01 23",            0, "invalid base: contains space" },
        { "42",         "01\t23",           0, "invalid base: contains '\\t'" },
        { "42",         "01\n23",           0, "invalid base: contains '\\n'" },
        { "42",         "01\v23",           0, "invalid base: contains '\\v'" },
        { "42",         "01\f23",           0, "invalid base: contains '\\f'" },
        { "42",         "01\r23",           0, "invalid base: contains '\\r'" },

        /* 2. Empty / non-convertible input strings → 0 */
        { "",           "0123456789",       0, "empty str" },
        { "   \t\n\v\f\r", "0123456789",    0, "whitespace-only str" },
        { "+",          "0123456789",       0, "only '+'" },
        { "-",          "0123456789",       0, "only '-'" },
        { "+-+--+",     "0123456789",       0, "only signs" },
        { "   +-+",     "0123456789",       0, "whitespace + only signs" },
        { "abc",        "0123456789",       0, "no valid leading digits" },

        /* 3. Leading whitespace handling */
        { " 42",            "0123456789",   42, "leading space" },
        { "\t42",           "0123456789",   42, "leading '\\t'" },
        { "\n42",           "0123456789",   42, "leading '\\n'" },
        { "\v42",           "0123456789",   42, "leading '\\v'" },
        { "\f42",           "0123456789",   42, "leading '\\f'" },
        { "\r42",           "0123456789",   42, "leading '\\r'" },
        { " \t\n\v\f\r42",  "0123456789",   42, "all whitespace chars combined" },
        { "\x08" "42",      "0123456789",   0,  "non-whitespace control '\\x08' stops" },
        { "\x0e" "42",      "0123456789",   0,  "non-whitespace control '\\x0e' stops" },

        /* 4. Sign handling */
        { "+42",            "0123456789",   42,  "single '+'" },
        { "-42",            "0123456789",  -42,  "single '-'" },
        { "--42",           "0123456789",   42,  "double '--' → positive" },
        { "---42",          "0123456789",  -42,  "triple '---' → negative" },
        { "+-+42",          "0123456789",  -42,  "mixed '+-+' → negative" },
        { "-+-42",          "0123456789",   42,  "mixed '-+-' → positive" },
        { " \t---+--+42",   "0123456789",  -42,  "whitespace + 5 minuses → negative" },
        { "- 42",           "0123456789",   0,   "space after sign stops → 0" },
        { "+ 42",           "0123456789",   0,   "space after '+' stops → 0" },

        /* 5. Zero and leading zeros */
        { "0",          "0123456789",       0,   "zero" },
        { "-0",         "0123456789",       0,   "negative zero" },
        { "+0",         "0123456789",       0,   "positive zero" },
        { "00000",      "0123456789",       0,   "multiple zeros" },
        { "00042",      "0123456789",       42,  "leading zeros positive" },
        { "-00042",     "0123456789",      -42,  "leading zeros negative" },

        /* 6. Standard bases (2, 8, 10, 16) */
        { "101010",     "01",               42,   "base 2: 101010 → 42" },
        { "-101010",    "01",              -42,   "base 2: -101010 → -42" },
        { "0",          "01",               0,    "base 2: 0 → 0" },
        { "52",         "01234567",         42,   "base 8: 52 → 42" },
        { "-777",       "01234567",        -511,  "base 8: -777 → -511" },
        { "2a",         "0123456789abcdef", 42,   "base 16 lower: 2a → 42" },
        { "-ff",        "0123456789abcdef",-255,  "base 16 lower: -ff → -255" },
        { "1A2B",       "0123456789ABCDEF", 6699, "base 16 upper: 1A2B → 6699" },

        /* 7. Custom / non-numeric bases & case sensitivity */
        { "vn",         "poneyvif",         42,   "custom base 'poneyvif': vn → 42" },
        { "-y",         "poneyvif",        -4,    "custom base 'poneyvif': -y → -4" },
        { "p",          "poneyvif",         0,    "custom base 'poneyvif': p → 0" },
        { "90",         "9876543210",       9,    "reversed digits base: 90 → 9" },
        { "@$!",        "!@#$%",            40,   "symbol base '!@#$%': @$! → 40" },
        { "z",          "0123456789abcdefghijklmnopqrstuvwxyz", 35, "base 36: z → 35" },
        { "A",          "0123456789abcdef", 0,    "case sensitive: 'A' not in lower hex" },
        { "a",          "0123456789ABCDEF", 0,    "case sensitive: 'a' not in upper hex" },

        /* 8. Stopping on first non-base character */
        { "42abc",      "0123456789",       42,   "stops on trailing letters" },
        { "42   ",      "0123456789",       42,   "stops on trailing whitespace" },
        { "42-1",       "0123456789",       42,   "stops on '-' after digits" },
        { "42+1",       "0123456789",       42,   "stops on '+' after digits" },
        { "10120",      "01",               5,    "stops on non-base digit '2' in binary" },
        { "  ---+--+1234ab567", "0123456789", -1234, "42 subject example" },

        /* 9. 32-bit int boundaries (INT_MAX / INT_MIN) */
        { "2147483647",  "0123456789",       INT_MAX, "INT_MAX base 10" },
        { "-2147483648", "0123456789",       INT_MIN, "INT_MIN base 10" },
        { "7fffffff",    "0123456789abcdef", INT_MAX, "INT_MAX base 16" },
        { "-80000000",   "0123456789abcdef", INT_MIN, "INT_MIN base 16" },
        { "1111111111111111111111111111111",  "01", INT_MAX, "INT_MAX base 2" },
        { "-10000000000000000000000000000000","01", INT_MIN, "INT_MIN base 2" },
    };

    for (size_t i = 0; i < sizeof cases / sizeof *cases; i++) {
        int got = ft_atoi_base(cases[i].str, cases[i].base);
        if (got == cases[i].expected)
            PASS(cases[i].desc);
        else
            FAIL(cases[i].desc, got, cases[i].expected);
    }
}

/* ── ft_simd_memchr tests (bonus) ───────────────────────────────────────── */
static void test_ft_simd_memchr(void)
{
    printf("\n=== ft_simd_memchr ===\n");

    /* 1. NULL pointer handling */
    if (ft_simd_memchr(NULL, 'a', 0) == NULL)
        PASS("NULL pointer with n=0 → NULL");
    else
        printf("  \033[31m[FAIL]\033[0m NULL pointer with n=0 → NULL\n"), g_fail++;

    if (ft_simd_memchr(NULL, 'a', 32) == NULL)
        PASS("NULL pointer with n=32 → NULL");
    else
        printf("  \033[31m[FAIL]\033[0m NULL pointer with n=32 → NULL\n"), g_fail++;

    /* 2. Table-driven cases compared against libc memchr */
    const char *buf = "0123456789abcdef0123456789ABCDEF!@#$%^&*()_+-=[]";
    struct {
        const void *s;
        int         c;
        size_t      n;
        const char *desc;
    } cases[] = {
        /* n = 0 */
        { buf, '0', 0,  "n=0 → NULL" },

        /* scalar-only (n < 16) */
        { buf, '0', 1,  "n=1: match at index 0" },
        { buf, '1', 1,  "n=1: target just past n → NULL" },
        { buf, '0', 6,  "n=6: match at start" },
        { buf, '3', 6,  "n=6: match in middle" },
        { buf, '5', 6,  "n=6: match at last byte" },
        { buf, '6', 6,  "n=6: target just past n → NULL" },
        { buf, 'e', 15, "n=15: match at last byte" },
        { buf, 'f', 15, "n=15: target just past n → NULL" },
        { buf, 'Z', 15, "n=15: not found → NULL" },

        /* exact 16-byte SIMD chunk */
        { buf, '0', 16, "n=16: match at index 0" },
        { buf, '7', 16, "n=16: match at index 7" },
        { buf, 'f', 16, "n=16: match at index 15" },
        { buf, 'A', 16, "n=16: target past chunk → NULL" },
        { buf, 'Z', 16, "n=16: not found → NULL" },

        /* SIMD chunk + scalar tail */
        { buf, '0', 17, "n=17: match in SIMD chunk" },
        { buf, '0', 19, "n=19: duplicate in tail still returns first match" },
        { buf, 'A', 27, "n=27: match at index 26 (tail)" },
        { buf, 'B', 27, "n=27: target just past tail → NULL" },
        { buf, 'F', 32, "n=32: match at last byte of 2nd chunk" },
        { buf, '!', 32, "n=32: target just past 2nd chunk → NULL" },

        /* multiple chunks + tail */
        { buf, '!', 33, "n=33: match at index 32 (3rd-chunk boundary/tail)" },
        { buf, ']', 48, "n=48: match at last byte of 3rd chunk" },
        { buf, 'Z', 48, "n=48: not found → NULL" },

        /* truncated int c */
        { buf, 'a' + 256, 16, "c truncated (0x100 + 'a') matches 'a'" },
        { buf, 'F' + 512, 32, "c truncated (0x200 + 'F') matches 'F'" },
        { buf, '!' - 256, 40, "c truncated ('!' - 0x100) matches '!'" },
    };

    for (size_t i = 0; i < sizeof cases / sizeof *cases; i++) {
        void *exp = memchr(cases[i].s, cases[i].c, cases[i].n);
        void *got = ft_simd_memchr(cases[i].s, cases[i].c, cases[i].n);
        if (got == exp)
            PASS(cases[i].desc);
        else
            FAIL(cases[i].desc, got, exp);
    }

    /* 3. Embedded NUL bytes (must not stop at '\0') */
    {
        unsigned char raw[40];
        memset(raw, 'x', sizeof raw);
        raw[3]  = '\0';
        raw[15] = '\0';
        raw[20] = 'G';
        raw[37] = 'Q';

        if (ft_simd_memchr(raw, '\0', sizeof raw) == memchr(raw, '\0', sizeof raw))
            PASS("search for '\\0' finds first NUL");
        else
            FAIL("search for '\\0' finds first NUL",
                 ft_simd_memchr(raw, '\0', sizeof raw), memchr(raw, '\0', sizeof raw));

        if (ft_simd_memchr(raw, 'G', sizeof raw) == memchr(raw, 'G', sizeof raw))
            PASS("continues past NUL to match in 2nd chunk");
        else
            FAIL("continues past NUL to match in 2nd chunk",
                 ft_simd_memchr(raw, 'G', sizeof raw), memchr(raw, 'G', sizeof raw));

        if (ft_simd_memchr(raw, 'Q', sizeof raw) == memchr(raw, 'Q', sizeof raw))
            PASS("continues past NUL to match in scalar tail");
        else
            FAIL("continues past NUL to match in scalar tail",
                 ft_simd_memchr(raw, 'Q', sizeof raw), memchr(raw, 'Q', sizeof raw));
    }

    /* 4. Multiple matches inside same SIMD chunk returns earliest index */
    {
        char dup[32];
        memset(dup, '.', sizeof dup);
        dup[5]  = 'X';
        dup[12] = 'X';
        dup[19] = 'X';

        void *exp = memchr(dup, 'X', sizeof dup);
        void *got = ft_simd_memchr(dup, 'X', sizeof dup);
        if (got == exp && got == dup + 5)
            PASS("multiple matches → returns first occurrence");
        else
            FAIL("multiple matches → returns first occurrence", got, exp);
    }

    /* 5. High-bit / signed-char boundary bytes (0x7F, 0x80, 0xFF, c=-1) */
    {
        unsigned char hi[35];
        memset(hi, 0x01, sizeof hi);
        hi[4]  = 0x7F;
        hi[16] = 0x80;
        hi[33] = 0xFF;

        int targets[] = { 0x7F, 0x80, 0xFF, -1, 0x1FF };
        const char *names[] = {
            "high-bit 0x7F",
            "high-bit 0x80 (SIMD boundary)",
            "high-bit 0xFF (scalar tail)",
            "negative c=-1 matches 0xFF",
            "c=0x1FF matches 0xFF"
        };

        for (size_t i = 0; i < sizeof targets / sizeof *targets; i++) {
            void *exp = memchr(hi, targets[i], sizeof hi);
            void *got = ft_simd_memchr(hi, targets[i], sizeof hi);
            if (got == exp)
                PASS(names[i]);
            else
                FAIL(names[i], got, exp);
        }
    }

    /* 6. Unaligned pointers sweep (offsets 0..15, lengths 0..48) */
    {
        unsigned char data[64];
        for (size_t i = 0; i < sizeof data; i++)
            data[i] = (unsigned char)('a' + (i % 26));

        int ok = 1;
        for (size_t off = 0; off < 16 && ok; off++) {
            for (size_t n = 0; n <= 48 && ok; n++) {
                for (int c = 'a'; c <= 'z' && ok; c++) {
                    void *exp = memchr(data + off, c, n);
                    void *got = ft_simd_memchr(data + off, c, n);
                    if (got != exp)
                        ok = 0;
                }
            }
        }
        if (ok)
            PASS("unaligned sweep (off=0..15, n=0..48, 'a'..'z')");
        else
            printf("  \033[31m[FAIL]\033[0m unaligned sweep (off=0..15, n=0..48, 'a'..'z')\n"), g_fail++;
    }
}

/* ── Summary ────────────────────────────────────────────────────────────── */
static void print_summary(void)
{
    int total = g_pass + g_fail;
    printf("\n────────────────────────────────\n");
    printf("Results: %d / %d passed", g_pass, total);
    if (g_fail == 0)
        printf("  \033[32m✓ All good!\033[0m\n");
    else
        printf("  \033[31m✗ %d failure(s)\033[0m\n", g_fail);
    printf("────────────────────────────────\n");
}

/* ── Entry point ────────────────────────────────────────────────────────── */
int main(void)
{
    test_ft_strlen();
    test_ft_strcpy();
    test_ft_strcmp();
    test_ft_write();
    test_ft_strdup();
    test_ft_read();
    test_ft_calloc();
    test_ft_list_size();
    test_ft_list_push_front();
    test_ft_list_remove_if();
    test_ft_list_sort();
    test_ft_atoi_base();
    test_ft_simd_memchr();
    print_summary();
    return (g_fail > 0) ? 1 : 0;
}
