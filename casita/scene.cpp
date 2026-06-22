#include "scene.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>

// ============================================================
// Constructor: construye una escena con
//   - un terreno 40x40 (plano verde)
//   - una casa (paredes rojas + techo a dos aguas: frontones
//     triangulares rojos + faldones plomos)
//   - un árbol (tronco marrón + copa verde) cerca de la casa
// ============================================================

namespace {
    // Dimensiones de la casa
    constexpr float HOUSE_W = 3.0f;   // ancho  (eje X)
    constexpr float HOUSE_D = 3.0f;   // profundidad (eje Z)
    constexpr float WALL_H  = 2.5f;   // alto de las paredes
    constexpr float ROOF_H  = 1.2f;   // altura del frontón sobre la pared

    // Centro de la casa (sobre el terreno, en Y=0)
    constexpr float HOUSE_CX = -4.f;
    constexpr float HOUSE_CZ =  2.f;
}

Scene::Scene() {
    // ------------------------------------------------------
    // 1) TERRENO: plano 40x40, verde, centrado en el origen
    // ------------------------------------------------------
    addObject(ObjectType::Plane, Vec3(0.f, 0.f, 0.f));
    {
        Object3D* terrain = objects_.back().get();
        terrain->setScale(Vec3(40.f, 1.f, 40.f));
        terrain->setColor(Color3(0.20f, 0.55f, 0.20f)); // verde
    }

    // ------------------------------------------------------
    // 2) CASA (apoyada sobre el terreno, base en Y=0)
    // ------------------------------------------------------
    const Color3 wallColor = Color3(0.75f, 0.15f, 0.15f); // rojo
    const Color3 roofColor = Color3(0.55f, 0.55f, 0.58f); // plomo

    const float halfW = HOUSE_W * 0.5f;
    const float halfD = HOUSE_D * 0.5f;
    const float wallCY = WALL_H * 0.5f; // centro vertical de la pared

    // --- 2.1) Cuatro paredes (rojas) ---
    // Pared frontal  (mira hacia +Z)
    addObject(ObjectType::Wall, Vec3(HOUSE_CX, wallCY, HOUSE_CZ + halfD));
    objects_.back()->setScale(Vec3(HOUSE_W, WALL_H, 1.f));
    objects_.back()->setColor(wallColor);

    // Pared posterior (mira hacia -Z) — rotada 180° en Y
    addObject(ObjectType::Wall, Vec3(HOUSE_CX, wallCY, HOUSE_CZ - halfD));
    objects_.back()->setScale(Vec3(HOUSE_W, WALL_H, 1.f));
    objects_.back()->setRotation(Vec3(0.f, 180.f, 0.f));
    objects_.back()->setColor(wallColor);

    // Pared lateral derecha (+X) — rotada 90° en Y para quedar en plano YZ
    addObject(ObjectType::Wall, Vec3(HOUSE_CX + halfW, wallCY, HOUSE_CZ));
    objects_.back()->setScale(Vec3(HOUSE_D, WALL_H, 1.f));
    objects_.back()->setRotation(Vec3(0.f, 90.f, 0.f));
    objects_.back()->setColor(wallColor);

    // Pared lateral izquierda (-X) — rotada -90° en Y
    addObject(ObjectType::Wall, Vec3(HOUSE_CX - halfW, wallCY, HOUSE_CZ));
    objects_.back()->setScale(Vec3(HOUSE_D, WALL_H, 1.f));
    objects_.back()->setRotation(Vec3(0.f, -90.f, 0.f));
    objects_.back()->setColor(wallColor);

    // --- 2.2) Dos triángulos (rojos): frontones frontal y posterior ---
    // Frontón frontal: triángulo apoyado sobre la pared frontal (+Z),
    // base = HOUSE_W, altura = ROOF_H
    addObject(ObjectType::RoofTriangle,
              Vec3(HOUSE_CX, WALL_H, HOUSE_CZ + halfD));
    objects_.back()->setScale(Vec3(HOUSE_W, ROOF_H, 1.f));
    objects_.back()->setColor(wallColor);

    // Frontón posterior (mismo triángulo, mirando hacia -Z)
    addObject(ObjectType::RoofTriangle,
              Vec3(HOUSE_CX, WALL_H, HOUSE_CZ - halfD));
    objects_.back()->setScale(Vec3(HOUSE_W, ROOF_H, 1.f));
    objects_.back()->setRotation(Vec3(0.f, 180.f, 0.f));
    objects_.back()->setColor(wallColor);

    // --- 2.3) Dos superficies inclinadas (plomo): faldones del techo ---
    // El techo a dos aguas sube desde el borde de cada pared lateral
    // (X = +-halfW, Y = WALL_H) hasta la cumbrera central (X = 0,
    // Y = WALL_H + ROOF_H). La longitud de cada faldón (hipotenusa) y
    // su ángulo de inclinación respecto a la horizontal se calculan a
    // partir de halfW (recorrido horizontal) y ROOF_H (recorrido vertical).
    //
    // El quad unitario (RoofSlope) está en el plano XY local, con
    // ancho en X y alto en Y, normal +Z. Tras escalar:
    //   - el eje X local mide 'slopeLen'        -> será la pendiente
    //   - el eje Y local mide 'HOUSE_D + margen' -> irá a lo largo de Z
    //
    // Rotación Rx=-90° lleva el eje Y local a -Z mundo y la normal
    // (antes +Z) a +Y mundo (hacia afuera/arriba), dejando el eje X
    // local horizontal sobre el plano XZ. Luego Rz=±slopeAngle inclina
    // ese eje X local hacia la cumbrera, dándole la pendiente del techo.
    const float slopeLen   = std::sqrt(halfW * halfW + ROOF_H * ROOF_H);
    const float slopeAngle = std::atan2(ROOF_H, halfW) * 180.f / 3.14159265f;

    // Faldón derecho (+X): el extremo x_local=+0.5 queda sobre la pared
    // (X=+halfW, Y=WALL_H) y x_local=-0.5 sobre la cumbrera (X=0, Y=WALL_H+ROOF_H).
    addObject(ObjectType::RoofSlope,
              Vec3(HOUSE_CX + halfW * 0.5f,
                   WALL_H + ROOF_H * 0.5f,
                   HOUSE_CZ));
    objects_.back()->setScale(Vec3(slopeLen, HOUSE_D + 0.4f, 1.f));
    objects_.back()->setRotation(Vec3(-90.f, 0.f, -slopeAngle));
    objects_.back()->setColor(roofColor);

    // Faldón izquierdo (-X): simétrico, rotado en sentido contrario
    addObject(ObjectType::RoofSlope,
              Vec3(HOUSE_CX - halfW * 0.5f,
                   WALL_H + ROOF_H * 0.5f,
                   HOUSE_CZ));
    objects_.back()->setScale(Vec3(slopeLen, HOUSE_D + 0.4f, 1.f));
    objects_.back()->setRotation(Vec3(-90.f, 0.f, slopeAngle));
    objects_.back()->setColor(roofColor);

    // ------------------------------------------------------
    // 3) ÁRBOL (cerca de la casa): tronco marrón + copa verde
    // ------------------------------------------------------
    const float treeX = HOUSE_CX + halfW + 2.0f;
    const float treeZ = HOUSE_CZ;
    const float trunkH = 1.4f;
    const float trunkR = 0.18f;

    // Tronco: cilindro marrón. El cilindro unitario (Object3D Cylinder)
    // ya está centrado en su eje, con base en Y=-0.5 y tope en Y=+0.5
    // (radio 0.4) cuando scale_=(1,1,1); se escala para obtener el
    // radio y la altura deseados, y se sube para que su base toque Y=0.
    addObject(ObjectType::Cylinder, Vec3(treeX, trunkH * 0.5f, treeZ));
    objects_.back()->setScale(Vec3(trunkR / 0.4f, trunkH, trunkR / 0.4f));
    objects_.back()->setColor(Color3(0.45f, 0.27f, 0.10f)); // marrón

    // Copa: esfera verde sobre el tronco
    const float crownR = 0.65f;
    addObject(ObjectType::Sphere, Vec3(treeX, trunkH + crownR * 0.7f, treeZ));
    objects_.back()->setScale(Vec3(crownR / 0.6f, crownR / 0.6f, crownR / 0.6f));
    objects_.back()->setColor(Color3(0.16f, 0.55f, 0.16f)); // verde

    // ------------------------------------------------------
    // Selección inicial: la primera pared de la casa
    // ------------------------------------------------------
    selectIndex(1);
}



