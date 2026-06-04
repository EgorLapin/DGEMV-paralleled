#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <iomanip>
#include <cmath>
#include <cstring>
#include <algorithm>
#include <functional>

void serial_init(double *matrix, double *vector, long long N)
{
    for (long long i = 0; i < N; ++i)
    {
        double vi = (i + 1) * 0.001;
        vector[i] = vi;
        for (long long j = 0; j < N; ++j)
        {
            matrix[i * N + j] = (i + 1) * (j + 1) * 0.001;
        }
    }
}

void serial_mult(const double *matrix, const double *vector, double *result, long long N)
{
    for (long long i = 0; i < N; ++i)
    {
        double sum = 0.0;
        for (long long j = 0; j < N; ++j)
        {
            sum += matrix[i * N + j] * vector[j];
        }
        result[i] = sum;
    }
}

void parallel_init(double *matrix, double *vector, long long N, long long start, long long end)
{
    for (long long i = start; i < end; ++i)
    {
        double vi = (i + 1) * 0.001;
        vector[i] = vi;
        for (long long j = 0; j < N; ++j)
        {
            matrix[i * N + j] = (i + 1) * (j + 1) * 0.001;
        }
    }
}

void parallel_mult(const double *matrix, const double *vector, double *result, long long N, long long start, long long end)
{
    for (long long i = start; i < end; ++i)
    {
        double sum = 0.0;
        for (long long j = 0; j < N; ++j)
        {
            sum += matrix[i * N + j] * vector[j];
        }
        result[i] = sum;
    }
}

double run_serial(long long N, double *matrix, double *vector, double *result)
{
    auto start = std::chrono::steady_clock::now();
    serial_init(matrix, vector, N);
    serial_mult(matrix, vector, result, N);
    auto end = std::chrono::steady_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    return elapsed.count();
}

double run_parallel(long long N, unsigned int p, double *matrix, double *vector, double *result)
{
    std::vector<std::thread> threads;
    threads.reserve(p);

    auto init_start = std::chrono::steady_clock::now();

    long long chunk_size = N / p;
    long long remainder = N % p;
    long long start_row = 0;
    for (unsigned int t = 0; t < p; ++t)
    {
        long long end_row = start_row + chunk_size + (t < remainder ? 1 : 0);
        threads.emplace_back(parallel_init, matrix, vector, N, start_row, end_row);
        start_row = end_row;
    }
    for (auto &th : threads)
    {
        th.join();
    }
    auto init_end = std::chrono::steady_clock::now();

    threads.clear();
    auto mult_start = std::chrono::steady_clock::now();
    start_row = 0;
    for (unsigned int t = 0; t < p; ++t)
    {
        long long end_row = start_row + chunk_size + (t < remainder ? 1 : 0);
        threads.emplace_back(parallel_mult, matrix, vector, result, N, start_row, end_row);
        start_row = end_row;
    }
    for (auto &th : threads)
    {
        th.join();
    }
    auto mult_end = std::chrono::steady_clock::now();

    std::chrono::duration<double> total = mult_end - init_start;
    return total.count();
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        std::cerr << "Недостаточно аргументов (надо >= 2): " << argv[0] << " N [p1 p2 ...]\n";
        return 1;
    }

    long long N = std::stoll(argv[1]);
    std::vector<unsigned int> threads_list;
    for (int i = 2; i < argc; ++i)
    {
        threads_list.push_back(std::stoi(argv[i]));
    }

    if (threads_list.empty())
    {
        threads_list = {1, 2, 4, 7, 8, 16, 20, 40};
    }

    bool has_serial = (std::find(threads_list.begin(), threads_list.end(), 1) != threads_list.end());

    std::vector<double> matrix(N * N);
    std::vector<double> vector(N);
    std::vector<double> result(N);

    std::cout << "Размер матрицы: " << N << "x" << N << "\n";
    std::cout << "Память под матрицу: " << (N * N * sizeof(double) / (1024.0 * 1024.0 * 1024.0)) << " GiB\n\n";

    double T1 = 0.0;
    bool T1_measured = false;

    std::cout << std::left << std::setw(8) << "p"
              << std::setw(15) << "Время (с)    "
              << std::setw(15) << "Ускорение (S_p)" << "\n";
    std::cout << std::string(38, '-') << "\n";

    for (unsigned int p : threads_list)
    {
        double time_val;
        if (p == 1)
        {
            time_val = run_serial(N, matrix.data(), vector.data(), result.data());
            T1 = time_val;
            T1_measured = true;
        }
        else
        {
            time_val = run_parallel(N, p, matrix.data(), vector.data(), result.data());
        }

        double speedup = 0.0;
        if (T1_measured && T1 > 0.0)
        {
            speedup = T1 / time_val;
        }

        std::cout << std::left << std::setw(8) << p
                  << std::fixed << std::setprecision(6) << std::setw(15) << time_val;
        if (p == 1)
        {
            std::cout << std::setw(15) << "1 (база)";
        }
        else
        {
            std::cout << std::setw(15) << std::setprecision(4) << speedup;
        }
        std::cout << "\n";
    }

    std::cout << "\nпервые 5: ";
    for (int i = 0; i < 5 && i < N; ++i)
    {
        std::cout << result[i] << " ";
    }
    std::cout << "\n";

    return 0;
}