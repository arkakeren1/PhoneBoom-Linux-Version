// Build: g++ phone_boom_linux.cpp -o phoneboom $(pkg-config --cflags --libs gtk+-3.0) -O2
#include <gtk/gtk.h>
#include <cmath>
#include <algorithm>
#include <vector>
#include <cstdio>
using std::min; using std::max;
struct Part { int k; double x, y, vx, vy, a, va, w, h; };
const char* names[] = {"BLAZE", "VOLT", "FROST", "VIPER", "INFERNO"};
const unsigned body[] = {0x220e0e, 0x181a0c, 0x0a1e30, 0x0a2214, 0x261208};
const unsigned trim[] = {0xff4632, 0xe1ff28, 0x3cd2ff, 0x32ff78, 0xff8c14};
// island x,y,w,h, flash x,y, processor x,y
const double m[5][8] = {{-80,-202,160,64, 0,-170, 100,-170}, {-8,-218,108,148, 72,-102, -32,-144},
  {-64,-224,128,128, 84,-206, 90,-160}, {48,-215,56,190, 18,-198, 24,-120}, {-104,-222,110,110, 74,-200, 24,-167}};
const std::vector<double> lens[5] = {{23,-40,-170,40,-170}, {20,72,-192,46,-144,20,-96},
  {18,0,-196,-36,-160,36,-160,0,-124}, {21,76,-185,76,-120,76,-55}, {20,-74,-192,-24,-192,-49,-142}};
