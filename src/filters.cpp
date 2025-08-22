#include <algorithm>
#include <cmath>
#include <cstdint>
#include <emscripten/emscripten.h>
#include <stdint.h>
#include <vector>

extern "C" {

EMSCRIPTEN_KEEPALIVE
void contrast(uint8_t *data, int w, int h) {
}

EMSCRIPTEN_KEEPALIVE
void grayscale(uint8_t *data, int w, int h) {
  const int n = w * h * 4;
  for (int i = 0; i + 3 < n; i += 4) {
    uint8_t y = (uint8_t)((data[i] + data[i + 1] + data[i + 2]) / 3);
    data[i] = data[i + 1] = data[i + 2] = y; // keep alpha
  }
}

EMSCRIPTEN_KEEPALIVE
void box_blur(uint8_t *data, int w, int h) {
  std::vector<uint8_t> out(w * h * 4);
  auto idx = [&](int x, int y) { return (y * w + x) * 4; };
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      int r = 0, g = 0, b = 0, a = 0, c = 0;
      for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
          int xx = std::min(std::max(x + dx, 0), w - 1);
          int yy = std::min(std::max(y + dy, 0), h - 1);
          int i = idx(xx, yy);
          r += data[i + 0];
          g += data[i + 1];
          b += data[i + 2];
          a += data[i + 3];
          ++c;
        }
      }
      int o = idx(x, y);
      out[o + 0] = (uint8_t)(r / c);
      out[o + 1] = (uint8_t)(g / c);
      out[o + 2] = (uint8_t)(b / c);
      out[o + 3] = (uint8_t)(a / c);
    }
  }
  std::copy(out.begin(), out.end(), data);
}

EMSCRIPTEN_KEEPALIVE
void sobel(uint8_t *data, int w, int h) {
  std::vector<float> gray(w * h);
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
      int i = (y * w + x) * 4;
      gray[y * w + x] = (data[i] + data[i + 1] + data[i + 2]) / 3.0f;
    }
  auto clamp255 = [](int v) { return (uint8_t)std::min(std::max(v, 0), 255); };
  int gxK[3][3] = {{-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1}};
  int gyK[3][3] = {{1, 2, 1}, {0, 0, 0}, {-1, -2, -1}};
  std::vector<uint8_t> out(w * h * 4);
  auto idx = [&](int x, int y) { return (y * w + x) * 4; };

  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
      float gx = 0, gy = 0;
      for (int ky = -1; ky <= 1; ++ky)
        for (int kx = -1; kx <= 1; ++kx) {
          int xx = std::min(std::max(x + kx, 0), w - 1);
          int yy = std::min(std::max(y + ky, 0), h - 1);
          gx += gray[yy * w + xx] * gxK[ky + 1][kx + 1];
          gy += gray[yy * w + xx] * gyK[ky + 1][kx + 1];
        }
      int mag = (int)std::sqrt(gx * gx + gy * gy);
      int o = idx(x, y);
      uint8_t m = clamp255(mag);
      out[o] = out[o + 1] = out[o + 2] = m;
      out[o + 3] = data[o + 3];
    }
  std::copy(out.begin(), out.end(), data);
}
}
