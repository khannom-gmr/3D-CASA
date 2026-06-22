#include "object3d.h"
#include <cmath>
#include <sstream>
#include <GL/glut.h>
#include <GL/glu.h>

int Object3D::next_id_ = 1;

float Vec3::length() const { return std::sqrt(x*x+y*y+z*z); }
Vec3  Vec3::normalized() const {
    float l=length(); return (l<1e-6f) ? Vec3(0,0,0) : Vec3(x/l,y/l,z/l);
}

std::string typeName(ObjectType t) {
    switch(t){
        case ObjectType::Cube:         return "Cube";
        case ObjectType::Sphere:       return "Sphere";
        case ObjectType::Torus:        return "Torus";
        case ObjectType::Teapot:       return "Teapot";
        case ObjectType::Cone:         return "Cone";
        case ObjectType::Cylinder:     return "Cylinder";
        case ObjectType::Plane:        return "Plane";
        case ObjectType::Wall:         return "Wall";
        case ObjectType::RoofTriangle: return "RoofTriangle";
        case ObjectType::RoofSlope:    return "RoofSlope";
    }
    return "Unknown";
}

Object3D::Object3D(ObjectType type, Vec3 position)
    : id_(next_id_++), type_(type), position_(position)
{
    // color_ se usa solo en el panel de propiedades / lista de escena (UI).
    // El render con iluminación usa applyMaterial() — sin glColor().
    switch(type){
        case ObjectType::Cube:         color_=Color3(0.4f,0.6f,1.0f); break;
        case ObjectType::Sphere:       color_=Color3(0.4f,1.0f,0.6f); break;
        case ObjectType::Torus:        color_=Color3(1.0f,0.6f,0.2f); break;
        case ObjectType::Teapot:       color_=Color3(0.9f,0.4f,0.4f); break;
        case ObjectType::Cone:         color_=Color3(0.8f,0.8f,0.3f); break;
        case ObjectType::Cylinder:     color_=Color3(0.7f,0.4f,1.0f); break;
        case ObjectType::Plane:        color_=Color3(0.25f,0.6f,0.25f); break;
        case ObjectType::Wall:         color_=Color3(0.75f,0.2f,0.2f);  break;
        case ObjectType::RoofTriangle: color_=Color3(0.75f,0.2f,0.2f);  break;
        case ObjectType::RoofSlope:    color_=Color3(0.55f,0.55f,0.58f); break;
    }
}

std::string Object3D::name() const {
    std::ostringstream ss;
    ss << typeName(type_) << "_" << id_;
    return ss.str();
}

void Object3D::scaleBy(Vec3 f) {
    scale_.x = std::max(0.05f, scale_.x * f.x);
    scale_.y = std::max(0.05f, scale_.y * f.y);
    scale_.z = std::max(0.05f, scale_.z * f.z);
}

void Object3D::applyTransform() const {
    glTranslatef(position_.x, position_.y, position_.z);
    glRotatef(rotation_.z, 0,0,1);
    glRotatef(rotation_.y, 0,1,0);
    glRotatef(rotation_.x, 1,0,0);
    glScalef(scale_.x, scale_.y, scale_.z);
}

