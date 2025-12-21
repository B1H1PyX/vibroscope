#include <iostream>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>

#define M_PI 3.14159
#define N 50

void fur(double x[], double A[], double fi[]);
void obrfur(double x[], double A[], double fi[]);
void inform(double An[], double lambda_n, double* u, double* niu);

int main()
{
    double T, r, k, dzeta, dt;
    double w[2 * N], wprov[2 * N];
    double Aw[N + 1], fiw[N + 1];
    double lambdkvadr = 0.0062;
    double U, nju;

    printf("Enter T, dzeta, k:\n");
    scanf_s("%lf, %lf, %lf", &T, &dzeta, &k);

    if (dzeta >= 1)
    {
        printf("Error: dzeta must be < 1\n");
        return 0;
    }

    dt = (2 * M_PI) / N;
    r = sqrt(1 - dzeta * dzeta);

    for (int i = 0; i < 2 * N; i++)
    {
        w[i] = k / (r * T) *
            exp(-i * dt * r / T) *
            sin(r * i * dt / T);
    }

    fur(w, Aw, fiw);
    obrfur(wprov, Aw, fiw);
    inform(Aw, lambdkvadr, &U, &nju);

    printf("T = %lf\n", T);
    printf("r = %lf\n", r);
    printf("k = %lf\n", k);
    printf("U = %lf\n", U);
    printf("nju = %lf\n", nju);

    return 0;
}

// ==============================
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

// ==============================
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

// ==============================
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
