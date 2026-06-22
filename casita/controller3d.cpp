#include "controller3d.h"
#include <cstdlib>
#include <GL/glut.h>
#include <cmath>


// Constructor

Controller3D::Controller3D(Scene &scene, Camera &camera,
                           const char* title, int width, int height)
    : scene_(scene), camera_(camera),
      window_(width, height, title),
      win_w_(width), win_h_(height)
{
    window_.setFrameCallback(
        [this](){ onFrame(); });

    window_.setReshapeCallback(
        [this](int w, int h){ onResize(w, h); });

    window_.setKeyCallback(
        [this](unsigned char k, int x, int y){ onKey(k, x, y); });

    window_.setSpecialKeyCallback(
        [this](int k, int x, int y){ onSpecialKey(k, x, y); });

    window_.setMouseCallback(
        [this](int btn, int st, int x, int y){ onMouse(btn, st, x, y); });

    window_.setMotionCallback(
        [this](int x, int y){ onMotion(x, y); });

    window_.setPassiveMotionCallback(
        [this](int x, int y){ onPassiveMotion(x, y); });
}

void Controller3D::run(int argc, char **argv) {
    window_.run(argc, argv);
}


// onFrame

void Controller3D::onFrame() {
    renderer_.render(scene_, camera_, win_w_, win_h_, hover_btn_);
}


// onResize

void Controller3D::onResize(int w, int h) {
    win_w_ = w;
    win_h_ = (h == 0) ? 1 : h;
    glViewport(0, 0, win_w_, win_h_);
}

void Controller3D::onKey(unsigned char key, int /*x*/, int /*y*/) {

    const float T  = 0.15f;      // paso de traslación
    const float S_UP = 1.10f;    // factor escala agrandar
    const float S_DN = 1.0f/1.10f;
    const float CAM_PAN  = 0.25f;
    const float CAM_ZOOM = 0.5f;
    const float FOV_STEP = 2.0f;

    switch (key) {
    //  Salir
    case 27: std::exit(0);

    //  Crear objetos (Punto 2)
    case '1': addObjectAtCenter(ObjectType::Cube);     break;
    case '2': addObjectAtCenter(ObjectType::Sphere);   break;
    case '3': addObjectAtCenter(ObjectType::Torus);    break;
    case '4': addObjectAtCenter(ObjectType::Teapot);   break;
    case '5': addObjectAtCenter(ObjectType::Cone);     break;
    case '6': addObjectAtCenter(ObjectType::Cylinder); break;

    //  Selección (Punto 3)
    case '\t': scene_.selectNext(); break;   // TAB
    case  '`': scene_.selectPrev(); break;

    //  Traslación del objeto (Punto 4)
    case 'w': scene_.translateSelected(Vec3( 0,  0, -T)); break;
    case 's': scene_.translateSelected(Vec3( 0,  0,  T)); break;
    case 'a': scene_.translateSelected(Vec3(-T,  0,  0)); break;
    case 'd': scene_.translateSelected(Vec3( T,  0,  0)); break;
    case 'q': scene_.translateSelected(Vec3( 0,  T,  0)); break;
    case 'e': scene_.translateSelected(Vec3( 0, -T,  0)); break;

    //  Rotación eje Z del objeto (Punto 4, los ejes X/Y van en flechas)
    case ',': scene_.rotateSelected(Vec3(0, 0,  5.f)); break;
    case '.': scene_.rotateSelected(Vec3(0, 0, -5.f)); break;

    //  Escala uniforme (Punto 4)
    case 'z': scene_.scaleSelected(Vec3(S_UP, S_UP, S_UP)); break;
    case 'x': scene_.scaleSelected(Vec3(S_DN, S_DN, S_DN)); break;

    //  Cámara: movimiento frontal hacia el target (Punto 6)
    // "Frontal" = acercar/alejar el ojo al target (zoom por radio)
    case 'i': camera_.moveFront(CAM_PAN);    break;  // frontal avanzar   // avanzar (acercar)
    case 'k': camera_.moveFront(-CAM_PAN);   break;  // frontal retroceder   // retroceder (alejar)

    //  Cámara: movimiento lateral (Punto 6)
    case 'j': camera_.moveLateral(-CAM_PAN); break;  // lateral
    case 'l': camera_.moveLateral( CAM_PAN); break;  // lateral

    //  Cámara: movimiento vertical (Punto 6)
    case 'u': camera_.moveVertical( CAM_PAN); break;  // vertical
    case 'o': camera_.moveVertical(-CAM_PAN); break;  // vertical

    //  Zoom explícito (Punto 6)
    case '+': camera_.zoomBy(-CAM_ZOOM * 2.f);  break;
    case '-': camera_.zoomBy( CAM_ZOOM * 2.f);  break;

    //  Proyección: FOV (Punto 7)
    case 'f': camera_.setFov(camera_.fov() + FOV_STEP); break;
    case 'v': camera_.setFov(camera_.fov() - FOV_STEP); break;

    //  Proyección: near (Punto 7)
    case 'n': camera_.setNear(camera_.near_() * 1.2f); break;
    case 'm': camera_.setNear(camera_.near_() * 0.8f); break;

    //  Proyección: far (Punto 7)
    case '[': camera_.setFar(camera_.far_() * 1.1f); break;
    case ']': camera_.setFar(camera_.far_() * 0.9f); break;

    //  Reset cámara
    case 'r': camera_.reset(); break;

    //  Características adicionales
    case 127: // Delete
    case   8: scene_.deleteSelected();    break;  // Backspace
    case 'c': scene_.duplicateSelected(); break;  // Copy
    case 'p': scene_.toggleWireframe();   break;  // Poly mode

    //  Guardar / Cargar escena
    case 'g': scene_.saveToFile("escena.scene");   break;
    case 'h': scene_.loadFromFile("escena.scene"); break;

    default: break;
    }

    glutPostRedisplay();
}


