/* Fexox OS Project, EULA GPLv2
 * FfiTest: checks libffi (calls, structs, closures) on top of musl. Exit code 0 = all passed. */
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <ffi.h>

static int g_fail;
#define CHECK(cond, what) do { \
    if (cond) printf("[ ok ] %s\n", what); \
    else { printf("[FAIL] %s (errno=%d)\n", what, errno); g_fail++; } } while (0)

static int    add3(int a, int b, int c)        { return a + b + c; }
static double mixf(double x, int n, float f)   { return x * n + f; }
typedef struct { int a; double b; char c; } S;
static S      make_s(int a, double b)          { S s = { a, b, 'z' }; return s; }
typedef struct { long x, y, z; } Big;                       /* returned through memory */
static Big    make_big(long v)                 { Big b = { v, v * 2, v * 3 }; return b; }

static void closure_fn(ffi_cif *cif, void *ret, void **args, void *user)
{
    (void)cif;
    *(int *)ret = *(int *)args[0] * *(int *)args[1] + *(int *)user;
}

int main(void)
{
    printf("FfiTest\n");
    ffi_cif cif; ffi_type *at[3]; void *av[3]; ffi_arg rv;

    at[0] = at[1] = at[2] = &ffi_type_sint;
    CHECK(ffi_prep_cif(&cif, FFI_DEFAULT_ABI, 3, &ffi_type_sint, at) == FFI_OK, "prep_cif (int,int,int)");
    int a = 1, b = 20, c = 300;
    av[0] = &a; av[1] = &b; av[2] = &c;
    ffi_call(&cif, FFI_FN(add3), &rv, av);
    CHECK((int)rv == 321, "ffi_call add3");

    at[0] = &ffi_type_double; at[1] = &ffi_type_sint; at[2] = &ffi_type_float;
    CHECK(ffi_prep_cif(&cif, FFI_DEFAULT_ABI, 3, &ffi_type_double, at) == FFI_OK, "prep_cif (double,int,float)");
    double x = 1.5, r2; int n = 4; float f = 0.25f;
    av[0] = &x; av[1] = &n; av[2] = &f;
    ffi_call(&cif, FFI_FN(mixf), &r2, av);
    CHECK(r2 == 6.25, "ffi_call mixed double/int/float (SSE args)");

    ffi_type *st_el[4] = { &ffi_type_sint, &ffi_type_double, &ffi_type_schar, NULL };
    ffi_type st = { 0, 0, FFI_TYPE_STRUCT, st_el };
    at[0] = &ffi_type_sint; at[1] = &ffi_type_double;
    CHECK(ffi_prep_cif(&cif, FFI_DEFAULT_ABI, 2, &st, at) == FFI_OK, "prep_cif returning struct");
    int ia = 7; double db = 2.5; S sr;
    av[0] = &ia; av[1] = &db;
    ffi_call(&cif, FFI_FN(make_s), &sr, av);
    CHECK(sr.a == 7 && sr.b == 2.5 && sr.c == 'z', "ffi_call returns struct");

    ffi_type *bg_el[4] = { &ffi_type_slong, &ffi_type_slong, &ffi_type_slong, NULL };
    ffi_type bg = { 0, 0, FFI_TYPE_STRUCT, bg_el };
    at[0] = &ffi_type_slong;
    CHECK(ffi_prep_cif(&cif, FFI_DEFAULT_ABI, 1, &bg, at) == FFI_OK, "prep_cif returning big struct");
    long lv = 5; Big br;
    av[0] = &lv;
    ffi_call(&cif, FFI_FN(make_big), &br, av);
    CHECK(br.x == 5 && br.y == 10 && br.z == 15, "ffi_call returns big struct (memory)");

    /* closures: need executable memory (mmap PROT_EXEC) */
    void *code = NULL;
    ffi_closure *cl = ffi_closure_alloc(sizeof(ffi_closure), &code);
    CHECK(cl != NULL && code != NULL, "ffi_closure_alloc");
    if (cl) {
        at[0] = at[1] = &ffi_type_sint;
        ffi_cif ccif;
        int bias = 1000;
        CHECK(ffi_prep_cif(&ccif, FFI_DEFAULT_ABI, 2, &ffi_type_sint, at) == FFI_OK, "prep_cif for closure");
        CHECK(ffi_prep_closure_loc(cl, &ccif, closure_fn, &bias, code) == FFI_OK, "ffi_prep_closure_loc");
        int (*fp)(int, int) = (int (*)(int, int))code;
        CHECK(fp(6, 7) == 1042, "call through closure (generated machine code runs)");
        ffi_closure_free(cl);
    }

    printf("FfiTest: %s (%d failed)\n", g_fail ? "FAILED" : "ALL OK", g_fail);
    return g_fail ? 1 : 0;
}
