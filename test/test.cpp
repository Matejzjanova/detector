#include "../include/detector/detector.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <fstream>
#include <gtest/gtest.h>
#include <ostream>
#include <vector>
class TestDetector : public ::testing::Test {
public:
  std::complex<double> *rect;
  double *small;
  double *result;

  std::complex<double> *modRect;
  std::vector<detected_signal *> signals;

  std::fstream in;

  size_t _2_n = pow(2, 14);

  TestDetector() {
    rect = new std::complex<double>[256];
    std::fill_n(rect, 100, 10);
    std::fill_n(rect + 100, 56, 10000);
    std::fill_n(rect + 156, 100, 10);

    small = new double[32];
    std::fill_n(small, 8, 10);
    std::fill_n(small + 8, 16, 10000);
    std::fill_n(small + 24, 8, 10);

    modRect = new std::complex<double>[256];
    for (int i = 0; i != 100; i++) {
      modRect[i] = 10;
    }
    for (int i = 0; i != 100; i++) {
      modRect[i] = 10000 * std::sin(i * 2 * M_1_PI * 10000);
    }
    for (int i = 0; i != 56; i++) {
      modRect[i] = 10;
    }

    in.open("test.raw");
    radioSpertrumFloat = new std::complex<float>[_2_n];
    in.read(reinterpret_cast<char *>(radioSpertrumFloat),
            _2_n * sizeof(std::complex<float>));

    in.close();

    radioSpertrumDouble = new std::complex<double>[_2_n];
    std::copy(radioSpertrumFloat, radioSpertrumFloat + _2_n,
              radioSpertrumDouble);
  }
  std::complex<float> *radioSpertrumFloat;
  std::complex<double> *radioSpertrumDouble;
};

TEST_F(TestDetector, testSink) {
  ASSERT_NE(rect, nullptr);
  ASSERT_NO_THROW(result = do_fft(rect, 256));
  // std::cout << "[ ";
  // for (int i = 0; i < 256; i++) {
  //   std::cout << result[i] << " ";
  // }
  // std::cout << " ]";
}

TEST_F(TestDetector, testModSink) {
  ASSERT_NO_THROW(result = do_fft(modRect, 256));

  std::ofstream file("testModSink", std::ios::out);

  for (int i = 0; i != 256; i++) {
    file << result[i] << std::endl;
  }
}

TEST_F(TestDetector, testDetect) {
  ASSERT_NO_THROW(signals = find_signals((double *)small, 32, 10, 1000));
}

TEST_F(TestDetector, testRadioSpectrum) {
  ASSERT_NO_THROW(result = do_fft(radioSpertrumDouble, _2_n));
  std::fstream out("radioSpectrum.bin", std::ios::out);
  out.write(reinterpret_cast<char *>(result), _2_n * sizeof(double));
  out.close();
  ASSERT_NO_THROW(signals = find_signals(result, _2_n, 2, 0.5));
}
