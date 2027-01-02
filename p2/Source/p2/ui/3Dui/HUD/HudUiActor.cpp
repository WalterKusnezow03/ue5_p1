#include "HudUiActor.h"
#include "AssetEnumCollection/assetEnums/Eui3DWidgetEnum.h"
#include "AssetPlugin/gamestart/assetManager.h"
#include "DebugPlugin/DebugHelper.h"
#include "CoreMath/Matrix/MMatrix.h"
#include "GameCore/util/Camera/CameraUtil.h"

AHudUiActor *AHudUiActor::instance = nullptr;


void AHudUiActor::BeginPlay(){
    Super::BeginPlay();
    EnableCollision(false);
    debugUiActorName = TEXT("AHudUiActor");
}

//tries to attach to camera if possible and fitted size
AHudUiActor *AHudUiActor::MakeInstanceAsCameraAttached(
    UWorld *world, 
    USceneComponent *attachTo,
    FVector relativeLocation,
    float defaultDepth
){
    AHudUiActor *made = MakeInstance(world, attachTo, relativeLocation);
    if(made){
        made->AttachToSceneCameraFitted(attachTo, defaultDepth);
    }
    return made;
}

AHudUiActor *AHudUiActor::MakeInstance(
    UWorld *world, 
    USceneComponent *attachTo,
    FVector relativeLocation
){
    if(!attachTo){
        return nullptr;
    }
    if(instance){
        instance->AttachToScene(attachTo);
        return instance;
    }
    if(!world){
        return nullptr;
    }

    UClass *SpawnClass = nullptr;

    if(assetManager *a = assetManager::instance()){
        SpawnClass = a->Find<Eui3DWidgetEnum, UClass>(Eui3DWidgetEnum::EPlayerHud);
    }
    if(!SpawnClass){
        DebugHelper::logMessage("AHudUiActor:: Hud BP not found");
        return nullptr;
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    FVector Location(0, 0, 0);
    AHudUiActor *spawned = world->SpawnActor<AHudUiActor>(
        SpawnClass,
        Location,
        FRotator::ZeroRotator,
        SpawnParams
    );

    if (!spawned)
    {
        DebugHelper::logMessage("AHudUiActor::MakeInstance - Spawn actor failed");
        return nullptr;
    }
    DebugHelper::logMessage("AHudUiActor:: Hud Spawn Success");

    

    //attach
    spawned->AttachToScene(attachTo);
    spawned->SetActorRelativeLocation(relativeLocation);
    spawned->SetPlayerReference(attachTo->GetOwner());
    instance = spawned;

    return spawned;
}

void AHudUiActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    Super::EndPlay(EndPlayReason);
    instance = nullptr;
}

void AHudUiActor::AttachToScene(USceneComponent *attachTo){
    if(attachTo){
        AttachToComponent(attachTo, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    }
}

void AHudUiActor::AttachToSceneCameraFitted(USceneComponent *attachTo, float defaultDepth){
    if(attachTo){
        AttachToScene(attachTo);
        if(UCameraComponent *castedCamera = Cast<UCameraComponent>(attachTo)){
            float xMax, yMax;
            GetMeshDataWorldSize(xMax, yMax);

            float depth = CameraUtil::FindDepthFor(castedCamera, xMax, yMax, defaultDepth);
            

            DebugHelper::logMessage("AHudUiActor::AttachToSceneCameraFitted Found Depth ", depth);
            FVector location(depth, 0.0f, 0.0f);
            SetActorRelativeLocation(location);
        }
    }
}





void AHudUiActor::SetPlayerReference(AActor *actor){
    if(actor){
        player = actor;
    }
}

UHudUiWidget *AHudUiActor::GetHudWidget(){
    return GetWidget<UHudUiWidget>();
}

void AHudUiActor::GetMeshDataWorldSize(float &xMax, float &yMax){
    GetMeshDataResolutionSize(xMax, yMax);
    float scale = GetMeshDataScaling();
    xMax *= scale;
    yMax *= scale;
}

void AHudUiActor::GetMeshDataResolutionSize(float &xMax, float &yMax){
    xMax = 1920.0f;
    yMax = 1080.0f;
}


float AHudUiActor::GetMeshDataScaling(){
    return 0.1f; //scaling factor to scale down mesh data in world space.
}

//init on beginplay
void AHudUiActor::CreateWidgetMeshData(){
    if(!bMeshDataCreated && Widget){
        float xMax, yMax;
        GetMeshDataResolutionSize(xMax, yMax);

        /*
        1-->2
        |   |
        0<--3
        */

        FVector v0(0, 0, 0);
        FVector v1(0, 0, yMax);
        FVector v2(0, xMax, yMax);
        FVector v3(0, xMax, 0);

        MeshData &data = Widget->GetMeshDataRef();
        data.append(v0,v1,v2);
        data.append(v0,v2,v3);
        data.centerMesh();

        MMatrix scale;
        float factor = GetMeshDataScaling();
        scale.scale(factor, factor, factor);
        data.transformAllVertecies(scale);

        FVector2D uv0(0, 1);
        FVector2D uv1(0, 0);
        FVector2D uv2(1, 0);
        FVector2D uv3(1, 1);
        data.appendUvs(uv0, uv1, uv2);
        data.appendUvs(uv0, uv2, uv3);

        data.calculateNormals();
        //data.flipNormals(); //shit happens
        data.flipWindingOrder();

        bMeshDataCreated = true;

        SetDrawSize(FVector2D(xMax, yMax));
    }
}



void AHudUiActor::Update(FPlayerStatus &playerStatus){
    if(UHudUiWidget *found = GetHudWidget()){
        found->UpdateWidget(playerStatus);
    }
}



void AHudUiActor::Tick(float deltatime){
    Super::Tick(deltatime);

    InitMiniMapIfNeeded();
    if (UHudUiWidget *found = GetHudWidget()){
        found->Tick(deltatime);
    }
}


//// ------ Mini Map ------

void AHudUiActor::InitMiniMapIfNeeded(){
    if(!player){
        return;
    }

    if(bWasMiniMapInited == false){
        if (UHudUiWidget *found = GetHudWidget())
        {
            if(found->InitMiniMap(player)){
                bWasMiniMapInited = true;
            }
            
        }
        
    }
}

void AHudUiActor::RegisterActorToMiniMap(AActor *actor, EMarkerType type){
    if(actor){
        if (UHudUiWidget *found = GetHudWidget()){
            found->RegisterActorToMiniMap(actor, type);
        }
    }
}

void AHudUiActor::UnRegisterActorFromMiniMap(AActor *actor){
    if(actor){
        if (UHudUiWidget *found = GetHudWidget()){
            found->UnRegisterActorFromMiniMap(actor);
        }
    }
}



