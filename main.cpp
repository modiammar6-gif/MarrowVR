#include <cstdio>
#include <cstring>
#ifndef SIM
#define XR_USE_PLATFORM_ANDROID
#define XR_USE_GRAPHICS_API_OPENGL_ES
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <android_native_app_glue.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#endif
#include <atomic>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <vector>
#ifndef SIM
#include <aaudio/AAudio.h>
#endif
using namespace glm;
using V = vec3;
using M = mat4;
M T(V p) { return translate(M(1), p); }
#ifndef SIM
M pose(XrPosef p) {
  auto q = p.orientation;
  return T({p.position.x, p.position.y, p.position.z}) *
         mat4_cast(quat(q.w, q.x, q.y, q.z));
}
#endif
struct Instance {
  M m;
  V color;
};
std::vector<Instance> boxes, crates;
void box(V p, V s, V c, M m = M(1)) {
  boxes.push_back({scale(m * T(p), s), c});
}
V steel(.17, .24, .31), black(.035, .045, .065), red(.63, .012, .028),
    mint(.1, 1, .84), gold(1, .38, .04), ivory(.93, .73, .49);
float rnd() { return float(rand()) / float(RAND_MAX); }
struct Bit {
  V p, v, c;
  float s, t;
};
std::vector<Bit> bits;
void burst(V p, int n) {
  for (int i = 0; i < n && bits.size() < 650; i++)
    bits.push_back({p, V(rnd() - .5, rnd(), rnd() - .43) * 5.f,
                    i % 9 ? red * (.3f + rnd()) : ivory, .015f + rnd() * .075f,
                    3 + rnd() * 3});
}
struct Mob {
  V p;
  int hp, arms;
  float phase;
  int kind = 0;
  float hurt = 0;
};
std::vector<Mob> mobs;
struct Actor {
  int id;
  M model;
  V tint;
  float cycle;
  int arms;
};
std::vector<Actor> actors;
int streak = 0;
float repair = 0;
void sign(const char *str, float y, float unit, V c, float z = -4) {
  const char *alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
  const int glyph[] = {
      0x2bea, 0x6bae, 0x7927, 0x6b6e, 0x79a7, 0x79a4, 0x796f, 0x5bed, 0x7497,
      0x124e, 0x5bad, 0x4927, 0x5fed, 0x5ffd, 0x7b6f, 0x7be4, 0x7b7b, 0x6bad,
      0x79cf, 0x7492, 0x5b6f, 0x5b6a, 0x5b7d, 0x5aad, 0x5a92, 0x72a7, 0x7b6f,
      0x2492, 0x73e7, 0x73cf, 0x5bc9, 0x79cf, 0x79ef, 0x7249, 0x7bef, 0x7bcf};
  float x = -(int(strlen(str)) * 4 - 2) * unit / 2;
  for (; *str; str++, x += 4 * unit) {
    auto p = strchr(alphabet, *str);
    if (!p)
      continue;
    for (int k = 0; k < 15; k++)
      if (glyph[p - alphabet] & (1 << (14 - k)))
        box({x + k % 3 * unit, y + (2 - k / 3) * unit, z},
            {unit * .94, unit * .94, .014}, c);
  }
}