// addObject: crea un nuevo objeto y lo agrega al final de la lista
void Scene::addObject(ObjectType type, Vec3 position) {
    objects_.push_back(std::make_unique<Object3D>(type, position));
}


// deleteSelected: elimina el objeto activo y ajusta la selección

void Scene::deleteSelected() {
    if (selected_idx_ < 0 || selected_idx_ >= (int)objects_.size()) return;
    objects_.erase(objects_.begin() + selected_idx_);
    clampSelection();
}

// duplicateSelected: copia el objeto seleccionado con un pequeño offset
void Scene::duplicateSelected() {
    if (selected_idx_ < 0 || selected_idx_ >= (int)objects_.size()) return;

    const Object3D* src = objects_[selected_idx_].get();
    Vec3 new_pos = src->position() + Vec3(0.5f, 0.5f, 0.f);

    addObject(src->type(), new_pos);

    // El nuevo objeto hereda color, rotación y escala del original
    Object3D* dup = objects_.back().get();
    dup->setColor(src->color());
    dup->setRotation(src->rotation());
    dup->setScale(src->scale());

    // Seleccionar el duplicado
    selectIndex((int)objects_.size() - 1);
}

// Selección

void Scene::selectIndex(int idx) {
    // Deseleccionar el anterior
    if (selected_idx_ >= 0 && selected_idx_ < (int)objects_.size())
        objects_[selected_idx_]->setSelected(false);

    selected_idx_ = idx;

    // Seleccionar el nuevo
    if (selected_idx_ >= 0 && selected_idx_ < (int)objects_.size())
        objects_[selected_idx_]->setSelected(true);
}

