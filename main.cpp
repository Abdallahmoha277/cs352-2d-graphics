#include <GL/glut.h>
#include <cmath>
#include <cstdlib>

bool night = true;
bool white = false;
float seconds = 0;

// كل صف يحدد الارتفاع ومكان الحافتين بالنسبة لمنتصف البرج
struct Level { int y, inner, outer; };
const Level levels[] = {
    {0,95,146}, {25,85,132}, {50,75,118}, {75,65,104}, {100,55,91},
    {120,49,82}, {145,43,73}, {170,37,65}, {195,31,58}, {220,25,51},
    {240,0,43}, {265,0,38}, {290,0,34}, {315,0,30}, {340,0,26},
    {365,0,23}, {390,0,21}, {415,0,19}, {440,0,17}, {465,0,16},
    {490,0,15}, {515,0,14}, {540,0,13}, {565,0,12}
};

void line(int x1, int y1, int x2, int y2) {
    glBegin(GL_LINES);
    glVertex2i(x1, y1);
    glVertex2i(x2, y2);
    glEnd();
}

// نصل كل زاوية بالزاوية المقابلة لنرسم حرف X
void crossBrace(Level a, Level b) {
    line(a.inner, a.y, b.outer, b.y);
    line(a.outer, a.y, b.inner, b.y);
}

void halfTower() {
    int count = sizeof(levels) / sizeof(levels[0]);
    for (int i = 0; i < count - 1; ++i) {
        Level a = levels[i];
        Level b = levels[i + 1];
        glLineWidth(3);
        line(a.outer, a.y, b.outer, b.y);
        line(a.inner, a.y, b.inner, b.y);
        glLineWidth(1);
        line(a.inner, a.y, a.outer, a.y);
        crossBrace(a, b);
    }
    glRecti(91, 0, 151, 7);
}

// نصف دائرة من صفر إلى 180 درجة
void arch(int radius) {
    glBegin(GL_LINE_STRIP);
    for (int degree = 0; degree <= 180; ++degree) {
        float angle = degree * 3.14159f / 180;
        glVertex2f(radius * std::cos(angle), radius * std::sin(angle));
    }
    glEnd();
}

void balcony(int y, int halfWidth) {
    glRecti(-halfWidth, y, halfWidth, y + 5);
    glLineWidth(1);
    line(-halfWidth, y + 12, halfWidth, y + 12);
    for (int x = -halfWidth; x <= halfWidth; x += 6)
        line(x, y + 5, x, y + 12);
}

void tower() {
    if (night) glColor3ub(245, 191, 107);
    else glColor3ub(103, 71, 47);
    halfTower();
    glPushMatrix();
    glScalef(-1, 1, 1);  // انعكاس حول المحور الرأسي
    halfTower();
    glPopMatrix();

    glLineWidth(2);
    arch(90);
    arch(96);
    balcony(110, 90);
    balcony(230, 54);
    balcony(560, 18);
    glRecti(-8, 572, 8, 583);
    glLineWidth(3);
    line(0, 583, 0, 620);
}

void lights() {
    float wave = std::sin(seconds);  // تتغير بسلاسة بين سالب و موجب واحد
    if (white) glColor3ub(255, 255, 255);
    else glColor3ub(255, 220, 80);
    glBegin(GL_TRIANGLES);           // نحرك طرف الشعاع
    glVertex2i(0, 620);
    glVertex2f(300 * wave - 20, 740);
    glVertex2f(300 * wave + 20, 740);
    glEnd();

    glPointSize(8 + 5 * wave);       // نكبر ونصغر لمعات الشرفة
    glBegin(GL_POINTS);
    for (int x = -84; x <= 84; x += 28)
        glVertex2i(x, 116);
    glEnd();
}

void display() {
    if (night) glClearColor(0.04f, 0.08f, 0.16f, 1);
    else glClearColor(0.55f, 0.80f, 1, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    glTranslatef(600, 60, 0);  // ننقل قاعدة البرج للمنتصف
    tower();
    if (night) lights();
    glutSwapBuffers();         // نعرض الإطار المكتمل
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, 1200, 0, 800);
    glMatrixMode(GL_MODELVIEW);
}

void keyboard(unsigned char key, int, int) {
    if (key == ' ') night = !night;
    if (key == 27) std::exit(0);
    glutPostRedisplay();
}

void mouse(int button, int state, int, int) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN)
        white = !white;
}

void animate(int) {
    seconds = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
    glutPostRedisplay();             // نطلب رسم إطار جديد
    glutTimerFunc(16, animate, 0);   // نكرر الطلب بعد نحو 16 مللي ثانية
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE);
    glutInitWindowPosition(200, 0);
    glutInitWindowSize(1200, 800);
    glutCreateWindow("231003820");
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutTimerFunc(0, animate, 0);
    glutMainLoop();
    return 0;
}
