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

void drawVector(auto& window, const glm::vec2& start, const glm::vec2& point) {
	std::vector<mikroplot::vec2> line = {
		{start.x, start.y }, mikroplot::vec2(start.x + point.x, start.y + point.y)
	};
	window.drawLines(line, 12, 10);
}

struct RigidBodyBox {
	glm::vec2 position = glm::vec2(0);
	glm::vec2 halfSize = glm::vec2(0);
	glm::vec2 velocity = glm::vec2(0);
	float rotation = 0.0f;
	float angularVelocity = 0.0f;
	float mass = 10.0f;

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
		window.drawPoints({ vertices[0] }, 11, 12);

		std::vector<mikroplot::vec2> vec = { {position.x, position.y },  vertices[0] };
		//window.drawLines(vec, 14,3);


	}

	float getMomentOfInteria() const { 
		float width = 2.0f * halfSize.x;
		float height = 2.0f * halfSize.y;
		return (mass / 12.0f) * (width * width + height * height);
	}
};

int main() {
	mikroplot::Window window(800, 800, "Moment rotations");
	
	RigidBodyBox rb;
	rb.position.x = 0.0f;
	rb.position.y = 0.0f;
	rb.halfSize.x = 1.5f;
	rb.halfSize.y = 1.5f;
	std::vector<mikroplot::vec2> points;

	glm::vec2 num(1,0);
	float angularVelocity = 2.0f*3.1414f;

	glm::vec3 num3D(1, 0, 0);

	mikroplot::Timer timer;
	while (false == window.shouldClose()) {
		glm::vec2 I1 = { 0,0 };
		glm::vec2 I2 = { 0,0 };
		
		if (window.getKeyPressed(mikroplot::KEY_LEFT)) {
			I2 = { 0,2 };
		}
		if (window.getKeyPressed(mikroplot::KEY_RIGHT)) {
			I1 = { 0,2 };
		}

		window.setScreen(-10.0f, 10.0f, -10.0f, 10.0f);
		window.drawAxis();

		// Kysy delta time:
		float deltaTime = timer.getDeltaTime();
		I1 = rotatePoint2D<glm::vec2>(I1, rb.rotation);
		I2 = rotatePoint2D<glm::vec2>(I2, rb.rotation);
		glm::vec2 r1 = rotatePoint2D<glm::vec2>({ rb.halfSize.x, rb.halfSize.y }, rb.rotation);
		glm::vec2 r2 = rotatePoint2D<glm::vec2>({ -rb.halfSize.x, rb.halfSize.y }, rb.rotation);
		
		// Lineaarinen liike:
		float dotProd1 = glm::dot(r1, I1);
		float dotProd2 = glm::dot(r2, I2);
		rb.velocity += glm::vec2(0, -0.3f) * deltaTime;
		rb.velocity += dotProd1 * I1 * deltaTime;
		rb.velocity += dotProd2 * I2 * deltaTime;

		rb.position += rb.velocity * deltaTime;

		// Rotaatio:
		auto M1 = glm::cross(glm::vec3(r1, 0), glm::vec3(I1, 0));
		rb.angularVelocity += M1.z / rb.getMomentOfInteria();

		auto M2 = glm::cross(glm::vec3(r2, 0), glm::vec3(I2, 0));
		rb.angularVelocity += M2.z / rb.getMomentOfInteria();

		// Integroi uusi kulma käytten "puoli kertaa kulmanopeus" kaavaa:
		rb.rotation += rb.angularVelocity * 0.5f * deltaTime;

		drawVector(window, rb.position, r1);		
		drawVector(window, rb.position+r1, I1);
		drawVector(window, rb.position, r2);
		drawVector(window, rb.position + r2, I2);
		rb.render(window);
		
		window.update();

	}
	return 0;
}