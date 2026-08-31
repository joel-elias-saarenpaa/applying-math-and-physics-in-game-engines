#include <stdio.h>
#include <mikroplot/window.h>
#include <glm/glm.hpp>

struct AABB {
	glm::vec2 position;
	glm::vec2 velocity;
	glm::vec2 halfSize;
	float mass = 1.0f;
	bool collides = false;

	auto getVertices() const {
		std::vector<mikroplot::vec2> res;
		res.push_back({ position.x + halfSize.x, position.y + halfSize.y });
		res.push_back({ position.x + halfSize.x, position.y - halfSize.y });
		res.push_back({ position.x - halfSize.x, position.y - halfSize.y });
		res.push_back({ position.x - halfSize.x, position.y + halfSize.y });
		res.push_back({ position.x + halfSize.x, position.y + halfSize.y });
		return res;
	}

};

void drawBoxes(auto& window, const auto& boxes) {
	for (const auto& body : boxes) {
		int color = body.collides ? 12 : 11;
		window.drawLines( body.getVertices(), color);
	}
}

void simulateBodies(auto& bodies, float deltaTime) {
	for (auto& body : bodies) {
		glm::vec2 acceleration = {0, -9.81f};
		//glm::vec2 acceleration = { 0, 0 };

		// Eulerin integrointi nopeudelle
		body.velocity += acceleration * deltaTime;

		// Eulerin integrointi positiolle
		body.position += body.velocity * deltaTime;
	}
}

bool isAABBAABBCollision(const auto& b1, const auto& b2) {
	auto d = glm::abs(b2.position - b1.position);
	auto r = b2.halfSize + b1.halfSize;
	return d.x < r.x && d.y < r.y;
}

void detectCollisions(auto& bodies, float deltaTime) {
	// Aseta törmäyslippu falseksi kaikille bodyille:
	for (auto& b : bodies) {
		b.collides = false;
	}

	// Kimmokerroin:
	float e = 0.9f;

	for (size_t i = 0; i < bodies.size(); ++i) {
		// Lattiaan törmäys:
		if ((bodies[i].position.y - bodies[i].halfSize.y)< -10.0f) {
			bodies[i].position -= bodies[i].velocity * deltaTime;
			bodies[i].velocity = glm::reflect(bodies[i].velocity, glm::vec2(0, 1));
		}
		
		// Vasen seinä:
		if ((bodies[i].position.x - bodies[i].halfSize.x) < -10.0f) {
			bodies[i].position -= bodies[i].velocity * deltaTime;
			bodies[i].velocity = glm::reflect(bodies[i].velocity, glm::vec2(1, 0));
		}

		// Oikea seinä:
		if ((bodies[i].position.x + bodies[i].halfSize.x) > 10.0f) {
			bodies[i].position -= bodies[i].velocity * deltaTime;
			bodies[i].velocity = glm::reflect(bodies[i].velocity, glm::vec2(-1, 0));
		}


		for (size_t j = i+1; j < bodies.size(); ++j) {
			auto& b1 = bodies[i];
			auto& b2 = bodies[j];

			if (isAABBAABBCollision(b1, b2)) {
				// Törmäys!
				b1.collides = true;
				b2.collides = true;
				// Palauta obnjektit edelliseen positioon steppaamalla 
				// niitä taaksepäin:
				b1.position -= b1.velocity * deltaTime;
				b2.position -= b2.velocity * deltaTime;

				// laske törmäyksen normaalivektori b1:n suhteen
				auto N = glm::normalize(b2.position - b1.position);
				if (std::abs(N.x) < std::abs(N.y)) {
					N.x = 0.0f;
				} else {
					N.y = 0.0f;
				}
				N = glm::normalize(N); // Takaisin 1 mittaiseksi
				

				// Suhteellinen nopeus (Hecker, equation 6):
				auto vab = b1.velocity - b2.velocity;
				float j = -(1 + e) * glm::dot(vab, N) 
					/ glm::dot(N, N*( 1.0f/b1.mass + 1.0f/b2.mass));

				// Uusi nupeus nopeus (Hecker, equation 4a, 4b):
				b1.velocity += (j / b1.mass) * N;
				b2.velocity -= (j / b2.mass) * N;
			}
		}
	}
}

// Mikropolot: https://github.com/Miceroy/mikroplot
int main() {
	std::vector<AABB> bodies;

	bodies.push_back({ {8, 5}, {-4,0}, {0.5f, 0.5f}, 2.0f });
	bodies.push_back({ {-8, 7}, {4,0}, {1.0f, 1.0f}, 2.0f });



	mikroplot::Timer timer;
	mikroplot::Window window(800, 800, "Hello window!");
	while (false == window.shouldClose()) {
		float deltaTime = timer.getDeltaTime();
		if (deltaTime > 0.01f) {
			deltaTime = 0.01f;
		}
		simulateBodies(bodies, deltaTime);
		detectCollisions(bodies, deltaTime);

		window.setScreen(-10, 10, -10, 10);
		window.drawAxis();
		drawBoxes(window, bodies);
		window.update();
	}
	return 0;
}