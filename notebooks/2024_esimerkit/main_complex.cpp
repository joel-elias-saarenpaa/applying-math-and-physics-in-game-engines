#include <stdio.h>
#include <mikroplot/window.h>
#include <cmath>
#include <glm/vec2.hpp>
#include <glm/glm.hpp>
#include <complex>
#include <thread>
#include <glm/gtc/quaternion.hpp>

template<typename T>
T rotatePoint2D(const glm::vec2& x0, float dw) {
	std::complex<float> r(x0.x, x0.y);
	std::complex<float> c(std::cos(dw), std::sin(dw));
	auto x1 = c * r * c;
	return T(x1.real(), x1.imag());
}

glm::vec3 rotatePoint3D(glm::vec3 x0, glm::vec3 dw) {
	auto r = x0;
	float angle = glm::length(dw);
	auto q = glm::angleAxis(angle, glm::normalize(dw));
	return q * r * glm::conjugate(q);
}

// Piirtää vektorin alkaen origosta
void drawVector(auto& window, const glm::vec2& point) {
	std::vector<mikroplot::vec2> line = {
		mikroplot::vec2(0,0), mikroplot::vec2(point.x, point.y)
	};
	window.drawLines(line, 12, 10);
}


struct RigidBodyBox {
	glm::vec2 position;
	glm::vec2 halfSize;
	float rotation = 0.0f;

	std::vector<mikroplot::vec2> getVertices() const {
		std::vector<mikroplot::vec2> res;
		res.push_back(rotatePoint2D<mikroplot::vec2>({ +halfSize.x, +halfSize.y }, rotation));
		res.push_back(rotatePoint2D<mikroplot::vec2>({ -halfSize.x, +halfSize.y }, rotation));
		res.push_back(rotatePoint2D<mikroplot::vec2>({ -halfSize.x, -halfSize.y }, rotation));
		res.push_back(rotatePoint2D<mikroplot::vec2>({ +halfSize.x, -halfSize.y }, rotation));

		for (auto& p : res) {
			p.x += position.x;
			p.y += position.y;
		}
		return res;
	}

	void render(auto& window) const {
		auto vertices = getVertices();
		vertices.push_back(vertices[0]);
		window.drawLines(vertices, 15, 5);
	}
};

int main() {
	mikroplot::Window window(800, 800, "Complex rotations");
	
	RigidBodyBox rb;
	rb.position.x = 1.0f;
	rb.position.y = 1.0f;
	rb.halfSize.x = 0.5f;
	rb.halfSize.y = 0.5f;
	std::vector<mikroplot::vec2> points;

	glm::vec2 num(1,0);
	float angularVelocity = 2.0f*3.1414f;

	glm::vec3 num3D(1, 0, 0);

	mikroplot::Timer timer;
	while (false == window.shouldClose()) {
		window.setScreen(-2.0f, 2.0f, -2.0f, 2.0f);
		window.drawAxis();

		// Kysy delta time:
		float deltaTime = timer.getDeltaTime();

		// 1 kierros / sekunti
		float rotationSpeed = 2.0f * 3.1415;

		// Integroi uusi kulma käytten "puoli kertaa kulmanopeus" kaavaa:
		rb.rotation += 0.5f * rotationSpeed * deltaTime;

		drawVector(window, { num3D.x, num3D.y });
		rb.render(window);

		window.update();
		float dw = rotationSpeed * 0.5f * deltaTime;

		//num = rotatePoint2D(num, dw);

		num3D = rotatePoint3D(num3D, glm::vec3(dw,0,1*dw));

	}
	return 0;
}