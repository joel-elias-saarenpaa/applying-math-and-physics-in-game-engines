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

static void draw_arrow(mikroplot::Window *w, const math::vec2 &start,
                       const math::vec2 &tip, int color = 8,
                       float thickness = 2.0f, float head_len = 0.4f) {
  const math::vec2 delta = tip - start;

  if (math::dot(delta, delta) < 1e-12f) {
    return;
  }

  const float angle = std::atan2(delta[1], delta[0]);

  const float a1 = angle + (5.0f * std::numbers::pi_v<float> / 6.0f);
  const float a2 = angle - (5.0f * std::numbers::pi_v<float> / 6.0f);

  const math::vec2 h1 = tip + math::vec2{std::cos(a1), std::sin(a1)} * head_len;
  const math::vec2 h2 = tip + math::vec2{std::cos(a2), std::sin(a2)} * head_len;

  w->drawLines({to_mplot_vec2(start), to_mplot_vec2(tip)}, color, thickness,
               true);
  w->drawLines({to_mplot_vec2(tip), to_mplot_vec2(h1)}, color, thickness, true);
  w->drawLines({to_mplot_vec2(tip), to_mplot_vec2(h2)}, color, thickness, true);
}

static void mikroplot_draw_heading_arrow(mikroplot::Window *w,
                                         SAT::CollisionSystem2D *cs,
                                         Collider handle, float length = 2.0f,
                                         float offset = 0.0f, int color = 8) {
  const uint32_t d = cs->slots[handle.index].dense_idx;
  const math::vec2 pos = cs->positions[d];
  const float angle = cs->rotations[d];

  const math::vec2 dir = {std::cos(angle), std::sin(angle)};
  const math::vec2 start = pos + dir * offset;
  const math::vec2 tip = start + dir * length;

  draw_arrow(w, start, tip, color);
}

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
    case CollisionSystem2D::Type::Convex: {
      const SAT::CollisionSystem2D::ConvexShapeCollider &shape =
          cs->convex_shapes[i];

      std::vector<mikroplot::vec2> lines;
      lines.reserve(shape.num_vertices + 1);

      for (uint32_t vi = 0; vi < shape.num_vertices; ++vi) {
        const math::vec2 &v = shape.local_vertices[vi];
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

static void mikroplot_draw_bphase_endpoints(mikroplot::Window *w,
                                            SAT::CollisionSystem2D *cs) {
  CollisionSystem2D::Frame::BroadPhase *broad = &cs->frame.broad_phase;
  for (uint32_t i = 0; i < broad->num_end_points; ++i) {
    const auto &ep = broad->bbox_end_points[i];
    const float v = ep.point;
    const bool is_start = ep.is_starting_point;

    // w->drawPoints({to_mplot_vec2(math::vec2{v, 0.0f})}, is_start ? 8 : 10,
    // 8);
    w->drawPoints({to_mplot_vec2(math::vec2{v, 0.0f})}, is_start ? 9 : 9, 8);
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

    w->drawLines(lines, 9, 2, true);
  }
}

static void mikroplot_draw_nphase_collisions(mikroplot::Window *w,
                                             SAT::CollisionSystem2D *cs) {
  for (uint32_t i = 0; i < cs->frame.narrow_phase.num_narrow_collisions; ++i) {
    auto *c = &cs->frame.narrow_phase.narrow_collisions[i];

    math::vec2 a = cs->positions[c->a];
    math::vec2 b = cs->positions[c->b];
    w->drawLines({{a[0], a[1]}, {b[0], b[1]}}, 12, 2, true);

    draw_arrow(w, c->edge_center, c->edge_center + c->edge_normal * 2.0f, 9);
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

  Collider user_convex_col_a =
      create_collider_convex_2d(cs, get_regular_polygon_verts(1.0f, 4));
  Collider convex_col_b =
      create_collider_convex_2d(cs, get_regular_polygon_verts(2.0f, 4));
  Collider convex_col_c = create_collider_convex_2d(
      cs, get_regular_polygon_verts(4.0f, 12), {5, 5});
  Collider convex_col_d = create_collider_convex_2d(
      cs, get_regular_polygon_verts(2.0f, 3), {-3, -4});

  float dt = 0.0f;
  double t0 = time_now();
  float t = 0.0f;
  while (!w.shouldClose()) {
    double t1 = time_now();
    dt = static_cast<float>(t1 - t0);
    t0 = t1;
    t += dt;

    float input_angle_dir = 0.0f;
    if (w.getKeyState(mikroplot::KEY_LEFT))
      input_angle_dir -= 1.0f;
    if (w.getKeyState(mikroplot::KEY_RIGHT))
      input_angle_dir += 1.0f;

    float input_move = 0.0f;
    if (w.getKeyState(mikroplot::KEY_UP))
      input_move += 1.0f;
    if (w.getKeyState(mikroplot::KEY_DOWN))
      input_move -= 1.0f;

    const float angle_delta = -2.0f * PI * input_angle_dir * dt;
    rotate(cs, user_convex_col_a, angle_delta);

    const uint32_t d = cs->slots[user_convex_col_a.index].dense_idx;
    const float angle = cs->rotations[d];

    const math::vec2 move_dir = {std::cos(angle), std::sin(angle)};
    const float speed = 5.0f;
    move(cs, user_convex_col_a, move_dir * input_move * speed * dt);

    math::vec2 pos_b =
        math::vec2{std::cos(t * 1.0f), std::sin(t * 1.0f)} * 1.0f;
    set_position(cs, convex_col_b, pos_b);
    rotate(cs, convex_col_b, -PI * 0.5f * dt);

    detect_collisions(cs);

    static const int z = 10;
    w.setScreen(-z, z, -z, z);
    w.drawAxis(23, 23, 2, 1);

    mikroplot_draw_heading_arrow(&w, cs, user_convex_col_a, 1.0f, 1.0f, 8);

    // mikroplot_draw_positions(&w, cs);
    mikroplot_draw_colliders(&w, cs);
    // mikroplot_draw_bboxes(&w, cs);
    // mikroplot_draw_bphase_endpoints(&w, cs);
    // mikroplot_draw_bphase_collisions(&w, cs);
    mikroplot_draw_nphase_collisions(&w, cs);

    w.update();
  }

  destroy_collider(cs, user_convex_col_a);
  destroy_collider(cs, convex_col_b);
  destroy_collider(cs, convex_col_c);
  destroy_collider(cs, convex_col_d);

  delete cs;
  return EXIT_SUCCESS;
}
