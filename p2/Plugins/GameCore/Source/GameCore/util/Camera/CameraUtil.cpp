#include "CameraUtil.h"
#include "Engine/GameViewportClient.h"


void FCameraStruct::ExtractViewPortSize(USceneComponent *comp){
    if(comp){
        if(UWorld *world = comp->GetWorld()){
            if (UGameViewportClient* viewport = world->GetGameViewport()){
                FVector2D viewPortResolution;
                viewport->GetViewportSize(viewPortResolution);

                heightFromResolution = viewPortResolution.X;
                widthFromResolution = viewPortResolution.Y;
            }
        }
    }
}

void FCameraStruct::Extract(UCameraComponent *comp){
    if(comp){
        HorizontalFOV = comp->FieldOfView;
        AspectRatio = comp->AspectRatio;

        VerticalFOV = FMath::RadiansToDegrees(
            2.0f * FMath::Atan(
                FMath::Tan(FMath::DegreesToRadians(HorizontalFOV) * 0.5f)
                / AspectRatio
            )
        );

        heightFromFOV = ExtractTanAlphaSize(VerticalFOV);
        widthFromFOV = ExtractTanAlphaSize(HorizontalFOV);

        ExtractViewPortSize(comp);
    }
}


float FCameraStruct::ExtractTanAlphaSize(float fovAngleDegrees){
    //tan Alpha ist die gesamte spannweite der (near) pane 
    //-> aber eines halben dreiecks mit dem öffnungswinkel alpha, dann * 2 um
    //auf ganze grösse zu skallieren. 
    float halfAngle = FMath::DegreesToRadians(fovAngleDegrees) * 0.5f;
    float tanAlpha = FMath::Tan(halfAngle);
    float sizeFull = 2.0f * tanAlpha;
    return sizeFull;
}





float CameraUtil::FindDepthFor(UCameraComponent *camera, float widht, float height, float defaultDepth){
    if(!camera){
        return defaultDepth;
    }
    FCameraStruct made;
    made.Extract(camera);
    return FindDepthFor(made, widht, height, defaultDepth);
}

float CameraUtil::FindDepthFor(FCameraStruct& data, float width, float height, float defaultDepth)
{
    if(!ParametersValid(data, width, height)){
        return defaultDepth;
    }

    //das funktioniert immernoch nicht und ist scheinbar einfach falsch.

    // Die größere Tiefe stellt sicher, dass Breite und Höhe gleichzeitig passen.
    //return FMath::Max(FindDepthFor(data.HorizontalFOV, width), FindDepthFor(data.VerticalFOV, height));

    //testing needed! 
    float sizeA = FMath::Max(FindDepthFor(data.HorizontalFOV, width), FindDepthFor(data.VerticalFOV, height));
    float sizeB = FMath::Max(
        FindDepthWithResolutionFor(data.heightFromResolution, height), 
        FindDepthWithResolutionFor(data.widthFromResolution, width)
    );
    return sizeA;

    //return FMath::Max(sizeA, sizeB);
}

bool CameraUtil::ParametersValid(FCameraStruct &data, float widht, float height){
    return 
    ParameterValid(widht) && 
    ParameterValid(height) && 
    ParameterValid(data.HorizontalFOV) &&
    ParameterValid(data.VerticalFOV);
}

bool CameraUtil::ParameterValid(float value){
    return FMath::IsFinite(value) && value > 0.0f;
}



float CameraUtil::FindDepthFor(float fovAngleDegrees, float targetHeightTanAlpha){
    float halfAngle = FMath::DegreesToRadians(fovAngleDegrees) * 0.5f;
    float tanAlpha = FMath::Tan(halfAngle);
    float sizeFull = 2.0f * tanAlpha;
    //nach dem strahlensatz wenn g die tanA ist und a die tiefe
    //g1 / a1 = g2 / a2
    //a2 = (g2 * a1) / g1

    //a1 ist einheitlich 1 
    //g1 ist die screen size

    // a2 = (g2 * a1) / g1
    //return targetHeightTanAlpha / sizeFull;
    return FindDepthWithResolutionFor(sizeFull, targetHeightTanAlpha);
}

float CameraUtil::FindDepthWithResolutionFor(float sizeFull, float targetHeightTanAlpha){
    //nach dem strahlensatz wenn g die tanA ist und a die tiefe
    //g1 / a1 = g2 / a2
    //a2 = (g2 * a1) / g1

    //a1 ist einheitlich 1 
    //g1 ist die screen size

    // a2 = (g2 * a1) / g1
    return targetHeightTanAlpha / sizeFull;
}