// ============================================================
// applyMaterial()
// ============================================================
// Configura el material OpenGL completo de cada tipo de objeto:
//   GL_AMBIENT   – color en zonas de sombra / luz indirecta
//   GL_DIFFUSE   – color base bajo iluminación directa (Lambertiano)
//   GL_SPECULAR  – color y fuerza del reflejo especular (Phong)
//   GL_EMISSION  – luz propia del objeto (no depende de fuentes)
//   GL_SHININESS – concentración del lóbulo especular [0..128]
//
// Cada objeto usa arrays GLfloat con nombre descriptivo para que
// la intención de cada componente sea explícita. GL_COLOR_MATERIAL
// se desactiva antes de entrar para que glMaterialfv tenga control
// exclusivo sobre el color.
// ============================================================
void Object3D::applyMaterial() const {

    glDisable(GL_COLOR_MATERIAL);  // los materiales mandan, no glColor()

    static const GLfloat NO_EMISSION[4] = {0.0f, 0.0f, 0.0f, 1.0f};

    switch (type_) {

    // ----------------------------------------------------------
    // TERRENO (Plane) — hierba verde húmeda y densa
    //
    //  Visual esperado: verde opaco y uniforme, casi sin brillo.
    //  Las hojas de hierba son Lambertianas: dispersan la luz en
    //  todas direcciones por igual, por lo que el especular es
    //  prácticamente inexistente (shininess muy baja).
    //  El ambient oscuro evita que las sombras se vean grises.
    // ----------------------------------------------------------
    case ObjectType::Plane: {
        // Ambiente: verde terroso oscuro — color en zonas sin luz directa
        GLfloat terrainAmbient[]  = {0.05f, 0.15f, 0.03f, 1.0f};
        // Difuso: verde hierba saturado — color principal bajo la luz
        GLfloat terrainDiffuse[]  = {0.15f, 0.55f, 0.10f, 1.0f};
        // Especular: casi nulo — la hierba no brilla
        GLfloat terrainSpecular[] = {0.03f, 0.06f, 0.02f, 1.0f};

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   terrainAmbient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   terrainDiffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  terrainSpecular);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,  NO_EMISSION);
        // Shininess mínima: lóbulo especular muy amplio y débil
        glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, 3.0f);
        break;
    }

    // ----------------------------------------------------------
    // PAREDES DE LA CASA (Wall) — ladrillo visto / estuco rojo
    //
    //  Visual esperado: rojo cálido saturado, superficie rugosa
    //  y mate. El ladrillo absorbe casi toda la luz especular;
    //  su textura irregular dispersa el haz de Phong, dando un
    //  brillo muy bajo y difuso. El ambient cálido mantiene la
    //  lectura del color incluso en sombra profunda.
    // ----------------------------------------------------------
    case ObjectType::Wall: {
        // Ambiente: rojo ladrillo oscuro cálido
        GLfloat wallAmbient[]  = {0.25f, 0.04f, 0.02f, 1.0f};
        // Difuso: rojo ladrillo intenso — protagonista visual
        GLfloat wallDiffuse[]  = {0.78f, 0.12f, 0.08f, 1.0f};
        // Especular: muy bajo, ligeramente rojizo (reflejo sucio)
        GLfloat wallSpecular[] = {0.12f, 0.05f, 0.04f, 1.0f};

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   wallAmbient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   wallDiffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  wallSpecular);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,  NO_EMISSION);
        // Shininess baja: reflejo ancho pero muy débil (rugosidad)
        glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, 6.0f);
        break;
    }

    // ----------------------------------------------------------
    // FRONTONES DEL TECHO (RoofTriangle) — ladrillo pintado
    //
    //  Visual esperado: mismo ladrillo rojo que la pared pero
    //  con una ligera diferencia — más oscuro y con algo más de
    //  especular para insinuar que el frontón tiene acabado con
    //  pintura sellante, diferenciándolo visualmente de la pared.
    // ----------------------------------------------------------
    case ObjectType::RoofTriangle: {
        // Ambiente: rojo muy oscuro (zona de unión con el techo en sombra)
        GLfloat roofAmbient[]  = {0.30f, 0.03f, 0.03f, 1.0f};
        // Difuso: rojo oscuro — ligeramente más apagado que la pared
        GLfloat roofDiffuse[]  = {0.65f, 0.08f, 0.07f, 1.0f};
        // Especular: pequeño toque blanco-rojizo (pintura semi-mate)
        GLfloat roofSpecular[] = {0.25f, 0.10f, 0.10f, 1.0f};

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   roofAmbient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   roofDiffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  roofSpecular);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,  NO_EMISSION);
        // Shininess media-baja: brillo concentrado pero débil
        glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, 18.0f);
        break;
    }

    // ----------------------------------------------------------
    // FALDONES DEL TECHO (RoofSlope) — pizarra natural
    //
    //  Visual esperado: gris azulado oscuro con un lustre
    //  característico de la pizarra. La superficie es semi-lisa
    //  y refleja la luz de forma concentrada (shininess alta),
    //  lo que produce un destello brillante y compacto que
    //  contrasta fuertemente con las paredes mate.
    // ----------------------------------------------------------
    case ObjectType::RoofSlope: {
        // Ambiente: gris azulado muy oscuro — pizarra en sombra
        GLfloat slopeAmbient[]  = {0.08f, 0.08f, 0.13f, 1.0f};
        // Difuso: gris medio con tinte azul frío (mineral)
        GLfloat slopeDiffuse[]  = {0.42f, 0.42f, 0.52f, 1.0f};
        // Especular: blanco azulado — el lustre brillante de la pizarra
        GLfloat slopeSpecular[] = {0.70f, 0.70f, 0.80f, 1.0f};

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   slopeAmbient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   slopeDiffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  slopeSpecular);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,  NO_EMISSION);
        // Shininess alta: reflejo Phong concentrado y brillante
        glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, 80.0f);
        break;
    }

    // ----------------------------------------------------------
    // TRONCO DEL ÁRBOL (Cylinder) — corteza rugosa de madera
    //
    //  Visual esperado: marrón cálido muy oscuro, completamente
    //  opaco y sin brillo. La corteza es una de las superficies
    //  más rugosas del mundo natural: absorbe casi toda la luz
    //  especular. Un ambient muy oscuro da sensación de densidad.
    //  Se añade una emisión mínima cálida para que el tronco no
    //  desaparezca en sombra completa.
    // ----------------------------------------------------------
    case ObjectType::Cylinder: {
        // Ambiente: marrón tierra muy oscuro
        GLfloat trunkAmbient[]  = {0.10f, 0.05f, 0.01f, 1.0f};
        // Difuso: marrón corteza cálido — color característico
        GLfloat trunkDiffuse[]  = {0.40f, 0.20f, 0.05f, 1.0f};
        // Especular: prácticamente nulo — corteza no brilla
        GLfloat trunkSpecular[] = {0.04f, 0.02f, 0.01f, 1.0f};
        // Emisión: mínimo cálido dorado para visibilidad en sombra
        GLfloat trunkEmission[] = {0.03f, 0.015f, 0.005f, 1.0f};

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   trunkAmbient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   trunkDiffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  trunkSpecular);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,  trunkEmission);
        // Shininess mínima: lóbulo tan amplio que es imperceptible
        glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, 2.0f);
        break;
    }

    // ----------------------------------------------------------
    // COPA DEL ÁRBOL (Sphere) — follaje verde denso y exuberante
    //
    //  Visual esperado: verde vegetal rico, difuso y sin brillo
    //  metálico. Las hojas son irregulares y dispersan la luz en
    //  todas direcciones. La emisión verde suave imita la luz
    //  que se filtra a través del follaje, dando "vida" propia
    //  a la copa incluso sin iluminación directa. Sin especular.
    // ----------------------------------------------------------
    case ObjectType::Sphere: {
        // Ambiente: verde musgo oscuro profundo
        GLfloat crownAmbient[]  = {0.03f, 0.12f, 0.02f, 1.0f};
        // Difuso: verde hoja vivo y saturado — color dominante
        GLfloat crownDiffuse[]  = {0.12f, 0.55f, 0.08f, 1.0f};
        // Especular: nulo — las hojas no producen reflejos Phong
        GLfloat crownSpecular[] = {0.02f, 0.05f, 0.02f, 1.0f};
        // Emisión: verde-amarillo suave (luz solar que atraviesa hojas)
        GLfloat crownEmission[] = {0.02f, 0.07f, 0.01f, 1.0f};

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   crownAmbient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   crownDiffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  crownSpecular);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,  crownEmission);
        // Shininess muy baja: cualquier reflejo es prácticamente invisible
        glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, 4.0f);
        break;
    }

    // ----------------------------------------------------------
    // CUBO — plástico azul brillante
    //
    //  Visual esperado: azul royal saturado con acabado plástico
    //  de alto brillo. El especular blanco puro y la shininess
    //  alta producen un punto de luz compacto y nítido, típico
    //  de un plástico ABS inyectado.
    // ----------------------------------------------------------
    case ObjectType::Cube: {
        GLfloat cubeAmbient[]  = {0.05f, 0.08f, 0.22f, 1.0f};
        GLfloat cubeDiffuse[]  = {0.15f, 0.40f, 0.90f, 1.0f};
        GLfloat cubeSpecular[] = {0.90f, 0.90f, 1.00f, 1.0f};

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   cubeAmbient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   cubeDiffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  cubeSpecular);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,  NO_EMISSION);
        // Shininess alta: punto especular nítido (plástico brillante)
        glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, 96.0f);
        break;
    }

    // ----------------------------------------------------------
    // TORO — metal dorado pulido (bronce / latón)
    //
    //  Visual esperado: dorado cálido con reflejo especular
    //  intenso y levemente anaranjado, imitando bronce pulido.
    //  El ambient dorado profundo mantiene la lectura metálica
    //  incluso en las zonas de sombra.
    // ----------------------------------------------------------
    case ObjectType::Torus: {
        GLfloat torusAmbient[]  = {0.25f, 0.15f, 0.00f, 1.0f};
        GLfloat torusDiffuse[]  = {0.80f, 0.55f, 0.05f, 1.0f};
        // Especular dorado-naranja: reflejo metálico cálido
        GLfloat torusSpecular[] = {1.00f, 0.80f, 0.30f, 1.0f};

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   torusAmbient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   torusDiffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  torusSpecular);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,  NO_EMISSION);
        // Shininess muy alta: bronce perfectamente pulido
        glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, 120.0f);
        break;
    }

    // ----------------------------------------------------------
    // TETERA — porcelana blanca con esmalte
    //
    //  Visual esperado: blanco puro o casi blanco con un reflejo
    //  especular muy brillante y limpio, característico del
    //  esmalte cerámico. La emisión blanca mínima da la sensación
    //  de que la porcelana irradia luz propia (efecto nacarado).
    // ----------------------------------------------------------
    case ObjectType::Teapot: {
        GLfloat teapotAmbient[]  = {0.20f, 0.18f, 0.18f, 1.0f};
        GLfloat teapotDiffuse[]  = {0.90f, 0.85f, 0.82f, 1.0f};
        // Especular blanco puro: esmalte altamente reflectivo
        GLfloat teapotSpecular[] = {1.00f, 1.00f, 1.00f, 1.0f};
        // Emisión nacarada mínima
        GLfloat teapotEmission[] = {0.04f, 0.04f, 0.05f, 1.0f};

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   teapotAmbient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   teapotDiffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  teapotSpecular);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,  teapotEmission);
        // Shininess máxima posible: esmalte cerámico de alta cocción
        glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, 128.0f);
        break;
    }

    // ----------------------------------------------------------
    // CONO — goma / caucho amarillo mate
    //
    //  Visual esperado: amarillo vivo y cálido (señalización),
    //  sin brillo. La goma tiene una superficie micro-rugosa que
    //  dispersa la luz uniformemente. Sin especular apreciable.
    // ----------------------------------------------------------
    case ObjectType::Cone: {
        GLfloat coneAmbient[]  = {0.18f, 0.16f, 0.00f, 1.0f};
        GLfloat coneDiffuse[]  = {0.88f, 0.76f, 0.02f, 1.0f};
        // Especular mínimo: pequeño reflejo difuso de goma
        GLfloat coneSpecular[] = {0.10f, 0.10f, 0.03f, 1.0f};

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   coneAmbient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   coneDiffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  coneSpecular);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,  NO_EMISSION);
        // Shininess muy baja: material mate sin punto de luz definido
        glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, 5.0f);
        break;
    }

    // ----------------------------------------------------------
    // Fallback — material neutro gris oscuro
    // ----------------------------------------------------------
    default: {
        GLfloat defaultAmbient[]  = {0.10f, 0.10f, 0.10f, 1.0f};
        GLfloat defaultDiffuse[]  = {0.50f, 0.50f, 0.50f, 1.0f};
        GLfloat defaultSpecular[] = {0.30f, 0.30f, 0.30f, 1.0f};

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   defaultAmbient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   defaultDiffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  defaultSpecular);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,  NO_EMISSION);
        glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, 32.0f);
        break;
    }

    } // switch
}

