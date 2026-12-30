#include "FMovementONNXModelsetup.h"

FMovementONNXModelsetup::FMovementONNXModelsetup(){
    SetupOnConstruct(); //default
}


void FMovementONNXModelsetup::SetupOnConstruct(){
    InitInputAndOutputNames();
    // W=1, H=20 Tokens, Channels=4 (x,y,z,t) -> ONNX Input {1,4,20,1}
    InitTensor(1, 20, 4);
    FString tmp = MakeFilePath();
}

bool FMovementONNXModelsetup::IsValid(){
    return true;
}

FString FMovementONNXModelsetup::MakeFilePath(){
    FString pluginName = "MovementNNExtension";
    FString fileName = ONNXFileName();
    savedFilePath = FONNXModelsetupBase::MakeFilePath(pluginName, fileName);
    return savedFilePath;
}

FString FMovementONNXModelsetup::ONNXFileName(){
    return "netB_ONNX.onnx";
}

void FMovementONNXModelsetup::InitInputAndOutputNames(){
    InputNames = { "input" };
    OutputNames = { "output" };
}
