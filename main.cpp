#include <GL/glut.h>
#include <cmath>
#include <vector>
#include <random>
#include <cstdlib>
#include <initializer_list>

bool night=true, sparklesOn=true;
float seconds=0;
const float pi=3.14159265f;
struct Point {float x,y;};
void ink(int hex, int alpha=255){
    glColor4ub(hex>>16,(hex>>8)&255,hex&255,alpha);
}
void quad(Point a, Point b, Point c, Point d){
    glBegin(GL_QUADS);
    for(auto p:{a,b,c,d}) glVertex2f(p.x,p.y);
    glEnd();
}
void disk(float x,float y,float r){
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x,y);
    for(int i=0;i<=60;i++) glVertex2f(x+r*cos(i*pi/30),y+r*sin(i*pi/30));
    glEnd();
}
int dark,bronze,gold,light;
struct Lamp {
    Point pos;
    float period, offset;
    int color;
};
std::vector<Lamp> lamps;
bool collecting = false;
int mirror = 1;

// Pick permanent positions along the ironwork while building the night scene.
void addLamps(Point a, Point b, float length) {
    static std::mt19937 rng(352);
    static std::uniform_real_distribution<float> unit(0, 1);
    int count = 1 + int(length / 15);
    for (int i = 0; i < count; ++i) {
        float t = (i + unit(rng)) / count;
        Point p = {mirror * (a.x + t*(b.x-a.x)), a.y + t*(b.y-a.y)};
        bool crowded = false;
        for (const Lamp& lamp : lamps) {
            if (std::hypot(lamp.pos.x-p.x, lamp.pos.y-p.y) < 10) {
                crowded = true;
                break;
            }
        }
        if (crowded) continue;
        float period = 0.38f + 0.85f * unit(rng);
        int tint = unit(rng) < 0.5f ? 0xffffff : 0x329aff;
        lamps.push_back({p, period, period*unit(rng), tint});
    }
}

