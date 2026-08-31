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
	// oletetaan että massa on 1 kg.
};


void simulate(std::vector<Particle>& bodies, float deltaTime) {
	// Gravity:
	auto g = glm::vec2(0, -9.81);

	//auto wind = glm::vec2(-1.0f, 0); // tuulee vasemmalle

	

	for (size_t i = 0; i < bodies.size(); ++i) {
		// Ilmanvastuksen laskeminen (LÄhde: https://fi.wikipedia.org/wiki/Ilmanvastus):
		//float p = 1.0f; // Ilman tiheys
		//float A = 1.0f; // kappaleen poikkipinta-ala
		//float C = 1.0f; // Ilmanvastuskerroin (muotokerroin)
		//auto F = 0.5 * p * glm::dot(bodies[i].velocity, bodies[i].velocity) * A * C;

		// Integroi uusi nopeus kiihtyvyydestä:
		// Jos objektilla on massa:
		//		auto acceleration = g / m;
		//		bodies[i].velocity += acceleration * deltaTime;
		// muutoin:
		bodies[i].velocity += (g/*+ wind*/)*deltaTime;


		// Euler integration for position:
		bodies[i].position += bodies[i].velocity * deltaTime;
	}

}

void render_particles(auto& window, const auto& particles) {
	std::vector<mikroplot::vec2> points;
	for (const auto& p : particles) {
		points.push_back({ p.position.x, p.position.y });
	}
	window.drawPoints(points, 11, 6);
}

void add_particle(std::vector<Particle>& particles, float angle, float speed) {
	glm::vec2 position = glm::vec2(0);
	glm::vec2 direction = glm::vec2(0,0);

	// Muunna annettu kulma suuntavektorin x ja y koordinaatteiksi:
	direction.x = cosf(angle);
	direction.y = sinf(angle);
	direction = glm::normalize(direction); // Varmista että pituus on 1, normalisoimalla vektori.
	assert( std::abs(1.0f - glm::length(direction)) < 0.01f); // glm::length(direction) == 1

	// Jos halutaan muuttaa suuntavektori kulmaksi, niin käytä tätä:
	// atan2f(y, x) -> kulma

	glm::vec2 velocity = direction * speed;
	particles.push_back(Particle{ 
		position, velocity
	});
}


// Mikropolot: https://github.com/Miceroy/mikroplot
int main() {
	std::vector<Particle> particles;

	mikroplot::Window window(800, 800, "Particle demo!");
	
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
	float initialAngle = 3.1415f/4.0f;
	float initialSpeed = 5.0f; // m/s

	mikroplot::Timer timer;
	while (false == window.shouldClose()) {
		// Update:
		float deltaTime = timer.getDeltaTime();
		simulate(particles, deltaTime);

		window.setScreen(-10, 10, -10, 10);
		window.drawAxis();

		render_particles(window, particles);
		//window.drawCircle({ 0,0 }, 3.0f);


		// Begin ImGuiFrame:
		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();


		// TODO: Draw GUI:
		ImGui::Begin("Partikkeliefekti", 0, ImGuiWindowFlags_AlwaysAutoResize);
		ImGui::Text("This is some useful text");
		if (ImGui::Button("Add particle")) {
			printf("Button pressed!\n");
			add_particle(particles, initialAngle, initialSpeed);
		}
		
		// Sliderit alkuvauhdille ja kulmalle:
		ImGui::SliderAngle("Kulma", &initialAngle);
		ImGui::SliderFloat("Initial speed", &initialSpeed, 1.0f, 10.0f);
		


		ImGui::End();


		// End ImGuiFrame:
		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());



		window.update();
	}
	return 0;
}