#pragma once
#include <WebServer.h>
#include <Update.h>

class LedController {
public :
    LedController();
    bool start();
    void handleRoot();
    void handleLoop();
private:

    WebServer server;
    bool ledState;

    void handleSetColor();
    void handleStatus();
    void handleToggleCycle();
    void handleSetEffect();
    void handleSetBrightness();
    void applyColorByName(String name);
    void effectSolid();
    void effectTheaterChase();
    void effectFire();
    void effectSinelon();
    void effectRainbow();
    void effectRainbowGlitter();
    void effectConfetti();
    void runCurrentEffect();
    void effectTwinkle();
};