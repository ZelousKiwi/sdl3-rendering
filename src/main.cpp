#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "main.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <vector>
#include <cstring>
#include <cstddef>
#include <unordered_map>



// global vars
static SDL_Window *window = NULL;
SDL_GPUDevice* device = NULL;

SDL_GPUShader* vertexShader;
SDL_GPUShader* fragmentShader; // can potentially removed of global if pipelineinfo func takes them as args 
SDL_GPUGraphicsPipeline* graphicsPipeline;
SDL_GPUBuffer* vertexBuff;
SDL_GPUBuffer* indexBuff;
SDL_GPUTexture* depthTexture;

int WinWidth = 900;
int WinHeight = 900;

struct vertexData{
    glm::vec3 pos;
    SDL_FColor colour;
};


std::vector<Uint16> indices;
std::vector<vertexData> vertices;
Uint32 indexBytesize;
Uint32 vertexByteSize;
SDL_FColor GREEN = {89.0f/255.0f, 186.0f/255.0f, 89.0f/255.0f,1.0f};
SDL_FColor BLUE = {121.0f/255.0f, 232.0f/255.0f, 242.0f/255.0f,1.0f};

glm::mat4 projMat;
glm::mat4 viewMat;
glm::mat4 modelMat;

float moveSpeed = 5.0f;
float sensitivity = 0.4;
bool toggleCamera = false;
glm::vec2 mouseMove = {0,0};
glm::vec3 upDir = glm::vec3(0.0f, 1.0f, 0.0f);

struct Camera{
    glm::vec3 pos;
    glm::vec3 center;
};
struct Look{
    float yaw;
    float pitch;
};
Look look{
    0.0f,
    0.0f
};
Camera camera{
    {3,3,3},
    {0,0,0}
};
std::unordered_map<SDL_Scancode, bool> keyDown;


glm::vec3 roationAxis(0.0f,1.0f,0.0f);
float rotateAngle = 0.0f;
float rotationSpeed = glm::radians(90.0f);
struct alignas(16) UBO{
    glm::mat4 mvp;
};

std::vector<Uint16> baseIndex = {
    0, 1, 2,  2, 3, 0, // Front
    1, 5, 6,  6, 2, 1, // Right
    5, 4, 7,  7, 6, 5, // Back
    4, 0, 3,  3, 7, 4, // Left
    4, 5, 1,  1, 0, 4, // Top
    3, 2, 6,  6, 7, 3  // Bottom
};


Uint64 lastTicks = SDL_GetTicks();





SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_SetLogPriorities(SDL_LOG_PRIORITY_VERBOSE);
    
    window = SDL_CreateWindow("renderer try 4",WinWidth,WinHeight,SDL_WINDOW_RESIZABLE);
    device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV,true,NULL);
    SDL_ClaimWindowForGPUDevice(device,window);

    // bool success = SDL_SetWindowRelativeMouseMode(window, true);

    vertexShader = loadShader("../shaders/shader.spv.vert"
        ,SDL_GPU_SHADERSTAGE_VERTEX,1
    );
    fragmentShader = loadShader("../shaders/shader.spv.frag"
        ,SDL_GPU_SHADERSTAGE_FRAGMENT,0
    );


    boxAt(0,0,0,1);

    if(indices.size() == 0 || vertices.size() == 0){
        std::cout << "No indices or vertices" << std::endl;
        return SDL_APP_SUCCESS;
    }

    indexBytesize = indices.size() * sizeof(indices[0]);
    vertexByteSize = vertices.size() * sizeof(vertices[0]);

    SDL_GPUTextureCreateInfo depthStnInfo = createDepthstencilInfo();
    
    depthTexture = SDL_CreateGPUTexture(device,&depthStnInfo);

    SDL_GPUBufferCreateInfo vertInfo = createBufferInfo(SDL_GPU_BUFFERUSAGE_VERTEX,vertexByteSize);
    vertexBuff = SDL_CreateGPUBuffer(device,
        &vertInfo
    );
    SDL_GPUBufferCreateInfo indexInfo = createBufferInfo(SDL_GPU_BUFFERUSAGE_INDEX,indexBytesize);
    indexBuff = SDL_CreateGPUBuffer(device,
        &indexInfo
    );


    //
    
    SDL_GPUTransferBufferCreateInfo transferInfo{};
    transferInfo.size = vertexByteSize + indexBytesize;
    transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    SDL_GPUTransferBuffer* transferBuff = SDL_CreateGPUTransferBuffer(device, &transferInfo);


    void* transferMem = SDL_MapGPUTransferBuffer(device, transferBuff, false);
    std::memcpy(transferMem,vertices.data(),vertexByteSize); // from cstring
    std::memcpy(static_cast<Uint8*>(transferMem) + vertexByteSize,indices.data(),indexBytesize);
    SDL_UnmapGPUTransferBuffer(device,transferBuff);


    SDL_GPUCommandBuffer* copyCmdBuff = SDL_AcquireGPUCommandBuffer(device);
    SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(copyCmdBuff);



    SDL_GPUTransferBufferLocation vertLoc = createTransferBuffLoc(transferBuff,0);;
    SDL_GPUBufferRegion vertDest = createBuffDest(vertexBuff, vertexByteSize);
    SDL_UploadToGPUBuffer(copyPass, &vertLoc, &vertDest, false);

    SDL_GPUTransferBufferLocation indexLoc = createTransferBuffLoc(transferBuff,vertexByteSize);
    SDL_GPUBufferRegion indexDest = createBuffDest(indexBuff,indexBytesize);
    SDL_UploadToGPUBuffer(copyPass, &indexLoc, &indexDest, false);

    SDL_EndGPUCopyPass(copyPass);
    SDL_SubmitGPUCommandBuffer(copyCmdBuff);

    SDL_ReleaseGPUTransferBuffer(device,transferBuff);

    //

    SDL_GPUColorTargetDescription colourTargetDescriptions[1];
    colourTargetDescriptions[0] = {};
    colourTargetDescriptions[0].format = SDL_GetGPUSwapchainTextureFormat(device, window);




    SDL_GPUVertexBufferDescription vertexBuffdesc{};
    vertexBuffdesc.slot = 0;
    vertexBuffdesc.pitch = sizeof(vertexData);
    static SDL_GPUVertexAttribute vertAttr[] = {
        { 
            0,
            0,
            SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
            (Uint32)offsetof(vertexData,pos)
        },
        { 
            1,
            0,
            SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4,
            (Uint32)offsetof(vertexData,colour)
        }
    };
    static SDL_GPUVertexInputState vertInpState{};
    vertInpState.num_vertex_buffers = 1;
    vertInpState.vertex_buffer_descriptions = &vertexBuffdesc;
    vertInpState.num_vertex_attributes = static_cast<Uint32>(std::size(vertAttr));
    vertInpState.vertex_attributes = vertAttr; // possible error recheck 

    SDL_GPUGraphicsPipelineTargetInfo pipTargetInfo = createPipelineTargetInfo(
        colourTargetDescriptions
    );

    SDL_GPUGraphicsPipelineCreateInfo pipelineInfo = createPipelineInfo(vertInpState,pipTargetInfo);


    graphicsPipeline = SDL_CreateGPUGraphicsPipeline(device,&pipelineInfo);


    SDL_ReleaseGPUShader(device, vertexShader);
    SDL_ReleaseGPUShader(device, fragmentShader);


    
    projMat = glm::perspective(glm::radians(70.0f), (float)WinWidth/(float)WinHeight,
     0.01f, 1000.0f
    );

    return SDL_APP_CONTINUE;
}








SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;
    }
    if(event->type == SDL_EVENT_WINDOW_RESIZED){
        SDL_GetWindowSize(window, &WinWidth, &WinHeight);
        projMat = glm::perspective(glm::radians(70.0f), (float)WinWidth/(float)WinHeight,
         0.01f, 1000.0f
        );
        if (depthTexture) {
            SDL_ReleaseGPUTexture(device, depthTexture);
        }
        SDL_GPUTextureCreateInfo depthStnInfo = createDepthstencilInfo();
        depthTexture = SDL_CreateGPUTexture(device, &depthStnInfo);
    }
    if (event->type == SDL_EVENT_KEY_DOWN) {
        keyDown[event->key.scancode] = true;
        if (event->key.scancode == SDL_SCANCODE_Q && !event->key.repeat) {
            toggleCamera = !toggleCamera;
        }
    }
    if(event->type == SDL_EVENT_KEY_UP){
        keyDown[event->key.scancode] = false;
    }
    if(event->type == SDL_EVENT_MOUSE_MOTION){
        mouseMove.x += event->motion.xrel;
        mouseMove.y += event->motion.yrel;
    }


    return SDL_APP_CONTINUE;
}







