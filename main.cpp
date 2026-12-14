#include <algorithm>
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glut.h>
#include <cmath>
#include <cstdlib>
#include <initializer_list>

const int width = 1200, height = 800, ground = 740;
const float pi = 3.14159265f;
bool night = true, white = false;
float timeSeconds = 0;

struct Color { unsigned char r, g, b; };
struct Point { float x, y; };
const Color gold = {255, 211, 99}, pearl = {245, 248, 255};

void color(Color c, int alpha = 255) {
    glColor4ub(c.r, c.g, c.b, alpha);
}

void line(float x, float y, float u, float v, float thickness = 1) {
    glLineWidth(thickness);
    glBegin(GL_LINES);
    glVertex2f(x, y);
    glVertex2f(u, v);
    glEnd();
}

void polygon(std::initializer_list<Point> points) {
    glBegin(GL_POLYGON);
    for (Point p : points) glVertex2f(p.x, p.y);
    glEnd();
}

void circle(float x, float y, float radius) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);
    for (int i = 0; i <= 64; ++i) {
        float a = i * pi / 32;
        glVertex2f(x + radius * std::cos(a), y + radius * std::sin(a));
    }
    glEnd();
}

void background() {
    glBegin(GL_QUADS);
    color(night ? Color{8,12,24} : Color{93,166,223});
    glVertex2i(0, 0);
    glVertex2i(width, 0);
    color(night ? Color{22,34,58} : Color{226,222,192});
    glVertex2i(width, height);
    glVertex2i(0, height);
    glEnd();

    color(night ? pearl : gold, 30);
    circle(1010, 155, 67);
    color(night ? pearl : Color{255,243,198});
    circle(1010, 155, 56);

    for (float x : {120, 212, 307, 790, 890, 994}) {
        float y = ground - 38 - int(x) % 23;
        color(night ? Color{27,34,51} : Color{179,163,145});
        glRectf(x, y, x + 78, ground);
        color(night ? Color{18,24,39} : Color{108,108,120});
        polygon({{x-3,y}, {x+11,y-17}, {x+67,y-17}, {x+81,y}});
        for (int i = 12; i < 75; i += 19)
            glRectf(x+i, y+12, x+i+7, y+22);
    }
    color(night ? Color{15,20,32} : Color{136,133,115});
    glRecti(0, ground, width, height);
}

// Front elevation. Each row gives height, inner edge, outer edge of one pier.
struct Level { float y, inside, outside; };
const Level levels[] = {
    {9,96,143}, {25,89,134}, {43,81,123}, {61,74,113}, {80,67,102},
    {101,60,92}, {126,54,82}, {146,50,76}, {167,45,69}, {187,40,63},
    {208,36,57}, {225,32,52}, {241,0,43}, {261,0,39}, {282,0,35},
    {302,0,31}, {322,0,28}, {342,0,25}, {362,0,23}, {382,0,21},
    {402,0,19}, {422,0,18}, {442,0,17}, {462,0,16}, {482,0,15},
    {502,0,14}, {520,0,13.5f}, {536,0,13}, {551,0,12.5f}, {566,0,12}
};
const float beacon = 606;
Color shade, metal, shine;

// A strip with a highlighted edge. Wide girders have their own diagonal ties.
void beam(float x, float y, float u, float v, float w) {
    float length = std::hypot(u-x,v-y);
    float dx = (y-v)*w/(2*length), dy = (u-x)*w/(2*length);
    color(shade);
    polygon({{x-dx,y-dy},{u-dx,v-dy},{u+dx,v+dy},{x+dx,y+dy}});
    color(metal);
    line(x-dx,y-dy,u-dx,v-dy);
    if (w >= 2 && length > 7) {
        int n = int(length/2);
        glBegin(GL_LINE_STRIP);
        for (int i=0; i<=n; ++i) {
            float t = float(i)/n, sign = i%2 ? 0.7f : -0.7f;
            glVertex2f(x+(u-x)*t+sign*dx, y+(v-y)*t+sign*dy);
        }
        glEnd();
    }
    color(shine);
    line(x+dx,y+dy,u+dx,v+dy);
}

void halfTower() {
    Level a = levels[0];
    for (Level b : levels) {
        if (b.y == a.y) continue;
        float w = a.y < 241 ? 4 : 2.4f;
        beam(a.inside,a.y,b.outside,b.y,w*0.52f);
        beam(a.outside,a.y,b.inside,b.y,w*0.52f);
        beam(a.inside,a.y,a.outside,a.y,1.5f);
        beam(a.outside,a.y,b.outside,b.y,w);
        beam(a.inside,a.y,b.inside,b.y,w*0.75f);
        color(shine);
        circle((a.inside+a.outside+b.inside+b.outside)/4,(a.y+b.y)/2,w/3);
        a=b;
    }
    // Stepped masonry foot.
    color(shade);
    polygon({{91,0},{151,0},{142,12},{97,12}});
    for (int i=0; i<3; ++i) beam(91+2*i,2+4*i,151-4*i,2+4*i,2);
}

