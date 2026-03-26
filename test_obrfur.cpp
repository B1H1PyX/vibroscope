#include <gtest/gtest.h>
#include "diagnostics.h"
#include <cmath>

TEST(ObrfurTest, RestoreSignal) {
    double x[2 * N], x_restored[2 * N];
    for (int i = 0; i < 2 * N; i++) x[i] = sin(2 * M_PI * i / (2 * N));
    double A[N + 1], fi[N + 1];
    fur(x, A, fi, N);
    obrfur(x_restored, A, fi, N);
    for (int i = 0; i < 2 * N; i++)
        EXPECT_NEAR(x[i], x_restored[i], 1e-2);
}
