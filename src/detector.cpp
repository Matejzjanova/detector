#include "../include/detector/detector.h"
#include "sdrlogger/sdrlogger.h"
#include <algorithm>
#include <complex>
#include <cstddef>
#include <cstdlib>
#include <fftw3.h>
#include <iostream>
#include <iterator>
#include <vector>

BaseLogger &logger = BaseLogger::get();

double *do_fft(std::complex<double> *time_dimesion_set, size_t N) {

  logger.init5Levels();
  logger.setLogLevel("ERROR");
  logger("DEBUG") << "In do_fft" << "\n";

  std::complex<double> *in, *out = nullptr;
  in = time_dimesion_set;
  out = new std::complex<double>[N];
  double *out_power = new double[N];

  logger("DEBUG") << "Create all arrays" << "\n";

  static fftw_plan p;
  p = fftw_plan_dft_1d(N, reinterpret_cast<fftw_complex *>(in),
                       reinterpret_cast<fftw_complex *>(out), FFTW_FORWARD,
                       FFTW_ESTIMATE);
  logger("DEBUG") << "Create plan" << "\n";
  fftw_execute(p);

  logger("DEBUG") << "Execute plan" << "\n";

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

  logger("DEBUG") << "min_power=" << *std::min(out_power, (out_power + N))
                  << "\n";
  logger("DEBUG") << "treshhold_dB=" << treshhold_dB << "\n";
  logger("DEBUG") << "treshhold=" << treshhold << "\n";
  bool signal_found = false;

  detected_signal *signal = new detected_signal();

  for (size_t i = 0; i < N - 1; i++) {
    // logger("DEBUG") << "power=" << out_power[i] << "\n";
    if (out_power[i] > treshhold && signal_found == false) {
      logger("INFO") << "smth found with power=" << out_power[i] << "\n";
      signal->borders.first = i;
      logger("INFO") << "borders.first=" << int(i) << "\n";
      signal_found = true;
    }
    if (out_power[i] < treshhold && signal_found == true) {
    }
    if (signal_found == true && i + 1 == N - 1) {

      signal->borders.second = i;
      logger("INFO") << "borders.second=" << int(i) << "\n";
      signal_found = false;

      if ((signal->borders.second - signal->borders.first) * 2 /
              (signal->borders.first + signal->borders.second) <
          band) {
        signal->is_wideband = false;
        logger("DEBUG") << "isnt wide" << "\n";
        return signal;
      } else {
        signal->is_wideband = true;
        logger("DEBUG") << "is wide" << "\n";
        return signal;
      }
    }
  }
  return nullptr;
};

std::vector<detected_signal *> find_signals(double *power, size_t N,
                                            double treshhold_dB, double band) {
  logger("DEBUG") << "in find_signals" << "\n";
  std::vector<detected_signal *> result;
  double *current_power = power;
  size_t current_N = N;
  double current_treshhold = treshhold_dB;

  double width = 0;
  size_t offset = 0;

  detected_signal *signal;

  while (signal != nullptr) {
    logger("DEBUG") << "current_N=" << int(current_N) << "\n";
    logger("DEBUG") << "offset=" << int(offset) << "\n";
    logger("DEBUG") << "in loop" << "\n";

    signal = find_signal_stack(current_power, current_N, current_treshhold,
                               band, nullptr);
    if (signal != nullptr) {
      logger("DEBUG") << "store signal" << "\n\n\n" << "\n";
      result.push_back(signal);
      width = signal->borders.second - signal->borders.first;
      offset = signal->borders.second;
      current_power += offset;
      current_N -= offset;
    } else {
      logger("DEBUG") << "nullptr signal, end of arr" << "\n";
    }
  }
  for (auto i : result) {
    logger("INFO") << "wideband processing" << "\n";
    if (i->is_wideband) {

      // logger("DEBUG") << "signal with width =" <<  << " is wide" << "\n";
      auto inter_result = find_signals(power + i->borders.first,
                                       i->borders.second - i->borders.first,
                                       treshhold_dB * 5, band);
      logger("DEBUG") << "concat vecs" << "\n";
      result.insert(result.end(), inter_result.begin(), inter_result.end());
    }
  }
  return result;
}