void arch() {
    // Concentric curves with triangular ties around the opening.
    for (int i=0; i<64; ++i) {
        float a = pi*i/64, b = pi*(i+1)/64;
        for (float r : {91,98})
            beam(r*std::cos(a),r*std::sin(a),r*std::cos(b),r*std::sin(b),1.6f);
        color(metal);
        line(91*std::cos(a),91*std::sin(a),98*std::cos(b),98*std::sin(b));
        line(98*std::cos(a),98*std::sin(a),91*std::cos(b),91*std::sin(b));
    }
    // Small arches under the first gallery.
    for (int x=-54; x<54; x+=6) {
        color(shine);
        glBegin(GL_LINE_STRIP);
        glVertex2f(x,std::sqrt(98*98-x*x));
        for (int i=0; i<=12; ++i)
            glVertex2f(x+3-3*std::cos(i*pi/12),100+3*std::sin(i*pi/12));
        glVertex2f(x+6,std::sqrt(98*98-(x+6)*(x+6)));
        glEnd();
        line(x,100,x,105);
    }
}

void balcony(float y, float radius, int count, float h) {
    color(shade);
    glRectf(-radius,y,radius,y+h);
    for (int i=0; i<=count; ++i) {
        float x = -radius + 2*radius*i/count;
        color(metal);
        line(x,y,x,y+h+4);
        if (i<count) {
            float right = x+2*radius/count;
            line(x,y,right,y+h/2);
            line(x,y+h/2,right,y);
        }
        color(shine);
        circle(x,y+h/2,0.75f);
    }
    for (float k : {0.0f,h/2,h,h+4}) beam(-radius-1,y+k,radius+1,y+k,1.4f);
}

void tower() {
    shade = night ? Color{82,48,31} : Color{68,52,47};
    metal = night ? Color{184,120,64} : Color{117,87,65};
    shine = night ? Color{255,221,156} : Color{183,142,108};
    halfTower();
    glPushMatrix();
    glScalef(-1,1,1);
    halfTower();
    glPopMatrix();
    arch();
    balcony(105,84,28,17);

    balcony(213,54,18,7);
    balcony(231,46,16,12);
    balcony(550,15,6,4);
    balcony(568,18,8,10);
    // Cupola, lantern, stepped antenna and tip.
    for (int i=0; i<20; ++i) {
        float a=i*pi/20, b=(i+1)*pi/20;
        beam(14*std::cos(a),582+12*std::sin(a),
             14*std::cos(b),582+12*std::sin(b),1.5f);
        if (i%3==0) line(14*std::cos(a),582+12*std::sin(a),10*std::cos(a),582);
    }
    beam(0,592,0,606,5);
    beam(0,606,0,650,1.5f);
    for (int y : {596,601,606,646}) beam(-3,y,3,y,1);
    color(shine);
    circle(0,650,1.5f);
}

void lights() {
    float angle = 1.12f * std::sin(timeSeconds * 0.65f);
    glBegin(GL_TRIANGLES);
    color(pearl,95);
    glVertex2f(0,beacon);
    color(pearl,0);
    for (float a : {angle-0.027f,angle+0.027f})
        glVertex2f(480*std::sin(a),beacon+480*std::cos(a));
    glEnd();

    for (Level p : levels) {
        for (int side : {-1,1}) {
            float pulse = std::sin(4*timeSeconds + p.y*1.37f + side);
            if (pulse < 0.4f) continue;
            float r = (pulse-0.4f)*8, x = side*p.outside;
            color(white ? pearl : gold,45);
            circle(x,p.y,r);
            color(white ? pearl : gold);
            line(x-r,p.y,x+r,p.y);
            line(x,p.y-r,x,p.y+r);
            circle(x,p.y,r*0.34f);
        }
    }
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    background();
    glTranslatef(width/2, ground, 0);
    glScalef(1, -1, 1);
    tower();
    if (night) lights();
    glutSwapBuffers();
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, width, height, 0);
    glMatrixMode(GL_MODELVIEW);
}

void keyboard(unsigned char key, int, int) {
    if (key == 27) std::exit(0);
    if (key == ' ') night = !night;
    glutPostRedisplay();
}

void mouse(int button, int state, int x, int y) {
    float dx = std::abs(x * 1200.0f / glutGet(GLUT_WINDOW_WIDTH) - width/2);
    float py = (ground - y * 800.0f / glutGet(GLUT_WINDOW_HEIGHT));
    float radius = 20;
    for (Level p : levels) {
        if (py <= p.y) { radius = p.outside + 10; break; }
    }
    if (night && button == GLUT_LEFT_BUTTON && state == GLUT_DOWN &&
        py >= 0 && py <= 653 && dx <= radius)
        white = !white;
}

void animate(int) {
    timeSeconds = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
    if (night) glutPostRedisplay();
    glutTimerFunc(16, animate, 0);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE);
    glutInitWindowPosition(200, 0);
    glutInitWindowSize(width, height);
    glutCreateWindow("231003820");
    glClearColor(0, 0, 0, 1);
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutTimerFunc(0, animate, 0);
    glutMainLoop();
    return 0;
}
