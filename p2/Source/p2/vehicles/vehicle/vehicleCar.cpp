#include "vehicleCar.h"
#include "GameCore/Input/InputContainer.h"
#include "CoreMath/Matrix/MMatrix.h"
#include <algorithm>
#include "DebugPlugin/DebugHelper.h"


AvehicleCar *AvehicleCar::Construct(UWorld *world){
    if(world){
        UClass *toSpawn = AvehicleCar::StaticClass();
        if (toSpawn){
            //Initialize SpawnParams if needed
            FActorSpawnParameters SpawnParams;

            // Spawn the actor
            FVector location(0, 0, 25);
            AvehicleCar *spawned = world->SpawnActor<AvehicleCar>(
                toSpawn,
                location,
                FRotator::ZeroRotator,
                SpawnParams
            );
            return spawned;
        }
    }
    return nullptr;
}

AvehicleCar::AvehicleCar() : AvehicleBase(){
    PrimaryActorTick.bCanEverTick = true;
}


void AvehicleCar::BeginPlay(){
    Super::BeginPlay(); //needed for transform setup
    
    findWheels();
    findRearFrontDistance();

    //debug
    configRWD();
}

void AvehicleCar::findRearFrontDistance(){
    rearFrontDistance = 500.0f;
    if(frontRight != nullptr && rearRight != nullptr){
        FVector a = frontRight->GetActorLocation();
        FVector b = rearRight->GetActorLocation();
        rearFrontDistance = FVector::Dist(a, b);
    }
}

void AvehicleCar::configFWD(){
    // Vorderräder haben Traktion - nichts disablen!
    // Hinterräder nur Lenkung
    if(rearRight != nullptr) rearRight->disableTraction();
    if(rearLeft != nullptr) rearLeft->disableTraction();
}

void AvehicleCar::configRWD(){
    // Front wheels steering only (no traction)
    if(frontRight != nullptr) frontRight->disableTraction();
    if(frontLeft != nullptr) frontLeft->disableTraction();
    // Rear wheels have traction (enabled by default)
}

void AvehicleCar::configAWD(){
    // All wheels have traction (all enabled)
    // Nothing needs to be disabled
}


void AvehicleCar::findWheels(){
    
    TArray<UChildActorComponent*> ChildActorComponents;
    GetComponents(ChildActorComponents);
    for (UChildActorComponent* Comp : ChildActorComponents)
    {
        if (Comp && Comp->GetChildActor())
        {
            AActor *ChildActor = Comp->GetChildActor();
            if(ChildActor){
                FString name = Comp->GetName();
                DebugHelper::logMessage("debugvehicle child name ", name);
                Awheel *wheelCasted = Cast<Awheel>(ChildActor);
                if(wheelCasted != nullptr){
                    if(name.Contains("FrontRight")){
                        frontRight = wheelCasted;
                        //frontRight->disableTraction();
                    }
                    if(name.Contains("FrontLeft")){
                        frontLeft = wheelCasted;
                        //frontLeft->disableTraction();
                    }
                    if(name.Contains("RearRight")){
                        rearRight = wheelCasted;
                    }
                    if(name.Contains("RearLeft")){
                        rearLeft = wheelCasted;
                    }
                }
            }
        }
    }
}


/**
 * anmerkungen:
 * drehen sich die räder beim schlittern aktuell von alleine?
 * das ist komisch.
 * Dasd koordinaten system scheint nicht angepasst zu sein.
 * Es muss set copomponent rotation sein, auf einem self parent. 
 * (oder auch nicht, ich weiss es noch nicht.)
 * 
 * kann man partikel effekte haben bei driften?
 * wäre schön und dann besser sichtbar alles.
 */



void AvehicleCar::Tick(float deltaTime){
    Super::Tick(deltaTime);
    
    processDriverInput(deltaTime);
    TickWheels(deltaTime);
}

/// @brief processes the driver input container and applys gas and steering to the car
void AvehicleCar::processDriverInput(float deltatime){
    if(driverInterface != nullptr){

        //set location
        FVector seatLocation = GetActorLocation(); //erstmal so
        driverInterface->setDriverLocation(seatLocation); //update player position

        //input
        InputContainer &inputRef = driverInterface->input();
        pushGasPedal(inputRef.forwardAxisValue());
        steer(deltatime, inputRef.rightAxisValue());

    }else{
        pushGasPedal(0.0f);
    }
}


