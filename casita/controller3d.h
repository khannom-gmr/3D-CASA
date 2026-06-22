#pragma once
#include <array>
#include "scene.h"
#include "camera.h"
#include "renderer3d.h"
#include "window.h"


// Controller3D
//
// Intermediario entre GLUT (Window) y la lógica (Scene + Camera).
// Responsabilidades:
//   - Recibir eventos crudos de Window y traducirlos en acciones
//   - Trackball: botón izquierdo del mouse + drag → orbitBy()
//   - Pan:       botón medio (o Shift + izquierdo) + drag → panBy()
//   - Zoom:      rueda del mouse → zoomBy()
//   - Teclado:   crear objetos, transformar, cámara, guardar/cargar

class Controller3D {
public:
    Controller3D(Scene &scene, Camera &camera, const char* title,
                 int width = 1200, int height = 700);
    void run(int argc, char **argv);

private:
    //  Callbacks internos
    void onFrame();
    void onResize(int w, int h);
    void onKey(unsigned char key, int x, int y);
    void onSpecialKey(int key, int x, int y);   // flechas del teclado
    void onMouse(int button, int state, int x, int y);
    void onMotion(int x, int y);                // drag
    void onPassiveMotion(int x, int y);         // hover (para toolbar)
    void onMouseWheel(int button, int state, int x, int y); // rueda = botón 3/4

    //  Acciones sobre la escena
    void addObjectAtCenter(ObjectType type);
    void applyTranslation(Vec3 delta);
    void applyRotation(Vec3 delta_deg);
    void applyScale(Vec3 factor);

    //  Estado del mouse para trackball
    int   last_mouse_x_   = 0;
    int   last_mouse_y_   = 0;
    bool  dragging_orbit_ = false;  // botón izquierdo
    bool  dragging_pan_   = false;  // botón medio o Shift+izq
    bool  shift_down_     = false;

    //  Hover sobre toolbar
    int hover_btn_ = -1;

    //  Tamaño de ventana
    int win_w_ = 1200;
    int win_h_ = 700;

    Scene      &scene_;
    Camera     &camera_;
    Window      window_;
    Renderer3D  renderer_;
};
