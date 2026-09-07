#include <mikroplot/window.h>

#include <cmath>
#include <cfloat>
#include <functional>
#include <numbers>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

static const std::string submissions_dir_path = "../../../submissions/t2/";
static const std::string vastaukset_file = "vastaukset.md";
static const fs::copy_options copy_options = fs::copy_options::update_existing;

const std::vector<mikroplot::RGBA> COLOR_PALETTE = {
	mikroplot::RGBA(0x00,0x00,0x00,0x00),	// 0  = Transparent black
	mikroplot::RGBA(0x00,0x00,0x00),		// 1  = Opaque black
	mikroplot::RGBA(0xFF,0xFF,0xFF),		// 2  = white
	mikroplot::RGBA(50,50,50),				// 3  = Gray1
	mikroplot::RGBA(100,100,100),			// 4  = Gray2
	mikroplot::RGBA(150,150,150),			// 5  = Gray3
	mikroplot::RGBA(200,200,200),			// 6  = Gray4
	mikroplot::RGBA(250,250,250),			// 7  = Gray5
	mikroplot::RGBA(0xFF,0x00,0x00),		// 8  = Red
	mikroplot::RGBA(0x00,0xFF,0x00),		// 9  = Green
	mikroplot::RGBA(0x00,0x00,0xFF),		// 10 = Blue
	mikroplot::RGBA(0x00,0xFF,0xFF),		// 11 = Cyan
	mikroplot::RGBA(0xFF,0x00,0xFF),		// 12 = Magenta
	mikroplot::RGBA(0xFF,0xFF,0x00),		// 13 = Yellow
	mikroplot::RGBA(127,127,127),		    // 14 = Gray
	mikroplot::RGBA(127,0x00,0x00),			// 15 = Dark Red
	mikroplot::RGBA(0x00,127,0x00),			// 16 = Dark Green 
	mikroplot::RGBA(0x00,0x00,127),			// 17 = Dark Blue
	mikroplot::RGBA(0x00,127,127),			// 18 = Dark Cyan
	mikroplot::RGBA(127,0x00,127),			// 19 = Dark Magenta
	mikroplot::RGBA(127,127,0x00),			// 20 = Dark Yellow
	mikroplot::RGBA(255,174,0x00),			// 21 = Orange
	mikroplot::RGBA(0x00,140,255),			// 22 = Blue
	mikroplot::RGBA(220,220,220),			// 23 = Light Gray
};

static auto derive(auto f, double x) {
	// https://stackoverflow.com/questions/1559695/implementing-the-derivative-in-c-c
	// https://www.johndcook.com/NumericalODEStepSize.pdf
	double step = sqrt(std::numeric_limits<double>::epsilon());

	double x_n0 = x;
	double x_n1 = x + step;

	double f_delta = f(x_n1) - f(x_n0);
	double x_delta = x_n1 - x_n0;
	double d = f_delta / x_delta;

	if (abs(d) < DBL_EPSILON)
		return 0.0;

	return d;
};

static auto newton(auto f, double x, double precision) {
	double x_n = x;
	for (size_t i = 0;; i++) {
		double y = f(x_n);
		double dy = derive(f, x_n);

		if (abs(dy) < DBL_EPSILON)
			return x_n;

		double x_n1 = x_n - (y / dy);
		double root_abs = abs(f(x_n1));
		printf("root_abs: %f\n", root_abs);
		if (root_abs < precision)
			return x_n1;
		x_n = x_n1;
	}
};

static void task_0(mikroplot::Window *w, std::ofstream *vastaukset_md) {
	auto f = [](double x) {
		return pow(x, 3) - 1;
	};

	static const int z = 10;
	w->setScreen(-z, z, -z, z);
	w->drawAxis(23, 23, 2, 1);
	w->drawFunction(f, 21, 2);
	double precision = 0.001;
	double x_n0 = 0.5;
	double x_root = newton(f, x_n0, precision);
	double y_root = f(x_root);
	w->drawCircle({ (float)x_root, (float)y_root }, 0.5f, 22);
	w->update();

	const std::string screenshot_file_0 = "0.png";
	w->screenshot(screenshot_file_0);
	w->update();

	fs::copy(screenshot_file_0, submissions_dir_path + screenshot_file_0, copy_options);

	*vastaukset_md << "\n";
	*vastaukset_md << "![0](./" << screenshot_file_0 << ")" << "\n";
	*vastaukset_md << "\nF = $" << "x^3 - 1" << "$" << ", Newton-Raphson Root = " << (float)x_root << "\n";
	*vastaukset_md << "\n";
}

static void task_1(mikroplot::Window* w, std::ofstream* vastaukset_md) {
	auto f = [](double x) {
		return cos(x) - pow(x, 3.0);
	};

	static const int z = 10;
	w->setScreen(-z, z, -z, z);
	w->drawAxis(23, 23, 2, 1);
	w->drawFunction(f, 21, 2);
	double precision = 0.001;
	double x_n0 = 0.5;
	double x_root = newton(f, x_n0, precision);
	double y_root = f(x_root);
	w->drawCircle({ (float)x_root, (float)y_root }, 0.5f, 22);
	w->update();

	const std::string screenshot_file_1 = "1.png";
	w->screenshot(screenshot_file_1);
	w->update();

	fs::copy(screenshot_file_1, submissions_dir_path + screenshot_file_1, copy_options);

	*vastaukset_md << "\n";
	*vastaukset_md << "![0](./" << screenshot_file_1 << ")" << "\n";
	*vastaukset_md << "\nF = $" << "\\cos(x) - x^3" << "$" << ", Newton-Raphson Root = " << (float)x_root << "\n";
	*vastaukset_md << "\n";
}

static void task_2(mikroplot::Window* w, std::ofstream* vastaukset_md) {
	auto f = [](double x) {
		return (pow(x, 4.0) + 11.0 * pow(x, 3.0) + 8.0 * pow(x, 2.0) + 20.0 * x - 10.0) / 1000.0;
	};

	auto f_derive = [&f](double x) {
		return derive(f, x);
	};

	static const int z = 10;
	w->setScreen(-z, z, -z, z);
	w->drawAxis(23, 23, 2, 1);
	w->drawFunction(f, 21, 2);
	double precision = sqrt(std::numeric_limits<double>::epsilon());
	double x_n0 = -9.0;
	double x_min = newton(f_derive, x_n0, precision);
	double y_min = f(x_min);
	w->drawCircle({ (float)x_min, (float)y_min }, 0.5f, 22);
	w->update();

	const std::string screenshot_file_2 = "2.png";
	w->screenshot(screenshot_file_2);
	w->update();

	fs::copy(screenshot_file_2, submissions_dir_path + screenshot_file_2, copy_options);

	*vastaukset_md << "\n";
	*vastaukset_md << "![0](./" << screenshot_file_2 << ")" << "\n";
	*vastaukset_md << "\nF = $" << "(x^4 + 11 \\cdot x^3 + 8 \\cdot x^2 + 20 \\cdot x - 10)/1000" << "$" << ", Newton-Raphson Minimum = " << (float)x_min << "\n";
	*vastaukset_md << "\n";
}

int main() {
	mikroplot::Window w(512, 512, "Tehtävä 2", COLOR_PALETTE, 2);
	w.update();

	fs::create_directories(submissions_dir_path);
	std::ofstream vastaukset_md(vastaukset_file);

	task_0(&w, &vastaukset_md);
	task_1(&w, &vastaukset_md);
	task_2(&w, &vastaukset_md);
		
	vastaukset_md.close();
	fs::copy(vastaukset_file, submissions_dir_path + vastaukset_file, copy_options);

	return 0;
}
