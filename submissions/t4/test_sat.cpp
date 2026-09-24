#include "sat/sat.h"

#include <chrono>
#include <mikroplot/window.h>
#include <numbers>

using namespace SAT;

double time_now() {
  using clock = std::chrono::steady_clock;
  return std::chrono::duration<double>(clock::now().time_since_epoch()).count();
}

const std::vector<mikroplot::RGBA> COLOR_PALETTE = {
    mikroplot::RGBA(0x00, 0x00, 0x00, 0x00), // 0  = Transparent black
    mikroplot::RGBA(0x00, 0x00, 0x00),       // 1  = Opaque black
    mikroplot::RGBA(0xFF, 0xFF, 0xFF),       // 2  = white
    mikroplot::RGBA(50, 50, 50),             // 3  = Gray1
    mikroplot::RGBA(100, 100, 100),          // 4  = Gray2
    mikroplot::RGBA(150, 150, 150),          // 5  = Gray3
    mikroplot::RGBA(200, 200, 200),          // 6  = Gray4
    mikroplot::RGBA(250, 250, 250),          // 7  = Gray5
    mikroplot::RGBA(0xFF, 0x00, 0x00),       // 8  = Red
    mikroplot::RGBA(0x00, 0xFF, 0x00),       // 9  = Green
    mikroplot::RGBA(0x00, 0x00, 0xFF),       // 10 = Blue
    mikroplot::RGBA(0x00, 0xFF, 0xFF),       // 11 = Cyan
    mikroplot::RGBA(0xFF, 0x00, 0xFF),       // 12 = Magenta
    mikroplot::RGBA(0xFF, 0xFF, 0x00),       // 13 = Yellow
    mikroplot::RGBA(127, 127, 127),          // 14 = Gray
    mikroplot::RGBA(127, 0x00, 0x00),        // 15 = Dark Red
    mikroplot::RGBA(0x00, 127, 0x00),        // 16 = Dark Green
    mikroplot::RGBA(0x00, 0x00, 127),        // 17 = Dark Blue
    mikroplot::RGBA(0x00, 127, 127),         // 18 = Dark Cyan
    mikroplot::RGBA(127, 0x00, 127),         // 19 = Dark Magenta
    mikroplot::RGBA(127, 127, 0x00),         // 20 = Dark Yellow
    mikroplot::RGBA(255, 174, 0x00),         // 21 = Orange
    mikroplot::RGBA(0x00, 140, 255),         // 22 = Blue
    mikroplot::RGBA(220, 220, 220),          // 23 = Light Gray
};

static mikroplot::vec2 to_mplot_vec2(math::vec2 v) {
  return mikroplot::vec2{v[0], v[1]};
};

static void mikroplot_draw_positions(mikroplot::Window *w,
                                     SAT::CollisionSystem2D *cs) {
  for (uint32_t i = 0; i < cs->num_colliders; ++i) {
    const math::vec2 pos = cs->positions[i];
    w->drawPoints({to_mplot_vec2(pos)}, 8, 8);
  }
}

static void mikroplot_draw_colliders(mikroplot::Window *w,
                                     SAT::CollisionSystem2D *cs) {
  for (uint32_t i = 0; i < cs->num_colliders; ++i) {
    const math::vec2 pos = cs->positions[i];
    const float angle_rad = cs->rotations[i];
    const float scale = cs->scales[i];

    switch (cs->types[i]) {
    case CollisionSystem2D::Type::Circle: {
      const SAT::CollisionSystem2D::CircleCollider &circle = cs->circles[i];
      w->drawCircle({pos[0], pos[1]}, circle.radius * scale, 21, 2, 36);
      break;
    }
    case CollisionSystem2D::Type::Quad: {
      const SAT::CollisionSystem2D::QuadCollider &quad = cs->quads[i];
      const float hx = quad.half_extents[0];
      const float hy = quad.half_extents[1];

      std::vector<mikroplot::vec2> lines = {
          to_mplot_vec2(local_to_world(pos, angle_rad, scale, {-hx, -hy})),
          to_mplot_vec2(local_to_world(pos, angle_rad, scale, {+hx, -hy})),
          to_mplot_vec2(local_to_world(pos, angle_rad, scale, {+hx, +hy})),
          to_mplot_vec2(local_to_world(pos, angle_rad, scale, {-hx, +hy})),
          to_mplot_vec2(local_to_world(pos, angle_rad, scale, {-hx, -hy})),
      };
      w->drawLines(lines, 22, 2, true);
      break;
    }
    case CollisionSystem2D::Type::Convex: {
      const SAT::CollisionSystem2D::ConvexShapeCollider &shape =
          cs->convex_shapes[i];

      std::vector<mikroplot::vec2> lines;
      lines.reserve(shape.num_vertices + 1);

      for (uint32_t vi = 0; vi < shape.num_vertices; ++vi) {
        const math::vec2 &v = shape.vertices[vi];
        lines.emplace_back(
            to_mplot_vec2(local_to_world(pos, angle_rad, scale, v)));
      }

      if (!lines.empty())
        lines.push_back(lines.front()); // close the loop

      w->drawLines(lines, 12, 2, true);
      break;
    }
    case CollisionSystem2D::Type::None:
      break;
    }
  }
}

