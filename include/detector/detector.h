#include <complex>
#include <fftw3.h>
#include <utility>
#include <vector>

struct detected_signal {
  bool is_wideband;
  bool is_nested;
  std::pair<size_t, size_t> borders = {0, 0};
};

double *do_fft(std::complex<double> *time_dimesion_set, size_t N);

detected_signal *find_signal_stack(double *out_power, size_t N,
                                   double treshhold_dB, double band,
                                   detected_signal *parent);

std::vector<detected_signal *> find_signals(double *power, size_t N,
                                            double treshhold_dB, double band);
