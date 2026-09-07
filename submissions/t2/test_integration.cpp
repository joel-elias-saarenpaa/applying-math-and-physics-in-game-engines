#include <mikroplot/window.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>

namespace fs = std::filesystem;

// static const std::string submissions_dir_path = "../../../submissions/t2/";
static const std::string vastaukset_file = "vastaukset.md";
static const fs::copy_options copy_options = fs::copy_options::update_existing;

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

// Old implementation
// static auto derive(auto f, double x) {
//   //
//   https://stackoverflow.com/questions/1559695/implementing-the-derivative-in-c-c
//   // https://www.johndcook.com/NumericalODEStepSize.pdf
//   double step = sqrt(std::numeric_limits<double>::epsilon());
//
//   double x_n0 = x;
//   double x_n1 = x + step;
//
//   double f_delta = f(x_n1) - f(x_n0);
//   double x_delta = x_n1 - x_n0;
//   double d = f_delta / x_delta;
//
//   if (abs(d) < DBL_EPSILON)
//     return 0.0;
//
//   return d;
// };

// Notes:
//
//
//
//
// The more a function curves, the more error there is. Smaller 'h' reduces
// this error.
// However, computers can't substract numbers accurately. f(x_n1) and
// f(x_n) are very close when 'h' is small.
// Types like double have limited percision, which means the least significant
// bits are rounded.
// When you substract two nearly identical doubles, the result is
// rounding garbage from the last digits.
// If you divide that rounding garbage by a tiny 'h', it gets scaled up, which
// makes the inaccuracies extreme (0.00001 / 0.000000001 = 10000).
//
// TLDR: 'h' needs to be big enough for minimizing rounding error, but small
// enough to minimize function curvature error.
//
// That is why you cant just recursively call derivatives, because the error
// keeps multiplying. Therefore, you need first and second order derivatives,
// which use the original values directly.
//
//
//
//
//
// Noise rule: precision should never be tighter than the noise floor of
// the quantity you're checking.
//
// How to calculate correct error/precision:
//
// 1. Calculate what the code computes:
// double d = (f(x+h) - f(x)) / h;
//
// We want to know how far 'd' is from true f'(x)
//
// 2. Get truncation error (Taylor's theorem),
//
// Calculate f(x+h), where each term is (h^n/n!) * f^(n)(x), where f^(n) is n'th
// derivative and h^2 is pow(h, 2).
//
// f(x+h) = f(x) + (h^1/1!)·f'(x) + (h^2/2!)·f''(x) + (h^3/3!)·f'''(x) + ...
//
// Factorials:
// 2! = 2 × 1         = 2
// 3! = 3 × 2 × 1     = 6
// 4! = 4 × 3 × 2 × 1 = 24
//
// no change                f(x+h) = f(x)
// account for slope        f(x+h) = f(x) + h * f'(x)
// account for curvature    f(x+h) = f(x) + h * f'(x) + (h^2 / 2) * f''(x)
// ...
// If you keep going infinitely, the function will be exactly true,
// but if you stop after finite number of terms, the parts that are not
// calculated are the truncation error/remainder.
//
// If we take the three term Taylor series:
// (f(x+h) = f(x) + h * f'(x) + (h^2/2) * f''(x))
//
// and solve for f'(x), we get:
// f'(x) = (f(x+h) - f(x))/h - (h^2/2)·f''(x)/h - ...
//
// we can see that (f(x+h) - f(x))/h is exactly what derive1 computes:
// double f_delta = f(x + h) - f(x);
// double d = f_delta / h;
//
// Which means that the rest, is the truncation error and that the secant line
// approximation that derive1 calculates is really just Taylor's theorem cut off
// at the first term, ignoring curvature correction etc.
//
// But we dont have to calculate all terms, since they get exponentially smaller
// and we can estimate the error from the biggest/first term that was left out
// from the Taylor series (in this case: (h^2/2) * f''(x)/h ) and simplify it:
// (h^2/2) * f''(x)/h
// = (h^2/h)/2 * f''(x)
// = (h/2) * f''(x)
//
// f''(x) can be negative or positive, but in this case we only care about the
// magnitude of the error, so the final truncation error term is:
// (h/2) * |f''(x)|
//
// 3. Get the rounding error:
//
// double cant store real numbers accurately.
//
// machine epsilon 'E' for double in C++ is:
// std::numeric_limits<double>::epsilon() ≈ 2.220446049250313e-16
//
// for example, if f(x) = 1.198, the smallest possible double that can be stored
// is ≈ E * 1.198 ≈ 2.66e-16
//
// but again, we dont care about the sign, we just want the magnitude of the
// error:
// E * |f(x)|
//
// We are calculating:
// f(x+h) - f(x) / h
//
// In the worst case, the individual errors add up instead of canceling out.
//
// Which means we have to take every f(x) rounding error into account:
// 2 * E * |f(x)|
//
// 'h' is a constant, which means its rounding error doesn't cumulate and we
// dont need to care about it.
//
// 4. Total rounding error
//
// The rounding errors dont depend on 'h', so we can factor that out:
// Truncation Error = E_truncation = (h/2) * |f''(x)| = |f''(x)|/2
// Rounding Error   = E_rounding = 2 * E * |f(x)|
//
// Total Error = E_total = E_truncation + E_rounding
//
// 5. Find the best h
//
// h is too large, the secant line doesn't match the real curve
// h is too small, the tiny h multiplier amplifies the rounding noise
//
// Using E_total-function, we can find the h, where the truncation error and
// rounding error are equal so they cancel out.
//
// If we plot rounding and truncation erros, they will cross at some point, the
// sum of these functions (E_total) represents a curve, where the lowest point
// is near this cross section.
// The lowest point is where truncation error == rounding error, where they
// both cancel out, which gives the maximum possible number of accurate digits.
//
// We can get the lowest point by taking the derivative of E_total, with respect
// to 'h' and setting it equal to 0.
//
// E = Machine Epsilon = std::numeric_limits<double>::epsilon()
// ≈ 2.220446049250313e-16
//
// A = E_truncation = 1/2 * |f''(x)|
// B = E_rounding   = 2 * E * |f(x)|
//
// F(h) = A * h + B / h;
//
// dE/dh = A - B/h^2
//
// A - B/h^2 = 0
// A = B/h^2
// h^2 = B/A
// h = sqrt(B/A)
//
// ..plug the constants etc.
//
// h ≈ sqrt(E)
//
//
//
//
//
//

