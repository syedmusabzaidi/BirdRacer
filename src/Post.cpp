// Bird Racer by Syed Musab | MIT License
#include "Post.hpp"
#include <rlgl.h>
#include <external/glad.h>

namespace {
constexpr auto highlights = R"(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
out vec4 finalColor;
void main() {
    vec2 stepUV = 3.0 / vec2(textureSize(texture0,0));
    vec3 sum=vec3(0.);
    for (int y=-2;y<=2;++y) {
        for (int x=-2;x<=2;++x) {
            vec2 offset=vec2(x,y);
            vec3 c=texture(texture0,fragTexCoord+offset*stepUV).rgb;
            float peak=max(c.r,max(c.g,c.b));
            sum+=c*smoothstep(.77,1.,peak)*exp(-.38*dot(offset,offset));
        }
    }
    finalColor=vec4(sum*.032,1.);
}
)";

void show(Texture2D image, int width, int height) {
    DrawTexturePro(image,{0,0,float(image.width),-float(image.height)},
                   {0,0,float(width),float(height)},{},0,WHITE);
}
}

RenderTexture2D loadSurface(int width,int height) {
    auto surface=LoadRenderTexture(width,height);
    if (IsRenderTextureReady(surface) && rlFramebufferComplete(surface.id)) return surface;
    if (surface.id) UnloadRenderTexture(surface);
    TraceLog(LOG_WARNING,"Could not create %d x %d render target",width,height);
    return {};
}

Post::~Post() {
    clear();
}

void Post::clear() {
    if (buffer) glDeleteFramebuffers(1,&buffer);
    if (depth) glDeleteRenderbuffers(1,&depth);
    if (color) glDeleteRenderbuffers(1,&color);
    if (scene.id) UnloadRenderTexture(scene);
    if (bloom.id) UnloadRenderTexture(bloom);
    if (filter.id && filter.id!=rlGetShaderIdDefault()) UnloadShader(filter);
    scene={};
    bloom={};
    filter={};
    buffer=color=depth=0;
}

void Post::setup(int width) {
    clear();
    scene=loadSurface(width,720);
    if (!scene.id) return;
    SetTextureWrap(scene.texture,TEXTURE_WRAP_CLAMP);
    if (bloomOn) {
        bloom=loadSurface(width/4,180);
        if (bloom.id) {
            SetTextureFilter(bloom.texture,TEXTURE_FILTER_BILINEAR);
            filter=LoadShaderFromMemory(nullptr,highlights);
            if (!filter.id || filter.id==rlGetShaderIdDefault()) {
                if (filter.locs && filter.locs!=rlGetShaderLocsDefault()) MemFree(filter.locs);
                filter={};
                UnloadRenderTexture(bloom);
                bloom={};
            }
        }
    }
    if (!aa) return;
    int samples=0;
    glGetIntegerv(GL_MAX_SAMPLES,&samples);
    if (samples<4) return;

    // Raylib's window MSAA doesn't apply to render textures.
    glGenFramebuffers(1,&buffer);
    glBindFramebuffer(GL_FRAMEBUFFER,buffer);
    auto attach=[&](unsigned& id, unsigned format, unsigned slot) {
        glGenRenderbuffers(1,&id);
        glBindRenderbuffer(GL_RENDERBUFFER,id);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER,4,format,width,720);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,slot,GL_RENDERBUFFER,id);
    };
    attach(color,GL_RGBA8,GL_COLOR_ATTACHMENT0);
    attach(depth,GL_DEPTH_COMPONENT24,GL_DEPTH_ATTACHMENT);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) {
        glDeleteFramebuffers(1,&buffer);
        glDeleteRenderbuffers(1,&color);
        glDeleteRenderbuffers(1,&depth);
        buffer=color=depth=0;
        TraceLog(LOG_WARNING,"MSAA unavailable, using single-sample rendering");
    } else TraceLog(LOG_INFO,"4x MSAA ready for %d x 720",width);
    glBindRenderbuffer(GL_RENDERBUFFER,0);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
}

void Post::begin(int width,RenderTexture2D target) {
    if (!attempted || builtAA!=aa || builtBloom!=bloomOn || (scene.id && scene.texture.width!=width)) {
        // Creating a framebuffer unbinds the canvas holding the previous player's panel.
        rlDrawRenderBatchActive();
        setup(width);
        builtAA=aa;
        builtBloom=bloomOn;
        attempted=true;
    }
    if (!scene.id) {
        if (target.id) BeginTextureMode(target);
        return;
    }
    auto surface=scene;
    if (buffer) surface.id=buffer;
    BeginTextureMode(surface);
}

void Post::finish(RenderTexture2D target) {
    if (!scene.id) return;
    int width=scene.texture.width;
    EndTextureMode();
    if (buffer) {
        glBindFramebuffer(GL_READ_FRAMEBUFFER,buffer);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,scene.id);
        glBlitFramebuffer(0,0,width,720,0,0,width,720,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
    bool glow=bloomOn && bloom.id && filter.id && filter.id!=rlGetShaderIdDefault();
    if (glow) {
        BeginTextureMode(bloom);
        BeginShaderMode(filter);
        show(scene.texture,width/4,180);
        EndShaderMode();
        EndTextureMode();
    }
    if (target.id) BeginTextureMode(target);
    show(scene.texture,width,720);
    if (glow) {
        BeginBlendMode(BLEND_ADDITIVE);
        show(bloom.texture,width,720);
        EndBlendMode();
    }
}
