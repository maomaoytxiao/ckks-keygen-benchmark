// keygen_bench_60bit_pi.cpp
#include <iostream>
#include <fstream>
#include <chrono>
#include <vector>
#include <numeric>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <string>
#include <cstdlib>
#include <sys/resource.h>
#include "openfhe.h"

using namespace lbcrypto;
using namespace std::chrono;

static constexpr int SCALE_BITS = 59;
static constexpr int N_WARMUP = 10;
static constexpr int N_TRIALS = 100;
static const std::vector<int> RING_DIMS = { 2048, 4096, 8192, 16384 };

struct Stats {
    int N; double avg_ms, std_ms, min_ms, max_ms;
    long peak_rss_kb;
};

static long get_peak_rss_kb() {
    struct rusage ru;
    getrusage(RUSAGE_SELF, &ru);
    return ru.ru_maxrss;
}

static Stats BenchmarkN(int ring_dim) {
    CCParams<CryptoContextCKKSRNS> parameters;
    parameters.SetSecurityLevel(HEStd_NotSet);
    parameters.SetMultiplicativeDepth(1);
    parameters.SetScalingModSize(SCALE_BITS);
    parameters.SetBatchSize(ring_dim / 2);
    parameters.SetRingDim(ring_dim);
    auto cc = GenCryptoContext(parameters);
    cc->Enable(PKE);

    for (int i = 0; i < N_WARMUP; i++) { auto k = cc->KeyGen(); (void)k; }

    std::vector<double> times_ms(N_TRIALS);
    for (int i = 0; i < N_TRIALS; i++) {
        auto t0 = high_resolution_clock::now();
        auto k = cc->KeyGen();
        auto t1 = high_resolution_clock::now();
        times_ms[i] = duration<double, std::milli>(t1 - t0).count();
        (void)k;
    }

    double sum = std::accumulate(times_ms.begin(), times_ms.end(), 0.0);
    double avg = sum / N_TRIALS;
    double min_t = *std::min_element(times_ms.begin(), times_ms.end());
    double max_t = *std::max_element(times_ms.begin(), times_ms.end());
    double sq = 0.0;
    for (double t : times_ms) sq += (t - avg) * (t - avg);
    double std_ms = std::sqrt(sq / N_TRIALS);
    return { ring_dim, avg, std_ms, min_t, max_t, get_peak_rss_kb() };
}

int main(int argc, char** argv) {
    std::string label = "pi3b";
    std::string out_csv = "keygen_bench_pi3b.csv";
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (i + 1 >= argc) break;
        std::string v = argv[++i];
        if (a == "--label") label = v;
        else if (a == "--out") out_csv = v;
    }
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "OpenFHE CKKS KeyGen edge baseline\n";
    std::cout << "  log_2 Q = " << SCALE_BITS << " bits, warmup=" << N_WARMUP
              << ", trials=" << N_TRIALS << ", label=" << label << "\n\n";

    std::vector<Stats> results;
    for (int N : RING_DIMS) {
        std::cout << "Running N = " << N << " ... " << std::flush;
        try {
            Stats s = BenchmarkN(N);
            std::cout << "done (" << s.avg_ms << " ms avg, " << s.std_ms << " ms std)\n";
            results.push_back(s);
        } catch (const std::exception& e) {
            std::cerr << "FAILED: " << e.what() << "\n";
            results.push_back({ N, -1, -1, -1, -1, -1 });
        }
    }

    std::cout << "\nResults:\n";
    std::cout << "+--------+-----------+-----------+-----------+-----------+\n";
    std::cout << "|   N    | mean (ms) | std (ms)  | min (ms)  | max (ms)  |\n";
    std::cout << "+--------+-----------+-----------+-----------+-----------+\n";
    for (const auto& s : results) {
        std::cout << "| " << std::setw(6) << s.N << " | " << std::setw(9) << s.avg_ms
                  << " | " << std::setw(9) << s.std_ms << " | " << std::setw(9) << s.min_ms
                  << " | " << std::setw(9) << s.max_ms << " |\n";
    }
    std::cout << "+--------+-----------+-----------+-----------+-----------+\n";

    std::ofstream csv(out_csv);
    csv << "label,N,scale_bits,trials,mean_ms,std_ms,min_ms,max_ms,peak_rss_kb\n";
    csv << std::fixed << std::setprecision(6);
    for (const auto& s : results) {
        csv << label << "," << s.N << "," << SCALE_BITS << "," << N_TRIALS << ","
            << s.avg_ms << "," << s.std_ms << "," << s.min_ms << "," << s.max_ms
            << "," << s.peak_rss_kb << "\n";
    }
    std::cout << "\nCSV: " << out_csv << "\n";
    return 0;
}