int wave = 1, left = 5, hp = 6, kills = 0;
float spawn = 1, cool[2], clockGame;
bool started = false;
std::atomic<int> sound;
#ifndef SIM
aaudio_data_callback_result_t audio(AAudioStream *, void *, void *data,
                                    int32_t n) {
  static unsigned seed = 1;
  static float env = 0, phase = 0;
  int k = sound.exchange(0);
  if (k)
    env = k == 1 ? .55f : .9f;
  for (int i = 0; i < n; i++) {
    seed = 1664525 * seed + 1013904223;
    phase += .01f + env * .025f;
    ((float *)data)[i] =
        env * (.52f * sinf(phase) + .47f * (int(seed) / 2147483648.f));
    env *= .9994f;
  }
  return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
#endif
V head(Mob m) { return m.p + V(0, 1.49f + .04f * sin(m.phase), .31); }
void fire(M hand, int h) {
  sound = h + 1;
  cool[h] = h ? .21 : .83;
  V o = hand[3];
  for (int j = 0; j < (h ? 1 : 10); j++) {
    V d = normalize(V(hand * vec4(j ? (.5 - rnd()) * .19 : 0,
                                  j ? (.5 - rnd()) * .19 : 0, -1, 0)));
    float best = 25;
    Mob *hit = nullptr;
    int part = 0;
    for (auto &m : mobs)
      if (m.hp > 0) {
        auto test = [&](V p, float r, int id) {
          float t = dot(p - o, d),
                q = r * r - dot(p - o - t * d, p - o - t * d);
          if (q >= 0 && t > 0 && t - sqrt(q) < best) {
            best = t - sqrt(q);
            hit = &m;
            part = id;
          }
        };
        test(head(m), .36, 0);
        test(m.p + V(0, 1.14, 0), .35, 1);
        test(m.p + V(0, .68, 0), .27, 1);
        for (int a : {-1, 1})
          if (m.arms & (a + 2 == 1 ? 1 : 2))
            test(m.p + V(.43 * a, .95, .12), .203, a < 0 ? 2 : 3);
      }
    if (hit) {
      hit->hurt = .11;
      hit->hp -= part ? 1 : 5;
      if (part >= 2)
        hit->arms &= ~(1 << (part - 2));
      burst(o + d * best, part >= 2 ? 32 : 17);
      if (hit->hp <= 0) {
        kills++;
        if (part == 0 && ++streak == 4) {
          hp = min(6, hp + 1);
          streak = 0;
          repair = 1;
        }
        if (part)
          streak = 0;
        burst(head(*hit), 50);
        burst(hit->p + V(0, 1, 0), 64);
      }
    }
  }
}
void world(float dt) {
  clockGame += dt;
  boxes.clear();
  crates.clear();
  actors.clear();
  repair -= dt;
  for (int a : {-1, 1}) {
    for (int i = 0; i < 12; i++) {
      float z = -2 - i;
      box({a * 2.7, .009, z}, {.06, .01, .8}, i % 3 ? steel : gold);
      box({a * 7.7, 4.24, z}, {.9, .12, .42}, black,
          T({a * 7.7, 4.24, z}) * rotate(M(1), a * .78f, V(0, 0, 1)) *
              T({-a * 7.7, -4.24, -z}));
    }
  }
  for (int i = 0; i < 3; i++) {
    float x = (i - 1) * 5;
    box({x, 1.85, -14.42}, {4.25, 3.7, .15}, black);
    for (int a : {-1, 1})
      box({x + a * 2, 1.8, -14.3}, {.078, 3.6, .15}, red * 1.6f);
    box({x, 3.65, -14.3}, {4.1, .078, .15}, red * 1.6f);
  }

  box({0, -.12, -6}, {22, .23, 22}, black);
  for (int i = -5; i <= 5; i++) {
    box({2 * i, 0, -6}, {.018, .006, 21}, steel);
    box({0, 0, 2 * i - 6}, {22, .006, .02}, steel);
    box({2 * i, 3, -15}, {1.96, 6, .25}, steel * .6f);
    box({2 * i, 3, -14.8}, {.18, 6, .3}, black);
    box({2 * i, 4.2, -14.6}, {1.52, .05, .1}, gold);
  }
  for (int i = 0; i < 6; i++)
    for (int a : {-1, 1}) {
      float z = 1 - i * 3;
      box({a * 9, 3, z}, {.4, 6, 3}, steel * .55f);
      box({a * 8.6, 3, z}, {.55, 6, .5}, steel);
      box({a * 8.3, 2, z}, {.055, 3, .12}, mint);
      box({a * 4, 5, z}, {7, .35, .45}, steel);
      box({a * 4, 4.8, z}, {4, .05, .25}, ivory);
      if (i < 3)
        crates.push_back({scale(T({a * 3.4, .01, -1.7 - i * 1.1}), V(1.7)),
                          V(.42, .46, .28)});
    }
  box({0, 5.5, -5}, {20, .4, 22}, black);
  for (int a : {-1, 1}) {
    box({a * 1.7, .45, -1.2}, {.1, .9, .1}, steel);
    box({a * 1.7, .9, 0}, {.09, .08, 2.5}, gold);
  }
  for (int i = 0; i < 6; i++)
    box({(i - 2.5) * .24, .75, -2}, {.21, .074, .05}, i < hp ? mint : steel);
  for (int i = 0; i < wave; i++)
    box({(i - (wave - 1) * .5) * .14, .6, -2}, {.1, .04, .05}, gold);
  if (!started || hp <= 0 || wave > 5) {
    V c = hp <= 0 ? red : mint;
    box({0, 1.85, -4.09}, {4.2, 1.28, .08}, black);
    sign(!started ? "MARROW" : hp <= 0 ? "OVERRUN" : "CLEARED", 2.05, .112, c);
    sign(!started ? "TRIGGER TO START" : "TRIGGER TO RETRY", 1.48, .045, ivory);
    for (int a : {-1, 1})
      actors.push_back({a < 0 ? 3 : 4, scale(T({a * 2.8, 0, -4.8}), V(.94)),
                        V(1), clockGame * .33f, 3});
    for (int i = 0; i < kills; i++)
      box({(i % 10 - 4.5) * .12, 1 - (i / 10) * .11, -4}, {.085, .06, .08},
          gold);
    return;
  }
  char hud[32];
  snprintf(hud, sizeof hud, "WAVE %d   KILLS %02d", wave, kills);
  sign(hud, 3.35, .052, mint, -6);
  if (repair > 0)
    sign("REPAIR", 1.03, .024, mint, -2);
  for (int k = 0; k < 4; k++)
    box({(k - 1.5) * .11, .52, -2}, {.084, .028, .04},
        k < streak ? red : steel);
  spawn -= dt;
  if (left && spawn <= 0) {
    int kind = wave >= 3 && left % 4 == 1   ? 2
               : wave >= 2 && left % 3 == 0 ? 1
                                            : 0;
    mobs.push_back({{(int(rand() % 3) - 1) * 5, 0, -13},
                    kind == 2   ? 5
                    : kind == 1 ? 2
                                : 3,
                    3,
                    rnd() * 6,
                    kind});
    left--;
    spawn = 2.2 - wave * .22;
  }
  for (auto &m : mobs) {
    if (m.hp <= 0)
      continue;
    float speed = (m.kind == 1   ? 1.52f
                   : m.kind == 2 ? .78f
                                 : 1.f) *
                  (m.arms ? 1.f : .55f);
    m.phase += dt * (5 + wave) * speed;
    m.hurt -= dt;
    m.p += normalize(-m.p) * dt * speed * (.77f + .16f * wave);
    if (length(m.p) < 2.35) {
      hp--;
      streak = 0;
      m.hp = 0;
      burst(m.p + V(0, 1, 0), 18);
      continue;
    }
    M mat = T(m.p) * rotate(M(1), atan2f(-m.p.x, -m.p.z), V(0, 1, 0));
    V tint = m.kind == 1   ? V(.75, 1, 1.3)
             : m.kind == 2 ? V(1.3, .87, .7)
                           : V(1);
    actors.push_back({2 + m.kind, scale(mat, V(.88)),
                      m.hurt > 0 ? V(1.8, .35, .3) : tint, m.phase / 6.283185f,
                      m.arms});
  }
  for (auto &b : bits) {
    b.v.y -= dt * 9;
    b.p += b.v * dt;
    b.t -= dt;
    if (b.p.y < .012) {
      b.p.y = .012;
      b.v = V(0);
      b.c = red * .46f;
    }
    box(b.p, b.p.y <= .012 ? V(b.s * 2, .011, b.s * 1.5) : V(b.s), b.c);
  }
  std::erase_if(bits, [](Bit b) { return b.t <= 0; });
  std::erase_if(mobs, [](Mob m) { return m.hp <= 0; });
  if (!left && mobs.empty()) {
    wave++;
    left = 3 + wave * 2;
    spawn = 2;
  }
}
void gun(M m, int h) {
  float kick = max(0.f, cool[h] - (h ? .11f : .73f));
  m = m * T({0, 0, kick * .65});
  actors.push_back(
      {h, scale(m * T({0, h ? 0 : -.026, h ? -.066 : -.30}), V(h ? .66 : .63)),
       V(1), 0, 3});
  box({0, 0, -3.5}, {.002, .002, 5.6}, h ? mint : gold, m);
  if (!h && kick > .065)
    box({0, 0, -.7}, {.07, .07, .17}, gold, m);
}
#ifndef SIM
V crate[] = {
#include "crate.h"
};
extern "C" const unsigned char models[];
asm(".pushsection .rodata\n.balign 4\n.global models\n.hidden "
    "models\nmodels:\n.incbin \"/tmp/models.bin\"\n.popsection");
struct Mesh {
  unsigned verts, indices, frames;
  size_t index, pos;
} mesh[5];
GLuint geometry;
GLuint prog, vbo, inst, fb;
void graphics() {
  prog = glCreateProgram();
  auto shader = [](int type, const char *src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    glAttachShader(prog, s);
  };
  shader(GL_VERTEX_SHADER, R"(#version 300 es
layout(location=0) in vec3 p;
layout(location=1) in mat4 model;
layout(location=5) in vec3 color;
layout(location=6) in vec4 palette;
layout(location=7) in vec3 nextPos;
uniform vec3 anim;
uniform mat4 vp;
out vec3 c,w;
void main(){c=color;vec3 pos=p;
 if(anim.x>0.){
 int limb=int(palette.a+.5);
 pos=mix(p,nextPos,anim.y)/5000.;
 if((limb & int(anim.z))!=limb)pos=vec3(0.);
 c*=palette.rgb/255.;
 }
 w=(model*vec4(pos,1.)).xyz;gl_Position=vp*vec4(w,1.);}
)");
  shader(GL_FRAGMENT_SHADER, R"(#version 300 es
precision highp float;
in vec3 c,w;out vec4 frag;uniform vec2 centers[12];uniform int count;
void main(){
vec3 n=normalize(cross(dFdx(w),dFdy(w)));
float f=.47+.48*max(0.,dot(n,normalize(vec3(.4,.9,.6))));
vec3 lit=c*f+max(c-vec3(.8),vec3(0.))*1.6;
if(w.y<.002 && n.y>.8){
 float aisle=abs(abs(w.x)-2.7);
 lit+=vec3(.11,.047,.012)*exp(-aisle*3.);
 lit+=vec3(.04,.085,.12)*(.6+.4*cos(2.094*w.z));
 float shade=1.;
 for(int i=0;i<count;i++){
 vec2 d=(w.xz-centers[i])*vec2(1.2,1.8);
 shade=min(shade,smoothstep(.04,1.,dot(d,d)));
 }
 lit*=.23+.77*shade;
}
lit+=vec3(.32,.058,.018)*pow(max(0.,dot(n,normalize(vec3(-.6,.25,-.6)))),2.);
lit+=vec3(.018,.11,.16)*max(0.,n.x);
lit+=vec3(.13,.027,.014)*smoothstep(10.,14.,-w.z);
frag=vec4(mix(lit,vec3(.058,.096,.14),smoothstep(3.,21.,length(w))*.78),1.);
})");
  glLinkProgram(prog);
  glUseProgram(prog);
  glGenFramebuffers(1, &fb);
  glBindFramebuffer(GL_FRAMEBUFFER, fb);
  std::vector<V> verts;
  for (int a = 0; a < 3; a++)
    for (int s : {-1, 1})
      for (int i : {0, 1, 2, 2, 1, 3}) {
        V p;
        p[a] = .5 * s;
        p[(a + 1) % 3] = (i & 1) - .5;
        p[(a + 2) % 3] = (i >> 1) - .5;
        verts.push_back(p);
      }
  verts.insert(verts.end(), std::begin(crate), std::end(crate));
  glGenBuffers(1, &vbo);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER, verts.size() * 12, verts.data(),
               GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, 0, 12, 0);
  glEnableVertexAttribArray(0);
  glGenBuffers(1, &inst);
  glBindBuffer(GL_ARRAY_BUFFER, inst);
  for (int i = 1; i <= 5; i++) {
    glEnableVertexAttribArray(i);
    glVertexAttribDivisor(i, 1);
    glVertexAttribPointer(i, i == 5 ? 3 : 4, GL_FLOAT, 0, sizeof(Instance),
                          (void *)(uintptr_t)((i - 1) * 16));
  }
  glEnable(GL_DEPTH_TEST);
  size_t offset = 0;
  for (auto &m : mesh) {
    memcpy(&m.verts, models + offset, 12);
    m.index = offset + 12;
    m.pos = m.index + 2 * m.indices;
    offset = m.pos + m.frames * m.verts * 10;
  }
  glGenBuffers(1, &geometry);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, geometry);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, offset, models, GL_STATIC_DRAW);
}
void draw(XrView view) {
  auto f = view.fov;
  float n = .045;
  M vp = frustum(n * tanf(f.angleLeft), n * tanf(f.angleRight),
                 n * tanf(f.angleDown), n * tanf(f.angleUp), n, 50.f) *
         inverse(pose(view.pose));
  glUniformMatrix4fv(glGetUniformLocation(prog, "vp"), 1, 0, &vp[0][0]);
  glClearColor(.04, .06, .09, 1);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  vec2 centers[12];
  int count = 0;
  for (auto &actor : actors)
    if (actor.id >= 2 && count < 12)
      centers[count++] = {actor.model[3].x, actor.model[3].z};
  glUniform1i(glGetUniformLocation(prog, "count"), count);
  if (count)
    glUniform2fv(glGetUniformLocation(prog, "centers[0]"), count,
                 &centers[0].x);
  GLint loc = glGetUniformLocation(prog, "anim");
  glUniform3f(loc, 0, 0, 0);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glVertexAttribPointer(0, 3, GL_FLOAT, 0, 12, 0);
  glDisableVertexAttribArray(6);
  glDisableVertexAttribArray(7);
  glBindBuffer(GL_ARRAY_BUFFER, inst);
  for (auto v : {&boxes, &crates}) {
    glBufferData(GL_ARRAY_BUFFER, v->size() * sizeof(Instance), v->data(),
                 GL_STREAM_DRAW);
    glDrawArraysInstanced(GL_TRIANGLES, v == &boxes ? 0 : 36,
                          v == &boxes ? 36 : sizeof(crate) / 12, v->size());
  }
  glEnableVertexAttribArray(6);
  glEnableVertexAttribArray(7);
  for (auto &a : actors) {
    auto &m = mesh[a.id];
    float t = fract(a.cycle) * m.frames;
    unsigned f = unsigned(t) % m.frames;
    size_t off = m.pos + 10 * m.verts * f;
    glBindBuffer(GL_ARRAY_BUFFER, geometry);
    glVertexAttribPointer(0, 3, GL_SHORT, 0, 10, (void *)off);
    glVertexAttribPointer(6, 4, GL_UNSIGNED_BYTE, 0, 10, (void *)(off + 6));
    glVertexAttribPointer(
        7, 3, GL_SHORT, 0, 10,
        (void *)(m.pos + 10 * m.verts * ((f + 1) % m.frames)));
    glUniform3f(loc, 1, fract(t), a.arms);
    Instance data{a.model, a.tint};
    glBindBuffer(GL_ARRAY_BUFFER, inst);
    glBufferData(GL_ARRAY_BUFFER, sizeof data, &data, GL_STREAM_DRAW);
    glDrawElementsInstanced(GL_TRIANGLES, m.indices, GL_UNSIGNED_SHORT,
                            (void *)m.index, 1);
  }
}
#define CHECK(x)                                                               \
  do {                                                                         \
    auto result = (x);                                                         \
    if (XR_FAILED(result)) {                                                   \
      __android_log_print(6, "Marrow", "%s: %d", #x, result);                  \
      return;                                                                  \
    }                                                                          \
  } while (0)
void android_main(android_app *app) {
  auto a = app->activity;
  JNIEnv *env;
  a->vm->AttachCurrentThread(&env, nullptr);
  PFN_xrInitializeLoaderKHR init = nullptr;
  CHECK(xrGetInstanceProcAddr(nullptr, "xrInitializeLoaderKHR",
                              (PFN_xrVoidFunction *)&init));
  XrLoaderInitInfoAndroidKHR li{XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR, nullptr,
                                a->vm, a->clazz};
  CHECK(init((XrLoaderInitInfoBaseHeaderKHR *)&li));
  XrInstanceCreateInfoAndroidKHR ai{XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR,
                                    nullptr, a->vm, a->clazz};
  const char *ext[] = {"XR_KHR_android_create_instance",
                       "XR_KHR_opengl_es_enable"};
  XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO, &ai};
  ci.enabledExtensionCount = 2;
  ci.enabledExtensionNames = ext;
  strcpy(ci.applicationInfo.applicationName, "Marrow");
  ci.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 34);
  XrInstance xr;
  CHECK(xrCreateInstance(&ci, &xr));
  XrSystemGetInfo gi{XR_TYPE_SYSTEM_GET_INFO, nullptr,
                     XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY};
  XrSystemId sys;
  CHECK(xrGetSystem(xr, &gi, &sys));
  PFN_xrGetOpenGLESGraphicsRequirementsKHR req;
  CHECK(xrGetInstanceProcAddr(xr, "xrGetOpenGLESGraphicsRequirementsKHR",
                              (PFN_xrVoidFunction *)&req));
  XrGraphicsRequirementsOpenGLESKHR gr{
      XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_ES_KHR};
  CHECK(req(xr, sys, &gr));
  auto display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
  eglInitialize(display, nullptr, nullptr);
  EGLint attr[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE,
                   EGL_OPENGL_ES3_BIT, EGL_NONE},
         count;
  EGLConfig config;
  eglChooseConfig(display, attr, &config, 1, &count);
  EGLint ca[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
  auto ctx = eglCreateContext(display, config, EGL_NO_CONTEXT, ca);
  EGLint pa[] = {EGL_WIDTH, 16, EGL_HEIGHT, 16, EGL_NONE};
  auto surf = eglCreatePbufferSurface(display, config, pa);
  eglMakeCurrent(display, surf, surf, ctx);
  graphics();
  XrGraphicsBindingOpenGLESAndroidKHR bind{
      XR_TYPE_GRAPHICS_BINDING_OPENGL_ES_ANDROID_KHR, nullptr, display, config,
      ctx};
  XrSessionCreateInfo se{XR_TYPE_SESSION_CREATE_INFO, &bind, 0, sys};
  XrSession session;
  CHECK(xrCreateSession(xr, &se, &session));
  XrPosef identity{{0, 0, 0, 1}, {0, 0, 0}};
  XrSpace room, hands[2];
  XrReferenceSpaceCreateInfo ri{XR_TYPE_REFERENCE_SPACE_CREATE_INFO, nullptr,
                                XR_REFERENCE_SPACE_TYPE_LOCAL, identity};
  ri.poseInReferenceSpace.position.y = -1.52;
  CHECK(xrCreateReferenceSpace(session, &ri, &room));
  XrActionSet set;
  XrActionSetCreateInfo ac{XR_TYPE_ACTION_SET_CREATE_INFO, nullptr, "game",
                           "Game"};
  CHECK(xrCreateActionSet(xr, &ac, &set));
  auto path = [&](const char *s) {
    XrPath p;
    xrStringToPath(xr, s, &p);
    return p;
  };
  XrPath side[] = {path("/user/hand/left"), path("/user/hand/right")};
  XrAction aim, trigger, rumble;
  XrActionCreateInfo action{XR_TYPE_ACTION_CREATE_INFO,
                            nullptr,
                            "aim",
                            XR_ACTION_TYPE_POSE_INPUT,
                            2,
                            side,
                            "Aim"};
  CHECK(xrCreateAction(set, &action, &aim));
  action.actionType = XR_ACTION_TYPE_FLOAT_INPUT;
  strcpy(action.actionName, "shoot");
  strcpy(action.localizedActionName, "Shoot");
  CHECK(xrCreateAction(set, &action, &trigger));
  action.actionType = XR_ACTION_TYPE_VIBRATION_OUTPUT;
  strcpy(action.actionName, "rumble");
  strcpy(action.localizedActionName, "Rumble");
  CHECK(xrCreateAction(set, &action, &rumble));
  XrActionSuggestedBinding keys[] = {
      {rumble, path("/user/hand/left/output/haptic")},
      {rumble, path("/user/hand/right/output/haptic")},
      {aim, path("/user/hand/left/input/aim/pose")},
      {aim, path("/user/hand/right/input/aim/pose")},
      {trigger, path("/user/hand/left/input/trigger/value")},
      {trigger, path("/user/hand/right/input/trigger/value")}};
  XrInteractionProfileSuggestedBinding profile{
      XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING, nullptr,
      path("/interaction_profiles/oculus/touch_controller"), 6, keys};
  CHECK(xrSuggestInteractionProfileBindings(xr, &profile));
  XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO,
                                       nullptr, 1, &set};
  CHECK(xrAttachSessionActionSets(session, &attach));
  for (int i : {0, 1}) {
    XrActionSpaceCreateInfo sp{XR_TYPE_ACTION_SPACE_CREATE_INFO, nullptr, aim,
                               side[i], identity};
    CHECK(xrCreateActionSpace(session, &sp, &hands[i]));
  }
  auto stereo = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
  XrViewConfigurationView cfg[2] = {{XR_TYPE_VIEW_CONFIGURATION_VIEW},
                                    {XR_TYPE_VIEW_CONFIGURATION_VIEW}};
  uint32_t num;
  CHECK(xrEnumerateViewConfigurationViews(xr, sys, stereo, 2, &num, cfg));
  int w = cfg[0].recommendedImageRectWidth * .87,
      h = cfg[0].recommendedImageRectHeight * .87;
  GLuint depth;
  glGenRenderbuffers(1, &depth);
  glBindRenderbuffer(GL_RENDERBUFFER, depth);
  glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                            GL_RENDERBUFFER, depth);
  XrSwapchain chain[2];
  std::vector<XrSwapchainImageOpenGLESKHR> images[2];
  for (int i : {0, 1}) {
    XrSwapchainCreateInfo sc{XR_TYPE_SWAPCHAIN_CREATE_INFO,
                             nullptr,
                             0,
                             XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT |
                                 XR_SWAPCHAIN_USAGE_SAMPLED_BIT,
                             GL_RGBA8,
                             1,
                             (unsigned)w,
                             (unsigned)h,
                             1,
                             1,
                             1};
    CHECK(xrCreateSwapchain(session, &sc, &chain[i]));
    CHECK(xrEnumerateSwapchainImages(chain[i], 0, &num, nullptr));
    images[i].resize(num, {XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR});
    CHECK(xrEnumerateSwapchainImages(
        chain[i], num, &num, (XrSwapchainImageBaseHeader *)images[i].data()));
  }
  AAudioStreamBuilder *builder;
  AAudioStream *stream = nullptr;
  AAudio_createStreamBuilder(&builder);
  AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_FLOAT);
  AAudioStreamBuilder_setChannelCount(builder, 1);
  AAudioStreamBuilder_setDataCallback(builder, audio, nullptr);
  if (AAudioStreamBuilder_openStream(builder, &stream) == 0)
    AAudioStream_requestStart(stream);
  AAudioStreamBuilder_delete(builder);
  bool running = false, focus = false, armed = false;
  while (!app->destroyRequested) {
    android_poll_source *src = nullptr;
    int events;
    if (ALooper_pollOnce(running ? 0 : 10, nullptr, &events, (void **)&src) >=
            0 &&
        src)
      src->process(app, src);
    XrEventDataBuffer event{XR_TYPE_EVENT_DATA_BUFFER};
    while (xrPollEvent(xr, &event) == XR_SUCCESS) {
      if (event.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
        auto state = ((XrEventDataSessionStateChanged *)&event)->state;
        focus = state == XR_SESSION_STATE_FOCUSED;
        if (state == XR_SESSION_STATE_READY) {
          XrSessionBeginInfo begin{XR_TYPE_SESSION_BEGIN_INFO, nullptr, stereo};
          CHECK(xrBeginSession(session, &begin));
          running = true;
        }
        if (state == XR_SESSION_STATE_STOPPING) {
          running = false;
          xrEndSession(session);
        }
        if (state == XR_SESSION_STATE_EXITING ||
            state == XR_SESSION_STATE_LOSS_PENDING)
          ANativeActivity_finish(a);
      }
      event = {XR_TYPE_EVENT_DATA_BUFFER};
    }
    if (!running)
      continue;
    XrFrameState fs{XR_TYPE_FRAME_STATE};
    CHECK(xrWaitFrame(session, nullptr, &fs));
    CHECK(xrBeginFrame(session, nullptr));
    XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO, nullptr, fs.predictedDisplayTime,
                       XR_ENVIRONMENT_BLEND_MODE_OPAQUE};
    XrCompositionLayerProjectionView views[2];
    XrCompositionLayerProjection layer{
        XR_TYPE_COMPOSITION_LAYER_PROJECTION, nullptr, 0, room, 2, views};
    auto base = (XrCompositionLayerBaseHeader *)&layer;
    XrView eye[2] = {{XR_TYPE_VIEW}, {XR_TYPE_VIEW}};
    XrViewState vs{XR_TYPE_VIEW_STATE};
    XrViewLocateInfo loc{XR_TYPE_VIEW_LOCATE_INFO, nullptr, stereo,
                         end.displayTime, room};
    CHECK(xrLocateViews(session, &loc, &vs, 2, &num, eye));
    if (fs.shouldRender && (vs.viewStateFlags & 3) == 3) {
      float dt = focus ? fs.predictedDisplayPeriod * 1e-9 : 0;
      world(dt);
      XrActiveActionSet active{set, 0};
      XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO, nullptr, 1, &active};
      CHECK(xrSyncActions(session, &sync));
      bool pressed = false;
      for (int i : {0, 1}) {
        cool[i] -= dt;
        XrSpaceLocation l{XR_TYPE_SPACE_LOCATION};
        CHECK(xrLocateSpace(hands[i], room, end.displayTime, &l));
        if ((l.locationFlags & 3) != 3)
          continue;
        XrActionStateGetInfo get{XR_TYPE_ACTION_STATE_GET_INFO, nullptr,
                                 trigger, side[i]};
        XrActionStateFloat val{XR_TYPE_ACTION_STATE_FLOAT};
        CHECK(xrGetActionStateFloat(session, &get, &val));
        M hand = pose(l.pose);
        if (focus && val.isActive && val.currentState > .55) {
          pressed = true;
          if (!started || hp <= 0 || wave > 5) {
            if (armed) {
              started = true;
              wave = 1;
              left = 5;
              hp = 6;
              kills = 0;
              streak = 0;
              repair = 0;
              spawn = .6;
              mobs.clear();
              bits.clear();
            }
          } else if (cool[i] <= 0) {
            fire(hand, i);
            XrHapticActionInfo ha{XR_TYPE_HAPTIC_ACTION_INFO, nullptr, rumble,
                                  side[i]};
            XrHapticVibration pulse{XR_TYPE_HAPTIC_VIBRATION, nullptr,
                                    i ? 32000000 : 82000000,
                                    XR_FREQUENCY_UNSPECIFIED, i ? .28f : .62f};
            xrApplyHapticFeedback(session, &ha,
                                  (const XrHapticBaseHeader *)&pulse);
          }
        }
        gun(hand, i);
      }
      armed = !pressed && focus;
      for (int i : {0, 1}) {
        uint32_t ix;
        CHECK(xrAcquireSwapchainImage(chain[i], nullptr, &ix));
        XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO,
                                      nullptr, XR_INFINITE_DURATION};
        CHECK(xrWaitSwapchainImage(chain[i], &wait));
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, images[i][ix].image, 0);
        glViewport(0, 0, w, h);
        draw(eye[i]);
        glFlush();
        CHECK(xrReleaseSwapchainImage(chain[i], nullptr));
        views[i] = {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW,
                    nullptr,
                    eye[i].pose,
                    eye[i].fov,
                    {chain[i], {{0, 0}, {w, h}}, 0}};
      }
      end.layerCount = 1;
      end.layers = &base;
    }
    CHECK(xrEndFrame(session, &end));
  }
  if (stream)
    AAudioStream_close(stream);
  xrDestroyInstance(xr);
  a->vm->DetachCurrentThread();
}
#else
#include <cassert>
#include <cstdio>
int main() {
  started = true;
  mobs.push_back({{0, 0, -6}, 3, 3, 0});
  fire(T({0, 1.62, 0}), 1);
  assert(kills == 1);
  world(.01);
  assert(mobs.empty());
  mobs.push_back({{0, 0, -6}, 3, 3, 0});
  fire(T({.425, .95, 0}), 1);
  assert(mobs[0].arms == 1);
  fire(T({0, 1.14, 0}), 0);
  assert(kills == 2);
  for (int i = 0; i < 8000 && wave <= 5; i++) {
    world(1.f / 72);
    for (auto &m : mobs)
      fire(T(head(m) + V(0, 0, 1)), 1);
  }
  assert(wave == 6 && hp == 6 && kills == 47);
  wave = 1;
  left = 5;
  hp = 6;
  for (int i = 0; i < 5000 && hp > 0; i++)
    world(1.f / 72);
  assert(hp <= 0);
  puts("PASS headshot, arm loss, scattergun, five waves, defeat");
}
#endif