SDL_AppResult SDL_AppIterate(void *appstate)
{
    Uint64 newTicks = SDL_GetTicks();
    float deltaTime = (float)(newTicks-lastTicks)/1000.0f;
    lastTicks = newTicks;

    SDL_GPUCommandBuffer* cmdBuffer = SDL_AcquireGPUCommandBuffer(device);

    SDL_GPUTexture* swapChainTexture;
    Uint32 width, height;
    SDL_WaitAndAcquireGPUSwapchainTexture(cmdBuffer,window,&swapChainTexture,&width,&height);

    rotateAngle += rotationSpeed * deltaTime;
    modelMat =  glm::translate(glm::mat4(1.0f),glm::vec3(0.0f, 0.0f, -5.0f)) * 
                glm::rotate(glm::mat4(1.0f),rotateAngle,roationAxis
    );
    updateCamera(deltaTime);
    mouseMove = {0,0};
    
    viewMat = glm::lookAt(camera.pos,camera.center,{0,1,0});

    UBO ubo;
    ubo.mvp = projMat * viewMat * modelMat;
    
    if(swapChainTexture != NULL)
    {
        // for background colour
        SDL_GPUColorTargetInfo colourTarget{};
        colourTarget.texture = swapChainTexture;
        colourTarget.clear_color = {200/255.0f, 200/255.0f, 200/255.0f, 255/255.0f};
        colourTarget.load_op = SDL_GPU_LOADOP_CLEAR;
        colourTarget.store_op = SDL_GPU_STOREOP_STORE;
        //
        
        SDL_GPUDepthStencilTargetInfo depthTargetInfo = createDepTargetInfo();
        
        SDL_GPURenderPass* renderPass = SDL_BeginGPURenderPass(cmdBuffer,&colourTarget,1,
            &depthTargetInfo
        );
        
        SDL_BindGPUGraphicsPipeline(renderPass,graphicsPipeline);

        SDL_GPUBufferBinding vertBind = createBuffBind(vertexBuff,0);
        SDL_BindGPUVertexBuffers(renderPass, 0,
            &vertBind,1
        );
        SDL_GPUBufferBinding indexBind = createBuffBind(indexBuff,0);
        SDL_BindGPUIndexBuffer(renderPass,
            &indexBind,SDL_GPU_INDEXELEMENTSIZE_16BIT
        );
        SDL_PushGPUVertexUniformData(cmdBuffer, 0, &ubo, sizeof(ubo));
        SDL_DrawGPUIndexedPrimitives(renderPass,indices.size(),1,0,0,0);
        SDL_EndGPURenderPass(renderPass);

    }



    SDL_SubmitGPUCommandBuffer(cmdBuffer);

    return SDL_APP_CONTINUE;
}









void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    SDL_ReleaseGPUTexture(device, depthTexture);
    SDL_ReleaseGPUBuffer(device, vertexBuff);
    SDL_ReleaseGPUBuffer(device,indexBuff);
    SDL_ReleaseGPUGraphicsPipeline(device, graphicsPipeline);
    SDL_DestroyGPUDevice(device);
    SDL_DestroyWindow(window);
}





SDL_GPUShader* loadShader(const char* shaderPath, SDL_GPUShaderStage shaderStage,Uint32 uniBuff){
    size_t shaderBinSize;
    void* shaderBin = SDL_LoadFile(shaderPath,&shaderBinSize);

    SDL_GPUShaderCreateInfo shaderInfo{};
    shaderInfo.code_size = shaderBinSize;
    shaderInfo.code = (Uint8*)shaderBin;
    shaderInfo.entrypoint = "main";
    shaderInfo.format = SDL_GPU_SHADERFORMAT_SPIRV;
    shaderInfo.stage = shaderStage;
    shaderInfo.num_storage_buffers = 0;
    shaderInfo.num_storage_textures = 0;
    shaderInfo.num_uniform_buffers = uniBuff;
    SDL_GPUShader* crShad = SDL_CreateGPUShader(device,&shaderInfo);
    SDL_free(shaderBin);

    return crShad;
}
SDL_GPUGraphicsPipelineTargetInfo createPipelineTargetInfo(SDL_GPUColorTargetDescription colDesc[1]){
    SDL_GPUGraphicsPipelineTargetInfo tarInf{};
    tarInf.color_target_descriptions = colDesc;
    tarInf.num_color_targets = 1;
    tarInf.has_depth_stencil_target = true;
    tarInf.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D24_UNORM;
    return tarInf;
}
SDL_GPUGraphicsPipelineCreateInfo createPipelineInfo(SDL_GPUVertexInputState vertinp,
     SDL_GPUGraphicsPipelineTargetInfo tarInfo
    ){
    SDL_GPUGraphicsPipelineCreateInfo pipInfo{};
    pipInfo.vertex_shader = vertexShader;
    pipInfo.fragment_shader = fragmentShader;
    pipInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pipInfo.vertex_input_state = vertinp;
    pipInfo.depth_stencil_state = createDepthStencilState();
    pipInfo.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_BACK;
    pipInfo.target_info = tarInfo;
    pipInfo.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pipInfo.rasterizer_state.front_face = SDL_GPU_FRONTFACE_CLOCKWISE;

    return pipInfo;

}
SDL_GPUTextureCreateInfo createDepthstencilInfo(){
    SDL_GPUTextureCreateInfo dpt{};
    dpt.format = SDL_GPU_TEXTUREFORMAT_D24_UNORM;
    dpt.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    dpt.width = (Uint32)WinWidth;
    dpt.height = (Uint32)WinHeight;
    dpt.layer_count_or_depth = 1;
    dpt.num_levels = 1;
    return dpt;
}
SDL_GPUDepthStencilTargetInfo createDepTargetInfo(){
    SDL_GPUDepthStencilTargetInfo dptTInf{};
    dptTInf.texture = depthTexture;
    dptTInf.load_op = SDL_GPU_LOADOP_CLEAR;
    dptTInf.clear_depth = 1;
    dptTInf.store_op = SDL_GPU_STOREOP_DONT_CARE;
    return dptTInf;
}
SDL_GPUDepthStencilState createDepthStencilState(){
    SDL_GPUDepthStencilState dep{};
    dep.enable_depth_test = true;
    dep.enable_depth_write = true;
    dep.compare_op = SDL_GPU_COMPAREOP_LESS;
    return dep;
}
SDL_GPUBufferCreateInfo createBufferInfo(SDL_GPUBufferUsageFlags usg, Uint32 sz){
    SDL_GPUBufferCreateInfo buffInfo{};
    buffInfo.usage = usg;
    buffInfo.size = sz;
    return buffInfo;
}
SDL_GPUTransferBufferLocation createTransferBuffLoc(SDL_GPUTransferBuffer* buff, Uint32 off){
    SDL_GPUTransferBufferLocation location{};
    location.transfer_buffer = buff;
    location.offset = off;
    return location;
}
SDL_GPUBufferRegion createBuffDest(SDL_GPUBuffer* buff, Uint32 sz){
    SDL_GPUBufferRegion dest{};
    dest.buffer = buff;
    dest.size = sz;
    return dest;
}
SDL_GPUBufferBinding createBuffBind(SDL_GPUBuffer* buff, Uint32 off){
    SDL_GPUBufferBinding buffBind{};
    buffBind.buffer = buff;
    buffBind.offset = off;
    return buffBind;
}

