#include "math/math.h"
#include "physics/physics.h"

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

static Handle create_static_box_2d(Physics2D *p, math::vec2 pos,
                                   math::vec2 half_size, Handle material,
                                   float angle_rad = 0.0f) {
  PhysicsBodyCreateInfo ci = {};
  ci.transform.position = pos;
  ci.transform.angle_rad = angle_rad;
  ci.body_type = Physics2D::BodyType::Static;
  ci.material = material;

  const float half_w = half_size[0];
  const float half_h = half_size[1];

  ci.convex.num_verts = 4;
  ci.convex.verts[0] = {-half_w, -half_h};
  ci.convex.verts[1] = {half_w, -half_h};
  ci.convex.verts[2] = {half_w, half_h};
  ci.convex.verts[3] = {-half_w, half_h};

  return create_body_2d(p, &ci);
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
                       "Physics Demo", nullptr, nullptr);
  if (!window)
    return EXIT_FAILURE;

  glfwMakeContextCurrent(window);
  gladLoadGL(glfwGetProcAddress);
  glfwSwapInterval(0);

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
  double t0 = time_now();
  float dt = 0.0f;
  float t = 0.0f;

  const float half_h = 20.0f;

  int display_w = 0;
  int display_h = 0;
  float vp_w = 0.0f;
  float vp_h = 0.0f;
  ImVec2 vp_origin = {0, 0};

  Physics2D *physics_2d = new Physics2D();

  Handle rubber = create_physics_material(
      physics_2d, Physics2D::PhysicsMaterial{
                      .restitution = 0.8f,
                      .restitutionMode = Physics2D::RestitutionMode::Average,
                  });

  Handle stone = create_physics_material(
      physics_2d, Physics2D::PhysicsMaterial{
                      .restitution = 0.1f,
                      .restitutionMode = Physics2D::RestitutionMode::Average,
                  });

  auto add_random_convex_body = [&](math::vec2 pos) {
    Physics2D::Transform t = {};
    t.position = pos;
    t.angle_rad = math::random_range(-math::PI, math::PI);

    PhysicsBodyCreateInfo convex_info = {};
    convex_info.transform = t;
    convex_info.body_type = Physics2D::BodyType::Dynamic;
    convex_info.convex = {};
    uint32_t sides = math::random_range(3, 18);
    // float radius = math::random_range(0.5f, 2.4f);
    float radius = math::random_range(0.2f, 0.4f);
    set_regular_polygon_verts(&convex_info.convex, radius, sides);
    convex_info.material = rubber;

    create_body_2d(physics_2d, &convex_info);
  };

  // Create convex bodies
  {
    static constexpr uint32_t num_convex_cols = Physics2D::MAX_BODIES - 20;
    const float spawn_bounds = (float)half_h - 5.0f;
    for (uint32_t i = 0; i < num_convex_cols; i++) {
      math::vec2 pos = {math::random_range(-spawn_bounds, spawn_bounds),
                        math::random_range(-spawn_bounds, spawn_bounds)};
      add_random_convex_body(pos);
    }
  }

  while (!glfwWindowShouldClose(window)) {
    bool view_size_changed = false;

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

      if (!math::equal(vp_w, (float)display_w) ||
          !math::equal(vp_h, (float)display_h)) {
        vp_w = (float)display_w;
        vp_h = (float)display_h;
        view_size_changed = true;
      } else {
        view_size_changed = false;
      }

      vp_origin = {0, 0};
    }

    // Calculate view info
    const float aspect = (float)vp_w / (float)vp_h;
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

    auto screen_to_world = [&](const ImVec2 &sp) -> math::vec2 {
      // screen to NDC (flip Y back)
      float ndc_x = ((sp.x - vp_origin[0]) / vp_w) * 2.0f - 1.0f;
      float ndc_y = (1.0f - (sp.y - vp_origin[1]) / vp_h) * 2.0f - 1.0f;

      math::mat4 inv_view_proj = math::inverse(view_proj);

      // unproject near and far points (OpenGL clip space is -1 to 1)
      math::vec4 n = inv_view_proj * math::vec4(ndc_x, ndc_y, -1.0f, 1.0f);
      math::vec4 f = inv_view_proj * math::vec4(ndc_x, ndc_y, 1.0f, 1.0f);
      n = n / n[3]; // perspective divide
      f = f / f[3];

      // intersect ray with z = 0 plane
      float t = n[2] / (n[2] - f[2]);
      return {n[0] + t * (f[0] - n[0]), n[1] + t * (f[1] - n[1])};
    };

    const ImVec2 mp = ImGui::GetMousePos();
    const math::vec2 mouse_wpos = screen_to_world(mp);

    // UPDATE FRAME
    {
      const Physics2D::Frame &frame = physics_2d->frame;
      const auto &bp = frame.bphase;
      const auto &np = frame.nphase;
      auto &s = physics_2d->frame.stats;

      ImGuiIO &io = ImGui::GetIO();

      // Update arena wall bounds
      {
        static Handle floor = INVALID_HANDLE;
        static Handle ceiling = INVALID_HANDLE;
        static Handle lwall = INVALID_HANDLE;
        static Handle rwall = INVALID_HANDLE;

        if (view_size_changed) {

          if (floor.valid())
            destroy_body_2d(physics_2d, floor);
          if (ceiling.valid())
            destroy_body_2d(physics_2d, ceiling);
          if (lwall.valid())
            destroy_body_2d(physics_2d, lwall);
          if (rwall.valid())
            destroy_body_2d(physics_2d, rwall);

          const Handle &wall_material = stone;
          const float wall_thickness = 0.5f;
          const float arena_half_w = half_h * aspect;
          const float arena_half_h = half_h;

          static bool visible = false;

          floor = create_static_box_2d(
              physics_2d,
              {0, -arena_half_h +
                      (visible ? +wall_thickness : -wall_thickness) - 0.1f},
              {arena_half_w - wall_thickness * 2 - 1e-5f, wall_thickness},
              wall_material);

          ceiling = create_static_box_2d(
              physics_2d,
              {0, arena_half_h + (visible ? -wall_thickness : +wall_thickness) +
                      0.1f},
              {arena_half_w - wall_thickness * 2 - 1e-5f, wall_thickness},
              wall_material);

          lwall = create_static_box_2d(
              physics_2d,
              {-arena_half_w + (visible ? +wall_thickness : -wall_thickness),
               0},
              {wall_thickness, arena_half_h}, wall_material);

          rwall = create_static_box_2d(
              physics_2d,
              {arena_half_w + (visible ? -wall_thickness : +wall_thickness), 0},
              {wall_thickness, arena_half_h}, wall_material);
        }
      }

      // Mouse force-field
      if (!io.WantCaptureMouse) {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
          ForceCreateInfo ci = {
              .pos = mouse_wpos,
              .force = 20.0f,
              .decay_duration = 0.0f,
              .decay_fallof = 0.1f,
          };
          add_global_force_2d(physics_2d, &ci);
        }
      }

      // Add/remove colliders with right-click
      {
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
          Handle b = physics_2d->bodies.get_where(
              [&](Handle h, Physics2D::PhysicsBody &b) {
                Physics2D::ConvexCollider *c =
                    physics_2d->convex_cols.get_data(b.collider_handle);

                Physics2D::BBox bb = get_world_bbox_convex(c, b.transform);
                return bb.is_point_in_bbox(mouse_wpos);
              });

          if (b.valid()) {
            destroy_body_2d(physics_2d, b);
          } else {
            add_random_convex_body(mouse_wpos);
          }
        }
      }

      // // Reset out-of-bounds bodies
      // {
      //   physics_2d->bodies.for_each([&](Handle h, Physics2D::PhysicsBody &b)
      //   {
      //     math::vec2 max_offset = {2.0f, 2.0f};
      //     Physics2D::BBox bb = {math::vec2{-half_w, -half_h} - max_offset,
      //                           math::vec2{half_w, half_h} + max_offset};
      //     if (!bb.is_point_in_bbox(b.transform.position)) {
      //       b.transform.position = {0, 0};
      //       b.velocity = {0, 0};
      //     }
      //   });
      // }

      // Update physics
      {
        update_physics(physics_2d, dt, t);
      }

      // Draw
      {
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

        static bool draw_bodies = true;
        static bool draw_bboxes = false;
        static bool draw_sweep_endpoints = false;
        static bool draw_broad_collisions = false;
        static bool draw_narrow_collisions = false;

        // Draw guide
        {
          const ImGuiWindowFlags box_flags =
              ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize |
              ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
              ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav |
              ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar;

          ImGui::SetNextWindowPos(ImVec2(10, 10));
          ImGui::SetNextWindowBgAlpha(0.85f);
          ImGui::Begin("##guide", nullptr, box_flags);
          ImGui::Text("Active Bodies: %u / %u", physics_2d->bodies.num_alive,
                      Physics2D::MAX_BODIES);

          ImGui::TextUnformatted("Hold mouse left to create a forcefield");
          ImGui::TextUnformatted("Right-click empty space to create a body");
          ImGui::TextUnformatted("Right-click on a body to delete it");

          ImGui::Checkbox("Draw bodies ", &draw_bodies);
          ImGui::Checkbox("Draw bboxes", &draw_bboxes);
          ImGui::Checkbox("Draw sweep endpoints", &draw_sweep_endpoints);
          ImGui::Checkbox("Draw broad-phase collisions",
                          &draw_broad_collisions);
          ImGui::Checkbox("Draw narrow-phase collisions",
                          &draw_narrow_collisions);

          ImGui::Text("Sweep:  %u / %u (peak %u)", bp.num_sweep_collisions,
                      (unsigned)bp.sweep_collisions.size(), s.max_sweep_pairs);

          ImGui::Text("Broad:  %u / %u (peak %u)", bp.num_broad_collisions,
                      (unsigned)bp.broad_collisions.size(), s.max_broad_pairs);

          ImGui::Text("Narrow: %u / %u (peak %u)", np.num_narrow_collisions,
                      (unsigned)np.narrow_collisions.size(),
                      s.max_narrow_pairs);

          if (ImGui::Button("Reset peaks")) {
            s.max_sweep_pairs = 0;
            s.max_broad_pairs = 0;
            s.max_narrow_pairs = 0;
          }
          ImGui::End();
        }

        // Draw bodies
        if (draw_bodies) {
          physics_2d->bodies.for_each([&](Physics2D::PhysicsBody &body) {
            const Physics2D::Transform &t = body.transform;

            float r, g, b;
            math::vec3 hsv = body.hsv_color;
            ImGui::ColorConvertHSVtoRGB(hsv[0], hsv[1], hsv[2], r, g, b);
            ImU32 color = ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, 1.0f));

            Physics2D::ConvexCollider *convex =
                physics_2d->convex_cols.get_data(body.collider_handle);

            const uint32_t num_points = convex->num_verts + 1;
            std::vector<ImVec2> points(num_points);

            for (uint32_t i = 0; i < num_points; i++) {
              math::vec2 local_p;
              if (i < num_points - 1) {
                local_p = convex->verts[i];
              } else {
                local_p = convex->verts[0];
              }
              const math::vec2 &world_p = transform_point(local_p, t);
              const ImVec2 &screen_p = world_to_screen(world_p);
              points[i] = screen_p;
            }

            dl->AddConvexPolyFilled(points.data(), num_points, color);
          });
        }

        // Draw debug info
        {

          // Draw bboxes
          if (draw_bboxes) {
            for (uint32_t i = 0; i < bp.num_wspace_bboxes; i++) {
              const Physics2D::BBox &bb = bp.wspace_bboxes[i];

              ImVec2 a = world_to_screen(bb.a);
              ImVec2 b = world_to_screen(bb.b);

              ImColor color = ImColor(0, 255, 0, 255);

              dl->AddRect(a, b, color);
            }
          }

          // Draw end points
          if (draw_sweep_endpoints) {
            for (uint32_t i = 0; i < bp.num_bbox_end_points; i++) {
              ImVec2 a = world_to_screen({bp.bbox_end_points[i].point, 0});

              ImColor color = ImColor(0, 255, 0, 255);
              dl->AddCircleFilled(a, 0.2f * pixels_per_unit, color);
            }
          }

          // Draw broad phase collisions
          if (draw_broad_collisions) {
            for (uint32_t i = 0; i < bp.num_broad_collisions; i++) {
              const Physics2D::Frame::BroadPhase::ColliderPair &collision =
                  bp.broad_collisions[i];

              ImVec2 a =
                  world_to_screen(physics_2d->bodies.get_data(collision.body_a)
                                      ->transform.position);
              ImVec2 b =
                  world_to_screen(physics_2d->bodies.get_data(collision.body_b)
                                      ->transform.position);

              ImColor color = ImColor(0, 255, 0, 255);
              dl->AddLine(a, b, color);
            }
          }

          // Draw narrow phase collisions
          if (draw_narrow_collisions) {
            for (uint32_t i = 0; i < np.num_narrow_collisions; i++) {
              const Physics2D::Collision &collision = np.narrow_collisions[i];

              for (uint32_t i = 0; i < collision.num_contacts; i++) {
                math::vec2 p = collision.contact_points[i];

                dl->AddLine(world_to_screen(p),
                            world_to_screen(p + collision.normal_a_to_b),
                            ImColor(255, 0, 0, 255));

                dl->AddCircleFilled(world_to_screen(p), 0.5f * pixels_per_unit,
                                    ImColor(0, 0, 0, 255));
              }
            }
          }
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
    delete physics_2d;

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
  }

  return EXIT_SUCCESS;
}
