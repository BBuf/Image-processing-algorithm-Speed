#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using Byte = unsigned char;
using Filter = void(Byte*, Byte*, int, int, int);
extern Filter RGB2Y_1, RGB2Y_2, RGB2Y_3, RGB2Y_4, RGB2Y_5, RGB2Y_6, RGB2Y_7;
extern Filter MedianBlur3X3_Ori, MedianBlur3X3_Faster;
extern Filter MedianBlur3X3_Fastest, MedianBlur3X3_Fastest_AVX;

using Bytes = std::vector<Byte>;

static Bytes pixels(std::size_t size) {
    static std::mt19937 rng(3817);
    Bytes data(size);
    for (auto& x : data) x = static_cast<Byte>(rng());
    return data;
}

static int checked = 0;

static void check(Filter* filter, const char* name, Bytes& src, const Bytes& expected,
                  int width, int height, int stride) {
    Bytes actual(expected.size(), 0xa5);
    filter(src.data(), actual.data(), width, height, stride);
    auto mismatch = std::mismatch(expected.begin(), expected.end(), actual.begin());
    if (mismatch.first != expected.end()) {
        throw std::runtime_error(std::string(name) + " at " + std::to_string(width) +
            "x" + std::to_string(height) + " stride=" + std::to_string(stride) +
            " byte=" + std::to_string(mismatch.first - expected.begin()) +
            " expected=" + std::to_string(*mismatch.first) +
            " actual=" + std::to_string(*mismatch.second));
    }
    ++checked;
}

static void gray(int w, int h, int padding) {
    const int step = 3 * w + padding;
    Bytes input = pixels(step * h);
    Bytes q8(w * h), q15(w * h);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const Byte* p = input.data() + y * step + x * 3;
            q8[y * w + x] = (29 * p[0] + 150 * p[1] + 77 * p[2]) / 256;
            // AVX2 rounds each weighted channel before the saturating sum.
            int sum = 0;
            const int weights[] = {3736, 19235, 9798};
            for (int c = 0; c < 3; ++c) {
                sum += (weights[c] * p[c] + 16384) / 32768;
            }
            q15[y * w + x] = std::min(255, sum);
        }
    }
    check(RGB2Y_1, "scalar", input, q8, w, h, step);
    check(RGB2Y_2, "unrolled", input, q8, w, h, step);
    check(RGB2Y_3, "indexed", input, q8, w, h, step);
    check(RGB2Y_4, "SSE 12", input, q8, w, h, step);
    check(RGB2Y_5, "SSE 15", input, q8, w, h, step);
    check(RGB2Y_6, "AVX2", input, q15, w, h, step);
    check(RGB2Y_7, "async AVX2", input, q15, w, h, step);
}

static void median(int w, int h, int channels) {
    int step = w * channels;
    Bytes input = pixels(step * h);
    Bytes expected(input.size(), 0xa5);
    for (int y = 1; y + 1 < h; ++y) {
        for (int x = 1; x + 1 < w; ++x) {
            for (int c = 0; c < channels; ++c) {
                std::array<Byte, 9> values;
                int index = 0;
                for (int dy = -1; dy <= 1; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        values[index++] = input[(y + dy) * step + (x + dx) * channels + c];
                    }
                }
                std::sort(values.begin(), values.end());
                expected[y * step + x * channels + c] = values[4];
            }
        }
    }
    check(MedianBlur3X3_Ori, "qsort", input, expected, w, h, step);
    check(MedianBlur3X3_Faster, "sorting network", input, expected, w, h, step);
    check(MedianBlur3X3_Fastest, "SSE median", input, expected, w, h, step);
    check(MedianBlur3X3_Fastest_AVX, "AVX2 median", input, expected, w, h, step);
}

int main() {
    try {
        for (int w = 1; w <= 73; ++w) {
            for (int h : {1, 2, 3, 7, 15, 16, 17, 31, 32, 33}) {
                gray(w, h, 0);
                median(w, h, 1);
                median(w, h, 3);
            }
        }
        for (int h : {0, 1, 15, 33, 47, 48, 49, 65, 99}) {
            gray(37, h, 5);
        }
        median(0, 3, 1);
        median(3, 0, 3);
        std::cout << checked << " image comparisons passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
