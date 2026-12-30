#include "NNMovementSocket.h"
#include "DebugPlugin/DebugHelper.h"

ANNMovementSocket* ANNMovementSocket::movementIntancePtr = nullptr;

void ANNMovementSocket::MakeNNMovementSocketInstance(UWorld* World)
{
    if(NNMovementinstance()){
        return;
    }
    if (World){
        FActorSpawnParameters SpawnParams;
        SpawnParams.Name = TEXT("ANNMovementSocketActor");
        FVector Location = FVector::ZeroVector;
        FRotator Rotation = FRotator::ZeroRotator;
        ANNMovementSocket* Spawned = World->SpawnActor<ANNMovementSocket>(
            ANNMovementSocket::StaticClass(), Location, Rotation, SpawnParams
        );   
        movementIntancePtr = Spawned;
    }
}

void ANNMovementSocket::OnBeginPlaySetupHandleStructure(){
    requestHandle = new NNMovementRequestHandle();
    requestTickData = new FNNRequestHandleTickDataBase();



    //debug set wait for gt disabled, by default is false.
    //SetWaitForGtDisabled();
}

//is not used right now and serves mainly debug purposes
void ANNMovementSocket::SetWaitForGtDisabled(){
    //debug set wait for gt disabled, by default is false.
    NNMovementRequestHandle *handle = GetHandle();
    if (handle){
        handle->SetSkipWaitForGroundTruth(true);
    }
}

void ANNMovementSocket::OnBeginPlaySetupFrameNames(){
    //just as used with python process!
    //ANNPathFinderSF means ANNPathFinderSharedFrame
    frameNameRequest = "ANNMovementSFIN";
    frameNameResult = "ANNMovementSFRES";
    frameNameGroundThruth = "ANNMovementSFGT";
    frameNameBatch = "ANNMovementSFB";
    frameNameNNType = "ANNMovementSFNN";
    frameNameAutoRegressLoops = "ANNMovementLoops";
}

void ANNMovementSocket::OnBeginPlayLaunchPython(){
    LaunchPythonProcess(
        "MovementNNExtension", 
        "nnmovement_server.py", //local nnmovement_server.py, from this plugin
        "NNCommunicationPlugin", //hier ist python installiert.
        "venv/bin/python",
        {"PORT_5051"}
    ); 
}

NNMovementRequestHandle *ANNMovementSocket::GetHandle(){
    if(requestHandle){
        return static_cast<NNMovementRequestHandle *>(requestHandle);
    }
    return nullptr;
}

void ANNMovementSocket::BeginPlay(){
    Super::BeginPlay();
}



void ANNMovementSocket::TickSocketConnected(float deltatime){
    Super::TickSocketConnected(deltatime);
    // --- nothing needed here for now ---
    //TickTask();

    if(logConnection){
        DebugHelper::showScreenMessage("ANNMovementSocket::TickSocketConnected", FColor::Cyan);
    }
    
    
}

void ANNMovementSocket::Tick(float deltatime){
    Super::Tick(deltatime);
    UpdateAutogressLoopCount();
}


//something like that is not needed as Python can build this from 
//iterating with the self out and prediction data out wanted
//but its cleaner this way
void ANNMovementSocket::UpdateAutogressLoopCount(){
    if(NNMovementRequestHandle *handle = GetHandle()){
        int loops = handle->AutoRegressLoops();
        float asFloat = loops; //needed as shared memory is processed as float.

        /*
        FMemory::Memcpy ( 
            void* Dest,
            const void* Src,
            SIZE_T Count  (in bytes if using unit8*)
        )
        */

        TArray<uint8> buffer;
        buffer.SetNum(sizeof(float));
        FMemory::Memcpy(buffer.GetData(), &asFloat, sizeof(float));

        //write data to page
        if(buffer.Num() > 0){
            //frameManager.MakeSureExists(frameNameAutoRegressLoops, resultBytes);
            WriteData(frameNameAutoRegressLoops, buffer);
        }
    }
}

//// ---- interaction ----




// ---- subrscribe observer pattern ----
void ANNMovementSocket::PredictTrajectories(
    INNMovementInterface *interfaceNotify,
    AActor *actor
){
    if(actor){
        FString name = actor->GetName();
        if(requestHandle){
            requestHandle->PredictData(interfaceNotify, name, actor);
        }
    }
}




void ANNMovementSocket::EndPlay(const EEndPlayReason::Type EndPlayReason){
    if(movementIntancePtr == this){
        movementIntancePtr = nullptr;
    }
    Super::EndPlay(EndPlayReason);
}