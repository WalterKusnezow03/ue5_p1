#pragma once

#include "CoreMinimal.h"

class GAMECORE_API FCameraStruct {

public:

    float VerticalFOV = 0.0f; //alpha angle
    float AspectRatio = 0.0f;
    float HorizontalFOV = 0.0f; //alpha angle

    //in tan(alpha) measurement
    float heightFromFOV = 0.0f;
    float widthFromFOV = 0.0f;

    //in viewport resolution
    float heightFromResolution = 0.0f;
    float widthFromResolution = 0.0f;

    void Extract(UCameraComponent *comp);

private:
    void ExtractViewPortSize(USceneComponent *comp);
    float ExtractTanAlphaSize(float fovAngleDegrees);
};

class GAMECORE_API CameraUtil {

public:
    /** 
     * Finds matching depth for Camera where a world width and height fit inside
     * the Frustum. (Only for Perspective Camera)
     */
    static float FindDepthFor(UCameraComponent *camera, float widht, float height, float defaultDepth);

private:
    static float FindDepthFor(float fovAngleDegrees, float targetHeightTanAlpha);
    static float FindDepthFor(FCameraStruct& data, float width, float height, float defaultDepth);

    static float FindDepthWithResolutionFor(float sizeFull, float targetHeightTanAlpha);

    static bool ParametersValid(FCameraStruct &data, float widht, float height);
    static bool ParameterValid(float value);
};