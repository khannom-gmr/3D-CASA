#include "window.h"
#include <GL/glut.h>

Window *Window::instance_ = nullptr;

Window::Window(int w, int h, const std::string &title)
    : width_(w), height_(h), title_(title) {}

void Window::setFrameCallback(const std::function<void()> &cb)                    { frame_callback_ = cb; }
void Window::setReshapeCallback(const std::function<void(int,int)> &cb)           { reshape_callback_ = cb; }
void Window::setMouseCallback(const std::function<void(int,int,int,int)> &cb)     { mouse_callback_ = cb; }
void Window::setKeyCallback(const std::function<void(unsigned char,int,int)> &cb) { key_callback_ = cb; }
void Window::setSpecialKeyCallback(const std::function<void(int,int,int)> &cb)    { special_key_callback_ = cb; }
void Window::setMotionCallback(const std::function<void(int,int)> &cb)            { motion_callback_ = cb; }
void Window::setPassiveMotionCallback(const std::function<void(int,int)> &cb)     { passive_motion_callback_ = cb; }

void Window::run(int argc, char **argv) {
    instance_ = this;
    initGlut(argc, argv);
    glutMainLoop();
}

void Window::initGlut(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(width_, height_);
    glutCreateWindow(title_.c_str());
    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutMouseFunc(mouseCallback);
    glutKeyboardFunc(keyboardCallback);
    glutSpecialFunc(specialKeyCallback);
    glutMotionFunc(motionCallback);
    glutPassiveMotionFunc(passiveMotionCallback);
}

void Window::displayCallback()                  { if(instance_) instance_->display(); }
void Window::reshapeCallback(int w, int h)      { if(instance_) instance_->reshape(w,h); }
void Window::mouseCallback(int b,int s,int x,int y){ if(instance_) instance_->mouse(b,s,x,y); }
void Window::keyboardCallback(unsigned char k,int x,int y){ if(instance_) instance_->keyboard(k,x,y); }
void Window::specialKeyCallback(int k,int x,int y){ if(instance_) instance_->specialKey(k,x,y); }
void Window::motionCallback(int x,int y)        { if(instance_) instance_->motion(x,y); }
void Window::passiveMotionCallback(int x,int y) { if(instance_) instance_->passiveMotion(x,y); }

void Window::display() {
    if(frame_callback_) frame_callback_();
    glutSwapBuffers();
}
void Window::reshape(int w, int h) {
    width_=w; height_=h;
    glViewport(0,0,w,h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);  glLoadIdentity();
    if(reshape_callback_) reshape_callback_(w,h);
    glutPostRedisplay();
}
void Window::mouse(int b,int s,int x,int y)      { if(mouse_callback_)   mouse_callback_(b,s,x,y); glutPostRedisplay(); }
void Window::keyboard(unsigned char k,int x,int y){ if(key_callback_)    key_callback_(k,x,y);    glutPostRedisplay(); }
void Window::specialKey(int k,int x,int y)        { if(special_key_callback_) special_key_callback_(k,x,y); glutPostRedisplay(); }
void Window::motion(int x,int y)                  { if(motion_callback_) motion_callback_(x,y);   glutPostRedisplay(); }
void Window::passiveMotion(int x,int y)           { if(passive_motion_callback_) passive_motion_callback_(x,y); glutPostRedisplay(); }