void Scene::selectById(int id) {
    for (int i = 0; i < (int)objects_.size(); ++i) {
        if (objects_[i]->id() == id) {
            selectIndex(i);
            return;
        }
    }
}

void Scene::selectNext() {
    if (objects_.empty()) return;
    int next = (selected_idx_ + 1) % (int)objects_.size();
    selectIndex(next);
}

void Scene::selectPrev() {
    if (objects_.empty()) return;
    int n = (int)objects_.size();
    int prev = (selected_idx_ - 1 + n) % n;
    selectIndex(prev);
}

const Object3D* Scene::selectedObject() const {
    if (selected_idx_ < 0 || selected_idx_ >= (int)objects_.size()) return nullptr;
    return objects_[selected_idx_].get();
}
Object3D* Scene::selectedObject() {
    if (selected_idx_ < 0 || selected_idx_ >= (int)objects_.size()) return nullptr;
    return objects_[selected_idx_].get();
}

// Transformaciones sobre el objeto seleccionado

void Scene::translateSelected(Vec3 delta) {
    if (auto* o = selectedObject()) o->translate(delta);
}
void Scene::rotateSelected(Vec3 delta_deg) {
    if (auto* o = selectedObject()) o->rotate(delta_deg);
}
void Scene::scaleSelected(Vec3 factor) {
    if (auto* o = selectedObject()) o->scaleBy(factor);
}

// clampSelection: después de borrar, ajusta el índice para que siga válido

void Scene::clampSelection() {
    if (objects_.empty()) {
        selected_idx_ = -1;
        return;
    }
    if (selected_idx_ >= (int)objects_.size())
        selected_idx_ = (int)objects_.size() - 1;
    if (selected_idx_ >= 0)
        objects_[selected_idx_]->setSelected(true);
}


// saveToFile: guarda la escena en formato texto simple
// Formato por línea: id type px py pz rx ry rz sx sy sz r g b

bool Scene::saveToFile(const std::string &path) const {
    std::ofstream f(path);
    if (!f.is_open()) return false;

    f << "# Editor 3D - Escena\n";
    f << objects_.size() << "\n";

    for (const auto &obj : objects_) {
        Vec3   p = obj->position();
        Vec3   r = obj->rotation();
        Vec3   s = obj->scale();
        Color3 c = obj->color();
        f << (int)obj->type() << " "
          << p.x << " " << p.y << " " << p.z << " "
          << r.x << " " << r.y << " " << r.z << " "
          << s.x << " " << s.y << " " << s.z << " "
          << c.r << " " << c.g << " " << c.b << "\n";
    }
    return true;
}


// loadFromFile: carga desde el formato guardado por saveToFile
bool Scene::loadFromFile(const std::string &path) {
    std::ifstream f(path);
    if (!f.is_open()) return false;

    std::string line;
    // Saltar comentarios
    while (std::getline(f, line))
        if (!line.empty() && line[0] != '#') break;

    int count = std::stoi(line);
    objects_.clear();
    selected_idx_ = -1;

    for (int i = 0; i < count; ++i) {
        if (!std::getline(f, line)) break;
        std::istringstream ss(line);
        int type_int;
        float px,py,pz,rx,ry,rz,sx,sy,sz,cr,cg,cb;
        ss >> type_int >> px >> py >> pz
           >> rx >> ry >> rz
           >> sx >> sy >> sz
           >> cr >> cg >> cb;

        auto type = static_cast<ObjectType>(type_int);
        addObject(type, Vec3(px,py,pz));
        Object3D* obj = objects_.back().get();
        obj->setRotation(Vec3(rx,ry,rz));
        obj->setScale(Vec3(sx,sy,sz));
        obj->setColor(Color3(cr,cg,cb));
    }

    if (!objects_.empty()) selectIndex(0);
    return true;
}
