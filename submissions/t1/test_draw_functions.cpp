#include <mikroplot/window.h>

#include <cmath>
#include <functional>
#include <numbers>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

template <typename T> auto derive(T a, auto f) {
  T h = 0.01;
  return (f(a + h) - f(a)) / h;
}

static const std::vector<std::pair<std::string, std::function<float(float)>>>
    MATH_FUNCTIONS = {
        // Original Functions
        {
            "x^2",
            [](float x) { return x * x; },
        },
        {
            "2x^{3} + 5x^{2} + 6x + 2\\sin(x)",
            [](float x) {
              return 2 * x * x * x + 5 * x * x + 6 * x + 2 * std::sin(x);
            },
        },
        {
            "\\cos(x)",
            [](float x) { return std::cos(x); },
        },
        {
            "e^{x}",
            [](float x) { return std::pow(std::numbers::e, x); },
        },
        {
            "\\ln(x)",
            [](float x) { return std::log(x); },
        },
        {
            "\\sqrt{x}",
            [](float x) { return std::sqrt(x); },
        },
        {
            "\\sin(x) \\cdot 1.2 \\cdot \\cos(x)",
            [](float x) { return std::sin(x) * 1.2f * std::cos(x); },
        },
        {
            "2.3 \\cdot \\sin(x) \\cdot 1.2 \\cdot \\cos(x)",
            [](float x) { return 2.3f * std::sin(x) * 1.2f * std::cos(x); },
        },
        {
            "x^{x}",
            [](float x) { return std::pow(x, x); },
        },
        {
            "\\tan(x)",
            [](float x) { return std::tan(x); },
        },
        {
            "x^4 + 2x^2 + 1",
            [](float x) { return x * x * x * x + 2 * x * x + 1; },
        },
        {
            "\\sin(x) + \\cos(x)",
            [](float x) { return std::sin(x) + std::cos(x); },
        },
        {
            "x \\cdot \\ln(x)",
            [](float x) { return x * std::log(x); },
        },
        {
            "\\frac{1}{x}",
            [](float x) { return 1.0f / x; },
        },
        {
            "\\sin(x^2)",
            [](float x) { return std::sin(x * x); },
        },

        // Derived Functions
        {
            "\\frac{d}{dx}(x^2)",
            [](float x) { return derive(x, [](float a) { return a * a; }); },
        },
        {
            "\\frac{d}{dx}(2x^{3} + 5x^{2} + 6x + 2\\sin(x))",
            [](float x) {
              return derive(x, [](float a) {
                return 2 * a * a * a + 5 * a * a + 6 * a + 2 * std::sin(a);
              });
            },
        },
        {
            "\\frac{d}{dx}(\\cos(x))",
            [](float x) {
              return derive(x, [](float a) { return std::cos(a); });
            },
        },
        {
            "\\frac{d}{dx}(e^{x})",
            [](float x) {
              return derive(
                  x, [](float a) { return std::pow(std::numbers::e, a); });
            },
        },
        {
            "\\frac{d}{dx}(\\ln(x))",
            [](float x) {
              return derive(x, [](float a) { return std::log(a); });
            },
        },
        {
            "\\frac{d}{dx}(\\sqrt{x})",
            [](float x) {
              return derive(x, [](float a) { return std::sqrt(a); });
            },
        },
        {
            "\\frac{d}{dx}(\\sin(x) \\cdot 1.2 \\cdot \\cos(x))",
            [](float x) {
              return derive(
                  x, [](float a) { return std::sin(a) * 1.2f * std::cos(a); });
            },
        },
        {
            "\\frac{d}{dx}(2.3 \\cdot \\sin(x) \\cdot 1.2 \\cdot \\cos(x))",
            [](float x) {
              return derive(x, [](float a) {
                return 2.3f * std::sin(a) * 1.2f * std::cos(a);
              });
            },
        },
        {
            "\\frac{d}{dx}(x^{x})",
            [](float x) {
              return derive(x, [](float a) { return std::pow(a, a); });
            },
        },
        {
            "\\frac{d}{dx}(\\tan(x))",
            [](float x) {
              return derive(x, [](float a) { return std::tan(a); });
            },
        },
        {
            "\\frac{d}{dx}(x^4 + 2x^2 + 1)",
            [](float x) {
              return derive(
                  x, [](float a) { return a * a * a * a + 2 * a * a + 1; });
            },
        },
        {
            "\\frac{d}{dx}(\\sin(x) + \\cos(x))",
            [](float x) {
              return derive(x,
                            [](float a) { return std::sin(a) + std::cos(a); });
            },
        },
        {
            "\\frac{d}{dx}(x \\cdot \\ln(x))",
            [](float x) {
              return derive(x, [](float a) { return a * std::log(a); });
            },
        },
        {
            "\\frac{d}{dx}(\\frac{1}{x})",
            [](float x) { return derive(x, [](float a) { return 1.0f / a; }); },
        },
        {
            "\\frac{d}{dx}(\\sin(x^2))",
            [](float x) {
              return derive(x, [](float a) { return std::sin(a * a); });
            },
        },
};

