#include "../include/detector/detector.h"
#include <complex>
#include <cstddef>
#include <cstdlib>
#include <fftw3.h>
#include <vector>
double *do_fft(std::complex<double> *time_dimesion_set, size_t N) {
  // time dimesion arr is smoothed
  std::complex<double> *in, *out;
  in = time_dimesion_set;
  out = new std::complex<double>[N];
  double *out_power = new double[N];
  static fftw_plan p;
  p = fftw_plan_dft_1d(N, reinterpret_cast<fftw_complex *>(in),
                       reinterpret_cast<fftw_complex *>(out), FFTW_FORWARD,
                       FFTW_ESTIMATE);
  fftw_execute(p);

  for (size_t i = 0; i < N - 1; ++i) {
    out_power[i] = std::pow(std::abs(out[i]), 2);
  }
  return out_power;
}

detected_signal *find_signal_stack(double *out_power, size_t N,
                                   double treshhold_dB, double band,
                                   detected_signal *parent) {

  double treshhold =
      *std::min(out_power, (out_power + N)) * std::pow(10, 0.1 * treshhold_dB);

  bool signal_found = false;

  detected_signal *signal = new detected_signal();

  for (size_t i = 0; i < N - 1; i++) {
    if (out_power[i] > treshhold_dB && signal_found == false) {
      signal->borders.first = i;
    }
    if (out_power[i] < treshhold_dB && signal_found == true) {
      signal->borders.second = i;
      signal_found = false;

      if ((signal->borders.first - signal->borders.second) * 2 /
              (signal->borders.first + signal->borders.second) <
          band) {
        signal->is_wideband = false;
      } else {
        signal->is_wideband = true;
      }

      size_t width = signal->borders.second - signal->borders.first;
      size_t right_border = signal->borders.second;

      find_signal_stack(out_power + right_border, width, 4 * treshhold_dB, band,
                        signal);
    }
  }
  if (signal->borders == std::pair<size_t, size_t>{0, 0}) {
    return nullptr;
  }
  return signal;
};

std::vector<detected_signal *> find_signals(double *power, size_t N,
                                            double treshhold_dB, double band) {
  std::vector<detected_signal *> result;
  double *current_power = power;
  double current_N = N;
  double current_treshhold = treshhold_dB;

  double width = 0;
  size_t offset = 0;

  detected_signal *signal;
  while (signal != nullptr) {
    signal = find_signal_stack(current_power, current_N, current_treshhold,
                               band, nullptr);
    result.push_back(signal);

    width = signal->borders.first - signal->borders.second;
    offset = signal->borders.first + signal->borders.second;
    current_power -= offset;
    current_N -= width;
  }
  for (auto i : result) {
    if (i->is_wideband) {
      auto inter_result = find_signals(power - i->borders.first,
                                       i->borders.second - i->borders.first,
                                       treshhold_dB * 5, band);
      result.insert(result.end(), inter_result.begin(), inter_result.end());
    }
  }
  return result;
}
