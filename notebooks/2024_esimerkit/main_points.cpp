#include <stdio.h>
#include <mikroplot/window.h>
#include <cmath>
#include <glm/vec2.hpp>
#include <glm/glm.hpp>

template<typename T>
T eulerIntegrate(const T& x0, float dt, auto derive) {
	// Kysy paljonko f'(x0) eli, derivaatan arvo kohdassa x0.
	auto dx0 = derive(x0,0);
	// Laske f(x0) + f'(x0) * dt;  
	return x0 + dx0 * dt;
}

auto simulatePointParticle(auto body, float dt) {
	auto oldPos = body.position;

	glm::vec2 acceleration(0, -9.81f);
	
#if 0
	// Integroi uusi nopeus voimista (kiihtyvyydestä):
	auto derivativeOfVelocity = [&]() {
		return acceleration;
	};
	body.velocity = eulerIntegrate(body.velocity, dt, derivativeOfVelocity);
#else
	body.velocity = body.velocity + acceleration * dt;
#endif


	// Integroi uusi paikka nopeudesta:
#if 0
	auto derivativeOfPosition = [&]() {
		return body.velocity;
	};

	body.position = eulerIntegrate(body.position, dt, derivativeOfPosition);
#else
	body.position = body.position + body.velocity * dt;
#endif

	// Törmäystarkistus:
	glm::vec2 N(0,0);
	// Alareuna
	if (body.position.y <= 0.0f) {
		body.position = oldPos;
		N.y = 1.0f;
	}
	// Vasen reuna
	if (body.position.x <= -10.0f) {
		body.position = oldPos;
		N.x = 1.0f;
	}
	// Oikea reuna
	if (body.position.x >= 10.0f) {
		body.position = oldPos;
		N.x = -1.0f;
	}

	// Törmäyksiin reagointi:
	if (glm::length(N) > 0.001f) {
		body.velocity = 0.9f*glm::reflect(body.velocity, N);
	}

	return body;
}


struct Particle {
	glm::vec2 position;
	glm::vec2 velocity;
};

void drawParticles(auto& window, const auto& particles) {
	std::vector<mikroplot::vec2> points;
	for (const auto& particle : particles) {
		points.push_back({ particle.position.x, particle.position.y});
	}
	window.drawPoints(points, 12, 10);
}

int main() {
	mikroplot::Window window(800, 800, "Particle points");


	std::vector<Particle> particles;

	// Paikka, nopeus
	particles.push_back({ {5, 5}, {-5, 5} });
	particles.push_back({ {5, 5}, {5, 5} });
	particles.push_back({ {5, 5}, {1, 15} });

	mikroplot::Timer timer;
	while (false == window.shouldClose()) {
		// Kysy delta time:
		float deltaTime = timer.getDeltaTime();

		// Simuloi kaikki partikkelit:
		for (auto& particle : particles) {
			particle = simulatePointParticle(particle, deltaTime);
		}

		window.setScreen(-10, 10, -10, 10);
		window.drawAxis();
		drawParticles(window, particles);
		window.update();
	}
	return 0;
}