#include "math/math.h"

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
                       "Exercise 8: Car Demo", nullptr, nullptr);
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

  float t = 0.0f;

  float wheel_input = 0.0f;
  float accel_input = 0.0f;
  float break_input = 0.0;

  math::vec2 car_pos = {0, 0};
  math::vec2 car_vel = {0, 0};
  math::vec2 car_dir = {0, 1};
  float car_steer_angle = 0.0f;

  const float car_mass = 1000.0f; // kg
  const float g = 9.81f;

  // Acceleration / ground friction
  const float mu_fwd = 5.0f;
  const float mu_lat = 2.0f;

  // Steering
  const float max_steer = 0.6f;
  const float steer_speed = 2.0f;
  const float steer_speed_falloff = 0.15f;
  const float steer_center_gain = 0.2f;
  const float wheelbase = 2.0f;

  // Drag
  const float C_roll = 0.002f;

  const float C_drag = 0.01f;
  const float air_density = 1.225f;
  const float frontal_area = 2.2f;

  // Engine acceleration
  const float engine_force_max = 15000.0f;
  const float engine_power = 10000000.0f;

  // Breaking/drifting
  const float brake_force_max = 10000.0f;

  const float drift_boost = 3.5f; // higher == snappier

  // maximum slip angle before the heading is snapped back onto the
  // velocity vector
  const float max_slip = 60.0f * math::PI / 180.0f;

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
      vp_origin = {0, 0};
    }

    // Calculate view info
    const float aspect = (float)vp_w / (float)vp_h;
    const float half_h = 40.0f;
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
      // Read input
      {
        accel_input = ImGui::IsKeyDown(ImGuiKey_W) ? 1.0f : 0.0f;
        break_input = ImGui::IsKeyDown(ImGuiKey_Space) ? 1.0f : 0.0f;
        wheel_input = (ImGui::IsKeyDown(ImGuiKey_D) ? 1.0f : 0.0f) -
                      (ImGui::IsKeyDown(ImGuiKey_A) ? 1.0f : 0.0f);
      }

      // All physics updates (semi-implicit Euler) need to happen inside here,
      // using fixed_dt:
      while (accumulator >= fixed_dt) {
        const float speed_now =
            std::fabs(car_vel[0] * car_dir[0] + car_vel[1] * car_dir[1]);
        const float steer_limit = max_steer / (1.0f + speed_now * 0.02f);
        const float steer_target = -wheel_input * steer_limit;

        if (wheel_input != 0.0f) {
          // the wheel turns more slowly the faster the car goes
          const float rate =
              steer_speed / (1.0f + speed_now * steer_speed_falloff);

          const float max_delta = rate * fixed_dt;
          const float diff = steer_target - car_steer_angle;
          car_steer_angle += std::clamp(diff, -max_delta, max_delta);
        } else { // hands off
          // the rolling tires pull the wheel back to forward
          // the restoring rate scales with speed, so a stationary car stays
          // turned
          car_steer_angle *=
              std::exp(-steer_center_gain * speed_now * fixed_dt);
        }
        car_steer_angle =
            std::clamp(car_steer_angle, -steer_limit, steer_limit);

        // car_dir is the direction the car wants to go
        // car_vel points at the direction the car is going
        float v_fwd = car_vel[0] * car_dir[0] + car_vel[1] * car_dir[1];
        float speed_total =
            std::sqrt(car_vel[0] * car_vel[0] + car_vel[1] * car_vel[1]);

        float yaw_rate = (v_fwd / wheelbase) * std::tan(car_steer_angle);

        // cap yaw rate so the heading can only rotate as fast as the
        // lateral grip physically allows,
        // with some headroom so the car can still get sideways
        const float max_yaw_rate =
            (mu_lat * g) / std::max(speed_total, 1.0f) * drift_boost;
        yaw_rate = std::clamp(yaw_rate, -max_yaw_rate, max_yaw_rate);

        float yaw = yaw_rate * fixed_dt;

        // turn the car towards the yaw radians (0 if no forward velocity)
        float c = std::cos(yaw);
        float s = std::sin(yaw);
        car_dir = math::normalize(math::vec2{
            car_dir[0] * c - car_dir[1] * s,
            car_dir[0] * s + car_dir[1] * c,
        });

        // cap the heading, so we dont oversteer
        if (speed_total > 1.0f) {
          const float vel_angle = std::atan2(car_vel[1], car_vel[0]);
          const float heading_angle = std::atan2(car_dir[1], car_dir[0]);
          const float slip =
              std::remainder(heading_angle - vel_angle, 2.0f * math::PI);

          if (std::fabs(slip) > max_slip) {
            const float new_heading = vel_angle + std::copysign(max_slip, slip);
            car_dir = {std::cos(new_heading), std::sin(new_heading)};
          }
        }

        const math::vec2 fwd = car_dir;
        const math::vec2 lat = {car_dir[1], -car_dir[0]};
        float vel_fwd = car_vel[0] * fwd[0] + car_vel[1] * fwd[1];
        float vel_lat = car_vel[0] * lat[0] + car_vel[1] * lat[1];

        const float N = car_mass * g;
        const float F_grip_fwd = mu_fwd * N; // longitudinal traction limit
        const float F_grip_lat = mu_lat * N; // lateral traction limit

        const float speed = std::fabs(vel_fwd);
        const float vel_sign = std::copysign(1.0f, vel_fwd);

        float F_engine =
            accel_input *
            std::min(engine_force_max, engine_power / std::max(speed, 1.0f));

        // the maximum amount of force needed to stop the car
        const float F_stop = car_mass * speed / fixed_dt;

        float F_brake = std::min(break_input * brake_force_max, F_stop);

        // the total force of the tires that are trying to push the car
        // braking force is always opposite to the car velocity
        float F_tires_fwd = F_engine - vel_sign * F_brake;

        // force that would cancel out sideway slipping completely
        float F_tires_lat = -car_mass * vel_lat / fixed_dt;

        // clamp each axis to its own grip limit
        // this stops a huge raw lateral demand from stopping the forward force
        F_tires_fwd = std::clamp(F_tires_fwd, -F_grip_fwd, F_grip_fwd);
        F_tires_lat = std::clamp(F_tires_lat, -F_grip_lat, F_grip_lat);

        // combine with a friction ellipse (instead of a circle) so that
        // lateral demand only eats into forward force proportionally to
        // how much of the lateral budget it uses
        // this lets the car keep moving through a drift
        const float fr = F_tires_fwd / F_grip_fwd;
        const float lr = F_tires_lat / F_grip_lat;
        const float ellipse = std::sqrt(fr * fr + lr * lr);
        if (ellipse > 1.0f) {
          F_tires_fwd /= ellipse;
          F_tires_lat /= ellipse;
        }

        // air drag acts opposite the velocity vector, so  it stops speed
        // even during a sideways slide
        // rolling resistance acts along the wheel/forward direction only
        const float speed_total2 =
            std::sqrt(vel_fwd * vel_fwd + vel_lat * vel_lat);

        const float F_air = 0.5f * air_density * C_drag * frontal_area *
                            speed_total2 * speed_total2;
        const float F_roll = C_roll * N;

        float resist_fwd = 0.0f;
        float resist_lat = 0.0f;
        if (speed_total2 > 1e-4f) {
          resist_fwd -= F_air * (vel_fwd / speed_total2);
          resist_lat -= F_air * (vel_lat / speed_total2);
        }
        if (std::fabs(vel_fwd) > 1e-4f) {
          resist_fwd -= std::copysign(F_roll, vel_fwd);
        }

        // don't let resist overshoot the velocity to zero in one step
        const float resist_mag = std::hypot(resist_fwd, resist_lat);
        const float max_resist = car_mass * speed_total2 / fixed_dt;
        if (resist_mag > max_resist && resist_mag > 1e-6f) {
          const float k = max_resist / resist_mag;
          resist_fwd *= k;
          resist_lat *= k;
        }

        // integrate (semi-implicit Euler)
        vel_fwd += (F_tires_fwd + resist_fwd) / car_mass * fixed_dt;
        vel_lat += (F_tires_lat + resist_lat) / car_mass * fixed_dt;

        // update car
        car_vel = fwd * vel_fwd + lat * vel_lat;
        car_pos += car_vel * fixed_dt;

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

      // Draw cars
      {
        auto draw_quad = [&](math::vec2 wpos, math::vec2 wdir,
                             math::vec2 wsize) {
          const math::vec2 fwd = math::normalize(wdir);
          const math::vec2 right = {fwd[1], -fwd[0]};

          float hw = wsize[0] * 0.5f;
          float hh = wsize[1] * 0.5f;

          math::vec2 local[4] = {
              {-hw, -hh},
              {hw, -hh},
              {hw, hh},
              {-hw, hh},
          };

          ImVec2 pts[4];
          for (int i = 0; i < 4; i++) {
            math::vec2 offset = right * local[i][0] + fwd * local[i][1];
            pts[i] = world_to_screen(wpos + offset);
          }

          dl->AddQuadFilled(pts[0], pts[1], pts[2], pts[3],
                            IM_COL32(255, 0, 0, 255));
        };

        float c = std::cos(car_steer_angle), s = std::sin(car_steer_angle);
        math::vec2 wheel_dir = {
            car_dir[0] * c - car_dir[1] * s,
            car_dir[0] * s + car_dir[1] * c,
        };

        math::vec2 wpos = car_pos;
        math::vec2 wdir = car_dir;
        math::vec2 wsize = {1.5f, 2.0f};
        draw_quad(wpos, wdir, wsize);

        ImVec2 wheel_p0 = world_to_screen({wpos[0], wpos[1]});
        ImVec2 wheel_p1 =
            world_to_screen(wpos + math::normalize(wheel_dir) * 2.0f);
        dl->AddLine(wheel_p0, wheel_p1, IM_COL32(255, 0, 0, 255));
      }

      // Draw guide
      {
        const ImGuiWindowFlags box_flags =
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav |
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar;

        ImGui::SetNextWindowPos(ImVec2(10, 10));
        ImGui::SetNextWindowBgAlpha(0.85f);
        ImGui::Begin("##guide_controls", nullptr, box_flags);
        ImGui::TextUnformatted("Controls");
        ImGui::Separator();
        ImGui::TextUnformatted("W       Accelerate");
        ImGui::TextUnformatted("Space   Brake");
        ImGui::TextUnformatted("A / D   Steer");
        ImGui::TextUnformatted(
            "(Drift by turning at high speeds, no need to press brake)");
        ImGui::End();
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
