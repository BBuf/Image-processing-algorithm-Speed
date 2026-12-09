# Image processing on x86 CPUs

C++ experiments in CPU image processing, from scalar loops to SSE, AVX2 and asynchronous work sharing.

## How fast is one grayscale conversion?

![Six historical grayscale timings on an i7-6700, from 12.139 ms for the baseline to 2.626 ms for AVX2 and std::async](docs/figures/rgb-to-gray.png)

The original test used an Intel Core i7-6700 at 3.40 GHz, 4032 × 3024 images and 1,000 iterations. OpenCV took **4.287 ms**. Processing 15 pixels per step in SSE took **5.843 ms**, slightly longer than the **5.579 ms** for 12 pixels per step. The chart selects six variants from the same historical table.

[Read the RGB-to-gray implementations](speed_rgb2gray_sse.cpp) · [See the complete historical measurements and original environment](https://github.com/BBuf/Image-processing-algorithm-Speed/blob/b1170cb3b4e84b0826f5b530e604b368d5222fa3/README.md)

## Other experiments

- [Sobel edge detection](speed_sobel_edgedetection_sse.cpp) and [Gaussian filtering](speed_gaussian_filter_sse.cpp)
- [Box filtering](speed_box_filter_sse.cpp) and [3 × 3 median filtering](speed_median_filter_3x3_sse.cpp)
- [Local histogram filter framework](speed_histogram_algorithm_framework/)

This repository is preserved as a record of the original CPU experiments.