// Local coordinates along a metal bar, with a bevel and small internal ties.
void bar(Point a,Point b,float w){
    float dx=b.x-a.x,dy=b.y-a.y;
    float len=std::hypot(dx,dy);
    if(len<0.01f) return;
    if (collecting) addLamps(a,b,len);
    glPushMatrix();
    glTranslatef(a.x,a.y,0);
    glRotatef(std::atan2(dy,dx)*180/pi,0,0,1);
    ink(dark); glRectf(0,-w*.65f,len,w*.65f);
    ink(gold); glRectf(0,-w*.48f,len,w*.38f);
    if(w>=3){
        ink(bronze); glRectf(0,-w*.22f,len,w*.22f);
        ink(light,170);
        glBegin(GL_LINE_STRIP);
        int n=int(len/2)+1;
        for(int i=0;i<=n;i++) glVertex2f(len*i/n,(i%2?1:-1)*w*.23f);
        glEnd();
    }
    ink(light); glRectf(0,-w*.48f,len,-w*.27f);
    glPopMatrix();
}
struct Row {float y,left,right;};
void lattice(Row a,Row b,int cells,float w){
    float top=(a.right-a.left)/cells, bottom=(b.right-b.left)/cells;
    for(int i=0;i<cells;i++){
        float x=a.left+i*top, u=b.left+i*bottom;
        bar({x,a.y},{u+bottom,b.y},w);
        bar({x+top,a.y},{u,b.y},w);
        ink(light); disk((x+u+(top+bottom)/2)/2,(a.y+b.y)/2,w*.72f);
    }
    bar({a.left,a.y},{a.right,a.y},w);
}
void pier(){
    Row rows[]={{878,28,75},{921,35,87},{967,42,101},{1015,50,116},
                {1065,60,132},{1100,69,144},{1146,90,165},{1198,119,191},
                {1225,137,205},{1256,150,222},{1283,160,237},{1313,171,253},
                {1341,181,268},{1373,192,286}};
    Row a=rows[0];
    for(auto b:rows){
        if(b.y==a.y) continue;
        lattice(a,b,a.y==1146?4:1,3.4f);
        bar({(a.left+a.right)/2,a.y},{(b.left+b.right)/2,b.y},2);
        bar({a.left,a.y},{b.left,b.y},7);
        bar({a.right,a.y},{b.right,b.y},6);
        a=b;
    }
    for(int i=0;i<4;i++){
        float y=1373+6*i;
        bar({190-4.f*i,y},{287+5.f*i,y},6);
    }
}
Point arc(float r,float angle){
    return {r*std::cos(angle),1392-r*std::sin(angle)};
}
void arch(){
    for(int i=0;i<64;i++){
        float a=i*pi/64,b=(i+1)*pi/64;
        for(float r:{184,190,207,212}) bar(arc(r,a),arc(r,b),r==207?4:3);
        bar(arc(190,a),arc(207,b),2);
        bar(arc(207,a),arc(190,b),1.5);
    }
    lattice({1146,-96,96},{1180,-115,115},11,2.5);
    for(int x=-120;x<120;x+=15){
        float y=1392-std::sqrt(float(212*212-x*x));
        bar({float(x),y},{float(x),1180},2);
    }
}
void deck(float y,float w,float h,int n){
    ink(dark); glRectf(-w,y,w,y+h);
    for(int i=0;i<n;i++){
        float x=-w+2*w*i/n;
        ink(bronze,145); glRectf(x,y+h*.6f,x+w/n,y+h);
        bar({x,y},{x,y+h},2);
        ink(light); disk(x,y+h*.65f,1.7);
    }
    for(float k:{0.f,.5f,.6f,.92f,1.f}) bar({-w-2,y+k*h},{w+2,y+k*h},3);
    for(float x=-w;x<=w;x+=4) bar({x,y+h*.5f},{x,y+h*.6f},1);
}
void tower(){
    dark=night?0x512c20:0x362622;
    bronze=night?0xad6331:0x624537;
    gold=night?0xffb957:0x876148;
    light=night?0xffebbc:0xc29b77;
    pier();
    glPushMatrix();
    glScalef(-1,1,1);
    mirror = -1;
    pier();
    mirror = 1;
    glPopMatrix();
    arch();
    lattice({878,-75,75},{910,-82,82},4,3);
    lattice({910,-82,82},{923,-87,87},14,2);
    deck(1085,168,61,18);
    Row a={254,-24,24};
    for(float y:{291,321,346,372,398,426,455,486,517,550,585,622,661,702,744,787,848}){
        float t=(y-254)/594;
        float r=24+15*t+29*t*t*t;
        Row b={y,-r,r};
        lattice(a,b,y==291?4:2,3);
        for(int s:{-1,1}) bar({s*a.right,a.y},{s*r,y},5);
        bar({0,a.y},{0,y},4);
        a=b;
    }
    for(int s:{-1,1}) bar({0,620},{s*23.f,848},4);
    deck(848,90,30,12);
    deck(224,36,31,10);
    for(int i=0;i<24;i++){
        float angle=i*pi/24,next=(i+1)*pi/24;
        Point p={24*std::cos(angle),224-24*std::sin(angle)};
        bar(p,{24*std::cos(next),224-24*std::sin(next)},2);
        if(i%3==0) bar(p,{p.x*.7f,224},1.5f);
    }
    bar({0,200},{0,148},9);
    bar({0,148},{0,95},3);
    for(float y:{95,148,157,166,190,213}) bar({-8,y},{8,y},2);
}
void lights(){
    float angle=1.08f*std::sin(seconds*.65f);
    glBegin(GL_TRIANGLES);
    ink(0xfff7de,80); glVertex2f(0,148);
    ink(0xfff7de,0);
    for(float d:{-.03f,.03f}) glVertex2f(750*sin(angle+d),148-750*cos(angle+d));
    glEnd();
    if (!sparklesOn) return;
    const float flashDuration = 0.12f;
    for (const Lamp& lamp : lamps) {
        float age = std::fmod(seconds + lamp.offset, lamp.period);
        if (age >= flashDuration) continue;
        float intensity = age < 0.025f ? age / 0.025f :
                          (flashDuration - age) / (flashDuration - 0.025f);
        float x = lamp.pos.x, y = lamp.pos.y;
        float r = 2 + 6 * intensity;
        ink(lamp.color, int(48 * intensity));
        disk(x, y, r * 1.4f);
        ink(lamp.color, int(255 * intensity));
        disk(x, y, r * 0.5f);
        glBegin(GL_LINES);
        glVertex2f(x-r, y); glVertex2f(x+r, y);
        glVertex2f(x, y-r); glVertex2f(x, y+r);
        glEnd();
        ink(0xffffff, int(235 * intensity));
        disk(x, y, r * 0.2f);
    }
}
void background(){
    glBegin(GL_QUADS);
    ink(night?0x020d20:0x5da6df); glVertex2i(0,0); glVertex2i(1200,0);
    ink(night?0x102039:0xe2dec0); glVertex2i(1200,800); glVertex2i(0,800);
    glEnd();
    ink(0xfffaff,30); disk(1010,155,66);
    ink(night?0xf5f8ff:0xfff3c6); disk(1010,155,56);
    for(float x:{120,212,307,790,890,994}){
        float y=702-int(x)%23;
        ink(night?0x1b2233:0xb3a391); glRectf(x,y,x+78,740);
        ink(night?0x121827:0x6c6c78);
        quad({x-3,y},{x+11,y-17},{x+67,y-17},{x+81,y});
        for(int i=12;i<75;i+=19) glRectf(x+i,y+12,x+i+7,y+22);
    }
    ink(night?0x0f1420:0x888573); glRecti(0,740,1200,800);
}
GLuint baseList=0;
void display(){
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    background();
    glTranslatef(600,42,0);
    glScalef(.5f,.5f,1);
    if(baseList) glCallList(baseList+int(night));
    else {
        collecting = lamps.empty();
        tower();
        collecting = false;
    }
    if(night) lights();
    glutSwapBuffers();
}
void reshape(int w,int h){
    glViewport(0,0,w,h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0,1200,800,0);
    glMatrixMode(GL_MODELVIEW);
}
void keyboard(unsigned char key,int,int){
    if(key==27) std::exit(0);
    if(key==' ') night=!night;
    glutPostRedisplay();
}
void mouse(int button,int state,int x,int y){
    float dx=std::abs(1200.f*x/glutGet(GLUT_WINDOW_WIDTH)-600);
    float py=800.f*y/glutGet(GLUT_WINDOW_HEIGHT);
    float limit=py<466?38:py<585?88:154;
    if(night && button==GLUT_LEFT_BUTTON && state==GLUT_DOWN &&
       py>=86 && py<=740 && dx<=limit) sparklesOn=!sparklesOn;
}
void animate(int){
    seconds=glutGet(GLUT_ELAPSED_TIME)/1000.f;
    if(night) glutPostRedisplay();
    glutTimerFunc(16,animate,0);
}
void init(){
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    baseList=glGenLists(2);
    if(baseList){
        for(bool mode:{false,true}){
            night=mode;
            glNewList(baseList+int(mode),GL_COMPILE);
            collecting = night;
            tower();
            collecting = false;
            glEndList();
        }
    }
}
int main(int argc,char** argv){
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_RGB|GLUT_DOUBLE|GLUT_MULTISAMPLE);
    glutInitWindowPosition(200,0);
    glutInitWindowSize(1200,800);
    if(!glutGet(GLUT_DISPLAY_MODE_POSSIBLE)) glutInitDisplayMode(GLUT_RGB|GLUT_DOUBLE);
    glutCreateWindow("231003820");
    init();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutTimerFunc(0,animate,0);
    glutMainLoop();
    return 0;
}
