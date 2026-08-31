#include <stdio.h>
#include <mikroplot/window.h>
#include <cmath>

template<typename T>
T derive(auto f, T x) {
	static const auto dx = 0.01f;
	return (f(x+dx) - f(x)) / dx;
}

// L�hde: https://fi.wikipedia.org/wiki/Newtonin_menetelm%C3%A4
template<typename T>
T newtonsIteration(auto f, T xn) {
	return xn - (f(xn) / derive(f, xn));

}


template<typename T>
T gradientDescent(auto f, T xn) {
	float learningRate = 0.01;
	return xn - learningRate * derive(f, xn);
}


// Mikropolot: https://github.com/Miceroy/mikroplot
int main() {
	mikroplot::Window window(800, 800, "Integration 1");


	static const auto myFunc = [](float x) {
		// 2x^3 + 3x^2 + 0.5:
		return (2 * x * x * x) - (3 * x * x) + 0.5f;
	};
	// Funktio 2:
	static const auto myFunc2 = [](float x) {
		// e^-x * 2 * cos(x)
		//return 3*exp(-x) * 2.0f * cosf(x);
		return exp(-x * 0.05f) * 2.0f * cosf(x);
	};
	// Derivaatta funktiolle 2:
	static const auto dMyFunc2 = [](float x) {
		return derive(myFunc2, x);
	};

	std::vector<mikroplot::vec2> lines;

	// Alkuarvaus, jota muutetaan iteraation aikana
	float s0 = 0.0f;

	while (false == window.shouldClose()) {
		window.setScreen(-10, 10, -10, 10);
		window.drawAxis();
#if 0
		/*float dx = 0.1f;
		for (float x = -1.0f; x < 2.0f; x += dx) {
			auto y = myFunc(x);
			lines.push_back({x,y}); // Piste <x, myfunc(x)>
		}*/

		window.drawPoints({ 
			{s0, myFunc(s0)} // Yksi piste
		}, 9, 10);

		float oldS0 = s0;
#if 0
		s0 = newtonsIteration(myFunc, s0);
		if (std::abs(oldS0 - s0) < 0.01f) {
			printf("L�ytyi juuri: %f\n", s0);
			s0 = -10.0f + (20.0f * float(rand()) / float(RAND_MAX)); // Arvo uusi numero v�lilt�: -10 .... 10
		}
#else 
		s0 = gradientDescent(myFunc, s0);
		if (std::abs(myFunc(s0)) < 0.05f) { // Kun funktion arvo s0:ssa on pieni, niin juuri/nollakohta l�ytyi.
			printf("L�ytyi juuri: %f\n", s0);
			s0 = -10.0f + (20.0f * float(rand()) / float(RAND_MAX)); // Arvo uusi numero v�lilt�: -10 .... 10
		}
		window.drawFunction(myFunc, 11);

		/*window.drawFunction([](float x) {
			return derive(myFunc, x);
		}, 10);*/
		window.drawLines(lines, 9, 2, true);
#endif
#endif
		// Minimin tai maksimin etsiminen:
		auto oldS0 = s0;
		s0 = newtonsIteration(dMyFunc2, s0);
		if (std::abs(oldS0 - s0) < 0.01f) {
			printf("L�ytyi minimi tai maksimi: x=%f, f(x)=%f\n", s0, myFunc2(s0));
			s0 = -10.0f + (20.0f * float(rand()) / float(RAND_MAX)); // Arvo uusi numero v�lilt�: -10 .... 10
		}
		window.drawFunction(myFunc2, 16);
		window.drawFunction(dMyFunc2, 11);
		


		window.update();
	}
	return 0;
}