#include <stdio.h>
#include <mikroplot/window.h>
#include <glm/glm.hpp>

// Imgui includet:
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>


struct Particle {
	glm::vec2 position;
	glm::vec2 velocity;
	// oletetaan ett‰ massa on 1 kg.

	glm::vec2 attachPoint; // Lis‰tty partikkelin kiinnityspiste jousivoima teht‰v‰n vuoksi.
};


void simulate(std::vector<Particle>& bodies, float deltaTime) {
	// Gravity:
	auto g = glm::vec2(0, -9.81);

	//auto wind = glm::vec2(-1.0f, 0); // tuulee vasemmalle

	

	for (size_t i = 0; i < bodies.size(); ++i) {
		// Ilmanvastuksen laskeminen (Lƒhde: https://fi.wikipedia.org/wiki/Ilmanvastus):
		//float p = 1.0f; // Ilman tiheys
		//float A = 1.0f; // kappaleen poikkipinta-ala
		//float C = 1.0f; // Ilmanvastuskerroin (muotokerroin)
		//auto F = 0.5 * p * glm::dot(bodies[i].velocity, bodies[i].velocity) * A * C;

		// Integroi uusi nopeus kiihtyvyydest‰:
		// Jos objektilla on massa:
		//		auto acceleration = g / m;
		//		bodies[i].velocity += acceleration * deltaTime;
		// muutoin:
		bodies[i].velocity += (g/*+ wind*/)*deltaTime;


		// Euler integration for position:
		bodies[i].position += bodies[i].velocity * deltaTime;
	}

}

void simulate_spring(std::vector<Particle>& bodies, float deltaTime) {
	// Gravity:
	const auto g = glm::vec2(0, -9.81);
	// Oletetaan, ett‰ kaikilla jousilla on sama jousivakio
	const auto k = 10.0f; 

	glm::vec2 windForce(-1, 0);

	for (size_t i = 0; i < bodies.size(); ++i) {
		// Jousivoiman laskeminen (L‰hde: https://fi.wikipedia.org/wiki/Jousivakio):
		// F = -k*x, jossa k = jousivakio, x=poikkama tasapainoasemasta.
		auto x = bodies[i].position - bodies[i].attachPoint;
		auto springF = -k * x;

		auto totalForce = g + springF + windForce;
		bodies[i].velocity += totalForce*deltaTime;

		// Vakiovaimennus:
		bodies[i].velocity *= 0.99f;

		// Euler integration for position:
		bodies[i].position += bodies[i].velocity * deltaTime;
	}

}

void render_particles(auto& window, const auto& particles) {
	std::vector<mikroplot::vec2> points;
	for (const auto& p : particles) {
		points.push_back({ p.position.x, p.position.y });
	}
	window.drawPoints(points, 12, 6);

	// Piirr‰ jousi viivana objektin positiosta sen kiinnityspisteeseen
	std::vector<mikroplot::vec2> lines;
	for (const auto& p : particles) {
		lines.push_back({ p.position.x, p.position.y });
		lines.push_back({ p.attachPoint.x, p.attachPoint.y });
	}
	window.drawLines(lines, 11, 2, true);


}

void add_particle(std::vector<Particle>& particles, float angle, float speed) {
	glm::vec2 position = glm::vec2(0);
	glm::vec2 direction = glm::vec2(0,0);

	// Muunna annettu kulma suuntavektorin x ja y koordinaatteiksi:
	direction.x = cosf(angle);
	direction.y = sinf(angle);
	direction = glm::normalize(direction); // Varmista ett‰ pituus on 1, normalisoimalla vektori.
	assert( std::abs(1.0f - glm::length(direction)) < 0.01f); // glm::length(direction) == 1

	// Jos halutaan muuttaa suuntavektori kulmaksi, niin k‰yt‰ t‰t‰:
	// atan2f(y, x) -> kulma

	glm::vec2 velocity = direction * speed;
	particles.push_back(Particle{ 
		position, velocity
	});
}

void add_spring_particle(auto& particles, const glm::vec2& position, const glm::vec2& attachPoint) {
	Particle part;
	part.position = position;
	part.velocity = glm::vec2(0);
	part.attachPoint = attachPoint;
	particles.push_back(part);
}

// Mikropolot: https://github.com/Miceroy/mikroplot
int main() {
	std::vector<Particle> particles;

	// Lis‰‰ Yksi ainoa partikkeli skeneen	
	auto initialPosition = glm::vec2(0, 0);
	auto attachPoint = glm::vec2(5, 5);
	add_spring_particle(particles, initialPosition, attachPoint);

	mikroplot::Window window(800, 800, "Spring demo!");
	
	// Alusta imgui
	
	// ImGuui config:
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable keyboard control
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

	ImGui::StyleColorsDark();
	//ImGui::StyleColorsLight();

	// ImGui init:
	ImGui_ImplGlfw_InitForOpenGL(window.getWindow(), true);
	ImGui_ImplOpenGL3_Init("#version 150");

	mikroplot::Timer timer;
	while (false == window.shouldClose()) {
		// Update:
		float deltaTime = timer.getDeltaTime();
		simulate_spring(particles, deltaTime);

		window.setScreen(-10, 10, -10, 10);
		window.drawAxis();

		render_particles(window, particles);
		//window.drawCircle({ 0,0 }, 3.0f);


		// Begin ImGuiFrame:
		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();


		// TODO: Draw GUI:
		

		// End ImGuiFrame:
		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());



		window.update();
	}
	return 0;
}