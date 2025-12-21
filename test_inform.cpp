#include <gtest/gtest.h>
#include "diagnostics.h"

TEST(InformTest, ComputeUandNju) {
    double A[N + 1];
    for (int i = 0; i <= N; i++) A[i] = 0.01 * (i + 1); // приклад спектру
    double U, nju;
    inform(A, 0.0062, &U, &nju);
    EXPECT_GT(U, 0);
    EXPECT_GT(nju, 0);
}
