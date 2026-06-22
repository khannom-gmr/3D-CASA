#pragma once
#include <string>


// Vec3: vector/punto en espacio 3D
struct Vec3 {
    float x = 0.f, y = 0.f, z = 0.f;
    Vec3() = default;
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

    Vec3 operator+(const Vec3 &o) const { return {x+o.x, y+o.y, z+o.z}; }
    Vec3 operator-(const Vec3 &o) const { return {x-o.x, y-o.y, z-o.z}; }
    Vec3 operator*(float s)       const { return {x*s,   y*s,   z*s};   }
    float dot(const Vec3 &o)      const { return x*o.x + y*o.y + z*o.z; }
    float length()                const;
    Vec3  normalized()            const;
};


// Color3: color RGB normalizado [0,1]
struct Color3 {
    float r = 1.f, g = 1.f, b = 1.f;
    Color3() = default;
    Color3(float r, float g, float b) : r(r), g(g), b(b) {}
};


// MaterialDef: define completamente un material OpenGL
// (ambient, diffuse, specular, emission, shininess)
struct MaterialDef {
    float ambient[4];
    float diffuse[4];
    float specular[4];
    float emission[4];
    float shininess;
};


// ObjectType: tipos de primitiva 3D soportados
enum class ObjectType {
    Cube,
    Sphere,
    Torus,
    Teapot,
    Cone,
    Cylinder,
    // Tipos para construir escenas (terreno, casa, árbol)
    Plane,        // plano rectangular (terreno)
    Wall,         // pared rectangular vertical
    RoofTriangle, // triángulo (frontón de techo a dos aguas)
    RoofSlope     // superficie inclinada rectangular (faldón de techo)
};

// Devuelve el nombre legible del tipo
std::string typeName(ObjectType t);


// Object3D: unidad básica de la escena
class Object3D {
public:
    Object3D(ObjectType type, Vec3 position = Vec3(0,0,0));

    //  Identidad
    int         id()       const { return id_; }
    ObjectType  type()     const { return type_; }
    std::string name()     const;

    //  Transformaciones
    Vec3  position()       const { return position_; }
    Vec3  rotation()       const { return rotation_; }
    Vec3  scale()          const { return scale_; }

    void  setPosition(Vec3 p)    { position_ = p; }
    void  setRotation(Vec3 r)    { rotation_ = r; }
    void  setScale(Vec3 s)       { scale_    = s; }

    void  translate(Vec3 delta)  { position_ = position_ + delta; }
    void  rotate(Vec3 delta)     { rotation_ = rotation_ + delta; }
    void  scaleBy(Vec3 factor);

    //  Color (solo para UI / panel de propiedades)
    Color3 color()         const { return color_; }
    void   setColor(Color3 c)    { color_ = c; }

    //  Selección
    bool  selected()       const { return selected_; }
    void  setSelected(bool s)    { selected_ = s; }

    //  Render
    void draw() const;
    void drawWireframe() const;

private:
    static int next_id_;

    int        id_;
    ObjectType type_;
    Vec3       position_;
    Vec3       rotation_ = Vec3(0,0,0);
    Vec3       scale_    = Vec3(1,1,1);
    Color3     color_;
    bool       selected_ = false;

    void drawPrimitive()  const;
    void applyTransform() const;

    // Aplica el material OpenGL completo según el tipo de objeto.
    // Elimina toda dependencia de glColor() para el render con iluminación.
    void applyMaterial()  const;
};