// ============================================================
// Geometría auxiliar (sin cambios respecto al original)
// ============================================================

static void drawQuadXZ() {
    glNormal3f(0.f, 1.f, 0.f);
    glBegin(GL_QUADS);
        glVertex3f(-0.5f, 0.f, -0.5f);
        glVertex3f( 0.5f, 0.f, -0.5f);
        glVertex3f( 0.5f, 0.f,  0.5f);
        glVertex3f(-0.5f, 0.f,  0.5f);
    glEnd();
}

static void drawQuadXY() {
    glNormal3f(0.f, 0.f, 1.f);
    glBegin(GL_QUADS);
        glVertex3f(-0.5f, -0.5f, 0.f);
        glVertex3f( 0.5f, -0.5f, 0.f);
        glVertex3f( 0.5f,  0.5f, 0.f);
        glVertex3f(-0.5f,  0.5f, 0.f);
    glEnd();

    glNormal3f(0.f, 0.f, -1.f);
    glBegin(GL_QUADS);
        glVertex3f(-0.5f, -0.5f, 0.f);
        glVertex3f(-0.5f,  0.5f, 0.f);
        glVertex3f( 0.5f,  0.5f, 0.f);
        glVertex3f( 0.5f, -0.5f, 0.f);
    glEnd();
}

