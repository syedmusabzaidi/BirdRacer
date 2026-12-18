// Bird Racer by Syed Musab | MIT License
#pragma once

#include <raylib.h>

RenderTexture2D loadSurface(int width, int height);

class Post {
public:
    Post() = default;
    Post(const Post&) = delete;
    Post& operator=(const Post&) = delete;
    ~Post();
    bool aa = true, bloomOn = true;
    void begin(int width, RenderTexture2D target);
    void finish(RenderTexture2D target);

private:
    RenderTexture2D scene{}, bloom{};
    Shader filter{};
    bool attempted = false, builtAA = false, builtBloom = false;
    unsigned buffer = 0, color = 0, depth = 0;
    void setup(int width);
    void clear();
};
