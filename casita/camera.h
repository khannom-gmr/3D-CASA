#pragma once
#include "object3d.h"


// Camera: dos modos combinados
//   1. Trackball (Punto 8): orbita alrededor de target_ con yaw/pitch/radius
//   2. Movimiento libre   (Punto 6): frontal, lateral, vertical, zoom
//
// gluLookAt()      → Punto 6
// gluPerspective() → Punto 7 (FOV, near, far modificables)
class Camera {
public:
    Camera();

    //  Aplicar al pipeline OpenGL
    void applyProjection(int vp_w, int vp_h) const;
    void applyView()                          const;

    //  Trackball (Punto 8)
    void orbitBy(float delta_yaw_deg, float delta_pitch_deg);
    void zoomBy(float delta);                // cambia el radio de órbita

    //  Movimiento libre (Punto 6)
    void moveFront(float delta);             // avanza/retrocede hacia donde mira
    void moveLateral(float delta);           // desplaza lateralmente (strafe)
    void moveVertical(float delta);          // sube/baja

    //  Pan del target (trackball + desplazamiento del punto de interés)
    void panBy(float dx, float dy);

    //  Proyección modificable (Punto 7)
    float fov()   const { return fov_; }
    float near_() const { return near__; }
    float far_()  const { return far__; }
    void  setFov(float f);
    void  setNear(float n);
    void  setFar(float f);

    //  Estado
    float radius() const { return radius_; }
    Vec3  target() const { return target_; }
    Vec3  position() const;
    void  reset();

private:
    float yaw_    =  30.f;
    float pitch_  =  25.f;
    float radius_ =   8.f;
    Vec3  target_ = Vec3(0,0,0);

    float fov_   =  45.f;
    float near__ =   0.1f;
    float far__  = 200.f;

    static constexpr float MIN_PITCH  = -89.f, MAX_PITCH  =  89.f;
    static constexpr float MIN_RADIUS =   0.5f, MAX_RADIUS = 100.f;
    static constexpr float MIN_FOV    =  10.f,  MAX_FOV    = 150.f;
    static constexpr float MIN_NEAR   =   0.01f,MAX_NEAR   =  10.f;
    static constexpr float MIN_FAR    =  20.f,  MAX_FAR    = 2000.f;

    // Vectores de orientación (recalculados cada vez que se necesitan)
    Vec3 forwardDir() const;   // dirección de cámara a target
    Vec3 rightDir()   const;   // vector derecha
    Vec3 upDir()      const;   // vector arriba real
};
