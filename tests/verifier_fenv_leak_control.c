/* Deliberately break restoration only in the negative-control build. */
#include <fenv.h>
static int leak_nearest(const fenv_t *env) {
    int rc = fesetenv(env);
    if (!rc && fegetround() == FE_TONEAREST) return fesetround(FE_UPWARD);
    return rc;
}
#define fesetenv leak_nearest
#include "../src/status_certificate.c"