void updateCamera(float dt){
    glm::vec2 moveInp = {0,0};
    if(keyDown[SDL_SCANCODE_W]) moveInp.y = 1;
    else if(keyDown[SDL_SCANCODE_S]) moveInp.y = -1;
    if(keyDown[SDL_SCANCODE_A]) moveInp.x = -1;
    else if(keyDown[SDL_SCANCODE_D]) moveInp.x = 1;
    // std::cout << "[" << mouseMove.x << "," << mouseMove.y << "]" << std::endl;

    glm::mat3 lookMat = glm::mat3(1.0f);
    if(toggleCamera == true){

        glm::vec2 lookInp = mouseMove * sensitivity;
        look.yaw = glm::mod(look.yaw - lookInp.x, 360.0f);
        look.pitch = look.pitch - lookInp.y;
        if (look.pitch > 89.0f)  look.pitch = 89.0f;
        if (look.pitch < -89.0f) look.pitch = -89.0f;

    }
    glm::mat4 tempLookMat = glm::mat4(1.0f);
    tempLookMat = glm::rotate(tempLookMat, glm::radians(look.yaw), glm::vec3(0.0f, 1.0f, 0.0f));
    tempLookMat = glm::rotate(tempLookMat, glm::radians(look.pitch), glm::vec3(1.0f, 0.0f, 0.0f));

    lookMat = glm::mat3(tempLookMat);
    
    glm::vec3 forward = lookMat * glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 right   = lookMat * glm::vec3(1.0f, 0.0f, 0.0f);

    glm::vec3 moveDir = forward * moveInp.y + right * moveInp.x;
    glm::vec3 normMov =  glm::normalize(moveDir);
    if (glm::any(glm::isnan(normMov))) {
        normMov = glm::vec3(0.0f);
    }
    glm::vec3 motion = normMov * moveSpeed * dt;

    camera.pos += motion;
    camera.center = camera.pos + forward;
}



void boxAt(float x, float y, float z , float side){
    Uint16 indexOffset = vertices.size();

    vertices.push_back({{x+side/2, y+side/2, z+side/2},GREEN});
    vertices.push_back({{x-side/2, y+side/2, z+side/2},GREEN});
    vertices.push_back({{x-side/2, y-side/2, z+side/2},GREEN});
    vertices.push_back({{x+side/2, y-side/2, z+side/2},GREEN});

    vertices.push_back({{x+side/2, y+side/2, z-side/2},BLUE});
    vertices.push_back({{x-side/2, y+side/2, z-side/2},BLUE});
    vertices.push_back({{x-side/2, y-side/2, z-side/2},BLUE});
    vertices.push_back({{x+side/2, y-side/2, z-side/2},BLUE});

    for (Uint16 num : baseIndex) {
        indices.push_back(num + indexOffset);
    }
}
