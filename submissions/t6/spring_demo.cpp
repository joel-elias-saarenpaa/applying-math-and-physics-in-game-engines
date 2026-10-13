#include "math/math.h"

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

struct Particle {
  math::vec4 color;
  math::vec2 position;
  math::vec2 velocity;
  float mass;
  float spring_constant;
};

static float particle_radius(const Particle *p) { return 0.25f * p->mass; }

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

static void glfw_error_callback(int error, const char *description) {
  fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

int main() {
  glfwSetErrorCallback(glfw_error_callback);
  if (!glfwInit())
    return EXIT_FAILURE;

  // Select GL version + let the backend select a GLSL version
  const char *glsl_version = nullptr;
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);

  // Create window with graphics context
  float x_scale, y_scale;
  glfwGetMonitorContentScale(glfwGetPrimaryMonitor(), &x_scale, &y_scale);
  float main_scale = x_scale;

  GLFWwindow *window =
      glfwCreateWindow((int)(1280 * main_scale), (int)(800 * main_scale),
                       "Exercise 6: Springs", nullptr, nullptr);
  if (!window)
    return EXIT_FAILURE;

  glfwMakeContextCurrent(window);
  gladLoadGL(glfwGetProcAddress);
  glfwSwapInterval(1); // Enable vsync

  // Setup Dear ImGui context
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  (void)io;

  // Setup Dear ImGui style
  ImGui::StyleColorsDark();

  // Setup scaling
  ImGuiStyle &style = ImGui::GetStyle();
  style.ScaleAllSizes(main_scale);
  io.Fonts->Clear();

  ImFontConfig cfg;
  cfg.SizePixels = 16.0f * main_scale;
  io.Fonts->AddFontDefault(&cfg);

  io.Fonts->Build();

  // Setup Platform/Renderer backends
  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init(glsl_version);

  // Mouse interaction
  const float mouse_radius = 3.0f;            // world units
  const float mouse_force_strength = 1000.0f; // force while holding

  const float fixed_dt = 1.0f / 120.0f;
  float accumulator = 0.0f;

  ImVec4 clear_color = ImVec4(1, 1, 1, 1);
  double t0 = time_now();

  int display_w = 0;
  int display_h = 0;
  float vp_w = 0.0f;
  float vp_h = 0.0f;
  ImVec2 vp_origin = {0, 0};

  const math::vec2 anchored_particle_spring_anchor_point = {-7, 9};
  const float anchored_particle_spring_length = 2.0f;
  const float anchored_particle_spring_damping = 1.0f;

  const uint32_t num_anchored_particles = 10;
  Particle anchored_particles[num_anchored_particles];

  // Randomize anchored particles
  for (uint32_t i = 0; i < num_anchored_particles; i++) {
    Particle *p = &anchored_particles[i];

    float h = (float)i / (float)num_anchored_particles;
    float s = 1.0f;
    float v = 1.0f;
    float r, g, b;
    ImGui::ColorConvertHSVtoRGB(h, s, v, r, g, b);

    p->color = {r, g, b, 1.0f};
    p->position = {math::random_range(-7.0f, 7.0f),
                   math::random_range(-3.0f, -1.0f)};
    p->velocity = {0, math::random_range(1.0f, 30.0f)}; // add initial bounce
    p->mass = math::random_range(1.0f, 5.0f);
    p->spring_constant = math::random_range(4.0f, 5.0f);
  }

  const math::vec2 chained_particle_spring_anchor_point = {7, 9};
  const float chained_particle_spring_length = 0.5f;
  const float chained_particle_spring_damping = 3.0f;

  const uint32_t num_chained_particles = 3;
  Particle chained_particles[num_chained_particles];

  // Randomize chained particles
  for (uint32_t i = 0; i < num_chained_particles; i++) {
    Particle *p = &chained_particles[i];

    float h = (float)i / (float)num_chained_particles;
    float s = 1.0f;
    float v = 1.0f;
    float r, g, b;
    ImGui::ColorConvertHSVtoRGB(h, s, v, r, g, b);

    p->color = {r, g, b, 1.0f};
    p->position = {0, 0};
    p->velocity = {0, 0};
    p->mass = math::random_range(2.0f, 3.0f);
    p->spring_constant = math::random_range(7.0f, 10.0f);
  }

  while (!glfwWindowShouldClose(window)) {
    // BEGIN FRAME
    {
      double t1 = time_now();
      float frame_dt = static_cast<float>(t1 - t0);
      t0 = t1;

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
      vp_origin = {0, 0};
    }

    // Calculate view info
    const float aspect = (float)vp_w / (float)vp_h;
    const float half_h = 10.0f;
    const float half_w = half_h * aspect;
    float pixels_per_unit = vp_h / (2.0f * half_h);
    const math::vec2 camera_pos = {0, 0};
    math::mat4 view_proj = make_view_proj_2d(camera_pos, half_h, aspect);

    auto world_to_screen = [&](const math::vec2 &wp) -> ImVec2 {
      math::vec4 clip = view_proj * math::vec4(wp[0], wp[1], 0.0f, 1.0f);
      if (clip[3] <= 0.0f)
        return ImVec2(-1e9f, -1e9f); // behind camera
      math::vec2 ndc = {clip[0] / clip[3], clip[1] / clip[3]};
      return ImVec2(vp_origin[0] + (ndc[0] * 0.5f + 0.5f) * vp_w,
                    vp_origin[1] + (1.0f - (ndc[1] * 0.5f + 0.5f)) * vp_h);
    };

    // Mouse to world (inverse of the ortho projection)
    const ImVec2 mp = ImGui::GetMousePos();
    const float ndc_x = ((mp.x - vp_origin.x) / vp_w) * 2.0f - 1.0f;
    const float ndc_y = 1.0f - ((mp.y - vp_origin.y) / vp_h) * 2.0f;
    const math::vec2 mouse_world = {camera_pos[0] + ndc_x * half_w,
                                    camera_pos[1] + ndc_y * half_h};

    const bool mouse_held =
        !io.WantCaptureMouse && ImGui::IsMouseDown(ImGuiMouseButton_Left);

    // UPDATE FRAME
    {
      auto mouse_force_field = [&](const Particle *p,
                                   const math::vec2 &pos) -> math::vec2 {
        const math::vec2 delta = pos - mouse_world;
        const float len = math::length(delta);

        // Circle-cicle collision
        if (len >= mouse_radius + particle_radius(p) || len < 1e-4f)
          return math::vec2(0.0f, 0.0f);

        return (delta / len) * mouse_force_strength;
      };

      // All physics updates (semi-implicit Euler) need to happen inside here,
      // using fixed_dt:
      while (accumulator >= fixed_dt) {
        const math::vec2 g = {0.0f, -9.81f}; // gravitational acceleration

        auto step_particle = [&](Particle *p,
                                 math::vec2 x_a /* spring anchor pos */,
                                 float L /* spring length */,
                                 float c /* spring damp */) {
          // Hooke's law: F_s = -kx,
          // where k == spring constant
          // and   x == displacement from the stable position

          const float m = p->mass;
          const float k = p->spring_constant;
          const math::vec2 x = p->position;
          const math::vec2 v = p->velocity;

          const math::vec2 d = x_a - x; // particle's distance from anchor
          const float d_len = math::length(d);
          const math::vec2 n = d / d_len; // direction towards anchor

          const math::vec2 F_spring = k * (d_len - L) * n; // F_s = kn(|d| - L)
          const math::vec2 F_damp = -c * v;                // F_d = -cv
          const math::vec2 F_gravity = m * g;              // F_g = mg
          const math::vec2 F_mouse =
              mouse_held ? mouse_force_field(p, x) : math::vec2(0.0f, 0.0f);

          const math::vec2 F =
              F_spring + F_damp + F_gravity + F_mouse; // F = sum of forces

          const math::vec2 a = F / m;

          // v' = v + a * dt
          p->velocity += a * fixed_dt;

          // x' = x + v' * dt  (semi-implicit Euler)
          p->position += p->velocity * fixed_dt;
        };

        // Simulate anchored particle spring motion
        {
          const math::vec2 x_a = anchored_particle_spring_anchor_point;
          const float L = anchored_particle_spring_length;
          const float c = anchored_particle_spring_damping;

          for (uint32_t i = 0; i < num_anchored_particles; i++) {
            step_particle(&anchored_particles[i], x_a, L, c);
          }
        }

        // Simulate chained particle spring motion
        {
          const float L = chained_particle_spring_length;
          const float c = chained_particle_spring_damping;

          for (uint32_t i = 0; i < num_chained_particles; i++) {
            math::vec2 x_a = i == 0 ? chained_particle_spring_anchor_point
                                    : chained_particles[i - 1].position;

            step_particle(&chained_particles[i], x_a, L, c);
          }
        }

        accumulator -= fixed_dt;
      }

      const ImVec2 anchored_particle_spring_anchor_point_screen_pos =
          world_to_screen(anchored_particle_spring_anchor_point);

      const ImVec2 chained_particle_spring_anchor_point_screen_pos =
          world_to_screen(chained_particle_spring_anchor_point);

      ImDrawList *dl = ImGui::GetBackgroundDrawList();

      // Draw plot grid
      {
        uint32_t num_lines_x = std::round(vp_w / pixels_per_unit);
        assert(num_lines_x % 2 == 0);

        for (uint32_t x = 0; x < num_lines_x; x++) {
          float offset_x = (float)num_lines_x / 2.0f;
          ImVec2 p0 = world_to_screen({(float)x - offset_x, -half_h});
          ImVec2 p1 = world_to_screen({(float)x - offset_x, half_h});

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
          ImVec2 p0 = world_to_screen({-half_w, (float)y - offset_y});
          ImVec2 p1 = world_to_screen({half_w, (float)y - offset_y});

          ImU32 color = IM_COL32(0, 0, 0, 32);
          float thickness = 1.0f;

          if (math::equal((float)y, offset_y)) {
            color = IM_COL32(255, 0, 0, 128);
            thickness = 1.5f;
          }

          dl->AddLine(p0, p1, color, thickness);
        }
      }

      // Draw particles
      {
        for (uint32_t i = 0; i < num_anchored_particles; i++) {
          Particle *p = &anchored_particles[i];

          ImVec2 particle_screen_pos =
              world_to_screen({p->position[0], p->position[1]});
          float particle_radius_px = particle_radius(p) * pixels_per_unit;
          ImU32 particle_color = ImGui::ColorConvertFloat4ToU32(
              ImVec4(p->color[0], p->color[1], p->color[2], p->color[3]));

          dl->AddLine(particle_screen_pos,
                      anchored_particle_spring_anchor_point_screen_pos,
                      particle_color);

          dl->AddCircleFilled(particle_screen_pos, particle_radius_px,
                              particle_color, 32);
        }

        for (uint32_t i = 0; i < num_chained_particles; i++) {
          Particle *p = &chained_particles[i];

          ImVec2 anchor_point_screen_pos =
              i == 0 ? chained_particle_spring_anchor_point_screen_pos
                     : world_to_screen(chained_particles[i - 1].position);

          ImVec2 particle_screen_pos =
              world_to_screen({p->position[0], p->position[1]});
          float particle_radius_px = particle_radius(p) * pixels_per_unit;
          ImU32 particle_color = ImGui::ColorConvertFloat4ToU32(
              ImVec4(p->color[0], p->color[1], p->color[2], p->color[3]));

          dl->AddLine(particle_screen_pos, anchor_point_screen_pos,
                      particle_color);

          dl->AddCircleFilled(particle_screen_pos, particle_radius_px,
                              particle_color, 32);
        }
      }

      // Draw mouse force field
      {
        if (mouse_held) {
          dl->AddCircle(mp, mouse_radius * pixels_per_unit,
                        IM_COL32(255, 0, 0, 255), 64, 1.5f);
        }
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
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
  }

  return EXIT_SUCCESS;
}
