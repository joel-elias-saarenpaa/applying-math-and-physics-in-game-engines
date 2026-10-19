#include "math/math.h"
#include "physics/physics.h"

#include <algorithm>
#include <cassert>
#include <cmath>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <glad/gl.h>

#include <GLFW/glfw3.h>

#include <chrono>
#include <stdio.h>
#include <thread>

static math::mat4 make_view_proj_2d(math::vec2 camera, float half_h,
	float aspect) {
	float half_w = half_h * aspect;

	float l = camera[0] - half_w;
	float r = camera[0] + half_w;
	float b = camera[1] - half_h;
	float t = camera[1] + half_h;

	return math::mat4(math::vec4(2.0f / (r - l), 0.0f, 0.0f, -(r + l) / (r - l)),
		math::vec4(0.0f, 2.0f / (t - b), 0.0f, -(t + b) / (t - b)),
		math::vec4(0.0f, 0.0f, 1.0f, 0.0f),
		math::vec4(0.0f, 0.0f, 0.0f, 1.0f));
}

static double time_now() {
	using clock = std::chrono::steady_clock;
	return std::chrono::duration<double>(clock::now().time_since_epoch()).count();
}

static void glfw_error_callback(int error, const char* description) {
	fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

int main() {
	glfwSetErrorCallback(glfw_error_callback);
	if (!glfwInit())
		return EXIT_FAILURE;

	// Select GL version + let the backend select a GLSL version
	const char* glsl_version = nullptr;
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);

	// Create window with graphics context
	float x_scale, y_scale;
	glfwGetMonitorContentScale(glfwGetPrimaryMonitor(), &x_scale, &y_scale);
	float main_scale = x_scale;

	GLFWwindow* window =
		glfwCreateWindow((int)(1280 * main_scale), (int)(800 * main_scale),
			"Exercise 8: Car Demo", nullptr, nullptr);
	if (!window)
		return EXIT_FAILURE;

	glfwMakeContextCurrent(window);
	gladLoadGL(glfwGetProcAddress);
	glfwSwapInterval(1); // Enable vsync

	// Setup Dear ImGui context
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	(void)io;

	// Setup Dear ImGui style
	ImGui::StyleColorsDark();

	// Setup scaling
	ImGuiStyle& style = ImGui::GetStyle();
	style.ScaleAllSizes(main_scale);
	io.Fonts->Clear();

	ImFontConfig cfg;
	cfg.SizePixels = 16.0f * main_scale;
	io.Fonts->AddFontDefault(&cfg);

	io.Fonts->Build();

	// Setup Platform/Renderer backends
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init(glsl_version);

	const float fixed_dt = 1.0f / 120.0f;
	float accumulator = 0.0f;

	ImVec4 clear_color = ImVec4(1, 1, 1, 1);
	double t0 = time_now();

	int display_w = 0;
	int display_h = 0;
	float vp_w = 0.0f;
	float vp_h = 0.0f;
	ImVec2 vp_origin = { 0, 0 };

	float t = 0.0f;

	Physics2D* physics_2d = new Physics2D();

	PhysicsBodyCreateInfo circle_info = {
		.transform = {},
		.type = Physics2D::ColliderType::Circle,
		.circle = {.radius = 1.0f},
	};
	Handle circle = create_body_2d(physics_2d, &circle_info);

	PhysicsBodyCreateInfo convex_info = {
		.transform = {},
		.type = Physics2D::ColliderType::Convex,
		.convex = {},
	};
	set_regular_polygon_verts(&convex_info.convex,  /* radius = */ 2.0f, /* sides = */5);
	Handle convex = create_body_2d(physics_2d, &convex_info);

	while (!glfwWindowShouldClose(window)) {
		// BEGIN FRAME
		{
			double t1 = time_now();
			float frame_dt = static_cast<float>(t1 - t0);
			t0 = t1;
			t += frame_dt;

			// clamp to avoid the "spiral of death"
			frame_dt = std::min(frame_dt, 0.25f);
			accumulator += frame_dt;

			glfwPollEvents();
			if (glfwGetWindowAttrib(window, GLFW_ICONIFIED) != 0) {
				std::this_thread::sleep_for(std::chrono::milliseconds(10));
				continue;
			}

			// Start the Dear ImGui frame
			ImGui_ImplOpenGL3_NewFrame();
			ImGui_ImplGlfw_NewFrame();
			ImGui::NewFrame();

			glfwGetFramebufferSize(window, &display_w, &display_h);

			vp_w = (float)display_w;
			vp_h = (float)display_h;
			vp_origin = { 0, 0 };
		}

		// Calculate view info
		const float aspect = (float)vp_w / (float)vp_h;
		const float half_h = 20.0f;
		const float half_w = half_h * aspect;
		float pixels_per_unit = vp_h / (2.0f * half_h);
		const math::vec2 camera_pos = { 0, 0 };
		math::mat4 view_proj = make_view_proj_2d(camera_pos, half_h, aspect);

		auto world_to_screen = [&](const math::vec2& wp) -> ImVec2 {
			math::vec4 clip = view_proj * math::vec4(wp[0], wp[1], 0.0f, 1.0f);
			if (clip[3] <= 0.0f)
				return ImVec2(-1e9f, -1e9f); // behind camera
			math::vec2 ndc = { clip[0] / clip[3], clip[1] / clip[3] };
			return ImVec2(vp_origin[0] + (ndc[0] * 0.5f + 0.5f) * vp_w,
				vp_origin[1] + (1.0f - (ndc[1] * 0.5f + 0.5f)) * vp_h);
			};

		// UPDATE FRAME
		{
			// All physics updates (semi-implicit Euler) need to happen inside here,
			// using fixed_dt:
			while (accumulator >= fixed_dt) {

				accumulator -= fixed_dt;
			}

			ImDrawList* dl = ImGui::GetBackgroundDrawList();

			// Draw plot grid
			{
				uint32_t num_lines_x = std::round(vp_w / pixels_per_unit);
				assert(num_lines_x % 2 == 0);

				for (uint32_t x = 0; x < num_lines_x; x++) {
					float offset_x = (float)num_lines_x / 2.0f;
					ImVec2 p0 = world_to_screen({ (float)x - offset_x, -half_h });
					ImVec2 p1 = world_to_screen({ (float)x - offset_x, half_h });

					ImU32 color = IM_COL32(0, 0, 0, 32);
					float thickness = 1.0f;

					if (math::equal((float)x, offset_x)) {
						color = IM_COL32(0, 255, 0, 128);
						thickness = 1.5f;
					}

					dl->AddLine(p0, p1, color, thickness);
				}

				uint32_t num_lines_y = std::round(vp_h / pixels_per_unit);
				assert(num_lines_y % 2 == 0);

				for (uint32_t y = 0; y < num_lines_y; y++) {
					float offset_y = (float)num_lines_y / 2.0f;
					ImVec2 p0 = world_to_screen({ -half_w, (float)y - offset_y });
					ImVec2 p1 = world_to_screen({ half_w, (float)y - offset_y });

					ImU32 color = IM_COL32(0, 0, 0, 32);
					float thickness = 1.0f;

					if (math::equal((float)y, offset_y)) {
						color = IM_COL32(255, 0, 0, 128);
						thickness = 1.5f;
					}

					dl->AddLine(p0, p1, color, thickness);
				}
			}

			// Draw bodies
			{
				physics_2d->bodies.for_each([&](Physics2D::PhysicsBody& b) {
					const Physics2D::Transform& t = b.transform;

					ImU32 color = IM_COL32(255, 0, 0, 255);

					switch (b.collider_type) {
					case Physics2D::ColliderType::Circle: {
						Physics2D::CircleCollider* circle = physics_2d->circle_cols.get_data(b.collider_payload);
						
						ImVec2 spos = world_to_screen(t.pos);
						float sr = circle->radius * pixels_per_unit;
						
						dl->AddCircle(spos, sr, color);
						break;
					}
					case Physics2D::ColliderType::Convex: {
						Physics2D::ConvexCollider* convex = physics_2d->convex_cols.get_data(b.collider_payload);

						const uint32_t num_points = convex->num_local_verts + 1;
						std::vector<ImVec2> points(num_points);
						
						// Fill points from local vertices in order
						for (uint32_t i = 0; i < convex->num_local_verts; i++) {
							const math::vec2& local_p = convex->local_verts[i];
							const math::vec2& world_p = transform_point(local_p, t);
							const ImVec2& screen_p = world_to_screen(world_p);
							points[i] = screen_p;
						}

						// Connect to the first point
						const math::vec2& local_p = convex->local_verts[0];
						const math::vec2& world_p = transform_point(local_p, t);
						const ImVec2& screen_p = world_to_screen(world_p);
						points[num_points-1] = screen_p;

						ImDrawFlags flags = 0;
						flags |= ImDrawFlags_Closed;
						flags |= ImDrawFlags_RoundCornersNone;

						dl->AddPolyline(points.data(), num_points, color, 0, 1.0f);

						break;
					}
					case Physics2D::ColliderType::None:
					default:
						break;
					}

					});
			}
		}

		// END FRAME
		{
			// Rendering
			ImGui::Render();

			glViewport(vp_origin.x, vp_origin.y, vp_w, vp_h);
			glClearColor(clear_color.x * clear_color.w, clear_color.y * clear_color.w,
				clear_color.z * clear_color.w, clear_color.w);
			glClear(GL_COLOR_BUFFER_BIT);
			ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

			glfwSwapBuffers(window);
		}
	}

	// Cleanup
	{
		delete physics_2d;

		ImGui_ImplOpenGL3_Shutdown();
		ImGui_ImplGlfw_Shutdown();
		ImGui::DestroyContext();

		glfwDestroyWindow(window);
		glfwTerminate();
	}

	return EXIT_SUCCESS;
}