static void mikroplot_draw_bphase_collisions(mikroplot::Window *w,
                                             SAT::CollisionSystem2D *cs) {
  for (uint32_t i = 0; i < cs->frame.broad_phase.num_broad_collisions; ++i) {
    SAT::CollisionSystem2D::ColliderPair *pair =
        &cs->frame.broad_phase.broad_collisions[i];

    math::vec2 a = cs->positions[pair->a];
    math::vec2 b = cs->positions[pair->b];

    std::vector<mikroplot::vec2> lines = {{a[0], a[1]}, {b[0], b[1]}};

    w->drawLines(lines, 8, 2, true);
  }
}

static void mikroplot_draw_nphase_collisions(mikroplot::Window *w,
                                             SAT::CollisionSystem2D *cs) {
  for (uint32_t i = 0; i < cs->frame.narrow_phase.num_narrow_collisions; ++i) {
    SAT::CollisionSystem2D::ColliderPair *pair =
        &cs->frame.narrow_phase.narrow_collisions[i];

    math::vec2 a = cs->positions[pair->a];
    math::vec2 b = cs->positions[pair->b];

    std::vector<mikroplot::vec2> lines = {{a[0], a[1]}, {b[0], b[1]}};

    w->drawLines(lines, 8, 2, true);
  }
}

static void mikroplot_draw_bboxes(mikroplot::Window *w,
                                  SAT::CollisionSystem2D *cs) {

  auto draw_bbox = [&](uint32_t idx, SAT::CollisionSystem2D::BoundingBox bbox) {
    std::vector<mikroplot::vec2> lines = {
        {bbox.a[0], bbox.a[1]}, {bbox.b[0], bbox.a[1]}, {bbox.b[0], bbox.b[1]},
        {bbox.a[0], bbox.b[1]}, {bbox.a[0], bbox.a[1]},
    };

    w->drawLines(lines, 9, 2, true);
  };

  for (uint32_t i = 0; i < cs->num_colliders; ++i) {
    draw_bbox(i, cs->frame.broad_phase.bboxes[i]);
  }
}

int main() {
  static const float PI = std::numbers::pi_v<float>;

  mikroplot::Window w(1024, 1024, "test_sat", COLOR_PALETTE, 2);
  w.update();

  CollisionSystem2D *cs = new CollisionSystem2D();

  // Collider circle_col_a = create_collider_circle_2d(cs, 1.0f, {-10.0f,
  // -0.5f}); Collider circle_col_b = create_collider_circle_2d(cs, 1.0f,
  // {10.0f, 0.5f}); Collider quad_col_a =
  //     create_collider_quad_2d(cs, {2.0f, 2.0f}, {-2.0f, -2.0f});
  // Collider quad_col_b = create_collider_quad_2d(cs, {1.0f, 1.0f},
  // {2.0f, 2.0f});
  Collider convex_col_a =
      create_collider_convex_2d(cs, get_triangle_verts(1.0f));
  Collider convex_col_b =
      create_collider_convex_2d(cs, get_triangle_verts(2.0f));

  float dt = 0.0f;
  double t0 = time_now();
  float t = 0.0f;
  while (!w.shouldClose()) {
    double t1 = time_now();
    dt = static_cast<float>(t1 - t0);
    t0 = t1;
    t += dt;

    // set_position(cs, circle_col_a, math::vec2{std::sin(t) * 3.0f, -0.8f});
    // set_position(cs, circle_col_b,
    //              math::vec2{-std::sin(t * 0.5f) * 3.0f, 0.8f});
    // set_scale(cs, circle_col_a, 1.0f + 0.5f * std::sin(t));
    // set_position(cs, quad_col_a, math::vec2{0.0f, std::sin(t) * 4.0f});
    // set_position(cs, quad_col_b, math::vec2{0.0f, -std::sin(t) * 4.0f});
    // rotate(cs, quad_col_a, PI / 4.0f * dt);
    // set_scale(cs, quad_col, 1.5f + 0.5f * std::sin(t));

    // const float omega = 2.0f; // rad/s
    math::vec2 pos_a = math::vec2{std::cos(t * 3.0f), 0} * 1.0f;
    set_position(cs, convex_col_a, pos_a);
    rotate(cs, convex_col_a, PI * dt);

    math::vec2 pos_b =
        math::vec2{std::cos(t * 1.0f), std::sin(t * 1.0f)} * 2.0f;
    set_position(cs, convex_col_b, pos_b);
    rotate(cs, convex_col_b, -PI * 0.5f * dt);

    detect_collisions(cs);

    static const int z = 10;
    w.setScreen(-z, z, -z, z);
    w.drawAxis(23, 23, 2, 1);

    // CollisionSystem2D::Frame::BroadPhase *broad = &cs->frame.broad_phase;
    // for (uint32_t i = 0; i < broad->num_end_points; ++i) {
    //   const auto &ep = broad->bbox_end_points[i];
    //   const float v = ep.point;
    //   const bool is_start = ep.is_starting_point;
    //
    //   w.drawPoints({to_mplot_vec2(math::vec2{v, 0.0f})}, is_start ? 8 : 10,
    //   8);
    // }

    // mikroplot_draw_positions(&w, cs);
    mikroplot_draw_colliders(&w, cs);
    // mikroplot_draw_bboxes(&w, cs);
    // mikroplot_draw_bphase_collisions(&w, cs);
    mikroplot_draw_nphase_collisions(&w, cs);

    w.update();
  }

  // destroy_collider(cs, circle_col_a);
  // destroy_collider(cs, circle_col_b);
  // destroy_collider(cs, quad_col_a);
  // destroy_collider(cs, quad_col_b);
  destroy_collider(cs, convex_col_a);
  destroy_collider(cs, convex_col_b);

  delete cs;
  return EXIT_SUCCESS;
}