static void drawTriangleXY() {
    glNormal3f(0.f, 0.f, 1.f);
    glBegin(GL_TRIANGLES);
        glVertex3f(-0.5f, -0.5f, 0.f);
        glVertex3f( 0.5f, -0.5f, 0.f);
        glVertex3f( 0.f,   0.5f, 0.f);
    glEnd();

    glNormal3f(0.f, 0.f, -1.f);
    glBegin(GL_TRIANGLES);
        glVertex3f(-0.5f, -0.5f, 0.f);
        glVertex3f( 0.f,   0.5f, 0.f);
        glVertex3f( 0.5f, -0.5f, 0.f);
    glEnd();
}

void Object3D::drawPrimitive() const {
    switch(type_){
        case ObjectType::Cube:
            glutSolidCube(1.0);
            break;
        case ObjectType::Sphere:
            glutSolidSphere(0.6, 32, 32);
            break;
        case ObjectType::Torus:
            glutSolidTorus(0.2, 0.5, 24, 48);
            break;
        case ObjectType::Teapot:
            glutSolidTeapot(0.6);
            break;
        case ObjectType::Cone:
            glutSolidCone(0.5, 1.0, 32, 16);
            break;
        case ObjectType::Cylinder: {
            GLUquadric* q = gluNewQuadric();
            gluQuadricNormals(q, GLU_SMOOTH);
            glPushMatrix();
            glTranslatef(0, -0.5f, 0);
            glRotatef(-90, 1, 0, 0);
            gluCylinder(q, 0.4, 0.4, 1.0, 32, 8);
            gluDisk(q, 0, 0.4, 32, 1);
            glTranslatef(0, 0, 1.0f);
            gluDisk(q, 0, 0.4, 32, 1);
            glPopMatrix();
            gluDeleteQuadric(q);
            break;
        }
        case ObjectType::Plane:
            drawQuadXZ();
            break;
        case ObjectType::Wall:
        case ObjectType::RoofSlope:
            drawQuadXY();
            break;
        case ObjectType::RoofTriangle:
            drawTriangleXY();
            break;
    }
}

