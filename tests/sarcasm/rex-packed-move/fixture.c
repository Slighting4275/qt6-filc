#include <stdio.h>

double v8_store_roundtrip(double value);
double extended_movdqu_roundtrip(double value, double other);
double extended_movdqa_copy(double value, double other);

int main(void)
{
    const double value = 42.5;
    const double other = -17.25;
    const double store = v8_store_roundtrip(value);
    const double roundtrip = extended_movdqu_roundtrip(value, other);
    const double copy = extended_movdqa_copy(value, other);

    if (store != value || roundtrip != value || copy != value) {
        fprintf(stderr, "Packed moves returned %g, %g, %g, expected %g\n",
                store, roundtrip, copy, value);
        return 1;
    }
    puts("REX-prefixed packed moves preserved the V8 store and high XMM operands");
}
