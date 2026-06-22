#pragma once
#include <vector>
#include <memory>
#include <string>
#include "object3d.h"
#include "camera.h"


// Scene: administra todos los objetos 3D de la escena
// Responsabilidades:
//   - Agregar / eliminar / duplicar objetos
//   - Manejar la selección activa
//   - Aplicar transformaciones al objeto seleccionado
//   - Exponer la lista para que el Renderer la dibuje
class Scene {
public:
    Scene();

    //  Administración de objetos
    void addObject(ObjectType type, Vec3 position = Vec3(0,0,0));
    void deleteSelected();
    void duplicateSelected();

    //  Selección
    // Selecciona por índice en el vector (-1 = deseleccionar todo)
    void selectIndex(int idx);
    // Selecciona por id único del objeto
    void selectById(int id);
    // Avanza al siguiente / anterior objeto en la lista
    void selectNext();
    void selectPrev();

    int  selectedIndex() const { return selected_idx_; }
    const Object3D* selectedObject() const;
          Object3D* selectedObject();

    //  Transformaciones sobre el objeto seleccionado
    void translateSelected(Vec3 delta);
    void rotateSelected(Vec3 delta_deg);
    void scaleSelected(Vec3 factor);

    //  Modos de visualización
    bool wireframeMode() const     { return wireframe_; }
    void toggleWireframe()         { wireframe_ = !wireframe_; }

    //  Acceso de solo lectura a la lista
    const std::vector<std::unique_ptr<Object3D>>& objects() const { return objects_; }
    int objectCount() const { return (int)objects_.size(); }

    //  Serialización (características adicionales del lab)
    bool saveToFile(const std::string &path) const;
    bool loadFromFile(const std::string &path);

private:
    std::vector<std::unique_ptr<Object3D>> objects_;
    int  selected_idx_ = -1;
    bool wireframe_    = false;

    void clampSelection();  // asegura que selected_idx_ siga siendo válido
};
