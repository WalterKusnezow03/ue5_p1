#include "vehicleBase.h"
#include "DebugPlugin/DebugHelper.h"

AvehicleBase::AvehicleBase(){
    driverInterface = nullptr;
    PrimaryActorTick.bCanEverTick = true;
}

void AvehicleBase::BeginPlay(){
    copyTransformOnStart();
    driverInterface = nullptr;
    SetActorTickEnabled(true);
}

void AvehicleBase::EndPlay(const EEndPlayReason::Type EndPlayReason){
    driverInterface = nullptr;
    requestUnseat = false;
    Super::EndPlay(EndPlayReason);
}

void AvehicleBase::copyTransformOnStart(){
    FVector currentLocation = GetActorLocation();
    translation.setTranslation(currentLocation);

    FRotator r = GetActorRotation();
    rotation.setRotation(r);
}

void AvehicleBase::UpdateVehicleRotation(MMatrix &rotationIn){
    //update rotation matrix
    rotation = rotationIn;

    FRotator rotator = rotation.extractRotator();
    SetActorRotation(rotator);
}

void AvehicleBase::Tick(float deltatime){
    Super::Tick(deltatime);
    processPlayerInputUnseatCheck(deltatime);
}

void AvehicleBase::processPlayerInputUnseatCheck(float deltatime){
    TickUnseatTimer(deltatime);
    ExitVehicleIfRequested();
}

void AvehicleBase::ExitVehicleIfRequested(){
    if(HasDriver()){

        bool tryUnseat = false;
        InputContainer &inputRef = driverInterface->input();
        if(inputRef.interactKeyWasPressed()){
            //gets key until copied (is Cached otherwise)
            //requestUnseat = true;
            tryUnseat = true;
        }
        if(tryUnseat && canUnseat()){
            requestUnseat = true;
        }

        //if already requested the timer is running
        //and can be checked for "unseat"
        if(requestUnseat && canUnseat()){
            //requestUnseat = false;
            //driverInterface = nullptr; //unseats the driver since the reference is removed
            //resetUnseatTimer();
            UnseatDriverWithTimeReset();
        }
    }
}

bool AvehicleBase::HasDriver(){
    return driverInterface != nullptr;
}

void AvehicleBase::UnseatDriverWithTimeReset(){
    requestUnseat = false;
    resetUnseatTimer();
    UnseatDriver();
}

void AvehicleBase::UnseatDriver(){
    requestUnseat = false;
    if(HasDriver()){
        driverInterface->SetSeatedStatus(false);
        driverInterface = nullptr;
    }
}


MMatrix AvehicleBase::transform(){
    return translation * rotation; //M = T * R <-- lese richtung
}


FVector AvehicleBase::moveDirectionToLocalRotationSpace(FVector &dir){
    MMatrix rInverse = rotation;
    rInverse.transpose();
    return rInverse * dir;
}

FVector AvehicleBase::moveDirectionToWorldRotationSpace(FVector &dir){
    return rotation * dir;
}

float AvehicleBase::velocity(){
    return velocityWorld.Size();
}



/*
float AvehicleBase::SlipAngle(){
    //find velocity and move to car rotation system
    FVector localMovementDirectionNormalized = velocityLocal.GetSafeNormal();

    //x axis ist immer forward
    FVector xAxis(1.0f, 0.0f, 0.0f);
    float slipAngle = FVector::DotProduct(
        localMovementDirectionNormalized, 
        xAxis
    ); //muss noch signiert werden! 

    if(slipAngle <= 0.01f){
        return 0.0f;
    }

    //normal.Z gibt winkel richtung an
    float sign = xAxis.X * localMovementDirectionNormalized.Y; // - ay * bx, rest fällt weg weil xAxis Y = 0 !
   
    
    //cos(theta) = a dot b // wenn a und b normalisiert
    slipAngle = std::acosf(slipAngle);
    slipAngle *= sign;

    return slipAngle;

}*/


float AvehicleBase::SlipAngle(){
    // Slip angle is the angle between vehicle heading and velocity direction
    // In local vehicle space: X is forward, Y is right
    
    // Clamp to avoid division by zero or noise when velocity is very small
    if(velocityLocal.Length() < 0.1f){
        return 0.0f;
    }
    
    FVector localVelocityNormalized = velocityLocal.GetSafeNormal();
    
    // atan2(Y, X) gives us the angle from forward (X) axis
    // Positive = sliding right, Negative = sliding left
    float slipAngle = std::atan2f(localVelocityNormalized.Y, localVelocityNormalized.X);
    
    return slipAngle;
}

void AvehicleBase::ForceToAcceleration(
    const FVector &force, 
    bool isInMeters,
    FVector &acceleration,
    float mass
){
    FVector accelerationMS2 = force / mass;
    if(isInMeters){
        acceleration = accelerationMS2 * 100.0f;
    }else{
        acceleration = accelerationMS2;
    }
}


/**
 * 
 * driver interaction
 * 
 */
void AvehicleBase::seatAsDriver(ISteeringinterface *driverIn){
    if(driverIn != nullptr){
        driverInterface = driverIn;
        DebugHelper::showScreenMessage("DRIVER SEAT", FColor::Cyan);
        DebugHelper::logMessage("AvehicleBase::seatAsDriver");
        resetUnseatTimer();

        driverIn->SetSeatedStatus(true);
    }
}

void AvehicleBase::resetUnseatTimer(){
    float time = 1.0f;
    unseatTimer.Begin(time);

    //reset unseat flag request aswell.
    requestUnseat = false;
}

void AvehicleBase::TickUnseatTimer(float deltaTime){
    unseatTimer.Tick(deltaTime);
}

bool AvehicleBase::canUnseat(){
    return unseatTimer.timesUp();
}