int screen = 0, sel = 0;
double temp = 35, t = 0, reveal = 0, W = 640, H = 1066, sc0 = 1;
bool boom, cooling, paused, drag;
std::vector<Part> parts;
cairo_t* c;
double rnd(double a, double b) { return g_random_double_range(a, b); }
double areaH() { return H - 190; }
void color(unsigned rgb, double a = 1) { cairo_set_source_rgba(c, (rgb>>16&255)/255.0, (rgb>>8&255)/255.0, (rgb&255)/255.0, a); }
void path(double x, double y, double w, double h, double r) {
  cairo_new_sub_path(c);
  cairo_arc(c, x+w-r, y+r, r, -G_PI/2, 0); cairo_arc(c, x+w-r, y+h-r, r, 0, G_PI/2);
  cairo_arc(c, x+r, y+h-r, r, G_PI/2, G_PI); cairo_arc(c, x+r, y+r, r, G_PI, 3*G_PI/2);
  cairo_close_path(c);
}
void fill(double x, double y, double w, double h, double r, unsigned col) { path(x,y,w,h,r); color(col); cairo_fill(c); }
void stroke(double x, double y, double w, double h, double r, unsigned col) { path(x,y,w,h,r); color(col); cairo_set_line_width(c, 3); cairo_stroke(c); }
void circle(double x, double y, double r, unsigned col, double a = 1) { cairo_new_sub_path(c); cairo_arc(c, x, y, r, 0, 2*G_PI); color(col, a); cairo_fill(c); }
void line(double a, double b, double d, double e, double w, unsigned col) { color(col); cairo_set_line_width(c, w); cairo_move_to(c,a,b); cairo_line_to(c,d,e); cairo_stroke(c); }
void text(const char* s, double x, double y, double size, unsigned col) {
  cairo_select_font_face(c, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
  cairo_set_font_size(c, size); cairo_text_extents_t e; cairo_text_extents(c, s, &e);
  color(col); cairo_move_to(c, x - e.x_advance/2, y + size*.35); cairo_show_text(c, s);
}
void camera(int i) {
  const double* d = m[i]; fill(d[0], d[1], d[2], d[3], 26, 0x2d303a);
  double r = lens[i][0];
  for (size_t j = 1; j < lens[i].size(); j += 2) {
    double x = lens[i][j], y = lens[i][j+1];
    circle(x, y, r, 0x787d8c); circle(x, y, r-5, 0x080a19); circle(x-4, y-4, 4, 0x78b4ff);
  }
  circle(d[4], d[5], 9, 0xffe696);
}
void phone(int i) {
  fill(-120,-240,240,480,34, body[i]); stroke(-120,-240,240,480,34, 0x6e7382); stroke(-110,-230,220,460,28, trim[i]);
  for (int j = 0; j < 3; j++) { line(-90+j*22,195,-40+j*22,125,6,trim[i]); line(90-j*22,195,40-j*22,125,6,trim[i]); }
  camera(i); text(names[i], 0, 80, 34, trim[i]);
}
void reset() { temp = 35; boom = cooling = paused = drag = false; parts.clear(); }
void add(int k, double w, double h) {
  parts.push_back({k, W/2 + rnd(-60,60), areaH()/2 + rnd(-100,100), rnd(-700,700), rnd(-1100,-100), rnd(0,6), rnd(-7,7), w, h});
}
void hot() {
  temp = 120; drag = false;
  if (sel == 2 || sel == 4) { cooling = true; return; }
  boom = true; add(0,132,264); add(1,120,170); add(2,m[sel][2],m[sel][3]);
  for (int i = 0; i < 6; i++) add(3,54,54);
  for (int i = 0; i < 7; i++) add(4,56,56);
}
void update(double dt) {
  t += dt; reveal = min(1.0, reveal + dt*1.6);
  if (cooling) { temp -= 14*dt; if (temp <= 35) { temp = 35; cooling = false; } }
  for (auto& q : parts) {
    q.vy += 1300*dt; q.x += q.vx*dt; q.y += q.vy*dt; q.a += q.va*dt;
    double rx = q.w/2, ry = q.h/2;
    if (q.x < rx) { q.x = rx; q.vx = fabs(q.vx)*.85; }
    if (q.x > W-rx) { q.x = W-rx; q.vx = -fabs(q.vx)*.85; }
    if (q.y < ry) { q.y = ry; q.vy = fabs(q.vy)*.85; }
    if (q.y > areaH()-ry) {
      q.y = areaH()-ry; q.vy = -fabs(q.vy)*.75;
      if (-q.vy < 180) { q.vy = -rnd(350,900); q.vx += rnd(-200,200); q.va = rnd(-8,8); }
    }
  }
}
void part(const Part& q) {
  cairo_save(c); cairo_translate(c, q.x, q.y); cairo_rotate(c, q.a);
  if (q.k == 0) { cairo_scale(c, .55, .55); phone(sel); }
  else if (q.k == 1) { fill(-55,-80,110,160,10,0xbec3cd); text("BATTERY",0,0,20,0x1e1e28); }
  else if (q.k == 2) { cairo_translate(c, -m[sel][0]-m[sel][2]/2, -m[sel][1]-m[sel][3]/2); camera(sel); }
  else if (q.k == 3) {
    for (int i = -15; i <= 15; i += 10) { line(i,-27,i,27,4,0xe6be46); line(-27,i,27,i,4,0xe6be46); }
    fill(-20,-20,40,40,4,0x1e7846); text("x_x",0,0,16,0xffffff);
  } else {
    for (int i = 0; i < 8; i++) { fill(-6,-28,12,14,1,0xd7a53c); cairo_rotate(c, G_PI/4); }
    circle(0,0,20,0xd7a53c); circle(0,0,7,0x3c2d14);
  }
  cairo_restore(c);
}
void card(int i, double& x, double& y) {
  int cols = i < 3 ? 3 : 2, col = i < 3 ? i : i-3;
  x = (W - (cols*160 + (cols-1)*24))/2 + col*184; y = H/2 - 320 + (i < 3 ? 0 : 340);
}
void test() {
  double cx = W/2, cy = areaH()/2 + 30, heat = (temp-20)/100;
  char b[64];
  if (!boom) {
    double sc = min(1.4, (areaH()-180)/520), sx = m[sel][6], sy = m[sel][7];
    double shake = temp > 95 && !paused ? (temp-95)*.25 : 0;
    cairo_save(c); cairo_translate(c, cx + rnd(-shake, shake+.001), cy + rnd(-shake, shake+.001));
    cairo_scale(c, sc * max(.01, sin(reveal*G_PI/2)), sc); phone(sel);
    cairo_pattern_t* g = cairo_pattern_create_radial(sx, sy, 0, sx, sy, 80 + heat*220);
    cairo_pattern_add_color_stop_rgba(g, 0, 1, (60+150*heat)/255, 0, .92*heat);
    cairo_pattern_add_color_stop_rgba(g, 1, 1, 0, 0, 0);
    path(-120,-240,240,480,34); cairo_set_source(c, g); cairo_fill(c); cairo_pattern_destroy(g);
    if (sel == 4 && cooling) {
      double f = max(0.0, (temp-35)/85);
      for (int i = 0; i < 70; i++) {
        double u = fmod(t*1.8 + i*.137, 1.0);
        unsigned green = (unsigned)(230*(1-u));
        circle(118 + u*165*f, -167 + sin(i*7.3 + t*9)*38*u, (8 + 20*sin(u*3.14))*(.4 + .6*f),
               0xff0014 | green << 8, .9*(1-u)*f);
      }
    }
    cairo_restore(c);
    double dir = sx < m[sel][0] ? -1 : 1, px = cx + sx*sc, py = cy + sy*sc;
    double lx = cx + dir*145*sc, ly = py + (sel == 4 ? 85 : 40)*sc;
    line(px,py,lx-dir*20,ly,2,0xaabed7); line(lx-dir*20,ly,lx,ly,2,0xaabed7);
    circle(px,py,11,0x0a0a0c); circle(px,py,8,0xff8c32);
    snprintf(b, sizeof b, "SoC %d°C", (int)temp); text(b, lx+dir*50, ly, 20, 0xffffff);
  } else { for (auto& q : parts) part(q); text("BOOM!", cx, 170, 90, 0xeb4614); }
  if (cooling) text("Auto cooling...", cx, 110, 28, 0x5ad7ff);
  fill(16,24,150,60,30,0x3e424c); text("‹ Phones",91,54,26,0xffffff);
  circle(W-55,54,34,0x3e424c); text(paused ? "►" : "II",W-55,54,28,0xffffff);
  fill(0,areaH(),W,190,1,0x282a31);
  snprintf(b, sizeof b, "Processor temperature: %d°C", (int)temp); text(b, cx, areaH()+32, 26, 0xffffff);
  double x = 50 + (W-100)*heat, y = areaH()+80;
  fill(50,y-5,W-100,10,5,0x484c58); fill(50,y-5,max(10.0,x-50),10,5,0xaad6ff); circle(x,y,22,0xaad6ff);
  stroke(40,areaH()+115,W-80,62,31,0x8a90a0); text("↻  Reset phone",cx,areaH()+146,26,0xffffff);
}
gboolean draw(GtkWidget* w, cairo_t* cr, gpointer) {
  c = cr; double ww = gtk_widget_get_allocated_width(w), wh = gtk_widget_get_allocated_height(w);
  sc0 = min(ww/640, wh/900); W = ww/sc0; H = wh/sc0; cairo_scale(c, sc0, sc0);
  color(0x11131a); cairo_paint(c);
  if (screen == 0) {
    text("PHONE BOOM",W/2,H/2-120,68,0xff7832); text("Processor heat test",W/2,H/2-50,28,0xffffff);
    fill(W/2-150,H/2+30,300,90,45,0x4678dc); text("Start test",W/2,H/2+75,34,0xffffff);
  } else if (screen == 1) {
    text("Select a phone to test",W/2,H/2-390,38,0xffffff);
    for (int i = 0; i < 5; i++) {
      double x, y; card(i,x,y); fill(x,y,160,300,18,0x282a31);
      cairo_save(c); cairo_translate(c,x+80,y+130); cairo_scale(c,.48,.48); phone(i); cairo_restore(c);
      text(names[i],x+80,y+272,24,0xffffff);
    }
  } else test();
  return TRUE;
}
void slide(double x) { temp = round(20 + 100*max(0.0, min(1.0, (x-50)/(W-100)))); if (temp >= 120) hot(); }
gboolean press(GtkWidget*, GdkEventButton* e, gpointer) {
  if (e->type != GDK_BUTTON_PRESS || e->button != 1) return TRUE;
  double x = e->x/sc0, y = e->y/sc0;
  if (screen == 0) { if (fabs(x-W/2) < 150 && fabs(y-H/2-75) < 45) screen = 1; }
  else if (screen == 1) {
    for (int i = 0; i < 5; i++) { double a, b; card(i,a,b);
      if (x > a && x < a+160 && y > b && y < b+300) { sel = i; reset(); reveal = 0; screen = 2; } }
  } else if (x < 180 && y < 95) { reset(); screen = 1; }
  else if (x > W-100 && y < 95) paused = !paused;
  else if (y > areaH()+110) reset();
  else if (y > areaH()+45 && !boom && !cooling) { drag = true; slide(x); }
  return TRUE;
}
gboolean motion(GtkWidget*, GdkEventMotion* e, gpointer) { if (drag) slide(e->x/sc0); return TRUE; }
gboolean release(GtkWidget*, GdkEventButton*, gpointer) { drag = false; return TRUE; }
gboolean tick(gpointer w) { if (!paused) update(.016); gtk_widget_queue_draw(GTK_WIDGET(w)); return TRUE; }
int main(int argc, char** argv) {
  gtk_init(&argc, &argv);
  GtkWidget* win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_title(GTK_WINDOW(win), "Phone Boom");
  gtk_window_set_default_size(GTK_WINDOW(win), 480, 800);
  GtkWidget* area = gtk_drawing_area_new(); gtk_container_add(GTK_CONTAINER(win), area);
  gtk_widget_add_events(area, GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_POINTER_MOTION_MASK);
  g_signal_connect(area, "draw", G_CALLBACK(draw), NULL);
  g_signal_connect(area, "button-press-event", G_CALLBACK(press), NULL);
  g_signal_connect(area, "button-release-event", G_CALLBACK(release), NULL);
  g_signal_connect(area, "motion-notify-event", G_CALLBACK(motion), NULL);
  g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);
  g_timeout_add(16, tick, area); gtk_widget_show_all(win); gtk_main(); return 0;
}
