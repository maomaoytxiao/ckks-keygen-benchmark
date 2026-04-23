# CKKS KeyGen Benchmark

Software baseline benchmark for comparing Cyclone V GX CKKS-KeyGen FPGA
accelerator against CPU implementations (x86 workstation, Raspberry Pi
400 / 3B+). Companion artifact to MS thesis at Arizona State University.

## Parameters
- Q = 0xFFFFFFFFFFE8001 (60-bit NTT-friendly prime, SCALE_BITS=59)
- Multiplicative depth = 1, HEStd_NotSet, BatchSize = N/2
- Ring dimensions: N = 2048, 4096, 8192, 16384
- 10 warmup + 100 measured KeyGen iterations

## Requires
OpenFHE v1.4.0 installed in /usr/local.

## Build

### Raspberry Pi 3B+ (Cortex-A53)
    g++ -O3 -mcpu=cortex-a53 -fopenmp -std=c++17 \
        -I/usr/local/include/openfhe \
        -I/usr/local/include/openfhe/pke \
        -I/usr/local/include/openfhe/core \
        -I/usr/local/include/openfhe/binfhe \
        -I/usr/local/include/openfhe/third-party/include \
        -L/usr/local/lib \
        keygen_bench_60bit_pi.cpp -o keygen_bench \
        -lOPENFHEpke -lOPENFHEcore -lOPENFHEbinfhe

### Raspberry Pi 400 / Pi 4 (Cortex-A72)
Replace `-mcpu=cortex-a53` with `-mcpu=cortex-a72`.

### x86 workstation
Replace `-mcpu=cortex-a53` with `-march=native`.

## Run
    # Set performance governor
    for c in $(seq 0 $(($(nproc)-1))); do
        echo performance | sudo tee /sys/devices/system/cpu/cpu$c/cpufreq/scaling_governor
    done

    # Pin to last core
    taskset -c $(($(nproc)-1)) ./keygen_bench --label pi3b_1400mhz --out result.csv

## Reference measurements
| Platform                                   | N=2048 (ms) | N=4096 (ms) |
|-------------------------------------------|-------------|-------------|
| Intel x86 workstation (OpenFHE, SW)       |    1.70     |    3.53     |
| Raspberry Pi 400 (Cortex-A72 @ 1800 MHz)  |    3.63     |    8.89     |
| Raspberry Pi 400 (Cortex-A72 @ 600 MHz)   |   10.16     |   22.53     |
| Cyclone V GX FPGA accelerator @ 75 MHz    |    8.82     |   18.33     |
| Cyclone V GX FPGA accelerator @ 50 MHz    |   13.10     |   28.20     |
