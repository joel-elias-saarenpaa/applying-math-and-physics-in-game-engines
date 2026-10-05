// https://github.com/ocornut/imgui/blob/master/examples/example_glfw_opengl3/main.cpp

#include "particles/particles.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <stdio.h>
#include <chrono>
#include <numbers>
#include <thread>

static double time_now() {
	using clock = std::chrono::steady_clock;
	return std::chrono::duration<double>(clock::now().time_since_epoch()).count();
}

static void glfw_error_callback(int error, const char* description)
{
	fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

int main() {
	glfwSetErrorCallback(glfw_error_callback);
	if (!glfwInit())
		return 1;

	// Select GL version + let the backend select a GLSL version
	const char* glsl_version = nullptr;
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);

	// Create window with graphics context
	float x_scale, y_scale;
	glfwGetMonitorContentScale(glfwGetPrimaryMonitor(), &x_scale, &y_scale);
	float main_scale = x_scale;

	GLFWwindow* window = glfwCreateWindow((int)(1280 * main_scale), (int)(800 * main_scale), "Dear ImGui GLFW+OpenGL3 example", nullptr, nullptr);
	if (window == nullptr)
		return 1;
	glfwMakeContextCurrent(window);
	gladLoadGL(glfwGetProcAddress);
	glfwSwapInterval(1); // Enable vsync

	// Setup Dear ImGui context
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	// io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
	// io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls

	// Setup Dear ImGui style
	ImGui::StyleColorsDark();
	//ImGui::StyleColorsLight();

	 // Setup scaling
	ImGuiStyle& style = ImGui::GetStyle();
	style.ScaleAllSizes(main_scale);        // Bake a fixed style scale. (until we have a solution for dynamic style scaling, changing this requires resetting Style + calling this again)

	// Setup Platform/Renderer backends
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init(glsl_version);

	// Load Fonts
	// - If fonts are not explicitly loaded, Dear ImGui will select an embedded font: either AddFontDefaultVector() or AddFontDefaultBitmap().
	//   This selection is based on (style.FontSizeBase * style.FontScaleMain * style.FontScaleDpi) reaching a small threshold.
	// - You can load multiple fonts and use ImGui::PushFont()/PopFont() to select them.
	// - If a file cannot be loaded, AddFont functions will return a nullptr. Please handle those errors in your code (e.g. use an assertion, display an error and quit).
	// - Read 'docs/FONTS.md' for more instructions and details.
	// - Use '#define IMGUI_ENABLE_FREETYPE' in your imconfig file to use FreeType for higher quality font rendering.
	// - Remember that in C/C++ if you want to include a backslash \ in a string literal you need to write a double backslash \\ !
	// - Our Emscripten build process allows embedding fonts to be accessible at runtime from the "fonts/" folder. See Makefile.emscripten for details.
	//style.FontSizeBase = 20.0f;
	//io.Fonts->AddFontDefaultVector();
	//io.Fonts->AddFontDefaultBitmap();
	//io.Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\segoeui.ttf");
	//io.Fonts->AddFontFromFileTTF("../../misc/fonts/DroidSans.ttf");
	//io.Fonts->AddFontFromFileTTF("../../misc/fonts/Roboto-Medium.ttf");
	//io.Fonts->AddFontFromFileTTF("../../misc/fonts/Cousine-Regular.ttf");
	//ImFont* font = io.Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\ArialUni.ttf");
	//IM_ASSERT(font != nullptr);

	bool show_demo_window = true;
	ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);
	float dt = 0.0f;
	double t0 = time_now();
	float t = 0.0f;

	ParticleSimulation sim;
	ParticleEmitter emitter(&sim);

	while (!glfwWindowShouldClose(window)) {
		// BEGIN FRAME
		{
			double t1 = time_now();
			dt = static_cast<float>(t1 - t0);
			t0 = t1;
			t += dt;

			// Poll and handle events (inputs, window resize, etc.)
			// You can read the io.WantCaptureMouse, io.WantCaptureKeyboard flags to tell if dear imgui wants to use your inputs.
			// - When io.WantCaptureMouse is true, do not dispatch mouse input data to your main application, or clear/overwrite your copy of the mouse data.
			// - When io.WantCaptureKeyboard is true, do not dispatch keyboard input data to your main application, or clear/overwrite your copy of the keyboard data.
			// Generally you may always pass all inputs to dear imgui, and hide them from your application based on those two flags.
			glfwPollEvents();
			if (glfwGetWindowAttrib(window, GLFW_ICONIFIED) != 0)
			{
				std::this_thread::sleep_for(std::chrono::milliseconds(10));
				continue;
			}

			// Start the Dear ImGui frame
			ImGui_ImplOpenGL3_NewFrame();
			ImGui_ImplGlfw_NewFrame();
			ImGui::NewFrame();
		}

		// UPDATE FRAME
		{
			//// Show the big demo window
			//{
			//	if (show_demo_window)
			//		ImGui::ShowDemoWindow(&show_demo_window);
			//}

			// Draw particle simulation ImGui-window
			{
				ImGui::Begin("Particle Simulation Settings", nullptr);

				// Simulation Settings
				if (ImGui::CollapsingHeader("Simulation Settings", ImGuiTreeNodeFlags_DefaultOpen)) {
					ImGui::Text("Active Particles: %u / %u", sim.frame.num_particles, ParticleSimulation::Frame::MAX_PARTICLES);

					ImGui::Separator();

					ImGui::DragFloat2("Gravity", &sim.gravity[0], 0.1f, -50.0f, 50.0f, "%.2f");
					ImGui::DragFloat2("Wind", &sim.wind[0], 0.1f, -50.0f, 50.0f, "%.2f");
				}

				ImGui::Spacing();

				// Emitter Settings
				if (ImGui::CollapsingHeader("Emitter Settings", ImGuiTreeNodeFlags_DefaultOpen)) {
					ImGui::DragFloat2("Position", &emitter.position[0], 1.0f);
					ImGui::DragFloat2("Direction", &emitter.direction[0], 0.05f, -1.0f, 1.0f);

					float angle_deg = math::degrees(emitter.angle_rad);
					if (ImGui::SliderFloat("Spread Angle (°)", &angle_deg, 0.0f, 360.0f, "%.1f°")) {
						emitter.angle_rad = math::radians(angle_deg);
					}

					ImGui::DragFloat("Min Speed", &emitter.min_speed, 0.1f, 0.0f, emitter.max_speed, "%.1f");
					ImGui::DragFloat("Max Speed", &emitter.max_speed, 0.1f, emitter.min_speed, 100.0f, "%.1f");
				
					ImGui::Separator();
				
					// Play / Stop Toggle Button
					if (!emitter.Playing()) {
						if (ImGui::Button("Play", ImVec2(80, 0))) {
							emitter.Play();
						}
					}
					else {
						if (ImGui::Button("Stop", ImVec2(80, 0))) {
							emitter.Stop();
						}
					}
				}

				ImGui::End();
			}

			// TODO: set fixed physics step instead
			sim.Step(dt);
		}

		// END FRAME
		{
			// Rendering
			ImGui::Render();
			int display_w, display_h;
			glfwGetFramebufferSize(window, &display_w, &display_h);
			glViewport(0, 0, display_w, display_h);
			glClearColor(clear_color.x * clear_color.w, clear_color.y * clear_color.w, clear_color.z * clear_color.w, clear_color.w);
			glClear(GL_COLOR_BUFFER_BIT);
			ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

			glfwSwapBuffers(window);
		}
	}

	// Cleanup
	{
		ImGui_ImplOpenGL3_Shutdown();
		ImGui_ImplGlfw_Shutdown();
		ImGui::DestroyContext();

		glfwDestroyWindow(window);
		glfwTerminate();
	}

	return EXIT_SUCCESS;
}
