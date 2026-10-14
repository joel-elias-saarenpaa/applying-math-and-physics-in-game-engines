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
  float restitution;
};

static float particle_radius(const Particle *p) { return 1.0f * p->mass; }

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
                       "Exercise 7: Collision", nullptr, nullptr);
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

  const float fixed_dt = 1.0f / 120.0f;
  float accumulator = 0.0f;

  ImVec4 clear_color = ImVec4(1, 1, 1, 1);
  double t0 = time_now();

  int display_w = 0;
  int display_h = 0;
  float vp_w = 0.0f;
  float vp_h = 0.0f;
  ImVec2 vp_origin = {0, 0};

  Particle a;
  a.position = {-10, 0};
  a.velocity = {5, 0};
  a.color = {1, 0, 0, 1};
  a.mass = 4;
  a.restitution = 1;
  Particle b;
  b.position = {5, 0};
  b.velocity = {-5, 0};
  b.color = {1, 0, 0, 1};
  b.mass = 1;
  b.restitution = 1;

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

    // UPDATE FRAME
    {
      // All physics updates (semi-implicit Euler) need to happen inside here,
      // using fixed_dt:
      while (accumulator >= fixed_dt) {

        // NOTES:
        //
        // a physics object has a macro-level property called restitution "e"
        // (restituutiokerroin), where
        //
        // e == 1, means that the kinematic energy (liike-energia) is preserved
        // for the impact-normal and velocity V == -V
        //
        // e == 0, means that all kinematic energy is lost in the impact and
        // the object does not bounce
        //
        // 0 < e < 1, means that the object has lost some kinematic energy and
        // bounces less, V >= -V
        //
        // V_relative_normal:
        // V                  == velocity,
        // N                  == normal
        // V_relative         == V_2 - V_1
        // V_relative_normal  == V_relative * N
        //
        // This tells us how fast the objects are closing in on eatch other,
        // before impact, in the normal direction N
        //
        // After impact, it tells us how fast they are moving away from eatch
        // other in the normal direction N
        //
        // Restitution "e" can then be calculated by:
        // e == -(V_relative_normal_after / V_relative_normal_before)
        //
        //
        // Therefore, "e" is not a specific value that can be determined purely
        // by one object's material
        // Restitution is only an effect, not a parameter to the system
        //
        // However, because of limited computational power, the calculation has
        // to be efficient and typically be able to support many particles in a
        // stable and predictable way
        //
        // A game engine calculates physics at 60FPS/16.7ms or 120FPS/8.3ms
        // In that duration, the system needs to process:
        // - tens of thousands of physics objects,
        // - broad- and narrow phase collision checks,
        // - contact resolve for each collision
        // - integration
        //
        // There are many models that can compute collisions, but the most
        // well-known and efficient method to do this in real time is the
        // impulse-based rigid body dynamics model
        // (jäykän kappaleen impulssimalli)
        //
        // Other models like the Finite Element Method (FEM) typically needs
        // multiple seconds or worst case hours for a single collision
        //
        // Impulse-model assumes that the objects cannot deform
        //
        // The impulse-model is stable because it's analytical and does not
        // depend on unstable differential errors that require a small timestep
        //
        // The impulse-model solves collisions using one function, for the
        // normal- and tangent components
        //
        // j_normal  = -(  ( (1+e) * V_relative_normal  ) / ( 1/m_1 + 1/m_2 )  )
        //
        // j_normal takes "e" (resitution) as a parameter, which means
        // we need to determine it beforehand
        // Typically engines like Unity or Unreal let the developers have
        // artistic control over the resitution (even if it is not physically
        // accurate), by having inputs for:
        // - restitution bounciness,
        // - restitution bounce combine mode
        //
        // e = combine_bounce(material_a_bounce, material_b_bounce, bounce_mode)
        //
        //
        // j_tangent = -(  ( V_relative_tangent ) / ( 1/m_1 + 1/m_2 )  )
        // - friction
        // - friction combine mode (avg, min, max, multiply)
        //
        // j_tangent is limited by a friction variable "u" (Coulomb), where
        // |j_tangent| <= u * |j_normal|
        //
        // u = combine_friction(u1, u2, friction_mode)
        //
        // so the final j_tangent (which respects friction) is:
        // j_tangent_raw == -(  ( V_relative_tangent ) / ( 1/m_1 + 1/m_2 )  )
        // j_tanget      == clamp(j_tangent_raw, -u*|j_normal|, u*|j_normal|)
        //
        //
        //
        // Using the calculated "j_normal" and "j_tangent", we can create a
        // single impulse-vector "J" (in 2D):
        // N == normal
        // T == tangent
        // J == j_normal * N  +  j_tangent * T
        // where object 2 gets impulse J and object 1 gets impulse -J
        //
        // V_2_after == V_2 + ( J/m_2 )
        // V_1_after == V_1 - ( J/m_1 )
        //
        // Because the impact is usully not perfectly at the average mass center
        // of the two objects, J affects both angular and linear velocities
        //
        // if mass (m) tells us how mutch linear force we need, inertia (I,
        // hitausmomentti), tells us how mutch we need to make the object spin:
        //
        //
        // Intuitively, rotation does not seem like linear movement
        // However, if we examine a point B that rotates around another point A
        //
        //      B     <- this point rotates in a circle around A
        //     /
        //    / radius == r
        //   /
        //  A         <- this point stays still
        //
        //
        // When you ask: "How fast does point B move?", you can anwser it by
        // telling how fast it rotates around point A:
        // "point B rotates around A by 2 radians per second"
        //
        // or you can anwser by saying how many meters per second it moves
        // linearly: "point B moves 2 m/s"
        //
        // Both of these describe the same thing, but from a different
        // perspective:
        // w == rotation of the entire object
        // v == movement of a single point/particle in the object
        // w_1 == w_1 - I_1^-1 * (r_1 * J)
        //
        // and these are connected by a radius "r":
        // v == r * w
        //
        // this means that any point can rotate at the same angular velocty "w",
        // but can have a different linear velocity "v" (which depends on the
        // distance to the rotational origin, AKA radius "r")
        //
        // this means that  when the object collides by a single point,
        // we need to know how fast that single point moves,
        // not the entire object
        //
        // if the objects rotate, their different points move at
        // different velocities, so the impact velocity is:
        // V_impact == V_masscenter + (w * r)
        // where "r" == distance from collision mass-center point to
        // collision-point
        //
        // which means that if:
        // r == 0, rotation does not affect velocty
        // r >  0, rotation affects velocity
        //
        //
        // Now the previous V_relative velocity is no longer centered, but
        // offset by the collision point:
        // V_relative == (V_2 + w_2 * r_2) - (V_1 + w_1 * r_1)
        //
        // Which means V_relative needs "w" as input:
        // w_2_after == w_2 + I_2^-1 * (r_2 * J)
        // w_1_after == w_1 - I_1^-1 * (r_1 * J)
        //
        //
        //
        // ------------------------------------------------------
        //
        // V_relative  depends on "w"
        // impulse "J" depends on V_relative
        // impulse "J" changes "w"
        // changed "w" changes V_relative
        //
        // w -> V_relative -> J -> w -> V_relative -> ...
        //
        //
        // V_relative == (V_2 + w_2 * r_2) - (V_1 + w_1 * r_1)
        //
        // J_normal == -(  ( (1+e) * V_relative_normal  ) / ( 1/m_1 + 1/m_2 )  )
        //
        // J_tangent_raw == -(  ( V_relative_tangent ) / ( 1/m_1 + 1/m_2 )  )
        // J_tanget      == clamp(j_tangent_raw, -u*|j_normal|, u*|j_normal|)
        //
        // J == j_normal * N  +  j_tangent * T
        //
        // V_2_after == V_2 + ( J/m_2 )
        // V_1_after == V_1 - ( J/m_1 )
        // w_2_after == w_2 + I_2^-1 * (r_2 * J)
        // w_1_after == w_1 - I_1^-1 * (r_1 * J)
        //
        //
        //
        //
        // -------------------------------------------------------------
        // Example without rotation:
        //
        // We want to find the impulse J
        //
        // We need some function that binds the initial state to the end state
        //
        // 1.
        // That function is the restitution:
        // e == -(v2 - v1)/(v2 - v1)
        //
        // 2.
        // We can represent v with J:
        // v1 == u1 - J/m1
        // v2 == u2 + J/m2
        //
        // 3.
        // Now we can solve J from the resitution function:
        // J == - ( ((1+e) * (u2-u1)) / (1/m1 + 1/m2) )
        //
        // rotation is the same concept
        //
        // -------------------------------------------------------------
        // Example with rotation:
        //
        //
        // The starting point:
        // mass:    m1, m2
        // inertia: I1, I2
        // linear velocity  (before collision): v1, v2
        // angular velocity (before collision): w1, w2
        // contact geometry: normal n, tangent t, levers r1, r2
        // restitution coefficient e and friction coefficient u
        //
        // We want to find impulse J:
        // J == j_n * n + j_t * t
        //
        //
        // 1. Calculate relative velocity V_rel:
        // V_rel == (v2 + w2 * r2) - (v1 + w1 * r1)
        //
        // Project V_rel to normal and tangent axis:
        // V_rel_n == V_rel * n
        // V_rel_t == V_rel * t
        //
        // 2. Present the aftermath of the collision using the J -impulse
        // function: We dont know J yet, but if we did, we could represent how
        // the velocities change after the collision:
        //
        // a == after, b == before:
        //
        // v1_a == v1_b - (J / m1)
        // v2_a == v2_b + (J / m2)
        // w1_a == w1_b - I1^-1 * (r1 * J)
        // w2_a == w1_b + I2^-1 * (r2 * J)
        //
        // We can calculate the relative velocity after the collision, using
        // the "after" values: vn_after and wn_after
        //
        // V_rel_a == (v2_a + w2_a * r2) - (v1_a + w1_a * r1)
        //
        // V_rel_a can then be opened and simplified to:
        // V_rel_a ==
        //      V_rel_b
        //      +
        //      J(1/m1 + 1/m2)           <- Change in linear velocity using mass
        //      +
        //      (I2^-1 * (r2 * J) * r2)  <- Angular rotation of object 2 using
        //      inertia
        //      +
        //      (I1^-1 * (r1 * J) * r1)  <- Angular rotation of object 1 using
        //      inertia
        //
        // 3.
        //
        // J can be solved from this:
        //
        // V_rel_a · n == -e * V_rel_b · n
        //

        auto step_particle = [&](Particle *p) {
          const float m = p->mass;
          // const math::vec2 x = p->position;
          // const math::vec2 v = p->velocity;

          const math::vec2 F = {0, 0}; // F = sum of forces

          const math::vec2 a = F / m;

          // v' = v + a * dt
          p->velocity += a * fixed_dt;

          // x' = x + v' * dt  (semi-implicit Euler)
          p->position += p->velocity * fixed_dt;
        };

        auto is_particle_collision = [](Particle *a, Particle *b) {
          return math::length(a->position - b->position) <=
                 (particle_radius(a) + particle_radius(b));
        };

        auto resolve_particle_collision = [](Particle *a, Particle *b) {
          float e = std::min(a->restitution, b->restitution); // restitution

          math::vec2 u1 = a->velocity; // initial velocity
          math::vec2 u2 = b->velocity; // initial velocity

          math::vec2 u_rel = u2 - u1; // initial relative velocity

          float inv_m1 = 1.0f / a->mass;
          float inv_m2 = 1.0f / b->mass;

          math::vec2 n = math::normalize(b->position - a->position);
          float u_rel_n = math::dot(u_rel, n); // project to normal

          // Restitution function:
          // e == -(v2 - v1)/(u2 - u1)
          //
          // We can represent v with J:
          // v1 == u1 - J/m1
          // v2 == u2 + J/m2
          //
          // Now we can solve J from the resitution function:
          // e == -[(u2 + J/m2) - (u1 - J/m1)] / (u2 - u1)
          //
          // [(u2 + J/m2) - (u1 - J/m1)] == [(u2 - u1) + J(1/m1 + 1/m2)]
          //
          // e == -[(u2 - u1) + J(1/m1 + 1/m2)] / (u2 - u1)
          //
          // e * (u2 - u1)  == -[(u2 - u1) + J(1/m1 + 1/m2)]
          // -e * (u2 - u1) ==   (u2 - u1) + J(1/m1 + 1/m2)
          //
          // -e * (u2 - u1) - (u2 - u1)     == J(1/m1 + 1/m2)
          // -e * (u2 - u1) -1 * (u2 - u1)  == J(1/m1 + 1/m2)
          // (u2 - u1) * -(e + 1)           == J(1/m1 + 1/m2)
          // -(1 + e)(u2 - u1)              == J(1/m1 + 1/m2)
          //
          // J == (-(1 + e)(u2 - u1)) / (1/m1 + 1/m2)
          // J == -((1 + e)(u2 - u1)) / (1/m1 + 1/m2)
          // J == -((1+e) * u_rel) / (inv_m1 + inv_m2)

          float J_scalar = -((1.0f + e) * u_rel_n) / (inv_m1 + inv_m2);
          math::vec2 J = J_scalar * n; // Collision impulse force

          a->velocity -= J * inv_m1;
          b->velocity += J * inv_m2;
        };

        step_particle(&a);
        step_particle(&b);

        if (is_particle_collision(&a, &b)) {
          resolve_particle_collision(&a, &b);
        }

        accumulator -= fixed_dt;
      }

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
        auto draw_particle = [&](Particle *p) {
          float r = particle_radius(p) * pixels_per_unit;
          ImVec2 pos = world_to_screen({p->position[0], p->position[1]});
          ImU32 color = ImGui::ColorConvertFloat4ToU32(
              ImVec4(p->color[0], p->color[1], p->color[2], p->color[3]));

          dl->AddCircleFilled(pos, r, color, 64);
        };

        draw_particle(&a);
        draw_particle(&b);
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
