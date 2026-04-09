#include <GL/glut.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <fstream>
#include <algorithm>
using namespace std;

// ================= WIRE =================
struct Wire {
    class Gate* from;
    class Gate* to;
    int inputPort;
};

// ================= BASE GATE =================
class Gate {
protected:
    int x, y;
    int w = 60, h = 40;

public:
    virtual int compute() = 0;
    virtual string getType() = 0;
    virtual void draw() = 0;

    void setPosition(int px,int py){ x=px; y=py; }
    bool isClicked(int mx,int my){ return (mx>=x && mx<=x+w && my>=y && my<=y+h); }
    void move(int mx,int my){ x = mx - w/2; y = my - h/2; }

    int getX(){ return x; }
    int getY(){ return y; }

    void drawPorts(bool twoInputs){
        glColor3f(0,0,0);

        for(int i=0;i<360;i++){
            float r=i*3.14/180;
        }

        // Input 1
        glBegin(GL_POLYGON);
        for(int i=0;i<360;i++){
            float r=i*3.14/180;
            glVertex2f(x-5+5*cos(r), y+30+5*sin(r));
        }
        glEnd();

        // Input 2
        if(twoInputs){
            glBegin(GL_POLYGON);
            for(int i=0;i<360;i++){
                float r=i*3.14/180;
                glVertex2f(x-5+5*cos(r), y+10+5*sin(r));
            }
            glEnd();
        }

        // Output
        glBegin(GL_POLYGON);
        for(int i=0;i<360;i++){
            float r=i*3.14/180;
            glVertex2f(x+w+5+5*cos(r), y+20+5*sin(r));
        }
        glEnd();
    }

    void drawBox(float r,float g,float b,string label,bool twoInputs,int output){
        // Shadow
        glColor3f(0.1,0.1,0.1);
        glRectf(x+3,y-3,x+w+3,y+h-3);

        // Box
        glColor3f(r,g,b);
        glRectf(x,y,x+w,y+h);

        drawPorts(twoInputs);

        // Label
        glColor3f(1,1,1);
        glRasterPos2f(x+5,y+22);
        for(char c:label)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12,c);

        // Output
        string out = to_string(output);
        glRasterPos2f(x+25,y-10);
        for(char c:out)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12,c);
    }
};

// ================= INPUT =================
class InputGate : public Gate {
    int value = 0;
public:
    int compute(){ return value; }
    string getType(){ return "IN"; }
    void toggle(){ value=!value; }
    void draw(){ drawBox(0.2,0.4,1,value?"1":"0",false,value); }
};

// ================= OUTPUT =================
class OutputGate : public Gate {
public:
    int compute();
    string getType(){ return "OUT"; }
    void draw(){ drawBox(0.0,0.8,0.8,"OUT",false,compute()); }
};

// ================= GATES =================
class ANDGate : public Gate { public: int compute(); string getType(){ return "AND"; } void draw(){ drawBox(0.2,0.8,0.2,"AND",true,compute()); } };
class ORGate  : public Gate { public: int compute(); string getType(){ return "OR"; } void draw(){ drawBox(1.0,0.5,0.0,"OR",true,compute()); } };
class NOTGate : public Gate { public: int compute(); string getType(){ return "NOT"; } void draw(){ drawBox(0.9,0.2,0.2,"NOT",false,compute()); } };
class XORGate : public Gate { public: int compute(); string getType(){ return "XOR"; } void draw(){ drawBox(0.6,0.2,0.8,"XOR",true,compute()); } };
class NANDGate: public Gate { public: int compute(); string getType(){ return "NAND"; } void draw(){ drawBox(0.6,0.3,0.1,"NAND",true,compute()); } };
class NORGate : public Gate { public: int compute(); string getType(){ return "NOR"; } void draw(){ drawBox(0.9,0.9,0.2,"NOR",true,compute()); } };

// ================= GLOBAL =================
vector<Gate*> circuit;
vector<Wire> wires;
Gate* selected=nullptr;
Gate* connectFrom=nullptr;
bool dragging=false;

enum Tool {NONE,IN,AND,OR,NOT,XOR,NAND,NOR,OUT,CLR};
Tool currentTool = NONE;

// ================= UTILITY =================
int getInput(Gate* g,int port){
    for(auto &w:wires)
        if(w.to==g && w.inputPort==port)
            return w.from->compute();
    return 0;
}

// ================= COMPUTE =================
int ANDGate::compute(){ return getInput(this,1)&getInput(this,2); }
int ORGate::compute(){ return getInput(this,1)|getInput(this,2); }
int NOTGate::compute(){ return !getInput(this,1); }
int XORGate::compute(){ return getInput(this,1)^getInput(this,2); }
int NANDGate::compute(){ return !(getInput(this,1)&getInput(this,2)); }
int NORGate::compute(){ return !(getInput(this,1)|getInput(this,2)); }
int OutputGate::compute(){ return getInput(this,1); }

// ================= DRAW WIRES =================
void drawWires(){
    for(auto &w:wires){
        float x1=w.from->getX()+60;
        float y1=w.from->getY()+20;
        float x2=w.to->getX()-5;
        float y2=(w.inputPort==1)?w.to->getY()+30:w.to->getY()+10;

        if(w.from->compute()) glColor3f(0,1,0);
        else glColor3f(0.5,0.5,0.5);

        glBegin(GL_LINES);
        glVertex2f(x1,y1);
        glVertex2f(x2,y2);
        glEnd();
    }
}

