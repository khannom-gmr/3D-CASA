#include "renderer3d.h"
#include <cmath>
#include <sstream>
#include <iomanip>
#include <string>
#include <GL/glut.h>
#include <GL/glu.h>


// ============================================================
// Helpers 2D (UI) — siguen usando glColor3f porque la
// iluminación está DESACTIVADA en ese contexto.
// ============================================================
static void fillRect(float x,float y,float w,float h,float r,float g,float b){
    glColor3f(r,g,b); glBegin(GL_QUADS);
    glVertex2f(x,y); glVertex2f(x+w,y);
    glVertex2f(x+w,y+h); glVertex2f(x,y+h); glEnd();
}
static void strokeRect(float x,float y,float w,float h,float r,float g,float b,float lw=1.f){
    glColor3f(r,g,b); glLineWidth(lw); glBegin(GL_LINE_LOOP);
    glVertex2f(x,y); glVertex2f(x+w,y);
    glVertex2f(x+w,y+h); glVertex2f(x,y+h); glEnd(); glLineWidth(1.f);
}
static void txt8(float x,float y,const std::string &t,float r,float g,float b){
    glColor3f(r,g,b); glRasterPos2f(x,y);
    for(char c:t) glutBitmapCharacter(GLUT_BITMAP_8_BY_13,c);
}
static void txt9(float x,float y,const std::string &t,float r,float g,float b){
    glColor3f(r,g,b); glRasterPos2f(x,y);
    for(char c:t) glutBitmapCharacter(GLUT_BITMAP_9_BY_15,c);
}
static std::string ff(float v,int p=2){
    std::ostringstream s; s<<std::fixed<<std::setprecision(p)<<v; return s.str();
}
static std::string fv(Vec3 v){
    return "("+ff(v.x)+","+ff(v.y)+","+ff(v.z)+")";
}

// Layout & toolbar hit-test
static const int BTN_H       = 46;
static const int BTN_TOP_OFF = Layout3D::MENUBAR_H + 10;
static const int N_BTNS      = 6;

int Renderer3D::hitToolbar(int wx, int wy){
    if(wx<0||wx>=Layout3D::TOOLBAR_W) return -1;
    int rel=wy-BTN_TOP_OFF; if(rel<0) return -1;
    int idx=rel/BTN_H; return (idx>=N_BTNS)?-1:idx;
}
bool Renderer3D::inViewport(int wx,int wy,int ww,int wh){
    int vx=Layout3D::TOOLBAR_W, vy=Layout3D::MENUBAR_H;
    int vw=ww-Layout3D::TOOLBAR_W-Layout3D::PANEL_W;
    int vh=wh-Layout3D::MENUBAR_H-Layout3D::STATUSBAR_H;
    return wx>=vx&&wx<vx+vw&&wy>=vy&&wy<vy+vh;
}

// UI 2D begin/end
void Renderer3D::beginUI(int ww,int wh) const {
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    gluOrtho2D(0,ww,0,wh);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
}
void Renderer3D::endUI() const {
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);  glPopMatrix();
    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
}

// ============================================================
// setupLighting
// ============================================================
// Configura la luz GL_LIGHT0 y activa la iluminación.
// IMPORTANTE: NO se activa GL_COLOR_MATERIAL aquí porque el
// render de objetos usa glMaterialfv() directamente mediante
// applyMaterial(). GL_COLOR_MATERIAL se activa solo en la UI 2D
// y en drawWireframe() (donde la iluminación está desactivada).
// ============================================================
void Renderer3D::setupLighting() const {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_NORMALIZE);

    // Desactivar GL_COLOR_MATERIAL para que los materiales de
    // applyMaterial() no sean sobreescritos por glColor().
    glDisable(GL_COLOR_MATERIAL);

    // Luz ambiental global (suave)
    float global_amb[] = {0.12f, 0.12f, 0.14f, 1.f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, global_amb);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);   // ilumina ambas caras

    // Componentes de GL_LIGHT0 (luz solar suave desde arriba-derecha)
    float amb[4]  = {0.00f, 0.00f, 0.00f, 1.f};  // la luz no aporta ambiente
    float dif[4]  = {0.92f, 0.88f, 0.82f, 1.f};  // blanco cálido
    float spc[4]  = {0.65f, 0.62f, 0.58f, 1.f};  // especular cálido
    float pos[4]  = {5.f,  10.f,   8.f,   0.f};  // dirección (w=0 → infinita)

    glLightfv(GL_LIGHT0, GL_AMBIENT,  amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  dif);
    glLightfv(GL_LIGHT0, GL_SPECULAR, spc);
    glLightfv(GL_LIGHT0, GL_POSITION, pos);
}

