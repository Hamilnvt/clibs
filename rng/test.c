#include <stdio.h>
#include <time.h>

#define RNG_IMPLEMENTATION
#include "rng.h"

int main(void)
{
    RNG rng;

    rng_init(&rng, time(NULL));

    uint64_t x = rng_generate(&rng);
    printf("%llu\n", x);

    double lf = rng_generate_double(&rng);
    printf("%lf\n", lf);

    bool b = rng_bernoulli(&rng, 0.33);
    printf("success? %s\n", b ? "true" : "false");

    int64_t y = rng_range(&rng, -67, 420);
    printf("%lld\n", y);

    return 0;
}