// ============================================================
// draw(): aplica transformación, material y dibuja la primitiva.
// NO llama a glColor() — todo el color viene de applyMaterial().
// ============================================================
void Object3D::draw() const {
    glPushMatrix();
    applyTransform();

    // Aplicar material completo (ambient/diffuse/specular/emission/shininess)
    // según el tipo de objeto. Esto reemplaza las antiguas llamadas a
    // glColor3f() y las asignaciones genéricas de glMaterialfv().
    applyMaterial();

    drawPrimitive();

    if (selected_) drawWireframe();

    // Restaurar GL_COLOR_MATERIAL para no interferir con la UI 2D
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    glPopMatrix();
}

// ============================================================
// drawWireframe(): contorno amarillo de selección.
// Desactiva iluminación → usa glColor() directamente (correcto).
// ============================================================
void Object3D::drawWireframe() const {
    glDisable(GL_LIGHTING);
    glColor3f(1.f, 1.f, 0.f);          // amarillo — solo para wireframe
    glLineWidth(2.f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glPushMatrix();
    glScalef(1.06f, 1.06f, 1.06f);
    switch(type_){
        case ObjectType::Cube:     glutWireCube(1.0);                   break;
        case ObjectType::Sphere:   glutWireSphere(0.6,16,16);           break;
        case ObjectType::Torus:    glutWireTorus(0.2,0.5,12,24);        break;
        case ObjectType::Teapot:   glutWireTeapot(0.6);                 break;
        case ObjectType::Cone:     glutWireCone(0.5,1.0,16,8);          break;
        case ObjectType::Cylinder: {
            GLUquadric* q = gluNewQuadric();
            gluQuadricNormals(q, GLU_NONE);
            glPushMatrix();
            glTranslatef(0,-0.5f,0);
            glRotatef(-90,1,0,0);
            gluCylinder(q,0.4,0.4,1.0,16,4);
            glPopMatrix();
            gluDeleteQuadric(q);
            break;
        }
        case ObjectType::Plane: {
            glBegin(GL_LINE_LOOP);
                glVertex3f(-0.5f, 0.001f, -0.5f);
                glVertex3f( 0.5f, 0.001f, -0.5f);
                glVertex3f( 0.5f, 0.001f,  0.5f);
                glVertex3f(-0.5f, 0.001f,  0.5f);
            glEnd();
            break;
        }
        case ObjectType::Wall:
        case ObjectType::RoofSlope: {
            glBegin(GL_LINE_LOOP);
                glVertex3f(-0.5f, -0.5f, 0.f);
                glVertex3f( 0.5f, -0.5f, 0.f);
                glVertex3f( 0.5f,  0.5f, 0.f);
                glVertex3f(-0.5f,  0.5f, 0.f);
            glEnd();
            break;
        }
        case ObjectType::RoofTriangle: {
            glBegin(GL_LINE_LOOP);
                glVertex3f(-0.5f, -0.5f, 0.f);
                glVertex3f( 0.5f, -0.5f, 0.f);
                glVertex3f( 0.f,   0.5f, 0.f);
            glEnd();
            break;
        }
    }
    glPopMatrix();
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glLineWidth(1.f);
    glEnable(GL_LIGHTING);
}
