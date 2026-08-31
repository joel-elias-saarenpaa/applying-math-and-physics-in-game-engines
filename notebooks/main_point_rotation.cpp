#include <stdio.h>
#include <mikroplot/window.h>
#include <glm/glm.hpp>
#include <complex>
#include <glm/gtc/quaternion.hpp> // gml Kvaternio

struct RotatingPoint2d {
	glm::vec2 r; // kehäpisteen paikka origon suhteen (lineaarisen liikken positio)
	float w; // Kulmanopeus (radiaaneina/sekunti) (lineaarisen liikkeen nopeus)
};

struct RotatingPoint3d {
	glm::vec3 r; // kehäpisteen paikka origon suhteen
	glm::vec3 w; // Kulmanopeus (radiaaneina/sekunti)
};


// Piirtää yhden pisteen ruudulle:
void drawPoint(auto& window, const auto& body) {
	std::vector< mikroplot::vec2 > line;
	line.push_back({0,0}); // Oletetaan, että piste pyörii origon ympäri
	line.push_back({body.r.x, body.r.y}); // Pisteen paikka

	window.drawLines(line, 13);
	line.erase(line.begin(), line.begin() + 1); // Poista eka elementti
	// ja piirrä piste
	window.drawPoints(line, 12, 8);

}

// 2d rotation step:
glm::vec2 rotStep(const glm::vec2& x0, float deltaTime, float w) {
	auto r = std::complex(x0.x, x0.y);
	float dw = 0.5f * w * deltaTime; // Kulmanopeuden derivaatta 0.5*w
	// Muunna kulman muutos kompleksiluvuksi trigonom funktioiden avulla.
	auto c = std::complex<float>(std::cos(dw), std::sin(dw));
	auto x1 = c * r * c; // Pyöritä pistettä r kompleksiluvun c verran.
	return glm::vec2(x1.real(), x1.imag()); // muunna saatu x1 takaisin glm::vec2:ksi ja palauta sew
}

glm::vec3 rotStep(const glm::vec3 x0, float deltaTime, glm::vec3 w) {
	auto r = x0;
	float angle = 0.5f * glm::length(w) * deltaTime;
	glm::quat q = glm::angleAxis(angle, glm::normalize(w));
	auto x1 = q * r * glm::conjugate(q);
	return glm::vec3(x1.x, x1.y, x1.z);
}



// Mikropolot: https://github.com/Miceroy/mikroplot
int main() {
#if 0
	RotatingPoint2d point;
	point.r.x = 3.0f;
	point.r.y = 0.0f;
	point.w = 2.0f * 3.1315926535f; // Kulmanopeus y kierros per sekunti.
#else
	RotatingPoint3d point;
	point.r.x = 3.0f;
	point.r.y = 0.0f;
	point.r.z = 0.0f;
	point.w = glm::vec3(0, 1.0f, 1.0f); // jonkin omituisen akselin ympäri.
#endif

	mikroplot::Timer timer;
	mikroplot::Window window(800, 800, "Rotating points!");
	while (false == window.shouldClose()) {
		window.setScreen(-10, 10, -10, 10);
		window.drawAxis();
#if 0
		// i: reaaliosa==0, ja imaginaariosa==1
		std::complex<float> i = { 0, 1 };
		auto result = i * i * i * i * i * i; // i^6
		point.r.x = result.real(); // reaaliosa x:ään
		point.r.y = result.imag(); // imaginääriosa y-akselille.
#endif
		float deltaTime = timer.getDeltaTime();
		
		// Inteegroi uusi r:n arvo kulmanopeuden dw perusteella:
		point.r = rotStep(point.r, deltaTime, point.w);


		drawPoint(window, point);
		window.update();
	}
	return 0;
}