// ================= TOOLBAR =================
void drawToolbar(){
    glColor3f(0.15,0.15,0.18);
    glRectf(0,560,900,600);

    string labels[]={"●IN","&AND","≥OR","!NOT","⊕XOR","!&NAND","!≥NOR","OUT","CLR"};

    for(int i=0;i<9;i++){
        float x1=10+i*90;
        float x2=80+i*90;

        if(i==8) glColor3f(0.8,0.2,0.2);
        else glColor3f(0.25,0.25,0.3);

        glRectf(x1,565,x2,595);

        glColor3f(1,1,1);
        glRasterPos2f(x1+15,580);
        for(char c:labels[i])
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12,c);
    }
}

// ================= SAVE =================
void saveCircuit(){
    ofstream f("circuit.txt");

    f<<circuit.size()<<endl;
    for(auto g:circuit)
        f<<g->getType()<<" "<<g->getX()<<" "<<g->getY()<<endl;

    f<<wires.size()<<endl;
    for(auto &w:wires){
        int fi=find(circuit.begin(),circuit.end(),w.from)-circuit.begin();
        int ti=find(circuit.begin(),circuit.end(),w.to)-circuit.begin();
        f<<fi<<" "<<ti<<" "<<w.inputPort<<endl;
    }

    cout<<"Saved\n";
}

// ================= LOAD =================
void clearAll(){
    for(auto g:circuit) delete g;
    circuit.clear();
    wires.clear();
}

void loadCircuit(){
    ifstream f("circuit.txt");
    if(!f) return;

    clearAll();

    int n; f>>n;
    for(int i=0;i<n;i++){
        string t; int x,y;
        f>>t>>x>>y;

        Gate* g=nullptr;
        if(t=="IN") g=new InputGate();
        else if(t=="AND") g=new ANDGate();
        else if(t=="OR") g=new ORGate();
        else if(t=="NOT") g=new NOTGate();
        else if(t=="XOR") g=new XORGate();
        else if(t=="NAND") g=new NANDGate();
        else if(t=="NOR") g=new NORGate();
        else if(t=="OUT") g=new OutputGate();

        if(g){ g->setPosition(x,y); circuit.push_back(g); }
    }

    int w; f>>w;
    for(int i=0;i<w;i++){
        int a,b,p;
        f>>a>>b>>p;
        wires.push_back({circuit[a],circuit[b],p});
    }

    cout<<"Loaded\n";
}

// ================= INPUT =================
void keyboard(unsigned char key,int,int){
    if(key=='s') saveCircuit();
    if(key=='l') loadCircuit();
}

// ================= DISPLAY =================
void display(){
    glClear(GL_COLOR_BUFFER_BIT);
    drawToolbar();
    drawWires();
    for(auto g:circuit) g->draw();
    glFlush();
}

// ================= MOUSE =================
void mouse(int button,int state,int x,int y){
    y=600-y;

    if(y>560){
        int i=x/90;
        if(i==8){ clearAll(); }
        else currentTool=(Tool)(i+1);
        return;
    }

    if(button==GLUT_LEFT_BUTTON && state==GLUT_DOWN){
        if(currentTool!=NONE){
            Gate* g=nullptr;
            if(currentTool==IN) g=new InputGate();
            if(currentTool==AND) g=new ANDGate();
            if(currentTool==OR) g=new ORGate();
            if(currentTool==NOT) g=new NOTGate();
            if(currentTool==XOR) g=new XORGate();
            if(currentTool==NAND) g=new NANDGate();
            if(currentTool==NOR) g=new NORGate();
            if(currentTool==OUT) g=new OutputGate();

            if(g){ g->setPosition(x,y); circuit.push_back(g); }
            currentTool=NONE;
            return;
        }

        for(auto g:circuit){
            if(g->isClicked(x,y)){
                if(auto ig=dynamic_cast<InputGate*>(g)) ig->toggle();
                selected=g; dragging=true;
                break;
            }
        }
    }

    if(button==GLUT_LEFT_BUTTON && state==GLUT_UP){
        dragging=false;
        selected=nullptr;
    }

    if(button==GLUT_RIGHT_BUTTON && state==GLUT_DOWN){
        for(auto g:circuit){
            if(g->isClicked(x,y)){
                if(!connectFrom) connectFrom=g;
                else{
                    wires.push_back({connectFrom,g,1});
                    connectFrom=nullptr;
                }
                break;
            }
        }
    }

    glutPostRedisplay();
}

// ================= DRAG =================
void motion(int x,int y){
    y=600-y;
    if(dragging && selected){
        selected->move(x,y);
        glutPostRedisplay();
    }
}

// ================= INIT =================
void init(){
    glClearColor(1,1,1,1);
    gluOrtho2D(0,900,0,600);
}

// ================= MAIN =================
int main(int argc,char** argv){
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_SINGLE|GLUT_RGB);
    glutInitWindowSize(900,600);
    glutCreateWindow("Logic Simulator");

    init();

    glutDisplayFunc(display);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutKeyboardFunc(keyboard);

    glutMainLoop();
    return 0;
}