void AvehicleCar::steer(float deltatime, float scalarDirection){
    float steer = steerSpeedRadPerSecond * deltatime * scalarDirection;
    if(frontRight != nullptr && frontLeft != nullptr){
        frontRight->addYaw(steer);
        frontLeft->addYaw(steer);
        
        
        //frontLeft->copyRotation(frontRight);
    }
}

void AvehicleCar::pushGasPedal(float scalar){
    //clamp
    scalar = std::min(scalar, 1.0f);
    scalar = std::max(scalar, 0.0f);

    gasPedalScalar = scalar;

    //ok
    if(showScreenLog && false) DebugHelper::showScreenMessage("gas pedal ", (float) scalar);
}

/// @brief reduces acceleration if brake > 0.0f, otherwise 1.0f
/// @return 
float AvehicleCar::brakeScalar(){
    float brake = 0.0f;
    float invert = 1.0f - brake;
    return invert;
}

float AvehicleCar::radPerSecondAcceleration(){
    return gasPedalScalar * brakeScalar() * accelerationOfMotor;
}

void AvehicleCar::TickWheels(float deltaTime){
    FVector deltaDirection(0, 0, 0);

    float radPerSecond = radPerSecondAcceleration();
    DebugHelper::logMessage(FString::Printf(
        TEXT("AvehicleCar::TickWheels pedal=%.4f motorAcceleration=%.4f angularAcceleration=%.4f deltaTime=%.4f"),
        gasPedalScalar,
        accelerationOfMotor,
        radPerSecond,
        deltaTime
    ));
    /**
     * muss angepasst werden auf die rad modis.
     */
    if(rearRight != nullptr){
        deltaDirection += rearRight->TickAngularAccelerationAndGetVelocity(radPerSecond, deltaTime, gasPedalScalar);
    } 
    if(rearLeft != nullptr){
        deltaDirection += rearLeft->TickAngularAccelerationAndGetVelocity(radPerSecond, deltaTime, gasPedalScalar);
    }
    

    if(frontLeft != nullptr){
        frontLeft->processVelocityFromVehicleSpace(velocityLocal);
    }
    if(frontRight != nullptr){
        frontRight->processVelocityFromVehicleSpace(velocityLocal);
    }

    


    applyDeltaRotation(deltaTime);
    applyForces(deltaTime);
}

void AvehicleCar::applyForces(float deltaTime){

    //alle kräfte aussummieren aus reifen

    //f total = sum(wheel forces)
    //F = m * a
    //a = F / M

    //integrieren
    TArray<Awheel *> allWheels = {
        frontRight, frontLeft, rearRight, rearLeft
    };


    FVector normal(0,0,1); //aus reifen ebene
    float slipAngle = SlipAngle();
    
    

    FVector totalForce(0, 0, 0);
    float massPerWheel = mass / allWheels.Num();
    for (int i = 0; i < allWheels.Num(); i++)
    {
        Awheel *current = allWheels[i];
        if(current){
            FVector localForce = current->AllForces(
                normal, 
                slipAngle, 
                massPerWheel,
                velocityLocal
            );
            totalForce += localForce;
            
            DrawForce(current, localForce);
        }
    }

    //TODO: in methode kommentieren 
    if(gasPedalScalar <= 0.0f){
        float forwardVelocity = velocityLocal.X;
        if(FMath::Abs(forwardVelocity) > 0.1f){
            float brakingForce =
                (brakingDeceleration / 100.0f) * mass;
            float brakeDirection = forwardVelocity > 0.0f ? -1.0f : 1.0f;
            totalForce.X += brakeDirection * brakingForce;
        }
    }

    if(showScreenLog){
        DebugHelper::showScreenMessage("Slip: ", (float)slipAngle);
        DebugHelper::showScreenMessage("force ", totalForce);
        DebugHelper::showScreenMessage("mass ", mass);
    }
    /*DebugHelper::logMessage(FString::Printf(
        TEXT("AvehicleCar::applyForces force=(%s), velocityLocal=(%s), slip=%.4f"),
        *totalForce.ToString(),
        *velocityLocal.ToString(),
        slipAngle
    ));*/
    

    
    
    /*FVector accelerationMS2 = totalForce / mass;
    FVector acceleration = accelerationMS2 * 100.0f;*/
    FVector acceleration;
    ForceToAcceleration(totalForce, true, acceleration, mass);

    
    if(showScreenLog)
    {
        DebugHelper::showScreenMessage("acceleration ", acceleration);
    }

    IntegrateMovement(acceleration, deltaTime); //nach kraft umgestellt.
}