// Grilla en Y=0 (glColor OK — iluminación desactivada dentro)
void Renderer3D::drawGrid() const {
    glDisable(GL_LIGHTING);
    const int N=12; const float S=1.f;
    glLineWidth(1.f); glBegin(GL_LINES);
    for(int i=-N;i<=N;++i){
        float t=i*S;
        glColor3f(i==0?0.8f:0.25f, 0.2f, i==0?0.2f:0.25f);
        glVertex3f(t,0,-N*S); glVertex3f(t,0,N*S);
        glColor3f(0.25f, 0.2f, i==0?0.8f:0.25f);
        glVertex3f(-N*S,0,t); glVertex3f(N*S,0,t);
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

// Gizmo de ejes en el origen (glColor OK — iluminación desactivada)
void Renderer3D::drawWorldGizmo() const {
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glLineWidth(3.f);

    glColor3f(0.95f,0.2f,0.2f);
    glBegin(GL_LINES); glVertex3f(0,0,0); glVertex3f(1.5f,0,0); glEnd();
    glColor3f(0.2f,0.95f,0.2f);
    glBegin(GL_LINES); glVertex3f(0,0,0); glVertex3f(0,1.5f,0); glEnd();
    glColor3f(0.2f,0.4f,0.95f);
    glBegin(GL_LINES); glVertex3f(0,0,0); glVertex3f(0,0,1.5f); glEnd();

    glColor3f(0.95f,0.2f,0.2f);
    glPushMatrix(); glTranslatef(1.5f,0,0); glRotatef(90,0,1,0);
    glutSolidCone(0.06,0.2,8,1); glPopMatrix();
    glColor3f(0.2f,0.95f,0.2f);
    glPushMatrix(); glTranslatef(0,1.5f,0); glRotatef(-90,1,0,0);
    glutSolidCone(0.06,0.2,8,1); glPopMatrix();
    glColor3f(0.2f,0.4f,0.95f);
    glPushMatrix(); glTranslatef(0,0,1.5f);
    glutSolidCone(0.06,0.2,8,1); glPopMatrix();

    glLineWidth(1.f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

// Gizmo de orientación en la esquina (glColor OK — sin iluminación)
void Renderer3D::drawCornerGizmo(const Camera &camera,
    int vx, int vy, int /*vw*/, int /*vh*/) const {
    const int SZ = Layout3D::GIZMO_SIZE;
    glViewport(vx+4, vy+4, SZ, SZ);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(50.f,1.f,0.1f,20.f);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    Vec3 eye=camera.position(), tgt=camera.target();
    Vec3 dir=(tgt-eye).normalized();
    gluLookAt(-dir.x*4,-dir.y*4,-dir.z*4, 0,0,0, 0,1,0);
    glDisable(GL_LIGHTING);
    glLineWidth(2.f);

    struct Ax{ float dx,dy,dz,r,g,b; char l; };
    Ax axes[]={
        {1.2f,0,0, 0.95f,0.2f,0.2f, 'X'},
        {0,1.2f,0, 0.2f,0.95f,0.2f, 'Y'},
        {0,0,1.2f, 0.2f,0.4f,0.95f, 'Z'}
    };
    for(auto &a:axes){
        glColor3f(a.r,a.g,a.b);
        glBegin(GL_LINES); glVertex3f(0,0,0); glVertex3f(a.dx,a.dy,a.dz); glEnd();
        glRasterPos3f(a.dx*1.2f,a.dy*1.2f,a.dz*1.2f);
        glutBitmapCharacter(GLUT_BITMAP_8_BY_13,a.l);
    }
    glLineWidth(1.f);
    glEnable(GL_LIGHTING);
}

// Escena 3D principal
void Renderer3D::draw3DScene(const Scene &scene, const Camera &camera,
    int vx, int vy, int vw, int vh) const {
    glViewport(vx,vy,vw,vh);
    camera.applyProjection(vw,vh);
    camera.applyView();
    glClearColor(0.10f,0.10f,0.13f,1.f);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    setupLighting();
    drawGrid();
    drawWorldGizmo();

    if(scene.wireframeMode())
        glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);

    for(const auto &obj : scene.objects())
        obj->draw();

    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    drawCornerGizmo(camera,vx,vy,vw,vh);
}

// Menubar
void Renderer3D::drawMenuBar(int ww,int wh) const {
    float y=wh-Layout3D::MENUBAR_H;
    fillRect(0,y,ww,Layout3D::MENUBAR_H,0.15f,0.15f,0.18f);
    glColor3f(0.32f,0.32f,0.38f); glBegin(GL_LINES);
    glVertex2f(0,y); glVertex2f(ww,y); glEnd();
    fillRect(4,y+4,48,24,0.1f,0.45f,0.8f);
    strokeRect(4,y+4,48,24,0.3f,0.65f,1.f);
    txt8(8,y+10,"OpenGL",1,1,1);
    const char* menus[]={"Inicio","Guardar[G]","Cargar[H]","Ver"};
    float mx=62.f;
    for(auto m:menus){
        fillRect(mx,y+4,70,24,0.22f,0.22f,0.27f);
        strokeRect(mx,y+4,70,24,0.38f,0.38f,0.44f);
        txt8(mx+4,y+10,m,0.88f,0.88f,0.88f); mx+=76.f;
    }
    txt9(ww/2.f-110,y+9,"Editor Grafico 3D - OpenGL",0.7f,0.8f,1.f);
}

// Toolbar de primitivas
void Renderer3D::drawToolbar(int wh, int hover_btn) const {
    int th=wh-Layout3D::MENUBAR_H-Layout3D::STATUSBAR_H;
    fillRect(0,Layout3D::STATUSBAR_H,Layout3D::TOOLBAR_W,th,0.18f,0.18f,0.22f);
    glColor3f(0.32f,0.32f,0.38f); glBegin(GL_LINES);
    glVertex2f(Layout3D::TOOLBAR_W-0.5f,Layout3D::STATUSBAR_H);
    glVertex2f(Layout3D::TOOLBAR_W-0.5f,wh-Layout3D::MENUBAR_H); glEnd();

    struct B{ const char* lbl; float r,g,b; const char* key; };
    static const B btns[N_BTNS]={
        {"Cubo", 0.4f,0.6f,1.f,"[1]"},{"Esf.", 0.4f,1.f,0.6f,"[2]"},
        {"Toro", 1.f,0.6f,0.2f,"[3]"},{"Tet.", 0.9f,0.4f,0.4f,"[4]"},
        {"Cono", 0.8f,0.8f,0.3f,"[5]"},{"Cil.", 0.7f,0.4f,1.f,"[6]"}
    };
    for(int i=0;i<N_BTNS;++i){
        float by=wh-BTN_TOP_OFF-(i+1)*BTN_H;
        bool hov=(hover_btn==i);
        float bg=hov?0.32f:0.24f;
        fillRect(3,by+2,Layout3D::TOOLBAR_W-6,BTN_H-4,bg,bg,bg+0.04f);
        fillRect(6,by+BTN_H/2-5,10,10,btns[i].r,btns[i].g,btns[i].b);
        txt8(5,by+BTN_H-14,btns[i].lbl,0.85f,0.85f,0.9f);
        txt8(5,by+4,btns[i].key,0.5f,0.5f,0.62f);
        strokeRect(3,by+2,Layout3D::TOOLBAR_W-6,BTN_H-4,
            hov?0.5f:0.35f, hov?0.7f:0.35f, hov?1.f:0.42f, hov?1.5f:1.f);
    }
}

// Panel de propiedades
void Renderer3D::drawPropertiesPanel(const Scene &scene,
    const Camera &camera, int ww, int wh) const {

    float px=ww-Layout3D::PANEL_W, py=Layout3D::STATUSBAR_H;
    float ph=wh-Layout3D::MENUBAR_H-Layout3D::STATUSBAR_H;
    fillRect(px,py,Layout3D::PANEL_W,ph,0.14f,0.14f,0.17f);
    glColor3f(0.3f,0.3f,0.38f); glBegin(GL_LINES);
    glVertex2f(px,py); glVertex2f(px,py+ph); glEnd();

    float lx=px+8.f, y=py+ph-22.f;
    const float dy=14.f, dy2=13.f;

    fillRect(px,y,Layout3D::PANEL_W,22,0.18f,0.18f,0.22f);
    txt9(lx,y+4,"PROPIEDADES",1.f,0.85f,0.3f);
    glColor3f(0.3f,0.3f,0.38f); glBegin(GL_LINES);
    glVertex2f(px,y); glVertex2f(px+Layout3D::PANEL_W,y); glEnd();
    y-=4.f;

    const Object3D* obj=scene.selectedObject();
    if(obj){
        y-=dy;
        txt9(lx,y,obj->name(),0.4f,0.85f,1.f); y-=dy;
        txt8(lx,y,"ID: "+std::to_string(obj->id())+"  Tipo: "+typeName(obj->type()),
             0.6f,0.6f,0.68f); y-=dy;

        glColor3f(0.28f,0.28f,0.34f); glBegin(GL_LINES);
        glVertex2f(px+4,y+dy-2); glVertex2f(px+Layout3D::PANEL_W-4,y+dy-2); glEnd();

        txt8(lx,y,"Posicion:",0.7f,0.7f,0.75f); y-=dy2;
        txt8(lx+6,y,"X: "+ff(obj->position().x),0.95f,0.4f,0.4f); y-=dy2;
        txt8(lx+6,y,"Y: "+ff(obj->position().y),0.4f,0.95f,0.4f); y-=dy2;
        txt8(lx+6,y,"Z: "+ff(obj->position().z),0.4f,0.6f,0.95f); y-=dy;

        txt8(lx,y,"Rotacion (grados):",0.7f,0.7f,0.75f); y-=dy2;
        txt8(lx+6,y,"X: "+ff(obj->rotation().x),0.95f,0.4f,0.4f); y-=dy2;
        txt8(lx+6,y,"Y: "+ff(obj->rotation().y),0.4f,0.95f,0.4f); y-=dy2;
        txt8(lx+6,y,"Z: "+ff(obj->rotation().z),0.4f,0.6f,0.95f); y-=dy;

        txt8(lx,y,"Escala:",0.7f,0.7f,0.75f); y-=dy2;
        txt8(lx+6,y,"X: "+ff(obj->scale().x),0.95f,0.4f,0.4f); y-=dy2;
        txt8(lx+6,y,"Y: "+ff(obj->scale().y),0.4f,0.95f,0.4f); y-=dy2;
        txt8(lx+6,y,"Z: "+ff(obj->scale().z),0.4f,0.6f,0.95f); y-=dy;

        Color3 c=obj->color();
        txt8(lx,y,"Color (UI):",0.7f,0.7f,0.75f); y-=dy2;
        fillRect(lx+4,y,22,11,c.r,c.g,c.b);
        strokeRect(lx+4,y,22,11,0.5f,0.5f,0.5f);
        txt8(lx+30,y,ff(c.r,1)+" "+ff(c.g,1)+" "+ff(c.b,1),0.8f,0.8f,0.8f);
        y-=dy;
    } else {
        y-=dy; txt8(lx,y,"Sin seleccion",0.5f,0.5f,0.55f); y-=dy;
    }

    y-=4.f;
    glColor3f(0.28f,0.28f,0.34f); glBegin(GL_LINES);
    glVertex2f(px+4,y); glVertex2f(px+Layout3D::PANEL_W-4,y); glEnd();
    y-=4.f;
    txt9(lx,y,"CAMARA",1.f,0.85f,0.3f); y-=dy;
    txt8(lx,y,"FOV: "+ff(camera.fov(),1)+" grados",0.6f,0.8f,0.6f); y-=dy2;
    txt8(lx,y,"Near: "+ff(camera.near_(),3)+"  Far: "+ff(camera.far_(),1),0.6f,0.8f,0.6f); y-=dy2;
    txt8(lx,y,"Radio: "+ff(camera.radius(),2),0.6f,0.8f,0.6f); y-=dy;

    y-=4.f;
    glColor3f(0.28f,0.28f,0.34f); glBegin(GL_LINES);
    glVertex2f(px+4,y); glVertex2f(px+Layout3D::PANEL_W-4,y); glEnd();
    y-=4.f;
    txt9(lx,y,"ESCENA ("+std::to_string(scene.objectCount())+" objs)",
         1.f,0.85f,0.3f); y-=dy;

    const float ih=24.f;
    for(int i=0;i<scene.objectCount()&&y>py+4;++i){
        const Object3D* o=scene.objects()[i].get();
        bool sel=(i==scene.selectedIndex());
        float ib=y-ih+2;
        if(sel){ fillRect(px+3,ib,Layout3D::PANEL_W-6,ih-2,0.22f,0.32f,0.5f);
                 strokeRect(px+3,ib,Layout3D::PANEL_W-6,ih-2,0.4f,0.65f,1.f,1.5f);}
        else    { fillRect(px+3,ib,Layout3D::PANEL_W-6,ih-2,0.17f,0.17f,0.20f);}
        Color3 co=o->color();
        fillRect(px+6,ib+ih/2-5,10,10,co.r,co.g,co.b);
        float tc=sel?1.f:0.82f;
        txt8(px+20,ib+ih-10,o->name(),tc,tc,sel?0.4f:tc);
        txt8(px+20,ib+3,fv(o->position()),0.48f,0.48f,0.55f);
        y-=ih;
    }

    y-=4.f;
    glColor3f(0.28f,0.28f,0.34f); glBegin(GL_LINES);
    glVertex2f(px+4,y); glVertex2f(px+Layout3D::PANEL_W-4,y); glEnd();
    y-=4.f;
    txt9(lx,y,"CONTROLES",0.7f,0.7f,0.75f); y-=dy;

    const char* ctrl[]={
        "1-6: Agregar objeto",
        "TAB / `: Seleccionar",
        "WASD/QE: Trasladar obj",
        "Flechas: Rotar X/Y obj",
        "PgUp/Dn: Rotar Z obj",
        "Z/X: Escala obj",
        "C: Duplicar  Del: Borrar",
        "P: Wireframe/Solido",
        "─── CAMARA ───",
        "I/K: Mov. frontal",
        "J/L: Mov. lateral",
        "U/O: Mov. vertical",
        "+/-: Zoom",
        "F/V: FOV +/-",
        "N/M: Near +/-  [/]: Far",
        "Drag izq: Trackball",
        "Rueda: Zoom",
        "R: Reset camara",
        "G: Guardar  H: Cargar",
    };
    for(auto c:ctrl){
        if(y<py+2) break;
        bool header=(c[0]=='\xe2'||std::string(c).substr(0,3)=="───");
        if(header) txt8(lx,y,c,0.6f,0.8f,0.6f);
        else       txt8(lx,y,c,0.5f,0.5f,0.57f);
        y-=dy2;
    }
}

// Barra de estado
void Renderer3D::drawStatusBar(const Scene &scene,
    const Camera &camera, int ww) const {
    fillRect(0,0,ww,Layout3D::STATUSBAR_H,0.15f,0.15f,0.18f);
    glColor3f(0.3f,0.3f,0.38f); glBegin(GL_LINES);
    glVertex2f(0,Layout3D::STATUSBAR_H-0.5f);
    glVertex2f(ww,Layout3D::STATUSBAR_H-0.5f); glEnd();

    const Object3D* obj=scene.selectedObject();
    std::string sel=obj ? ("Sel: "+obj->name()
        +"  Pos:"+fv(obj->position())) : "Sin seleccion";
    txt8(8,8,sel,1.f,1.f,0.3f);

    std::string cam="FOV:"+ff(camera.fov(),0)
        +"° Near:"+ff(camera.near_(),2)+" Far:"+ff(camera.far_(),0)
        +" Radio:"+ff(camera.radius(),1);
    txt8(ww/2.f-120,8,cam,0.55f,0.55f,0.62f);

    std::string mode=scene.wireframeMode()?"[WIREFRAME]":"[SOLIDO]";
    txt8(ww-90.f,8,mode,0.3f,0.9f,0.3f);
}

// Render principal
void Renderer3D::render(const Scene &scene, const Camera &camera,
    int ww, int wh, int hover_btn) const {
    glClearColor(0.10f,0.10f,0.13f,1.f);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    int vx=Layout3D::TOOLBAR_W, vy=Layout3D::STATUSBAR_H;
    int vw=ww-Layout3D::TOOLBAR_W-Layout3D::PANEL_W;
    int vh=wh-Layout3D::MENUBAR_H-Layout3D::STATUSBAR_H;

    draw3DScene(scene,camera,vx,vy,vw,vh);

    // Activar GL_COLOR_MATERIAL antes de entrar a la UI 2D para que
    // los glColor3f() de los helpers 2D funcionen correctamente.
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    glViewport(0,0,ww,wh);
    beginUI(ww,wh);
    drawMenuBar(ww,wh);
    drawToolbar(wh,hover_btn);
    drawPropertiesPanel(scene,camera,ww,wh);
    drawStatusBar(scene,camera,ww);
    endUI();
}
