#include <stdio.h>
#include <mikroplot/window.h>
#include <functional>
#include <fstream>

// Funktio laskee annetun funktion derivaatan annetussa pisteess‰ x
template<typename T>
auto derive(auto f, T x) {
	// Derivaatan m‰‰ritelm‰:
	auto dx = 0.01f;
	return (f(x+dx) - f(x)) / dx;
}

float xPow2(float x) {
	return x * x;
}

float xPow3(float x) {
	return x * x * x;
}

void drawFunctionAndItsDerivative(auto& window, auto f, int color) {
	// Funktio:
	window.drawFunction(f, color);
	// Funktion derivaatta:
	window.drawFunction([f](auto x) {
		return derive(f, x);
	}, color);
}

// Mikropolot: https://github.com/Miceroy/mikroplot
int main() {
	std::vector<mikroplot::vec2> lines = {
		{-3.0f, 2.0f}, {-2.0f, 1.0f}, {3.0f, 5.0f}
	};

	mikroplot::Window window(800, 800, "Draw functions");

	bool takeScreenshot = true;

	std::vector< std::function<float(float)> > allFunctionToTest = {
		xPow2, xPow3
	};

	int index = 0;
	while (false == window.shouldClose() && index < (allFunctionToTest.size()+1)) {
		// -10 - 10
		window.setScreen(-10, 10, -10, 10);
		// Piirt‰‰ koordinaattialkselit:
		window.drawAxis();
		if (index < allFunctionToTest.size()) {
			drawFunctionAndItsDerivative(window, allFunctionToTest[index], 9);
		}
		// Funktion xPow2 derivaatta:
		/*drawFunctionAndItsDerivative(window, logf, 8);
		window.drawFunction([](auto x) {
			return 1.0f/x;
		}, 9);*/

		//window.drawFunction(xPow3, 9);
		//window.drawFunction(expf, 10);
		//window.drawFunction(logf, 11);
		

#if 0
		// piirr‰ ympyr‰ origoon s‰teell‰ 3
		window.drawCircle({ 0,0 }, 3.0f);

		// Piirr‰ viivasegmenttej‰, v‰rill‰ 13 (keltainen)
		window.drawLines(lines, 13);

		// Piirr‰ vakiofunktio 0
		window.drawFunction([](float value) {
			return 0.0;
		}, 9);

		// Piirr‰ y = x
		window.drawFunction([](float x) {
			return x;
		}, 9);

		// Piirr‰ y = 2 + 3*x
		window.drawFunction([](float x) {
			return 2.0f + 3.0f * x;
		}, 10);

		// Piirr‰ y = sin(x)
		window.drawFunction([](float x) {
			return sinf(x);
		}, 10);
#endif

		// P‰ivit‰ ikkuna
		window.update();

		// Ota screenshotti tiedostoon screenshot.png
		window.screenshot(std::to_string(index) + ".png");
		++index;
	}

	std::ofstream file("results.md");

	file << "# Vastaukset\n";
	file << "Etunimi sukunimi\n\n";

	for (size_t i = 0; i < allFunctionToTest.size(); ++i) {
		file << "![]("+ std::to_string(i) + ".png \"Funktio "+ std::to_string(i) + "\" )\n";
	}
	file.close();
	
	// Kopioi tiedostot submissions kansioon:
	system("md \"../submissions/t1\"");
	system("copy /Y *.png \"../submissions/t1\"");
	system("copy /Y results.md \"../submissions/t1\"");
	system("cd \"../submissions/t1\"");
	system("git add .");
	system("git pull");
	system("git commit -a -m\"TYehtava 1 done!\"");
	system("git push");

	return 0;
}