const std::vector<mikroplot::RGBA> COLOR_PALETTE = {
    mikroplot::RGBA(0x00, 0x00, 0x00, 0x00), // 0  = Transparent black
    mikroplot::RGBA(0x00, 0x00, 0x00),       // 1  = Opaque black
    mikroplot::RGBA(0xFF, 0xFF, 0xFF),       // 2  = white
    mikroplot::RGBA(50, 50, 50),             // 3  = Gray1
    mikroplot::RGBA(100, 100, 100),          // 4  = Gray2
    mikroplot::RGBA(150, 150, 150),          // 5  = Gray3
    mikroplot::RGBA(200, 200, 200),          // 6  = Gray4
    mikroplot::RGBA(250, 250, 250),          // 7  = Gray5
    mikroplot::RGBA(0xFF, 0x00, 0x00),       // 8  = Red
    mikroplot::RGBA(0x00, 0xFF, 0x00),       // 9  = Green
    mikroplot::RGBA(0x00, 0x00, 0xFF),       // 10 = Blue
    mikroplot::RGBA(0x00, 0xFF, 0xFF),       // 11 = Cyan
    mikroplot::RGBA(0xFF, 0x00, 0xFF),       // 12 = Magenta
    mikroplot::RGBA(0xFF, 0xFF, 0x00),       // 13 = Yellow
    mikroplot::RGBA(127, 127, 127),          // 14 = Gray
    mikroplot::RGBA(127, 0x00, 0x00),        // 15 = Dark Red
    mikroplot::RGBA(0x00, 127, 0x00),        // 16 = Dark Green
    mikroplot::RGBA(0x00, 0x00, 127),        // 17 = Dark Blue
    mikroplot::RGBA(0x00, 127, 127),         // 18 = Dark Cyan
    mikroplot::RGBA(127, 0x00, 127),         // 19 = Dark Magenta
    mikroplot::RGBA(127, 127, 0x00),         // 20 = Dark Yellow
    mikroplot::RGBA(255, 174, 0x00),         // 21 = Orange
    mikroplot::RGBA(0x00, 140, 255),         // 22 = Blue
    mikroplot::RGBA(220, 220, 220),          // 23 = Light Gray
};

int main() {
  mikroplot::Window w(512, 512, "Tehtävä 1", COLOR_PALETTE, 2);
  w.update();

  static const std::string submissions_t1_dir_path = "../../../submissions/t1/";
  static const std::string vastaukset_file = "vastaukset.md";

  const auto copy_options = fs::copy_options::update_existing;
  fs::create_directories(submissions_t1_dir_path);

  std::ofstream vastaukset_md(vastaukset_file);

  for (size_t i = 0; i < MATH_FUNCTIONS.size(); i++) {
    const auto &[file_name, function] = MATH_FUNCTIONS[i];

    static const int z = 10;
    w.setScreen(-z, z, -z, z);
    w.drawAxis(23, 23, 2, 1);
    w.drawFunction(function, i < 15 ? 21 : 22, 2);
    w.update();

    const std::string i_str = std::to_string(i);
    const std::string screenshot_file = i_str + ".png";
    w.screenshot(screenshot_file);
    w.update();

    vastaukset_md << "\n";
    vastaukset_md << "![" << i_str << "](./" << screenshot_file << ")" << "\n";
    vastaukset_md << "$$\n" << file_name << "\n$$\n";
    vastaukset_md << "\n";

    fs::copy(screenshot_file, submissions_t1_dir_path + screenshot_file,
             copy_options);
  }

  vastaukset_md.close();

  fs::copy(vastaukset_file, submissions_t1_dir_path + vastaukset_file,
           copy_options);

  return 0;
}