static auto derive1(auto f, double x) {
  double h = sqrt(std::numeric_limits<double>::epsilon());
  double f_delta = f(x + h) - f(x);
  double d = f_delta / h;
  if (abs(d) < DBL_EPSILON)
    return 0.0;
  return d;
}

static auto derive2(auto f, double x) {
  double h = pow(std::numeric_limits<double>::epsilon(), 0.25);
  double f_delta = f(x + h) - 2.0 * f(x) + f(x - h);
  double d = f_delta / (h * h);
  if (abs(d) < DBL_EPSILON)
    return 0.0;
  return d;
}

// First order (f') Newton-Raphson
static auto newton1(auto f, double x, double precision = 1e-10) {
  double x_n = x;
  for (size_t i = 0;; i++) {
    double y = f(x_n);
    double d1y = derive1(f, x_n); // f'(x_n)

    if (abs(d1y) < DBL_EPSILON)
      return x_n;

    double x_n1 = x_n - (y / d1y);
    double root = abs(f(x_n1));
    // printf("root: %f\n", root);
    if (root < precision)
      return x_n1;
    x_n = x_n1;
  }
};

// Second order (f'') order Newton-Raphson
static auto newton_minimum(auto f, double x, double precision = 1e-6) {
  double x_n = x;
  for (size_t i = 0;; i++) {
    double y = derive1(f, x_n);   // f'(x_n)
    double d2y = derive2(f, x_n); // f''(x_n)

    if (abs(d2y) < DBL_EPSILON)
      return x_n;

    double x_n1 = x_n - (y / d2y);

    // Here we need to check the slope to find where the curvature settles,
    // instead of checking where the f(x) == 0
    double gradient = abs(derive1(f, x_n1));
    // printf("gradient: %f\n", gradient);
    if (gradient < precision)
      return x_n1;
    x_n = x_n1;
  }
}

