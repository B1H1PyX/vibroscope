#include <cmath>
#include "diagnostics.h"

void fur(double x[], double A[], double fi[])
{
    double a[N + 1], b[N + 1];
    double s1, s2;

    for (int k = 0; k <= N; k++)
    {
        s1 = 0;
        s2 = 0;
        for (int i = 0; i < 2 * N - 1; i++)
        {
            s1 += x[i] * cos(M_PI * i * k / N);
            s2 += x[i] * sin(M_PI * i * k / N);
        }

        a[k] = s1 / N;
        b[k] = s2 / N;
        A[k] = sqrt(a[k] * a[k] + b[k] * b[k]);

        if (A[k] != 0)
            fi[k] = atan2(b[k], a[k]);
        else
            fi[k] = 0;
    }
}

void obrfur(double x[], double A[], double fi[])
{
    double s;

    for (int i = 0; i < 2 * N; i++)
    {
        s = 0;
        for (int k = 1; k <= N; k++)
            s += A[k] * sin(M_PI * i * k / N + fi[k]);

        x[i] = A[0] / 2 + s + A[N] * cos(M_PI * i) / 2;
    }
}

void inform(double An[], double lambda_n, double* u, double* ny)
{
    double s_u = 0, s_h = 0;
    double Un, Hn;

    for (int k = 1; k < N - 1; k++)
    {
        if (An[k] > lambda_n)
        {
            s_u += 1.0 / (k + 0.5) * log(An[k] / lambda_n);
            s_h += log(An[k] / lambda_n);
        }
    }

    Un = ((log(An[0] / lambda_n) + log(An[N - 1] / lambda_n)) / 2.0 + s_u);
    Hn = ((log(An[0] / lambda_n) + log(An[N - 1] / lambda_n)) / 2.0 + s_h);

    *u = Un;
    *ny = Hn / Un;
}
