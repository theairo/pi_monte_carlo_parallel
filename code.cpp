#include <iostream>
#include <vector>
#include <windows.h>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <chrono>

using namespace std;

struct ThreadData {
    long long points_count;
    unsigned int seed;
    long long inside_counter;
};

inline double random_0_1(unsigned int& seed) {
    return (seed = 1664525u * seed + 1013904223u) / 4294967295.0;
}

DWORD WINAPI monte_carlo_worker(LPVOID param) {
    ThreadData* data = (ThreadData*)param;
    long long local_inside = 0;

    for (long long i = 0; i < data->points_count; ++i) {
        double x = random_0_1(data->seed);
        double y = random_0_1(data->seed);
        if (x * x + y * y <= 1.0) {
            ++local_inside;
        }
    }

    data->inside_counter = local_inside;
    return 0;
}
void run_monte_carlo_experiment(const vector<long long>& n_values, const vector<int>& m_values) {
    const string file_path = "pi_monte_carlo_results.csv";
    ofstream file(file_path);
    
    if (!file.is_open()) {
        cerr << "Не вдалося відкрити файл для запису: " << file_path << '\n';
        return;
    }

    file << "N,M,pi_estimated,accuracy_error,total_time_sec,time_per_point,base_batch,remainder\n";

    for (long long n : n_values) {
        for (int m : m_values) {
            cout << "Розраховуємо N=" << n << ", M=" << m << '\n';

            auto start_time = chrono::high_resolution_clock::now();
            
            vector<HANDLE> threads(m);
            vector<ThreadData> t_data(m);

            const long long base_batch = n / m;
            const long long remainder = n % m;

            for (int i = 0; i < m; ++i) {
                t_data[i].points_count = base_batch + (i < remainder ? 1 : 0);
                t_data[i].seed = static_cast<unsigned int>(time(nullptr) + i * 2654435761u + n);
                
                threads[i] = CreateThread(NULL, 0, monte_carlo_worker, &t_data[i], 0, NULL);
            }
            for (int i = 0; i < m; ++i) {
                WaitForSingleObject(threads[i], INFINITE);
            }

            long long n_ins = 0;
            for (int i = 0; i < m; ++i) {
                n_ins += t_data[i].inside_counter;
                CloseHandle(threads[i]);
            }

            auto end_time = chrono::high_resolution_clock::now();
            double execution_time = chrono::duration<double>(end_time - start_time).count();

            const double pi_estimated = (4.0 * n_ins) / n;
            const double accuracy_error = abs(pi_estimated - acos(-1.0));
            const double time_per_point = execution_time / n;

            file << setprecision(15) 
                 << n << ',' << m << ',' << pi_estimated << ',' << accuracy_error << ',' 
                 << execution_time << ',' << time_per_point << ',' << base_batch << ',' << remainder << '\n';
        }
    }
    cout << "Успіх\n";
}

int main() {
    const vector<long long> target_n = {
        1000000LL, 10000000LL, 100000000LL, 1000000000LL, 10000000000LL, 100000000000LL
    };
    const vector<int> target_m = { 128 };

    run_monte_carlo_experiment(target_n, target_m);
    return 0;
}