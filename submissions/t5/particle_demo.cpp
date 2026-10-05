// References:
// https://github.com/ocornut/imgui/blob/master/examples/example_glfw_opengl3/main.cpp
// Claude was used for "value_curve_editor"-function

#include "particles/particles.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <glad/gl.h>

#include <GLFW/glfw3.h>

#include <chrono>
#include <stdio.h>
#include <thread>

// Returns true if the curve was modified this frame
// Left-drag a point to move it
// Right-click empty space to add point
// Right-click an existing point to delete it
static bool value_curve_editor(const char *label, ValueCurve &curve,
                               ImVec2 size) {
  ImGui::PushID(label);
  bool changed = false;

  if (size.x < 0.0f)
    size.x = ImGui::GetContentRegionAvail().x + size.x + 1.0f;

  const ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
  ImGui::InvisibleButton("##canvas", size,
                         ImGuiButtonFlags_MouseButtonLeft |
                             ImGuiButtonFlags_MouseButtonRight);
  const bool hovered = ImGui::IsItemHovered();
  ImDrawList *dl = ImGui::GetWindowDrawList();
  ImGuiIO &io = ImGui::GetIO();

  const float t_snap = 0.25f;
  const float size_snap = curve.max_size * t_snap;
  auto snap = [](float v, float inc) {
    return inc > 0.0f ? std::round(v / inc) * inc : v;
  };

  auto clamp_handle = [&](float abs_t, float abs_s, float lo_t, float hi_t) {
    float at = std::clamp(snap(abs_t, t_snap), lo_t, hi_t);
    float as = std::clamp(snap(abs_s, size_snap), 0.0f, curve.max_size);
    return std::pair<float, float>{at, as};
  };

  const float pad = 10.0f;
  const ImVec2 p0 = {canvas_pos.x + pad, canvas_pos.y + pad};
  const ImVec2 p1 = {canvas_pos.x + size.x - pad, canvas_pos.y + size.y - pad};

  auto t2x = [&](float t) { return p0.x + t * (p1.x - p0.x); };
  auto s2y = [&](float s) {
    return p1.y - (s / curve.max_size) * (p1.y - p0.y);
  };
  auto x2t = [&](float x) {
    return std::clamp((x - p0.x) / (p1.x - p0.x), 0.f, 1.f);
  };
  auto y2s = [&](float y) {
    return std::clamp((p1.y - y) / (p1.y - p0.y), 0.f, 1.f) * curve.max_size;
  };

  // Background and grid
  dl->AddRectFilled(p0, p1, IM_COL32(30, 30, 34, 255));

  const int major_every = 5;
  const int t_lines = (int)std::round(1.0f / t_snap);
  const int size_lines = (int)std::round(curve.max_size / size_snap);

  for (int i = 0; i <= t_lines; ++i) {
    float x = t2x(i * t_snap);
    ImU32 c = (i % major_every == 0) ? IM_COL32(255, 255, 255, 40)
                                     : IM_COL32(255, 255, 255, 15);
    dl->AddLine({x, p0.y}, {x, p1.y}, c);
  }
  for (int i = 0; i <= size_lines; ++i) {
    float y = s2y(i * size_snap);
    ImU32 c = (i % major_every == 0) ? IM_COL32(255, 255, 255, 40)
                                     : IM_COL32(255, 255, 255, 15);
    dl->AddLine({p0.x, y}, {p1.x, y}, c);
  }
  dl->AddLine({p0.x, p1.y}, {p1.x, p1.y}, IM_COL32(255, 255, 255, 70));
  dl->AddLine({p0.x, p0.y}, {p0.x, p1.y}, IM_COL32(255, 255, 255, 70));
  dl->AddRect(p0, p1, IM_COL32(120, 120, 130, 255));

  const int last_idx = (int)curve.keys.size() - 1;

  // Hit test
  const float key_hit_r = 10.0f;
  const float handle_hit_r = 8.0f;
  int hover_key = -1;
  int hover_mode = 0; // 1 = key, 2 = in handle, 3 = out handle
  float best_d = 1e9f;

  if (hovered) {
    for (int i = 0; i < (int)curve.keys.size(); ++i) {
      const ValueKey &k = curve.keys[i];
      {
        ImVec2 kp = {t2x(k.t), s2y(k.size)};
        float dx = io.MousePos.x - kp.x, dy = io.MousePos.y - kp.y;
        float d = std::sqrt(dx * dx + dy * dy);
        if (d < key_hit_r && d < best_d) {
          best_d = d;
          hover_key = i;
          hover_mode = 1;
        }
      }
      if (i > 0) {
        ImVec2 hp = {t2x(k.t + k.in_dt), s2y(k.size + k.in_dsize)};
        float dx = io.MousePos.x - hp.x, dy = io.MousePos.y - hp.y;
        float d = std::sqrt(dx * dx + dy * dy);
        if (d < handle_hit_r && d < best_d) {
          best_d = d;
          hover_key = i;
          hover_mode = 2;
        }
      }
      if (i < last_idx) {
        ImVec2 hp = {t2x(k.t + k.out_dt), s2y(k.size + k.out_dsize)};
        float dx = io.MousePos.x - hp.x, dy = io.MousePos.y - hp.y;
        float d = std::sqrt(dx * dx + dy * dy);
        if (d < handle_hit_r && d < best_d) {
          best_d = d;
          hover_key = i;
          hover_mode = 3;
        }
      }
    }
  }

  // Drag state
  // NOTE: these used to be static locals, which were shared by every call to
  // this function
  // Since both the size and opacity curves call this, dragging one curve would
  // simultaneously mutate the other's keys
  // We now store them in ImGui's per-ID state storage so each editor gets its
  // own instance
  ImGuiStorage *storage = ImGui::GetStateStorage();
  const ImGuiID drag_key_id = ImGui::GetID("drag_key");
  const ImGuiID drag_mode_id = ImGui::GetID("drag_mode");

  int drag_key = storage->GetInt(drag_key_id, -1);
  int drag_mode = storage->GetInt(drag_mode_id, 0);

  auto set_drag = [&](int k, int m) {
    drag_key = k;
    drag_mode = m;
    storage->SetInt(drag_key_id, k);
    storage->SetInt(drag_mode_id, m);
  };

  if (hovered && hover_key >= 0 &&
      ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
    if (io.KeyCtrl && hover_mode == 1) {
      ValueKey &k = curve.keys[hover_key];
      k.in_dt = 0.0f;
      k.in_dsize = 0.0f;
      k.out_dt = 0.0f;
      k.out_dsize = 0.0f;
      changed = true;
      set_drag(-1, 0);
    } else {
      set_drag(hover_key, hover_mode);
    }
  }
  if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
    set_drag(-1, 0);
  }

  if (drag_key >= 0 && drag_key < (int)curve.keys.size() && drag_mode != 0) {
    ValueKey &k = curve.keys[drag_key];
    float mt = x2t(io.MousePos.x);
    float ms = y2s(io.MousePos.y);

    if (drag_mode == 1) {
      // Move the key itself
      float nt = snap(mt, t_snap);
      float ns = snap(ms, size_snap);
      if (drag_key == 0)
        nt = 0.0f;
      else if (drag_key == last_idx)
        nt = 1.0f;
      else
        nt = std::clamp(nt, curve.keys[drag_key - 1].t,
                        curve.keys[drag_key + 1].t);
      k.t = nt;
      k.size = ns;

      // Re-clamp both handles to the segment window and to the drag area
      if (drag_key > 0) {
        float lo = curve.keys[drag_key - 1].t;
        float at = std::clamp(k.t + k.in_dt, lo, k.t);
        float as = std::clamp(k.size + k.in_dsize, 0.0f, curve.max_size);
        k.in_dt = at - k.t;
        k.in_dsize = as - k.size;
      }
      if (drag_key < last_idx) {
        float hi = curve.keys[drag_key + 1].t;
        float at = std::clamp(k.t + k.out_dt, k.t, hi);
        float as = std::clamp(k.size + k.out_dsize, 0.0f, curve.max_size);
        k.out_dt = at - k.t;
        k.out_dsize = as - k.size;
      }
    } else if (drag_mode == 2) {
      float lo = curve.keys[drag_key - 1].t;
      auto [at, as] = clamp_handle(mt, ms, lo, k.t);
      k.in_dt = at - k.t;
      k.in_dsize = as - k.size;
    } else if (drag_mode == 3) {
      float hi = curve.keys[drag_key + 1].t;
      auto [at, as] = clamp_handle(mt, ms, k.t, hi);
      k.out_dt = at - k.t;
      k.out_dsize = as - k.size;
    }
    changed = true;
  }

  // Right-click: delete key or add key on empty space
  if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
    if (hover_key >= 0 && hover_mode == 1) {
      if (hover_key != 0 && hover_key != last_idx && curve.keys.size() > 2) {
        curve.keys.erase(curve.keys.begin() + hover_key);
        set_drag(-1, 0);
        changed = true;
      }
    } else if (hover_key == -1) {
      float nt = snap(x2t(io.MousePos.x), t_snap);
      float ns = snap(y2s(io.MousePos.y), size_snap);
      if (nt > 0.0f && nt < 1.0f) {
        bool too_close = false;
        for (auto &k : curve.keys)
          if (std::fabs(k.t - nt) < t_snap * 0.5f) {
            too_close = true;
            break;
          }
        if (!too_close) {
          auto it = std::lower_bound(
              curve.keys.begin(), curve.keys.end(), nt,
              [](const ValueKey &a, float t) { return a.t < t; });
          int idx = (int)(it - curve.keys.begin());

          ValueKey k;
          k.t = nt;
          k.size = ns;

          const ValueKey &prev = curve.keys[idx - 1];
          const ValueKey &next = curve.keys[idx];
          {
            auto [at, as] =
                clamp_handle(nt + (prev.t - nt) / 3.0f,
                             ns + (prev.size - ns) / 3.0f, prev.t, nt);
            k.in_dt = at - nt;
            k.in_dsize = as - ns;
          }
          {
            auto [at, as] =
                clamp_handle(nt + (next.t - nt) / 3.0f,
                             ns + (next.size - ns) / 3.0f, nt, next.t);
            k.out_dt = at - nt;
            k.out_dsize = as - ns;
          }

          curve.keys.insert(it, k);
          changed = true;
        }
      }
    }
  }

  // Curve polyline
  const int SAMPLES = 256;
  ImVec2 prev_pt{};
  for (int i = 0; i < SAMPLES; ++i) {
    float t = (float)i / (SAMPLES - 1);
    ImVec2 pt = {t2x(t), s2y(curve.Evaluate(t))};
    if (i)
      dl->AddLine(prev_pt, pt, IM_COL32(255, 200, 90, 255), 2.0f);
    prev_pt = pt;
  }

  // Handle lines + dots
  auto handle_cols = [](bool active) {
    struct {
      ImU32 line, dot;
    } c;
    c.line =
        active ? IM_COL32(255, 210, 110, 220) : IM_COL32(150, 150, 165, 140);
    c.dot =
        active ? IM_COL32(255, 230, 150, 255) : IM_COL32(180, 180, 200, 220);
    return c;
  };

  for (int i = 0; i < (int)curve.keys.size(); ++i) {
    const ValueKey &k = curve.keys[i];
    ImVec2 kp = {t2x(k.t), s2y(k.size)};

    if (i > 0) {
      bool active = (drag_key == i && drag_mode == 2) ||
                    (hover_key == i && hover_mode == 2 && hovered);
      auto c = handle_cols(active);
      ImVec2 hp = {t2x(k.t + k.in_dt), s2y(k.size + k.in_dsize)};
      dl->AddLine(kp, hp, c.line, 1.5f);
      dl->AddCircleFilled(hp, 4.0f, c.dot);
    }
    if (i < last_idx) {
      bool active = (drag_key == i && drag_mode == 3) ||
                    (hover_key == i && hover_mode == 3 && hovered);
      auto c = handle_cols(active);
      ImVec2 hp = {t2x(k.t + k.out_dt), s2y(k.size + k.out_dsize)};
      dl->AddLine(kp, hp, c.line, 1.5f);
      dl->AddCircleFilled(hp, 4.0f, c.dot);
    }
  }

  // Key dots on top
  for (int i = 0; i < (int)curve.keys.size(); ++i) {
    ImVec2 kp = {t2x(curve.keys[i].t), s2y(curve.keys[i].size)};
    const bool is_endpoint = (i == 0 || i == last_idx);
    bool active = (drag_key == i && drag_mode == 1);
    bool hover = (hover_key == i && hover_mode == 1 && hovered);
    ImU32 col = active        ? IM_COL32(255, 255, 255, 255)
                : hover       ? IM_COL32(255, 220, 120, 255)
                : is_endpoint ? IM_COL32(150, 150, 200, 255)
                              : IM_COL32(200, 200, 200, 255);
    dl->AddCircleFilled(kp, 6.0f, col);
    dl->AddCircle(kp, 6.0f, IM_COL32(0, 0, 0, 255));
  }

  ImGui::PopID();
  return changed;
}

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
                       "Exercise 5: Particles", nullptr, nullptr);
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

  ImVec4 clear_color = ImVec4(1, 1, 1, 1);
  float dt = 0.0f;
  double t0 = time_now();
  float t = 0.0f;

  ParticleSimulation sim;
  ParticleEmitter emitter(&sim);
  emitter.Play();

  int display_w = 0;
  int display_h = 0;
  float vp_w = 0.0f;
  float vp_h = 0.0f;
  ImVec2 vp_origin = {0, 0};

  while (!glfwWindowShouldClose(window)) {
    // BEGIN FRAME
    {
      double t1 = time_now();
      dt = static_cast<float>(t1 - t0);
      t0 = t1;
      t += dt;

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

    // UPDATE FRAME
    {
      // Draw particle simulation ImGui-window
      {
        ImGui::SetNextWindowPos(ImVec2(900.0f, 50.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(600.0f, 800.0f),
                                 ImGuiCond_FirstUseEver);
        ImGui::Begin("Particle Simulation Settings", nullptr);

        const float label_col = 200.0f; // uniform label column width

        // Simulation Settings
        {
          if (ImGui::CollapsingHeader("Simulation Settings",
                                      ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Text("Active Particles: %u / %u", sim.frame.num_particles,
                        ParticleSimulation::Frame::MAX_PARTICLES);

            ImGui::Text("Active Emitters: %u / %u", sim.num_emitters,
                        ParticleSimulation::MAX_EMITTERS);

            ImGui::Separator();

            ImGui::AlignTextToFramePadding();
            ImGui::Text("Gravity");
            ImGui::SameLine(label_col);
            ImGui::SetNextItemWidth(-1);
            ImGui::DragFloat2("##Gravity", &sim.gravity[0], 0.1f, -50.0f, 50.0f,
                              "%.2f");

            ImGui::AlignTextToFramePadding();
            ImGui::Text("Wind Frequency");
            ImGui::SameLine(label_col);
            ImGui::SetNextItemWidth(-1);
            ImGui::DragFloat("##Wind_Frequency", &sim.wind_freguency, 0.1f,
                             0.0f, 10.0f, "%.2f");

            ImGui::AlignTextToFramePadding();
            ImGui::Text("Wind Strength");
            ImGui::SameLine(label_col);
            ImGui::SetNextItemWidth(-1);
            ImGui::DragFloat("##Wind_Strength", &sim.wind_strength, 1.0f, 0.0f,
                             100.0f, "%.2f");

            ImGui::BeginDisabled(true);
            ImGui::AlignTextToFramePadding();
            ImGui::Text("Wind (Result)");
            ImGui::SameLine(label_col);
            ImGui::SetNextItemWidth(-1);
            ImGui::DragFloat2("##Wind", &sim.wind[0], 0.1f, -50.0f, 50.0f,
                              "%.2f");
            ImGui::EndDisabled();

            if (ImGui::Button("Reset Sim Params")) {
              sim.Reset();
            }
          }
        }

        ImGui::Spacing();

        // Emitter Settings
        {
          if (ImGui::CollapsingHeader("Emitter Settings",
                                      ImGuiTreeNodeFlags_DefaultOpen)) {

            // Spawn count
            {
              int min_p = (int)emitter.min_particles;
              int max_p = (int)emitter.max_particles;

              ImGui::AlignTextToFramePadding();
              ImGui::Text("Min Particles");
              ImGui::SameLine(label_col);
              ImGui::SetNextItemWidth(-1);
              if (ImGui::DragInt("##Min Particles", &min_p, 1.0f, 0,
                                 (int)ParticleEmitter::MAX_PARTICLES)) {
                emitter.min_particles = (uint32_t)min_p;
                if (emitter.max_particles < emitter.min_particles)
                  emitter.max_particles = emitter.min_particles;
              }

              ImGui::AlignTextToFramePadding();
              ImGui::Text("Max Particles");
              ImGui::SameLine(label_col);
              ImGui::SetNextItemWidth(-1);
              if (ImGui::DragInt("##Max Particles", &max_p, 1.0f,
                                 (int)emitter.min_particles,
                                 (int)ParticleEmitter::MAX_PARTICLES)) {
                emitter.max_particles = (uint32_t)max_p;
              }
            }

            ImGui::Separator();

            // Lifetime
            {
              ImGui::AlignTextToFramePadding();
              ImGui::Text("Min Lifetime");
              ImGui::SameLine(label_col);
              ImGui::SetNextItemWidth(-1);
              ImGui::DragFloat("##Min Lifetime", &emitter.min_lifetime, 0.05f,
                               0.0f, emitter.max_lifetime, "%.2f s");

              ImGui::AlignTextToFramePadding();
              ImGui::Text("Max Lifetime");
              ImGui::SameLine(label_col);
              ImGui::SetNextItemWidth(-1);
              ImGui::DragFloat("##Max Lifetime", &emitter.max_lifetime, 0.05f,
                               emitter.min_lifetime, 60.0f, "%.2f s");
            }

            ImGui::Separator();

            // Spawn transform
            {
              ImGui::AlignTextToFramePadding();
              ImGui::Text("Position");
              ImGui::SameLine(label_col);
              ImGui::SetNextItemWidth(-1);
              ImGui::DragFloat2("##Position", &emitter.position[0], 1.0f);

              ImGui::AlignTextToFramePadding();
              ImGui::Text("Min Spawn Offset");
              ImGui::SameLine(label_col);
              ImGui::SetNextItemWidth(-1);
              ImGui::DragFloat("##Min Spawn Offset", &emitter.min_spawn_offset,
                               0.01f, 0.0f, emitter.max_spawn_offset, "%.3f");

              ImGui::AlignTextToFramePadding();
              ImGui::Text("Max Spawn Offset");
              ImGui::SameLine(label_col);
              ImGui::SetNextItemWidth(-1);
              ImGui::DragFloat("##Max Spawn Offset", &emitter.max_spawn_offset,
                               0.01f, emitter.min_spawn_offset, 100.0f, "%.3f");

              ImGui::AlignTextToFramePadding();
              ImGui::Text("Direction");
              ImGui::SameLine(label_col);
              ImGui::SetNextItemWidth(-1);

              float dir_angle = math::degrees(
                  std::atan2(emitter.direction[1], emitter.direction[0]));
              if (ImGui::SliderFloat("##Direction Angle", &dir_angle, 0.0f,
                                     360.0f, "%.1f°")) {
                float dir_rad = math::radians(dir_angle);
                emitter.direction = {std::cos(dir_rad), std::sin(dir_rad)};
              }

              if (ImGui::IsItemDeactivatedAfterEdit()) {
                if (math::length(emitter.direction) > 0.0f)
                  emitter.direction = math::normalize(emitter.direction);
              }

              ImGui::AlignTextToFramePadding();
              ImGui::Text("Spread Angle");
              ImGui::SameLine(label_col);
              ImGui::SetNextItemWidth(-1);
              int spread_angle =
                  (int)std::lround(math::degrees(emitter.angle_rad));
              spread_angle = std::clamp(spread_angle, 0, 360);
              if (ImGui::SliderInt("##Spread Angle", &spread_angle, 0, 360,
                                   "%d°")) {
                emitter.angle_rad = math::radians((float)spread_angle);
              }
            }

            ImGui::Separator();

            // Speed
            {
              ImGui::AlignTextToFramePadding();
              ImGui::Text("Min Speed");
              ImGui::SameLine(label_col);
              ImGui::SetNextItemWidth(-1);
              ImGui::DragFloat("##Min Speed", &emitter.min_speed, 0.1f, 0.0f,
                               emitter.max_speed, "%.1f");
              if (ImGui::IsItemDeactivatedAfterEdit() &&
                  emitter.max_speed < emitter.min_speed)
                emitter.max_speed = emitter.min_speed;

              ImGui::AlignTextToFramePadding();
              ImGui::Text("Max Speed");
              ImGui::SameLine(label_col);
              ImGui::SetNextItemWidth(-1);
              ImGui::DragFloat("##Max Speed", &emitter.max_speed, 0.1f,
                               emitter.min_speed, 100.0f, "%.1f");
            }

            ImGui::Separator();

            // World size
            {
              ImGui::AlignTextToFramePadding();
              ImGui::Text("Min World Size");
              ImGui::SameLine(label_col);
              ImGui::SetNextItemWidth(-1);
              ImGui::DragFloat("##Min World Size", &emitter.min_world_size,
                               0.05f, 0.0f, emitter.max_world_size, "%.2f");

              ImGui::AlignTextToFramePadding();
              ImGui::Text("Max World Size");
              ImGui::SameLine(label_col);
              ImGui::SetNextItemWidth(-1);
              ImGui::DragFloat("##Max World Size", &emitter.max_world_size,
                               0.05f, emitter.min_world_size, 100.0f, "%.2f");

              if (ImGui::CollapsingHeader("Size Over Lifetime",
                                          ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::TextDisabled("Left-drag: move  |  R-click: add/remove");
                value_curve_editor("size_curve", emitter.size_curve,
                                   ImVec2(-1, 180));
              }
            }

            // Opacity
            {
              if (ImGui::CollapsingHeader("Opacity Over Lifetime",
                                          ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::TextDisabled("Left-drag: move  |  R-click: add/remove");
                value_curve_editor("opacity_curve", emitter.opacity_curve,
                                   ImVec2(-1, 180));
              }
            }

            ImGui::Separator();

            // Play/Stop toggle
            {
              if (!emitter.Playing()) {
                if (ImGui::Button("Play", ImVec2(80, 0))) {
                  emitter.Play();
                }
              } else {
                if (ImGui::Button("Stop", ImVec2(80, 0))) {
                  emitter.Stop();
                }
              }
            }

            ImGui::SameLine();

            ImGui::BeginDisabled(!emitter.Playing());
            if (ImGui::Button("Respawn")) {
              emitter.Restart();
            }
            ImGui::EndDisabled();

            ImGui::SameLine();
            if (ImGui::Button("Reset Emitter Params")) {
              emitter.Reset();
            }
          }
        }

        ImGui::Spacing();

        // Emitter Status
        {
          if (ImGui::CollapsingHeader("Emitter Status",
                                      ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Text("Playing: %s", emitter.Playing() ? "yes" : "no");
            ImGui::Text("Emitter ID: %s",
                        emitter.Playing() ? std::to_string(emitter.id).c_str()
                                          : "—");
            ImGui::Text("Current Particles: %u / %u", emitter.num_particles,
                        ParticleEmitter::MAX_PARTICLES);

            if (ImGui::TreeNode("Particles")) {
              for (uint32_t i = 0; i < emitter.num_particles; i++) {
                Particle &p = emitter.particles[i];
                ImGui::Text("[%2u] life %.2f  pos(%.2f, %.2f)  vel(%.2f, %.2f)",
                            i, p.lifetime, p.position[0], p.position[1],
                            p.velocity[0], p.velocity[1]);
              }
              ImGui::TreePop();
            }
          }
        }

        ImGui::End();
      }

      // Simulate particles
      {
        sim.Step(dt, t);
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

      // Draw emitters
      {
        for (uint32_t i = 0; i < sim.num_emitters; i++) {
          ParticleEmitter *e = sim.emitters[i];
          if (!e)
            continue;

          const ImVec2 origin = world_to_screen(e->position);

          // Spawn radius rings
          if (e->min_spawn_offset > 0.0f)
            dl->AddCircle(origin, e->min_spawn_offset * pixels_per_unit,
                          IM_COL32(80, 220, 80, 100), 48, 1.0f);
          if (e->max_spawn_offset > 0.0f)
            dl->AddCircle(origin, e->max_spawn_offset * pixels_per_unit,
                          IM_COL32(80, 220, 80, 200), 48, 1.5f);

          // Direction + half-angle
          float dx = e->direction[0], dy = e->direction[1];
          float dlen = std::sqrt(dx * dx + dy * dy);
          if (dlen > 1e-6f) {
            dx /= dlen;
            dy /= dlen;
          } else {
            dx = 1.0f;
            dy = 0.0f;
          }

          float base_angle = std::atan2(dy, dx);
          float half_angle = std::max(e->angle_rad * 0.5f, 1e-4f);

          const float speed_to_world = 0.5f;
          const float len_min = e->min_speed * speed_to_world;
          const float len_max = e->max_speed * speed_to_world;

          // Screen-space angles:
          // ImGui y is down, so world y-up maps to -y screen
          // PathArcTo sweeps clockwise in screen space, so a_lo <= a_hi
          const float a_center = -base_angle;
          const float a_lo = a_center - half_angle;
          const float a_hi = a_center + half_angle;

          const float r_min_px = len_min * pixels_per_unit;
          const float r_max_px = len_max * pixels_per_unit;
          const int arc_segs = 64;

          if (r_max_px > 0.5f) {
            dl->PathLineTo(origin);
            dl->PathArcTo(origin, r_max_px, a_lo, a_hi, arc_segs);
            dl->PathFillConvex(IM_COL32(80, 220, 80, 30));

            dl->PathClear();
            dl->PathArcTo(origin, r_max_px, a_lo, a_hi, arc_segs);
            dl->PathStroke(IM_COL32(80, 220, 80, 220), 0, 1.5f);
          }

          if (r_min_px > 0.5f) {
            dl->PathLineTo(origin);
            dl->PathArcTo(origin, r_min_px, a_lo, a_hi, arc_segs);
            dl->PathFillConvex(IM_COL32(80, 220, 80, 40));

            dl->PathClear();
            dl->PathArcTo(origin, r_min_px, a_lo, a_hi, arc_segs);
            dl->PathStroke(IM_COL32(80, 220, 80, 140), 0, 1.0f);
          }

          dl->AddCircleFilled(origin, 4.0f, IM_COL32(80, 255, 80, 255));
        }
      }

      // Draw particles
      {
        for (uint32_t i = 0; i < sim.frame.num_particles; i++) {
          Particle *p = sim.frame.particles[i];

          float age = 1.0f - std::clamp(p->lifetime, 0.0f, 1.0f);

          float alpha = emitter.opacity_curve.Evaluate(age);
          ImU32 col = IM_COL32(255, 220, 120, (int)(alpha * 255));

          float scale_t = emitter.size_curve.Evaluate(age);

          float radius_px = p->world_size * scale_t * pixels_per_unit;

          ImVec2 screen_pos = world_to_screen({p->position[0], p->position[1]});
          dl->AddCircleFilled(screen_pos, radius_px, col, 32);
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
