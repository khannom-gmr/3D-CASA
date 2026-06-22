#pragma once
#include "scene.h"
#include "camera.h"

struct Layout3D {
    static const int TOOLBAR_W   = 52;
    static const int MENUBAR_H   = 32;
    static const int STATUSBAR_H = 28;
    static const int PANEL_W     = 250;
    static const int GIZMO_SIZE  = 80;
};

class Renderer3D {
public:
    void render(const Scene &scene, const Camera &camera,
                int win_w, int win_h, int hover_btn) const;

    static int  hitToolbar(int wx, int wy);
    static bool inViewport(int wx, int wy, int win_w, int win_h);

private:
    void draw3DScene(const Scene &scene, const Camera &camera,
                     int vx, int vy, int vw, int vh) const;
    void drawWorldGizmo() const;                         // Punto 5: gizmo en origen
    void drawCornerGizmo(const Camera &camera,
                         int vx, int vy, int vw, int vh) const;
    void drawGrid() const;
    void setupLighting() const;

    void beginUI(int ww, int wh) const;
    void endUI() const;
    void drawMenuBar(int ww, int wh) const;
    void drawToolbar(int wh, int hover_btn) const;
    void drawPropertiesPanel(const Scene &scene,
                             const Camera &camera,
                             int ww, int wh) const;
    void drawStatusBar(const Scene &scene, const Camera &camera,
                       int ww) const;
};
