#pragma once
#include <vector>

void boxAt(float x, float y, float z , float side);
SDL_GPUShader* loadShader(const char* shaderPath, SDL_GPUShaderStage shaderStage,Uint32 uniBuff);
SDL_GPUBufferCreateInfo createBufferInfo(SDL_GPUBufferUsageFlags usg, Uint32 sz);
SDL_GPUTransferBufferLocation createTransferBuffLoc(SDL_GPUTransferBuffer* buff, Uint32 off);
SDL_GPUBufferRegion createBuffDest(SDL_GPUBuffer* buff, Uint32 sz);
SDL_GPUBufferBinding createBuffBind(SDL_GPUBuffer* buff, Uint32 off);
