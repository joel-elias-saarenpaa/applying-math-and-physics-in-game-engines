#include <mikroplot/window.h>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct Particle {
	glm::vec2 position;						// 0. derivaatta (paikka)
	glm::vec2 velocity = glm::vec2(0.0f);	// 1. derivaatta (nopeus)
	float timeAlive = 0.0f;
};

void drawParticles(auto& window, const std::vector<Particle>& particles, int color) {
	std::vector<mikroplot::vec2> mpPoints;
	for (auto p : particles) {
		mpPoints.push_back({ p.position.x, p.position.y });
	}
	auto pointSize = 5;
	window.drawPoints(mpPoints, color, pointSize);
}

auto integrateEuler(auto x0, float dt, auto deriveFunc) {
	auto dx = deriveFunc(x0, 0); // Kysy derivaatta pisteessä t+0
	auto x1 = x0 + dx * dt;
	return x1;
}

auto simulate(auto body, float dt) {
	// Nopeuden derivaatta on kiihtyvyys (tässä pelkkä gravitaatiovoima)
	auto dVel = [](auto s, float dt) {
		return glm::vec2(0, -9.81f);
	};
	// paikan derivaatta on nopeus, joten palauta suoraan bodyn velocity.
	auto dPos = [&body](auto s, float dt) {
		return body.velocity;
	};

	body.velocity = integrateEuler(body.velocity, dt, dVel);
	body.position = integrateEuler(body.position, dt, dPos);

	// Törmäyksiin reagointi: Yksinkertainen peiliheijastus lattiasta (jos velovity y on alasuuntaan)
	if (body.position.y <= 0.0f && body.velocity.y < 0.0f) {
		auto N = glm::vec2(0, 1);
		body.velocity = 0.9f * glm::reflect(body.velocity, N);
	}
	return body;
}

struct ParticleEmitter {
	void spawn() {
		glm::vec2 initialSpeed;
		// coneAngle
		initialSpeed.x = 1.0f;
		float maxY = tanf(0.5f * coneAngle) * initialSpeed.x;
		float randNum0 = float(rand() / float(RAND_MAX)); // 0 <= randNum0 <= 1.0 
		randNum0 = 1.0f - randNum0 * 2.0f;  // -1.0 <= randNum0 <= 1.0
		initialSpeed.y = maxY * randNum0;
		float randNum1 = float(rand() / float(RAND_MAX)); // 0 <= randNum1 <= 1.0 
		float speed = minSpeed + randNum1 * (maxSpeed - minSpeed);
		initialSpeed = speed * glm::normalize(initialSpeed);

		// incluudaa: <glm/gtc/matrix_transform.hpp>
		glm::mat4 rotationMat = glm::rotate(glm::mat4(1.0f), rotation, glm::vec3(0, 0, 1));
		auto result = rotationMat * glm::vec4(initialSpeed.x, initialSpeed.y, 0.0, 1.0f);

		particles.push_back(Particle{ {position.x, position.y}, {result.x, result.y} });
	}

	void update(float dt) {
		timeFromPrevSpawn += dt;
		while (timeFromPrevSpawn > spawnInterval) {
			spawn();
			timeFromPrevSpawn -= spawnInterval;
		}

		for (size_t i = 0; i < particles.size(); ++i) {
			particles[i].timeAlive += dt;
			particles[i] = simulate(particles[i], dt);

			if (particles[i].timeAlive >= 2.0f) {
				particles.erase(particles.begin() + i);
				--i;
			}
		}
	}

	float timeFromPrevSpawn = 0.0f;
	glm::vec2 position;
	std::vector<Particle> particles;
	float minSpeed = 3.0f;
	float maxSpeed = 7.0f;
	float coneAngle = 0.5f;
	float rotation = 0.0f;
	float spawnInterval = 0.1f;
};


// Main code
int main(int, char**)
{
    mikroplot::Window window(900, 900, "Particle demo by MikkoR");
    ImVec4 clear_color = ImVec4(0.0f, 0.55f, 0.60f, 1.00f);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls

    // Setup Dear ImGui style
    //ImGui::StyleColorsDark();
    ImGui::StyleColorsLight();

    // Setup Platform/Renderer backend
    ImGui_ImplGlfw_InitForOpenGL(window.getWindow(), true);
    ImGui_ImplOpenGL3_Init("#version 150");


	ParticleEmitter particles1;
	particles1.position.x = 2.0f;
	particles1.position.y = 3.0f;
	particles1.minSpeed = 3.0f;
	particles1.maxSpeed = 7.0f;
	particles1.coneAngle = 0.5f;
	particles1.rotation = 0.0f;
	particles1.spawnInterval = 0.05f;

    // Main loop
	mikroplot::Timer timer;
    while (window.shouldClose() == false) {
		float dt = timer.getDeltaTime();
		particles1.update(dt);

        // Render:
        window.setScreen(-1, 11, -1, 11);
        window.drawAxis();

        // TODO: Piirrä muut objektit
		drawParticles(window, particles1.particles, 12);

        { // GUI käyttäen imgui
            static int counter = 0;

            // Start the Dear ImGui frame
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            ImGui::Begin("Partikkeli efekti", 0, ImGuiWindowFlags_AlwaysAutoResize);                          // Create a window called "Hello, world!" and append into it.

            ImGui::Text("This is some useful text.");               // Display some text (you can use a format strings too)
            ImGui::SliderFloat("rotation", &particles1.rotation, -2.0f*3.1415f, 2.0f * 3.1415f);            // Edit 1 float using a slider from 0.0f to 1.0f
			ImGui::SliderFloat("coneAngle", &particles1.coneAngle, 0.0f, 2.0f);            // Edit 1 float using a slider from 0.0f to 1.0f
			ImGui::SliderFloat("Min Speed", &particles1.minSpeed, 1.0f, 5.0f);
			ImGui::SliderFloat("Max Speed", &particles1.maxSpeed, 5.0f, 20.0f);

																						   /*ImGui::ColorEdit3("clear color", (float*)&clear_color); // Edit 3 floats representing a color

            if (ImGui::Button("Button"))                            // Buttons return true when clicked (most widgets return true when edited/activated)
                counter++;
            ImGui::SameLine();
            ImGui::Text("counter = %d", counter);*/

            //ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
            ImGui::End();

            // Render ImGui
            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        }


        window.update();
    }

    return 0;
}

