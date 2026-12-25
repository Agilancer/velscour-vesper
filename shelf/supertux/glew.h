// glew.h: SuperTux asks GLEW for its OpenGL. Here shelf/oldgl.c fetches all of it when the window is made, and there is nothing to ask for
#pragma once
#define GL_GLEXT_PROTOTYPES
#include <SDL_opengl.h>
#define GLEW_OK 0
#define GLEW_VERSION 1
#define GLEW_ARB_texture_non_power_of_two 1
#define GLEW_VERSION_3_3 0
static bool glewExperimental;
static inline GLenum glewInit() { return GLEW_OK; }
static inline const char *glewGetErrorString(GLenum) { return ""; }
static inline const char *glewGetString(GLenum) { return "none"; }
