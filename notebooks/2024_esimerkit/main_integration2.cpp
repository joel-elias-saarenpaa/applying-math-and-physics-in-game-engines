#include <stdio.h>
#include <mikroplot/window.h>
#include <cmath>

template<typename T>
T eulerIntegrate(const auto& y0, const T& x0, float dt, auto derive) {
	// Kysy paljonko f'(x0) eli, derivaatan arvo kohdassa x0.
	auto dx0 = derive(x0,0);
	// Laske f(x0) + f'(x0) * dt;  
	return y0 + dx0 * dt;
}

template<typename T>
T midPointIntegrate(const auto& y0, const T& x0, float dt, auto derive) {
	// laske f'(x/2)
	auto dx0 = derive(x0, 0);
	// laske f(0) + f'(0)*(dt/2);
	auto dx1 = x0 + derive(x0, dt / 2.0f);
	// laske f'(x0+dx/2), kun f(x/2) tiedet��n
	dx0 = derive(dx1, dt / 2.0f);
	// laske paljonko on f0 + x*(f'(x/2)
	return y0 + dx0 * dt;
}

template<typename T>
T rungeKuttaIntegrate(const auto& y0, const T& x0, float dt, auto derive) {
	auto k1 = derive(x0, 0); // 1. kerroin
	auto t2 = x0 + 0.5f * k1;
	auto k2 = derive(t2, 0.5f * dt) * dt;
	auto t3 = x0 + 0.5f * k2;
	auto k3 = derive(t3, 0.5f * dt) * dt;
	auto t4 = x0 + k3;
	auto k4 = derive(t4, dt);
	return y0 + ((1.0 / 6.0f) * k1)
		+  ((1.0 / 3.0f) * k2)
		+  ((1.0 / 3.0f) * k3)
		+  ((1.0 / 6.0f) * k4);
}

template<typename T>
T derive(auto f, T x) {
	static const auto dx = 0.0001f;
	return (f(x + dx) - f(x)) / dx;
}

// Mikropolot: https://github.com/Miceroy/mikroplot
int main() {
	mikroplot::Window window(800, 800, "Euler integration");


	std::vector<mikroplot::vec2> lines;

	auto f = expf;


	// exponenttifunktion derivaatta on se itse.
	auto derivF = [f](float x, float dx) {
		return derive(f, x+dx);
	};

	while (false == window.shouldClose()) {
		window.setScreen(-10, 10, -10, 10);
		window.drawAxis();
		lines.clear();

		/*lines.push_back({0,0});
		lines.push_back({ 3,2 });
		window.drawLines(lines);*/

		// Piirra e^x
		lines.clear();
		float dx = 0.1;
		for (float x = -5.0f; x < 5.0f; x += dx) {
			lines.push_back({ x, f(x) });
		}
		window.drawLines(lines);

		// Piirr� eulerin integraatiolla saadut pisteet:
		// x = x + deriv(x) * dt;
		lines.clear();

		float y0 = f(-5.0);
		lines.push_back({ -5.0f, y0 });
		
		for (float x = -5.0f; x < 5.0f; x += dx) {
			y0 = eulerIntegrate(y0, x, dx, derivF);
			lines.push_back({ x, y0 });
		}
		window.drawLines(lines, 12);
#if 0
		// Piirr� midpoint integraatiolla saadut pisteet:
		// x = x + deriv(x) * dt;
		lines.clear();
		y0 = f(-5.0);
		lines.push_back({ -5.0f, y0 });
		for (float x = -5.0f; x < 5.0f; x += dx) {
			y0 = midPointIntegrate(y0, x, dx, derivF);
			lines.push_back({ x, y0 });
		}
		window.drawLines(lines, 13);

		// Piirr� runge-kutta integraatiolla saadut pisteet:
		// x = x + deriv(x) * dt;
		lines.clear();
		y0 = f(-5.0);
		lines.push_back({ -5.0f, y0 });
		for (float x = -5.0f; x < 5.0f; x += dx) {
			y0 = rungeKuttaIntegrate(y0, x, dx, derivF);
			lines.push_back({ x, y0 });
		}
		window.drawLines(lines, 16);
#endif
		window.update();
	}
	return 0;
}