#include "../include/detector/detector.h"
#include <algorithm>
#include <complex>
#include <cstddef>
#include <cstdlib>
#include <fftw3.h>
#include <iostream>
#include <iterator>
#include <vector>
double *do_fft(std::complex<double> *time_dimesion_set, size_t N) {
  std::cout << "In do_fft" << std::endl;
  std::complex<double> *in, *out = nullptr;
  in = time_dimesion_set;
  out = new std::complex<double>[N];
  double *out_power = new double[N];
  std::cout << "Create all arrays" << std::endl;
  static fftw_plan p;
  p = fftw_plan_dft_1d(N, reinterpret_cast<fftw_complex *>(in),
                       reinterpret_cast<fftw_complex *>(out), FFTW_FORWARD,
                       FFTW_ESTIMATE);
  std::cout << "Create plan" << std::endl;
  fftw_execute(p);
  std::cout << "Execute plan" << std::endl;

  for (size_t i = 0; i < N - 1; i++) {
    out_power[i] = std::pow(std::abs(out[i]) / N, 2);
  }
  std::rotate(out_power, out_power + N / 2, out_power + N);

  std::fill(out_power + N / 2 - 5, out_power + N / 2 + 5,
            *std::min(out_power, out_power + N));
  return out_power;
}

detected_signal *find_signal_stack(double *out_power, size_t N,
                                   double treshhold_dB, double band,
                                   detected_signal *parent) {

  double treshhold =
      *std::min(out_power, (out_power + N)) * std::pow(10, 0.1 * treshhold_dB);

  std::cout << "min_power=" << *std::min(out_power, (out_power + N))
            << std::endl;
  std::cout << "treshhold=" << treshhold << std::endl;
  std::cout << "treshhold_dB=" << treshhold_dB << std::endl;
  bool signal_found = false;

  detected_signal *signal = new detected_signal();

  for (size_t i = 0; i < N - 1; i++) {
    // std::cout << "power=" << out_power[i] << std::endl;
    if (out_power[i] > treshhold && signal_found == false) {
      std::cout << "smth found with power=" << out_power[i] << std::endl;
      signal->borders.first = i;
      std::cout << "borders.first=" << i << std::endl;
      signal_found = true;
    }
    if (out_power[i] < treshhold && signal_found == true) {
    }
    if (signal_found == true && i + 1 == N - 1) {

      signal->borders.second = i;
      std::cout << "borders.second=" << i << std::endl;
      signal_found = false;

      if ((signal->borders.second - signal->borders.first) * 2 /
              (signal->borders.first + signal->borders.second) <
          band) {
        signal->is_wideband = false;
        std::cout << "isnt wide" << std::endl;
        return signal;
      } else {
        signal->is_wideband = true;
        std::cout << "is wide" << std::endl;
        return signal;
      }
    }
  }
  return nullptr;
};

std::vector<detected_signal *> find_signals(double *power, size_t N,
                                            double treshhold_dB, double band) {
  std::cout << "in find_signals" << std::endl;
  std::vector<detected_signal *> result;
  double *current_power = power;
  size_t current_N = N;
  double current_treshhold = treshhold_dB;

  double width = 0;
  size_t offset = 0;

  detected_signal *signal;

  while (signal != nullptr) {
    std::cout << "current_N=" << current_N << std::endl;
    std::cout << "offset=" << offset << std::endl;
    std::cout << "in loop" << std::endl;

    signal = find_signal_stack(current_power, current_N, current_treshhold,
                               band, nullptr);
    if (signal != nullptr) {
      std::cout << "store signal" << "\n\n\n" << std::endl;
      result.push_back(signal);
      width = signal->borders.second - signal->borders.first;
      offset = signal->borders.second;
      current_power += offset;
      current_N -= offset;
    } else {
      std::cout << "nullptr signal, end of arr" << std::endl;
    }
  }
  for (auto i : result) {
    std::cout << "wideband processing" << std::endl;
    if (i->is_wideband) {

      std::cout << "signal=" << i << " is wide" << std::endl;
      auto inter_result = find_signals(power + i->borders.first,
                                       i->borders.second - i->borders.first,
                                       treshhold_dB * 5, band);
      std::cout << "concat vecs" << std::endl;
      result.insert(result.end(), inter_result.begin(), inter_result.end());
    }
  }
  return result;
}
