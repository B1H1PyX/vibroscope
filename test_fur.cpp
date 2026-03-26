#include <gtest/gtest.h>
#include "diagnostics.h"
#include <cmath>

TEST(FurTest, BasicSignal) {
    double x[2 * N];
    for (int i = 0; i < 2 * N; i++) x[i] = sin(2 * M_PI * i / (2 * N));
    double A[N + 1], fi[N + 1];
    fur(x, A, fi, N);
    EXPECT_NEAR(A[1], 1.0 / (2 * N) * (2 * N / 2), 1e-2);
}
