#include "controller3d.h"
#include "scene.h"
#include "camera.h"

int main(int argc, char **argv) {
    // La escena ya crea 4 objetos de ejemplo en su constructor:

    Scene  scene;
    Camera camera;

    Controller3D controller(scene, camera,"Editor Grafico 3D - OpenGL", 1500, 1000);
    controller.run(argc, argv);
    return 0;
}