// onSpecialKey — flechas del teclado → rotación del objeto (Punto 4)
//
//   Flecha arriba/abajo   → rotar eje X (inclinar hacia adelante/atrás)
//   Flecha izq/der        → rotar eje Y (girar horizontal)
//   PageUp/PageDown       → rotar eje Z (balanceo)
void Controller3D::onSpecialKey(int key, int /*x*/, int /*y*/) {
    const float R = 5.f;   // grados por tecla
    switch (key) {
        case GLUT_KEY_UP:        scene_.rotateSelected(Vec3( R, 0, 0)); break;
        case GLUT_KEY_DOWN:      scene_.rotateSelected(Vec3(-R, 0, 0)); break;
        case GLUT_KEY_LEFT:      scene_.rotateSelected(Vec3(0, -R, 0)); break;
        case GLUT_KEY_RIGHT:     scene_.rotateSelected(Vec3(0,  R, 0)); break;
        case GLUT_KEY_PAGE_UP:   scene_.rotateSelected(Vec3(0, 0,  R)); break;
        case GLUT_KEY_PAGE_DOWN: scene_.rotateSelected(Vec3(0, 0, -R)); break;
        default: break;
    }
    glutPostRedisplay();
}


// onMouse — botones del mouse
//
// Botón izquierdo + drag           → trackball (orbitar cámara) (P8)
// Botón medio    + drag            → pan de cámara              (P6)
// Shift + botón izquierdo + drag   → pan de cámara              (P6)
// Rueda arriba (btn 3)             → zoom acercar               (P8)
// Rueda abajo  (btn 4)             → zoom alejar                (P8)
// Click en toolbar                 → agregar objeto             (P2)

void Controller3D::onMouse(int button, int state, int x, int y) {

    //  Rueda del mouse → zoom (Punto 8)
    if (button == 3 && state == GLUT_DOWN) {
        camera_.zoomBy(-0.4f);
        glutPostRedisplay();
        return;
    }
    if (button == 4 && state == GLUT_DOWN) {
        camera_.zoomBy( 0.4f);
        glutPostRedisplay();
        return;
    }

    //  Click en toolbar → agregar objeto (Punto 2)
    int tb = Renderer3D::hitToolbar(x, y);
    if (tb >= 0 && state == GLUT_DOWN) {
        static const ObjectType map[] = {
            ObjectType::Cube,   ObjectType::Sphere, ObjectType::Torus,
            ObjectType::Teapot, ObjectType::Cone,   ObjectType::Cylinder
        };
        if (tb < 6) addObjectAtCenter(map[tb]);
        glutPostRedisplay();
        return;
    }

    //  Solo procesar drags dentro del viewport 3D
    if (!Renderer3D::inViewport(x, y, win_w_, win_h_)) return;

    last_mouse_x_ = x;
    last_mouse_y_ = y;

    // Detectar modificadores
    int mods = glutGetModifiers();
    shift_down_ = (mods & GLUT_ACTIVE_SHIFT) != 0;

    if (button == GLUT_LEFT_BUTTON) {
        bool pressed = (state == GLUT_DOWN);
        if (pressed && shift_down_) {
            dragging_pan_   = true;
            dragging_orbit_ = false;
        } else if (pressed) {
            dragging_orbit_ = true;
            dragging_pan_   = false;
        } else {
            dragging_orbit_ = false;
            dragging_pan_   = false;
        }
    }

    if (button == GLUT_MIDDLE_BUTTON) {
        dragging_pan_   = (state == GLUT_DOWN);
        dragging_orbit_ = false;
    }

    glutPostRedisplay();
}

// onMotion — arrastre del mouse (Punto 8: trackball)
void Controller3D::onMotion(int x, int y) {
    float dx = static_cast<float>(x - last_mouse_x_);
    float dy = static_cast<float>(y - last_mouse_y_);
    last_mouse_x_ = x;
    last_mouse_y_ = y;

    if (dragging_orbit_) {
        // 0.3 grados por pixel — sensibilidad moderada
        camera_.orbitBy( dx * 0.3f, -dy * 0.3f);
    }

    if (dragging_pan_) {
        // Factor pequeño para movimiento suave
        camera_.panBy( dx * 0.008f, -dy * 0.008f);
    }

    glutPostRedisplay();
}

// onPassiveMotion — hover sobre toolbar para resaltar botones
void Controller3D::onPassiveMotion(int x, int y) {
    int prev = hover_btn_;
    hover_btn_ = Renderer3D::hitToolbar(x, y);
    if (hover_btn_ != prev) glutPostRedisplay();
}

// addObjectAtCenter
void Controller3D::addObjectAtCenter(ObjectType type) {
    // Distribuye los objetos en espiral para que no se solapan
    int n = scene_.objectCount();
    float angle  = n * 1.2f;                      // ángulo en radianes
    float radius = 0.8f + (n / 6) * 1.2f;        // radio crece cada 6 objs
    Vec3 pos(
        std::cos(angle) * radius,
        0.f,
        std::sin(angle) * radius
    );
    scene_.addObject(type, pos);
    scene_.selectIndex(scene_.objectCount() - 1);
}
