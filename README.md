# Image processing on x86 CPUs

C++ experiments in CPU image processing, from scalar loops to SSE, AVX2 and asynchronous work sharing.

## How fast is one grayscale conversion?

![Six historical grayscale timings on an i7-6700, from 12.139 ms for the baseline to 2.626 ms for AVX2 and std::async](docs/figures/rgb-to-gray.png)

The original test used an Intel Core i7-6700 at 3.40 GHz, 4032 × 3024 images and 1,000 iterations. OpenCV took **4.287 ms**. Processing 15 pixels per step in SSE took **5.843 ms**, slightly longer than the **5.579 ms** for 12 pixels per step. The chart selects six variants from the same historical table.

[Read the RGB-to-gray implementations](speed_rgb2gray_sse.cpp) · [See the complete historical measurements and original environment](https://github.com/BBuf/Image-processing-algorithm-Speed/blob/b1170cb3b4e84b0826f5b530e604b368d5222fa3/README.md)

## Check grayscale and median filtering

On an x86-64 CPU with AVX2, compare the kernels against independent scalar
references. The tests use synthetic images and require only a C++17 compiler.
Run these commands from the repository root.

```sh
g++ -std=c++17 -O1 -g -mavx2 -pthread -DIMAGE_KERNELS_ONLY \
  -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer \
  speed_rgb2gray_sse.cpp speed_median_filter_3x3_sse.cpp tests/simd_rows.cpp -o /tmp/simd-rows
/tmp/simd-rows
```

- **Grayscale.** The input is BGR with a byte stride. Output rows have exactly
  `width` bytes. Variants 1–5 truncate the Q8 weighted sum. AVX2 variants
  6 and 7 round the Q15 products per channel and saturate the sum. Use the
  matching reference when comparing vector blocks and scalar tails.
- **Row ownership.** At height 33 with two workers, the first owns rows
  0–16 and the second owns 17–32. Smaller images and a zero hardware hint
  use the serial path. The tests include odd heights, padded BGR inputs and
  widths around the 10-, 12- and 15-pixel steps.
- **Median.** The four variants take separate, tightly packed 8-bit input
  and output buffers with one or three channels. Each channel uses its own
  nine samples. The kernels leave the one-pixel border untouched. The demo
  initializes that border from the source.

With OpenCV 4 development files and `pkg-config`, build the two standalone
programs and check the lossless output on generated images.

```sh
for program in speed_rgb2gray_sse speed_median_filter_3x3_sse; do
  g++ -std=c++17 -O2 -mavx2 -pthread "$program.cpp" $(pkg-config --cflags --libs opencv4) -o "/tmp/$program"
done
python3 tests/check_images.py /tmp/speed_rgb2gray_sse /tmp/speed_median_filter_3x3_sse
```

Each program accepts an input path and an output path, e.g.
`/tmp/speed_rgb2gray_sse input.jpg gray.png`. The numbers above predate
these boundary fixes. No new performance measurements are implied.

## Other experiments

- [Sobel edge detection](speed_sobel_edgedetection_sse.cpp) and [Gaussian filtering](speed_gaussian_filter_sse.cpp)
- [Box filtering](speed_box_filter_sse.cpp) and [3 × 3 median filtering](speed_median_filter_3x3_sse.cpp)
- [Local histogram filter framework](speed_histogram_algorithm_framework/)

This repository is preserved as a record of the original CPU experiments.
