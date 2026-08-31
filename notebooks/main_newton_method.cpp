#include <stdio.h>
#include <mikroplot/window.h>
#include <thread>
#include <cmath>

//Derivointifunktio:
template<typename T>
static inline auto derive(T x, auto F) {
	T h = 0.1;
	return (F(x + h) - F(x)) / h;
}

static inline auto drawFunctionAndItsDerivative(mikroplot::Window& window, auto F) {
	// Piirrä funktio: (väri 12, leveys 2)
	window.drawFunction(F, 12, 2);
	// Ja sen derivaatta (väri 13, leveys 2)
	window.drawFunction([F](float x) {
		return derive(x, F);
	}, 13, 2);
}

static inline bool isZero(float x) {
	return abs(x - 0) < 0.001f;
}

static inline auto newtonsIteration(auto F, float x0) {
	if (isZero( derive(x0, F) )) return x0; // Estä nollalla jakaminen
	return x0 - ( F(x0) / derive(x0, F) );
}

// Vähän niinkuin gradiend descent:
//auto derivativeDescent(auto F, float x0) {
//	float learningRate = 0.01f;
//	return x0 - learningRate * derive(x0,F);
//}

// Kertoma rekursiolla:
static const auto factorial(int x) {
	if (x <= 1) return x;
	return x * factorial(x - 1);
}

// Exponenttifuynktio käyttäen Taylorin sarjaa:
static const float exponent_impl(float x, int n) {
	if (n == 0) return 1;
	return exponent_impl(x, n-1) + (powf(x,n)/factorial(n));
}


static const auto myExp(float x) {
	return exponent_impl(x, 10);
}


// Mikropolot: https://github.com/Miceroy/mikroplot
int main() {
	// 2*x^3 + 3x^2 + 0.5;
	static const auto myFunc = [](float x) {
		return (2*x*x*x) + (3*x*x) + 0.5f;
	};
	
	static const auto myFunc2 = [](float x) {
		return std::exp(-x * 0.05f) * 2.0f * std::cos(x);
	};
	
	mikroplot::Window window(800, 800, "NB - Newton-rhapsody");

	float x0 = -10.0f; // Alkuarvaus
	
	float FLOAT_TOLERANCE = 0.01;

	// Etsitään funktion myFunc, minimi tai maksimi. Periaate, löydä derivaatan nollakohta:
	
	// 1. myFunc funktion derivaatta dMyFunc
	static const auto dMyFunc = [](float x) {
		return derive(x, myFunc);
	};



	while (false == window.shouldClose()) {
		window.setScreen(-15, 15, -15, 15);
		window.drawAxis();
		auto functionToSolve = dMyFunc; // Etsi derivaatan nollakohta dMyFunc, sillä löytyy sitten myFunc funktion joku minimi tai maksimi.

		window.drawFunction(myExp, 11, 2);


#if 0
		drawFunctionAndItsDerivative(window, myFunc);
	
		printf("x0 nyt: %f\n", x0);
		// Askella seuraava arvaus: Tallenna uusi arvaus:
		float x1 = newtonsIteration(functionToSolve, x0);

		// Funktion nollakohta löytyy, jos uusi x0 on sama kuin vanha x0:
		// if ( x0 == x1 )
		if (std::abs(x1 - x0) < FLOAT_TOLERANCE) {
			printf("Juuri löytynyt: x=%f, F(x)=%f\n", x1, functionToSolve(x1));
			window.drawPoints({ {x1, functionToSolve(x1)} }, 11, 8);
			//break; // exit,
		} else {
			// Juurta ei löytynyt, tallenna uusi arvaus x0:aan, seuraavaan iteraatio steppiin.
			x0 = x1;
		}
#endif

		window.update();
		using namespace std::chrono_literals;
		std::this_thread::sleep_for(1000ms);
	}


	using namespace std::chrono_literals;
	std::this_thread::sleep_for(10000ms);
	return 0;
}