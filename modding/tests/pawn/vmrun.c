#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "amx.h"
#include "amxaux.h"
int AMXAPI amx_CoreInit(AMX *amx);
int AMXAPI amx_FloatInit(AMX *amx);

static int fails, checks;
static cell AMX_NATIVE_CALL n_check(AMX *amx, const cell *p)
{
    ++checks;
    if (!p[1]) { ++fails; printf("  check %d failed\n", (int)p[2]); }
    return 0;
}
static cell AMX_NATIVE_CALL n_print_s(AMX *amx, const cell *p)
{
    cell *c = amx_Address(amx, p[1]);
    char buf[256];
    amx_GetString(buf, c, 0, sizeof buf);
    printf("  [%s] first cell=%d\n", buf, (int)c[0]);
    return 0;
}
static const AMX_NATIVE_INFO nat[] = { {"check", n_check}, {"print_s", n_print_s}, {NULL, NULL} };

int main(int argc, char **argv)
{
    AMX amx;
    size_t size = aux_ProgramSize(argv[1]);
    void *mem = calloc(1, size);
    if (aux_LoadProgram(&amx, argv[1], mem) != AMX_ERR_NONE) { printf("load failed\n"); return 2; }
    amx_CoreInit(&amx);
    amx_FloatInit(&amx);
    if (amx_Register(&amx, nat, -1) != AMX_ERR_NONE) { printf("natives missing\n"); return 2; }
    cell ret;
    int err = amx_Exec(&amx, &ret, AMX_EXEC_MAIN);
    if (err) { printf("exec error %d: %s\n", err, aux_StrError(err)); return 2; }
    printf("%d/%d checks passed\n", checks - fails, checks);
    return fails != 0;
}
