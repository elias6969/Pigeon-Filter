#include <algorithm>
#include <cmath>
#include <cstdint>
#include <emscripten/bind.h>
#include <emscripten/val.h>
#include <vector>

using emscripten::typed_memory_view;
using emscripten::val;

class Image {
public:
  Image(int w, int h) : w_(w), h_(h), pixels_(w * h * 4, 0) {}

  int width() const { return w_; }
  int height() const { return h_; }

  void load(val jsUint8Array) {
    const size_t n = jsUint8Array["length"].as<size_t>();
    pixels_.resize(n);
    val view = val(typed_memory_view(pixels_.size(), pixels_.data()));
    view.call<void>("set", jsUint8Array);
  }

  val pixelsView() {
    return val(typed_memory_view(pixels_.size(), pixels_.data()));
  }

  void grayscale() {
    for (size_t i = 0; i + 3 < pixels_.size(); i += 4) {
      uint8_t y = uint8_t((pixels_[i] + pixels_[i + 1] + pixels_[i + 2]) / 3);
      pixels_[i] = pixels_[i + 1] = pixels_[i + 2] = y;
    }
  }

  void boxBlur() {
    std::vector<uint8_t> out = pixels_;
    auto idx = [&](int x, int y) { return (y * w_ + x) * 4; };
    for (int y = 1; y < h_ - 1; ++y)
      for (int x = 1; x < w_ - 1; ++x) {
        int r = 0, g = 0, b = 0;
        for (int dy = -1; dy <= 1; ++dy)
          for (int dx = -1; dx <= 1; ++dx) {
            size_t i = idx(x + dx, y + dy);
            r += pixels_[i];
            g += pixels_[i + 1];
            b += pixels_[i + 2];
          }
        size_t o = idx(x, y);
        out[o] = uint8_t(r / 9);
        out[o + 1] = uint8_t(g / 9);
        out[o + 2] = uint8_t(b / 9);
        out[o + 3] = pixels_[o + 3];
      }
    pixels_.swap(out);
  }

  void sobel() {
    auto gray = std::vector<float>(w_ * h_);
    for (int y = 0; y < h_; ++y)
      for (int x = 0; x < w_; ++x) {
        size_t i = (y * w_ + x) * 4;
        gray[y * w_ + x] =
            (pixels_[i] + pixels_[i + 1] + pixels_[i + 2]) / 3.0f;
      }
    auto out = pixels_;
    int gxK[3][3] = {{-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1}};
    int gyK[3][3] = {{1, 2, 1}, {0, 0, 0}, {-1, -2, -1}};
    for (int y = 1; y < h_ - 1; ++y)
      for (int x = 1; x < w_ - 1; ++x) {
        float gx = 0, gy = 0;
        for (int ky = -1; ky <= 1; ++ky)
          for (int kx = -1; kx <= 1; ++kx) {
            float v = gray[(y + ky) * w_ + (x + kx)];
            gx += v * gxK[ky + 1][kx + 1];
            gy += v * gyK[ky + 1][kx + 1];
          }
        int mag = std::clamp(int(std::sqrt(gx * gx + gy * gy)), 0, 255);
        size_t i = (y * w_ + x) * 4;
        out[i] = out[i + 1] = out[i + 2] = uint8_t(mag);
      }
    pixels_.swap(out);
  }

private:
  int w_, h_;
  std::vector<uint8_t> pixels_;
};

EMSCRIPTEN_BINDINGS(ImageLab) {
  emscripten::class_<Image>("Image")
      .constructor<int, int>()
      .function("width", &Image::width)
      .function("height", &Image::height)
      .function("load", &Image::load)
      .function("pixelsView", &Image::pixelsView)
      .function("grayscale", &Image::grayscale)
      .function("boxBlur", &Image::boxBlur)
      .function("sobel", &Image::sobel);
}
