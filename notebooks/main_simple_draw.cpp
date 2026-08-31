#include <stdio.h>
#include <mikroplot/window.h>
#include <fstream> // std::ofstream
#include <thread>
#include <cmath>

//Derivointifunktio:
template<typename T>
auto derive(T x, auto F) {
	T h = 0.1;
	return (F(x + h) - F(x)) / h;
}

auto drawFunctionAndItsDerivative(mikroplot::Window& window, auto F) {
	// Piirrä funktio: (väri 12, leveys 2)
	window.drawFunction(F, 12, 2);
	// Ja sen derivaatta (väri 13, leveys 2)
	window.drawFunction([F](float x) {
		return derive(x, F);
	}, 13, 2);
}


// Mikropolot: https://github.com/Miceroy/mikroplot
int main() {

	std::ofstream outFile("vastaukset.md");
	outFile << "# Vastaukset\n";
	outFile << "Mikko Romppainen\n";

	// 2.0f * x^2:
	auto pow2 = [](float x) {
		return 2.0f * (x * x);
	};

	// D(x^2) = 2*x
	auto dPow2 = [pow2](float x) {
		return derive(x, pow2);
	};


	auto siniFunktio = [](float x) {
		return sinf(x);
	};

	auto siniAmplitudi3Funktio = [](float x) {
		return 3.0f* sinf(x);
	};

	auto sini10FFunktio = [](float x) {
		return sinf(10.0f*x);
	};

	// x^3:
	auto pow3 = [](float x) {
		return x * x * x;
	};

	auto ePowX = [](float x) {
		return expf(x);
	};

	std::vector < std::function<float(float)> > functions = {
		pow2, pow3, siniFunktio, siniAmplitudi3Funktio, sini10FFunktio, ePowX //i=5
	};

	std::vector<std::string> functionNames = {
		"x^2", "x^3", "sin(x)", "3*sin(x)", "sin(10 * x)", "e^x"
	};


	int i = 0;
	mikroplot::Window window(800, 800, "NB - Simple draw");

	while (false == window.shouldClose()) {
		window.setScreen(-15, 15, -15, 15);
		window.drawAxis();

		// pow2 (functions[0]) + D( functions[0] ):
		//drawFunctionAndItsDerivative(window, functions[0]);


		// pow3 (functions[1]) + D( functions[1] ):


		//drawFunctionAndItsDerivative(window, functions[i]);

		// Oikea derivaatta
		/*window.drawFunction([](float x) {
			return 3.0f*cos(x);
		}, 11, 2);
		*/

#if 1
		window.drawFunction(pow2, 12, 4);

		window.drawFunction(dPow2, 12, 4);
#endif
#if 0
		// Visualisoifunktio: y = x^2
		window.drawFunction(pow2, 12, 4);
		window.drawFunction(pow3, 11, 2);

		// Piirrä: sin(x)
		window.drawFunction(functions[2], 11, 2);

		// siniAmplitudi3Funktio
		window.drawFunction(functions[3], 11, 2);

		// sini10FFunktio
		window.drawFunction(functions[4], 13, 2);
#endif

		window.update();

		std::string fileName = "kuva_" + std::to_string(i) + ".png";
		window.screenshot(fileName); // 0.png, 1.png ....
		outFile << "Funktio: " + functionNames[i] << std::endl;
		outFile << "![](" + fileName + " \"Funktio:" + std::to_string(i) + "\")" << std::endl;



		// Kasvata i:tä
		//++i;
		// Ja lopeta ohjelma, kun kaikki fuktiot on tulostettu
		if (i>= functions.size()) {
			window.update();
			//break; // while (false == window.shouldClose())
		}
		using namespace std::chrono_literals;

		std::this_thread::sleep_for(1000ms);
	}


	return 0;
}