void AvehicleCar::DrawForce(Awheel *wheel, FVector &local){
    if(wheel){
        FVector worldForce = moveDirectionToWorldRotationSpace(local);
        FVector posA = wheel->GetActorLocation();
        FVector posB = posA + worldForce.GetSafeNormal() * 100.0f;
        DebugHelper::showLineBetween(GetWorld(), posA, posB, FColor::Red, 0.1f);
    }
}

void AvehicleCar::IntegrateMovement(FVector &acceleration, float deltaTime){
    //to world
    FVector accelerationWorld = moveDirectionToWorldRotationSpace(acceleration);

    //add gravity once in world space
    FVector gravity(0, 0, -981);
    accelerationWorld += gravity;

    //v(t) = v0 + at
    FVector previousVelocityWorld = velocityWorld;
    FVector previousVelocityLocal = velocityLocal;
    velocityLocal += acceleration * deltaTime;
    velocityWorld += accelerationWorld * deltaTime;

    // Stop at zero instead of allowing friction to reverse the vehicle.
    if(previousVelocityLocal.X * velocityLocal.X < 0.0f){
        velocityLocal.X = 0.0f;
    }
    if(previousVelocityLocal.Y * velocityLocal.Y < 0.0f){
        velocityLocal.Y = 0.0f;
    }

    float verticalVelocityZ = velocityWorld.Z;
    velocityWorld = moveDirectionToWorldRotationSpace(velocityLocal);
    velocityWorld.Z = verticalVelocityZ;

    //x(t) = x0 + v0t + 1/2*a*t^2
    FVector x0 = translation.getTranslation();
    FVector accelerationPart = 0.5f * accelerationWorld * deltaTime * deltaTime;
    FVector xt = x0 + previousVelocityWorld * deltaTime + accelerationPart;
    FVector positionDelta = xt - x0;

    /*DebugHelper::logMessage(FString::Printf(
        TEXT("AvehicleCar::IntegrateMovement accelerationLocal=(%s), accelerationWorld=(%s), velocityLocal=(%s), velocityWorld=(%s), positionDelta=(%s), deltaTime=%.4f"),
        *acceleration.ToString(),
        *accelerationWorld.ToString(),
        *velocityLocal.ToString(),
        *velocityWorld.ToString(),
        *positionDelta.ToString(),
        deltaTime
    ));*/
    
    //verify ground truth muss auch von rädern aus gehen später.
    double groundTruth = 40.0;
    if(xt.Z < groundTruth){
        xt.Z = groundTruth;
        velocityWorld.Z = 0.0f;
        velocityLocal.Z = 0.0f;
    }



    translation.setTranslation(xt);
    SetActorLocation(xt);
}


//achtung stimmt ggf nicht
//yaw rotation of wheels
void AvehicleCar::applyDeltaRotation(float deltaTime){
    //float rearFrontDistance = 500.0f; //5m ?

    //debug
    //return;

    if (frontRight != nullptr){
        float theta = frontRight->thetaYawRad();

        //ankathete = rotationRadius,
        //theta dreieck gegeben durch steer angle weil orthogonales dreieck
        //geg khatete ist abstand front to rear

        float tanTheta = std::tan(theta);
        if(isNotZero(tanTheta)){
            //tan(theta) = g / a
            //g = tan(theta) * a
            //a = g / tan(theta)
            float rotationRadius = rearFrontDistance / tanTheta;
            if(isNotZero(rotationRadius)){
                float angularVelocity = velocity() / rotationRadius;

                //angularVelocity *= 0.01f; //damp debug

                //Rotation anwenden
                float deltaYaw = angularVelocity * deltaTime;
                //DebugHelper::logMessage("AvehicleCar::DeltaYaw ", deltaYaw);
                MMatrix deltaRotationMatrix;
                deltaRotationMatrix.yawRadAdd(deltaYaw);

                if(showScreenLog){
                    DebugHelper::showScreenMessage("wheel yaw ", theta, FColor::Yellow);
                    DebugHelper::showScreenMessage("base lenght ", rearFrontDistance, FColor::Yellow);
                    DebugHelper::showScreenMessage("delta yaw ", deltaYaw, FColor::Yellow);
                }

                if(std::abs(deltaYaw) > 0.0f){
                    DebugHelper::logMessage(
                        FString::Printf(
                            TEXT("AvehicleCar::DeltaYaw %.2f, wheel %.2f"), deltaYaw, theta
                        )
                    );
                }
                

                MMatrix result = rotation * deltaRotationMatrix; //<-- lese richtung
                UpdateVehicleRotation(result);
            }
        }
    }
}




bool AvehicleCar::isNotZero(float value){
    return std::abs(value) > 0.001f;
}
