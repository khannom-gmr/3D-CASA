#include "camera.h"
#include <cmath>
#include <algorithm>
#include <GL/glut.h>

static constexpr float PI     = 3.14159265f;
static constexpr float DEG2RAD = PI / 180.f;

Camera::Camera() {}

// position: coordenadas cartesianas de la cámara
Vec3 Camera::position() const {
    float yr = yaw_   * DEG2RAD;
    float pr = pitch_ * DEG2RAD;
    return Vec3(
        target_.x + radius_ * std::cos(pr) * std::sin(yr),
        target_.y + radius_ * std::sin(pr),
        target_.z + radius_ * std::cos(pr) * std::cos(yr)
    );
}

// Vectores de orientación de la cámara
Vec3 Camera::forwardDir() const {
    return (target_ - position()).normalized();
}
Vec3 Camera::rightDir() const {
    Vec3 fwd = forwardDir();
    Vec3 wup(0,1,0);
    return Vec3(
        fwd.y*wup.z - fwd.z*wup.y,
        fwd.z*wup.x - fwd.x*wup.z,
        fwd.x*wup.y - fwd.y*wup.x
    ).normalized();
}
Vec3 Camera::upDir() const {
    Vec3 r = rightDir(), fwd = forwardDir();
    return Vec3(
        r.y*fwd.z - r.z*fwd.y,
        r.z*fwd.x - r.x*fwd.z,
        r.x*fwd.y - r.y*fwd.x
    );
}

// applyProjection: gluPerspective (Punto 7)
void Camera::applyProjection(int vp_w, int vp_h) const {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = (vp_h > 0) ? (float)vp_w / vp_h : 1.f;
    gluPerspective(fov_, aspect, near__, far__);
    glMatrixMode(GL_MODELVIEW);
}

// applyView: gluLookAt (Punto 6)
void Camera::applyView() const {
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    Vec3 eye = position();
    Vec3 up  = (std::fabs(pitch_) > 85.f)
        ? Vec3(0, 0, (pitch_ > 0) ? -1.f : 1.f)
        : Vec3(0, 1, 0);
    gluLookAt(eye.x, eye.y, eye.z,
              target_.x, target_.y, target_.z,
              up.x, up.y, up.z);
}

// orbitBy: trackball (Punto 8)
void Camera::orbitBy(float dyaw, float dpitch) {
    yaw_   += dyaw;
    pitch_ += dpitch;
    while (yaw_ >= 360.f) yaw_ -= 360.f;
    while (yaw_ <    0.f) yaw_ += 360.f;
    pitch_ = std::max(MIN_PITCH, std::min(MAX_PITCH, pitch_));
}

// zoomBy: cambia el radio de órbita (Punto 8: acercarse/alejarse)
void Camera::zoomBy(float delta) {
    radius_ += delta;
    radius_ = std::max(MIN_RADIUS, std::min(MAX_RADIUS, radius_));
}

// moveFront: mueve la cámara Y el target hacia donde apunta (Punto 6)
// Diferencia con zoom: todo el sistema se traslada, no cambia el radio.
void Camera::moveFront(float delta) {
    Vec3 fwd = forwardDir();
    target_ = target_ + fwd * delta;
    // No cambia radius_, solo mueve el punto de interés en el mundo
}

// moveLateral: strafe izquierda/derecha (Punto 6)
void Camera::moveLateral(float delta) {
    Vec3 right = rightDir();
    target_ = target_ + right * delta;
}

// moveVertical: sube/baja (Punto 6)
void Camera::moveVertical(float delta) {
    // Siempre en el eje Y del mundo para movimiento vertical claro
    target_.y += delta;
}


// panBy: desplaza target lateralmente (usado en Shift+drag)
void Camera::panBy(float dx, float dy) {
    target_ = target_ + rightDir() * (-dx) + upDir() * dy;
}

// Setters con límites (Punto 7)
void Camera::setFov(float f) {
    fov_ = std::max(MIN_FOV, std::min(MAX_FOV, f));
}
void Camera::setNear(float n) {
    near__ = std::max(MIN_NEAR, std::min(MAX_NEAR, n));
}
void Camera::setFar(float f) {
    far__ = std::max(MIN_FAR, std::min(MAX_FAR, f));
}

void Camera::reset() {
    yaw_=30.f; pitch_=25.f; radius_=8.f;
    target_=Vec3(0,0,0);
    fov_=45.f; near__=0.1f; far__=200.f;
}