static void task_0(mikroplot::Window *w, std::ofstream *vastaukset_md) {
  auto f = [](double x) { return pow(x, 3) - 1; };

  static const int z = 10;
  w->setScreen(-z, z, -z, z);
  w->drawAxis(23, 23, 2, 1);
  w->drawFunction(f, 21, 2);
  double x_n0 = 0.5;
  double x_root = newton1(f, x_n0);
  double y_root = f(x_root);

  printf("task_0: (%f, %f)\n", x_root, y_root);

  w->drawCircle({(float)x_root, (float)y_root}, 0.5f, 22);
  w->update();

  const std::string screenshot_file_0 = "0.png";
  w->screenshot(screenshot_file_0);
  w->update();

  fs::copy(screenshot_file_0, SUBMISSIONS_DIR_PATH + screenshot_file_0,
           copy_options);

  *vastaukset_md << "\n";
  *vastaukset_md << "![0](./" << screenshot_file_0 << ")" << "\n";
  *vastaukset_md << "\nF = $" << "x^3 - 1" << "$"
                 << ", Newton-Raphson Root = " << (float)x_root << "\n";
  *vastaukset_md << "\n";
}

static void task_1(mikroplot::Window *w, std::ofstream *vastaukset_md) {
  auto f = [](double x) { return cos(x) - pow(x, 3.0); };

  static const int z = 10;
  w->setScreen(-z, z, -z, z);
  w->drawAxis(23, 23, 2, 1);
  w->drawFunction(f, 21, 2);
  double x_n0 = 0.5;
  double x_root = newton1(f, x_n0);
  double y_root = f(x_root);

  printf("task_1: (%f, %f)\n", x_root, y_root);

  w->drawCircle({(float)x_root, (float)y_root}, 0.5f, 22);
  w->update();

  const std::string screenshot_file_1 = "1.png";
  w->screenshot(screenshot_file_1);
  w->update();

  fs::copy(screenshot_file_1, SUBMISSIONS_DIR_PATH + screenshot_file_1,
           copy_options);

  *vastaukset_md << "\n";
  *vastaukset_md << "![0](./" << screenshot_file_1 << ")" << "\n";
  *vastaukset_md << "\nF = $" << "\\cos(x) - x^3" << "$"
                 << ", Newton-Raphson Root = " << (float)x_root << "\n";
  *vastaukset_md << "\n";
}

static void task_2(mikroplot::Window *w, std::ofstream *vastaukset_md) {
  auto f = [](double x) {
    return (pow(x, 4.0) + 11.0 * pow(x, 3.0) + 8.0 * pow(x, 2.0) + 20.0 * x -
            10.0) /
           1000.0;
  };

  static const int z = 10;
  w->setScreen(-z, z, -z, z);
  w->drawAxis(23, 23, 2, 1);
  w->drawFunction(f, 21, 2);
  double x_n0 = -9.0;
  double x_min = newton_minimum(f, x_n0);
  double y_min = f(x_min);

  printf("task_2: (%f, %f)\n", x_min, y_min);

  w->drawCircle({(float)x_min, (float)y_min}, 0.5f, 22);
  w->update();

  const std::string screenshot_file_2 = "2.png";
  w->screenshot(screenshot_file_2);
  w->update();

  fs::copy(screenshot_file_2, SUBMISSIONS_DIR_PATH + screenshot_file_2,
           copy_options);

  *vastaukset_md << "\n";
  *vastaukset_md << "![0](./" << screenshot_file_2 << ")" << "\n";
  *vastaukset_md
      << "\nF = $"
      << "(x^4 + 11 \\cdot x^3 + 8 \\cdot x^2 + 20 \\cdot x - 10)/1000" << "$"
      << ", Newton-Raphson Minimum = " << (float)x_min << "\n";
  *vastaukset_md << "\n";
}

int main() {
  mikroplot::Window w(512, 512, "Tehtävä 2", COLOR_PALETTE, 2);
  w.update();

  fs::create_directories(SUBMISSIONS_DIR_PATH);
  std::ofstream vastaukset_md(vastaukset_file);

  task_0(&w, &vastaukset_md);
  task_1(&w, &vastaukset_md);
  task_2(&w, &vastaukset_md);

  vastaukset_md.close();
  fs::copy(vastaukset_file, SUBMISSIONS_DIR_PATH + vastaukset_file,
           copy_options);

  return 0;
}
