#pragma once
#include <functional>
#include <string>

class Window {
public:
    Window(int width, int height, const std::string &title = "Editor 3D");

    void setFrameCallback(const std::function<void()> &cb);
    void setReshapeCallback(const std::function<void(int,int)> &cb);
    void setMouseCallback(const std::function<void(int,int,int,int)> &cb);
    void setKeyCallback(const std::function<void(unsigned char,int,int)> &cb);
    void setSpecialKeyCallback(const std::function<void(int,int,int)> &cb);
    void setMotionCallback(const std::function<void(int,int)> &cb);
    void setPassiveMotionCallback(const std::function<void(int,int)> &cb);

    void run(int argc, char **argv);
    int width()  const { return width_; }
    int height() const { return height_; }

private:
    void initGlut(int argc, char **argv);

    static void displayCallback();
    static void reshapeCallback(int w, int h);
    static void mouseCallback(int btn, int st, int x, int y);
    static void keyboardCallback(unsigned char key, int x, int y);
    static void specialKeyCallback(int key, int x, int y);
    static void motionCallback(int x, int y);
    static void passiveMotionCallback(int x, int y);

    void display();
    void reshape(int w, int h);
    void mouse(int btn, int st, int x, int y);
    void keyboard(unsigned char key, int x, int y);
    void specialKey(int key, int x, int y);
    void motion(int x, int y);
    void passiveMotion(int x, int y);

    static Window *instance_;
    int width_, height_;
    std::string title_;

    std::function<void()>                    frame_callback_;
    std::function<void(int,int)>             reshape_callback_;
    std::function<void(int,int,int,int)>     mouse_callback_;
    std::function<void(unsigned char,int,int)> key_callback_;
    std::function<void(int,int,int)>         special_key_callback_;
    std::function<void(int,int)>             motion_callback_;
    std::function<void(int,int)>             passive_motion_callback_;
};
