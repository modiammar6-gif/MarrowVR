#pragma once
#include <cmath>
namespace hall {
constexpr float pi = 3.14159265f, tau = 2 * pi;
struct Vertex {
  V p, c;
};
struct Builder {
  std::vector<Vertex> v;
  V ash{.18, .21, .28}, slate{.075, .095, .15}, brass{.67, .37, .11},
      iron{.055, .046, .069}, fire{1.7, .92, .35}, blue{.12, .68, 1.35};
  void quad(V a, V b, V c, V d, V tint) {
    for (V p : {a, b, c, a, c, d})
      v.push_back({p, tint});
  }
  void block(V p, V s, V c) {
    V a(s.x / 2, 0, 0), b(0, s.y / 2, 0), d(0, 0, s.z / 2);
    for (int i = 0; i < 3; i++) {
      for (float k : {-1.f, 1.f}) {
        V q = p + d * k;
        quad(q - a - b, q + a - b, q + a + b, q - a + b, c);
      }
      V t = a;
      a = b;
      b = d;
      d = t;
    }
  }
  // Sweep a tapered profile along an arbitrary axis.
  void tube(V p, V q, float r, float end, V c, int n = 12) {
    V dir = normalize(q - p),
      a = normalize(cross(dir, abs(dir.y) < .9f ? V(0, 1, 0) : V(1, 0, 0))),
      b = cross(dir, a);
    V prev = a;
    for (int i = 1; i <= n; i++) {
      V u = a * cosf(tau * i / n) + b * sinf(tau * i / n);
      quad(p + r * prev, p + r * u, q + end * u, q + end * prev, c);
      prev = u;
    }
  }
  void lathe(V p, float y, float h, float r, float R, V c, int n = 24) {
    tube(p + V(0, y, 0), p + V(0, y + h, 0), r, R, c, n);
  }
  // Circular mouldings with a rounded cross section.
  void ring(V p, float radius, float thickness, V c, float arc = tau,
            int n = 64) {
    auto point = [&](float a, float t) {
      float r = radius + thickness * cosf(t);
      return p + V(r * cosf(a), r * sinf(a), thickness * sinf(t));
    };
    for (int i = 0; i < n; i++)
      for (int j = 0; j < 8; j++) {
        float a = arc * i / n, b = arc * (i + 1) / n, t = tau * j / 8,
              u = tau * (j + 1) / 8;
        quad(point(a, t), point(b, t), point(b, u), point(a, u), c);
      }
  }
  void pillar(V p) {
    lathe(p, 0, .32, .72, .72, slate);
    lathe(p, .32, .17, .72, .55, ash);
    lathe(p, .49, .075, .56, .56, brass);
    lathe(p, .565, .32, .56, .39, slate);
    lathe(p, .885, 4.7, .39, .39, ash, 32);
    for (int i = 0; i < 12; i++) {
      V q = p + V(.39 * cosf(tau * i / 12), 0, .39 * sinf(tau * i / 12));
      lathe(q, .89, 4.7, .065, .065, ash * 1.35f, 8);
    }
    for (float y : {.87f, 1.04f, 4.97f, 5.48f})
      lathe(p, y, .082, .475, .475, brass);
    lathe(p, 5.56, .38, .42, .76, ash);
    lathe(p, 5.94, .145, .76, .76, brass);
    block(p + V(0, 6.23, 0), {1.52, .29, 1.52}, slate);
  }
  void lamp(V p) {
    lathe(p, 1.08, 4.5, .025, .025, iron, 8);
    lathe(p, 0, .19, .02, .28, brass, 10);
    lathe(p, .19, .08, .28, .28, iron, 10);
    lathe(p, .27, .56, .2, .26, fire, 10);
    lathe(p, .83, .09, .33, .33, brass, 10);
    lathe(p, .92, .22, .33, .025, iron, 10);
    for (int i = 0; i < 5; i++) {
      V d(cosf(tau * i / 5), 0, sinf(tau * i / 5));
      tube(p + .21f * d + V(0, .25, 0), p + .27f * d + V(0, .85, 0), .024, .024,
           iron, 6);
    }
  }
  void rose(V p, float r) {
    V front(0, 0, .08);
    for (int i = 0; i < 24; i++) {
      float a = tau * i / 24, b = tau * (i + 1) / 24;
      V u(cosf(a), sinf(a), 0), w(cosf(b), sinf(b), 0);
      for (int k = 0; k < 4; k++) {
        float l = r * k / 4, h = l + r / 4;
        V col = k == 0   ? fire
                : k == 1 ? V(1.3, .12, .19)
                : k == 2 ? blue
                         : V(.28, .22, 1.18);
        quad(p + u * l, p + u * h, p + w * h, p + w * l,
             col * (i % 2 ? .76f : 1.f));
      }
      tube(p + front, p + front + u * r, .023, .043, iron, 5);
      if (i % 2 == 0) {
        V q = p + front + u * r * .65f;
        ring(q, r * .164f, .033, brass, tau, 22);
      }
    }
    for (float f : {.24f, .46f, .84f, 1.f})
      ring(p + front, r * f, .054, iron);
    ring(p + front, r + .14, .14, ash);
    ring(p + front, r + .29, .044, brass);
  }
  void banner(V p) {
    auto edge = [&](float x, float t) {
      return p + V(x, -t * (3.25f - .85f * abs(x)), .09 * sinf(x * 14 + t * 2));
    };
    tube(p - V(.87, 0, 0), p + V(.87, 0, 0), .058, .058, brass);
    for (int i = 0; i < 32; i++) {
      float x = (i - 16) * .042f;
      quad(edge(x, 0), edge(x + .042, 0), edge(x + .042, 1), edge(x, 1),
           i == 1 || i == 30 ? brass : V(.68, .021, .063));
    }
    V q = p + V(0, -1.34, .12);
    for (int a : {-1, 1})
      for (int b : {-1, 1})
        tube(q + V(a * .36, 0, 0), q + V(0, b * .66, 0), .034, .034, brass, 6);
    tube(q - V(0, .94, 0), q + V(0, .94, 0), .037, .037, brass);
  }
  void build() {
    v.reserve(203000);
    block({0, -.17, -5}, {22, .29, 24}, iron);
    for (int i = -7; i <= 7; i++)
      for (int j = -10; j <= 3; j++) {
        float x = i * 1.4f, z = j * 1.4f,
              t = .78f + .23f * abs(sinf(i * 34.7f + j * 7.9f));
        block({x, -.062, z}, {1.382, .12, 1.382}, ash * t);
      }
    // Brass compass inlay with radiating points.
    V center(0, .001, -4.65);
    for (int i = 0; i < 144; i++) {
      float a = tau * i / 144, b = tau * (i + 1) / 144;
      V u(cosf(a), 0, sinf(a)), w(cosf(b), 0, sinf(b));
      for (float r : {.62f, 2.1f, 2.27f}) {
        float h = r + (i % 3 == 0 ? .058f : .028f);
        quad(center + u * r, center + w * r, center + w * h, center + u * h,
             brass);
      }
      if (i % 9 == 0) {
        V tip = center + u * (i % 18 ? 1.39f : 2.f),
          d(-u.z * .16, 0, u.x * .16);
        quad(center + u * .68f - d, tip, tip, center + u * .68f, brass);
        quad(center + u * .68f + d, tip, tip, center + u * .68f, slate);
      }
    }
    block({0, 6, -14.5}, {21, 13, .4}, slate);
    block({0, 11.8, -5}, {21, .6, 24}, iron);
    block({0, 5.5, 5}, {22, 12, .5}, slate);
    for (int k = -1; k <= 1; k++) {
      float x = k * 5;
      V p(x, 2.45, -14);
      block({x, 1.22, -14.09}, {3.6, 2.46, .12}, iron);
      for (int i = 0; i < 32; i++) {
        float a = pi * i / 32, b = pi * (i + 1) / 32;
        V u(cosf(a), sinf(a), 0), w(cosf(b), sinf(b), 0);
        quad(p, p + 1.8f * u, p + 1.8f * w, p, iron);
        quad(p + 1.82f * u, p + 2.27f * u, p + 2.27f * w, p + 1.82f * w,
             ash * (i % 2 ? 1.f : .7f));
      }
      ring(p, 1.82, .095, brass, pi, 36);
      ring(p, 2.27, .1, slate, pi, 36);
      for (int a : {-1, 1}) {
        if (k == 0 || a == k)
          pillar({x + a * 2.5, 0, -13.68});
        block({x + a * 1.53, 1.22, -13.96}, {.055, 2.44, .05}, fire);
      }
      rose({x, k ? 7.53 : 7.28, -13.98}, k ? 1.53 : 2.27);
    }
    for (int a : {-1, 1}) {
      // Votive altars flank the firing line.
      V altar(a * 3.48, 0, -3.78);
      block(altar + V(0, .325, 0), {1.18, .65, 1.04}, slate);
      block(altar + V(0, .1, 0), {1.32, .2, 1.13}, ash);
      block(altar + V(0, .66, 0), {1.28, .07, 1.09}, brass);
      block(altar + V(0, .75, 0), {1.37, .13, 1.16}, ash);
      for (int u = -2; u <= 2; u++) {
        V post = altar + V(.224 * u, 0, .525);
        lathe(post, .2, .44, .038, .038, brass, 8);
        for (int k = 0; k < 2; k++) {
          V candle = altar + V(.205 * u, .815, .18 - k * .36);
          float h = .14f + .065f * ((7 * u + 15 + k * 2) % 5);
          lathe(candle, 0, h, .067, .067, V(.96, .72, .44), 12);
          lathe(candle, h, .034, .027, .039, fire, 8);
          lathe(candle, h + .034, .106, .039, .001, fire, 8);
        }
      }
      block({a * 8.6, 5, -5}, {.38, 13, 22}, slate);
      for (int j = 0; j < 4; j++) {
        float z = 1 - j * 4.25;
        V p(a * 5.92, 0, z);
        pillar(p);
        if (j > 0) {
          banner({a * 5.92, 5.88, z + .6});
          lamp({a * 4.72, 2.22, z + .45});
        }
        for (int i = 0; i < 3; i++) {
          float x = a * (7.9 - i * .9);
          V q(x, 0, z - 2.1);
          lathe(q, 0, 6, .28, .28, ash, 12);
          lathe(q, .42, 4.75, .287, .287, i == 1 ? blue : slate, 12);
        }
      }
      for (int i = 0; i < 14; i++) {
        float z = 1 - i;
        block({a * 2.86, 0, z}, {.077, .009, .97}, brass);
        block({a * 2.98, 0, z}, {.028, .009, .97}, brass);
      }
    }
    for (int j = 0; j < 4; j++) {
      V p(0, 5.49, 1 - j * 4.25);
      ring(p, 5.91, .355, ash, pi, 60);
      ring(p + V(0, 0, .33), 5.91, .055, brass, pi, 60);
      if (j > 0)
        for (int a : {-1, 1})
          lamp({a * 3.27, 5.32, p.z});
    }
  }
};
GLuint buffer;
GLsizei size;
void upload() {
  Builder b;
  b.build();
  size = b.v.size();
  glGenBuffers(1, &buffer);
  glBindBuffer(GL_ARRAY_BUFFER, buffer);
  glBufferData(GL_ARRAY_BUFFER, size * sizeof(Vertex), b.v.data(),
               GL_STATIC_DRAW);
}
} // namespace hall
