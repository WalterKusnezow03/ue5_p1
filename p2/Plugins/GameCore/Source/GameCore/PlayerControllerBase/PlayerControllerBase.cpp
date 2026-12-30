// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerControllerBase.h"

#include "DebugPlugin/DebugHelper.h"
#include "Animation/AnimSequence.h"
#include "GameCore/team/teamEnum.h"

#include <cmath>
#include "GameCore/interfaces/Interactinterface.h"
#include "GameFramework/Character.h" // Falls noch nicht inkludiert
#include "GameFramework/CharacterMovementComponent.h"
#include "AssetEnumCollection/assetEnums/weaponAttachmentEnum.h"
#include "Components/CapsuleComponent.h" // Include for UCapsuleComponent
#include "Camera/CameraComponent.h" // Include for UCameraComponent

#include "GameCore/PlayerInfo/PlayerInfo.h"

#include "GameCore/world/worldLevelBase.h"


// Sets default values
APlayerControllerBase::APlayerControllerBase()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
    

    aiming = false;

    // Set capsule size
    float radius = 45.0f;
    float halfHeight = 85.0f; //100cm leg, 70 arms / torso = 170 -> 170 /2 = 85.0f
    GetCapsuleComponent()->InitCapsuleSize(radius, halfHeight);

    CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
    CameraComponent->SetupAttachment(GetCapsuleComponent());
    //CameraComponent->SetRelativeLocation(FVector(-39.56f, 1.75f, 84.f)); // Position the camera
    //CameraComponent->SetRelativeLocation(FVector(0.0f, 0.0f, halfHeight * 2.0f)); // Position the camera
    CameraComponent->SetRelativeLocation(FVector(0.0f, 0.0f, halfHeight)); // Position the camera
    CameraComponent->bUsePawnControlRotation = true;

    DebugHelper::logMessage("debugsetup player capsule");

    // Set default values
    TurnRateGamepad = 45.f;
    LookUpRateGamepad = 45.f;

	TurnRateGamepad = 90.f;
    LookUpRateGamepad = 90.f;

	health = 100;

    sprinting = false;


    

}

bool APlayerControllerBase::IsPaused(){
    return isPausedFlag;
}

// Called when the game starts or when spawned
void APlayerControllerBase::BeginPlay()
{
	Super::BeginPlay();
    setTeam(teamEnum::playerTeam);
    AworldLevelBase::SetPlayerReference(this);
}

// Called to bind functionality to input
void APlayerControllerBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

    // Bind input actions
    PlayerInputComponent->BindAxis("MoveForward", this, &APlayerControllerBase::MoveForward);
    PlayerInputComponent->BindAxis("MoveRight", this, &APlayerControllerBase::MoveRight);
    PlayerInputComponent->BindAxis("Turn", this, &APawn::AddControllerYawInput);
    PlayerInputComponent->BindAxis("LookUp", this, &APawn::AddControllerPitchInput);
    PlayerInputComponent->BindAxis("TurnRate", this, &APlayerControllerBase::TurnAtRate);
    PlayerInputComponent->BindAxis("LookUpRate", this, &APlayerControllerBase::LookUpAtRate);

    PlayerInputComponent->BindAction("openPauseKey", IE_Pressed, this, &APlayerControllerBase::openPauseMenu);

    PlayerInputComponent->BindAction("InteractKey", IE_Pressed, this, &APlayerControllerBase::interact);
    PlayerInputComponent->BindAction("InteractKey", IE_Released, this, &APlayerControllerBase::interactReleased);

	PlayerInputComponent->BindAction("ReloadKey", IE_Pressed, this, &APlayerControllerBase::reload);
	PlayerInputComponent->BindAction("DropKey", IE_Pressed, this, &APlayerControllerBase::drop);
    PlayerInputComponent->BindAction("JumpKey", IE_Pressed, this, &APlayerControllerBase::Jump);

    PlayerInputComponent->BindAction("sprintKey", IE_Pressed, this, &APlayerControllerBase::sprint);
    PlayerInputComponent->BindAction("sprintKey", IE_Released, this, &APlayerControllerBase::sprint);

    // Bind the key down action, here, not needed
	// PlayerInputComponent->BindAction("InteractKey", IE_Pressed, this, &AplayerScript::OnInteractKeyDown);
	// Bind the key up action
    PlayerInputComponent->BindAction("leftMouse", IE_Pressed, this, &APlayerControllerBase::leftMouseDown);
	PlayerInputComponent->BindAction("leftMouse", IE_Released, this, &APlayerControllerBase::leftMouseUp);

    PlayerInputComponent->BindAction("rightMouse", IE_Pressed, this, &APlayerControllerBase::aim);
    PlayerInputComponent->BindAction("rightMouse", IE_Released, this, &APlayerControllerBase::aim);

}

// Called every frame
void APlayerControllerBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

    //processPendingRecoil();

    PlayerInfo::Update(
        GetActorLocation(),
        cameraRotation(),
        playerLookDir()
    );

    //deprecated
    //UpdateCursorVisibilityBasedOnPause();
}

/**
 * Implemented take damage method from interface, need to override it, this method is not valid yet
 */
void APlayerControllerBase::takedamage(FCustomHitResult &result){
    health -= result.Damage();
	if(health <= 0){
		health = 0;
	}
}


bool APlayerControllerBase::IsInRange(const FVector &position, float maxDistance){
	float distSquared = maxDistance * maxDistance;

    //testing needed!
    FVector currentLocation = CameraLocation(); //GetActorLocation()
    return FVector::DistSquared(position, currentLocation) <= distSquared;
}




//Movement
/**
 * moves the player forward
 */
void APlayerControllerBase::MoveForward(float Value)
{
    if(MovementMarkedLocked()){
        return;
    }

    playerInputContainer.setForwardAxis(Value);

    if ((Controller != nullptr) && (Value != 0.0f))
    {
        GetCharacterMovement()->MaxWalkSpeed = BASE_SPEED;
        GetCharacterMovement()->MinAnalogWalkSpeed = BASE_SPEED - 1;
        if (sprinting) {
            GetCharacterMovement()->MaxWalkSpeed = SPRINT_SPEED;
            GetCharacterMovement()->MinAnalogWalkSpeed = SPRINT_SPEED - 1;
        }
        

        const FRotator Rotation = Controller->GetControlRotation();
        const FRotator YawRotation(0, Rotation.Yaw, 0);

        const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

       
        AddMovementInput(Direction, Value);
        
    
        isWalking = true;

        //DebugHelper::showScreenMessage("PlayerControllerBase: Forward", FColor::Green);
    }
}

void APlayerControllerBase::MoveRight(float Value)
{
    if(MovementMarkedLocked()){
        return;
    }

    playerInputContainer.setRightAxis(Value);

    if ( (Controller != nullptr) && (Value != 0.0f) )
    {
        const FRotator Rotation = Controller->GetControlRotation();
        const FRotator YawRotation(0, Rotation.Yaw, 0);

        const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
        AddMovementInput(Direction, Value);

    }
}

void APlayerControllerBase::TurnAtRate(float Rate)
{
    if(IsPaused()){
        return;
    }
    float yawRate = Rate * TurnRateGamepad * GetWorld()->GetDeltaSeconds();
    AddControllerYawInput(yawRate);
    //AddControllerYawInput(Rate * TurnRateGamepad * GetWorld()->GetDeltaSeconds());
}

APlayerController *APlayerControllerBase::GetPlayerController(){
    if(APlayerController *ptr = Cast<APlayerController>(GetController())){
        return ptr;
    }
    return nullptr;
}
void APlayerControllerBase::CollectUserInput(UserInput &input){
    input.UpdateKeyBoardData(GetPlayerController());
}




void APlayerControllerBase::LookUpAtRate(float Rate)
{
    if(IsPaused()){
        return;
    }


    if(Controller){
        float DeltaPitch = Rate * LookUpRateGamepad * GetWorld()->GetDeltaSeconds();
        FRotator currentRotaion = Controller->GetControlRotation();
        float newPitch = currentRotaion.Pitch + DeltaPitch;
        if(CameraPitchInValidRange(newPitch)){
            //AddControllerPitchInput(Rate * LookUpRateGamepad * GetWorld()->GetDeltaSeconds());
            AddControllerPitchInput(DeltaPitch);
        }
    }
    
	//AddControllerPitchInput(Rate * LookUpRateGamepad * GetWorld()->GetDeltaSeconds());
	//UE_LOG(LogTemp, Warning, TEXT("Turning at rate: %f"), Rate);
}

//is tested
void APlayerControllerBase::AddPitchRotation(float DeltaPitchDeg){
    if(CameraComponent && Controller){
        //for some reason the rotation is unreal side flipped here
        float flippedRotationDelta = DeltaPitchDeg * -1.0f;

        FRotator currentRotation = CameraComponent->GetComponentRotation();
        //UE_LOG(LogTemp, Warning, TEXT("APlayerControllerBase::Current Pitch: %f, Adding: %f"), currentRotation.Pitch, DeltaPitchDeg);
        
        float newPitch = currentRotation.Pitch + flippedRotationDelta;
        //UE_LOG(LogTemp, Warning, TEXT("APlayerControllerBase::New Pitch before clamp: %f"), newPitch);

        //add recoil, since set rotation is blocking any other
        //mouse pitch input
        if(CameraPitchInValidRange(newPitch)){
            //for some reason the rotation is unreal side flipped here
            AddControllerPitchInput(flippedRotationDelta);
        }




        /*newPitch = FMath::Clamp(newPitch, -89.0f, 89.0f);
        UE_LOG(LogTemp, Warning, TEXT("APlayerControllerBase::New Pitch after clamp: %f"), newPitch);
        
        // Apply the clamped pitch to camera
        //CameraComponent->SetWorldRotation(FRotator(newPitch, currentRotation.Yaw, currentRotation.Roll));
        // Also sync the controller rotation
        Controller->SetControlRotation(FRotator(newPitch, currentRotation.Yaw, currentRotation.Roll));*/
    }
}

bool APlayerControllerBase::CameraPitchInValidRange(float angle){
    return angle > -89.0f && angle < 89.0f;
}

/// @brief add pending recoil from a weapon for example
/// @param value 
void APlayerControllerBase::addPendingRecoil(float value){
    //debug apply immidiate.
    AddPitchRotation(value);
}



void APlayerControllerBase::Jump(){
    if(IsPaused() || MovementMarkedLocked()){
        return;
    }

    if (CanJump()){
        ACharacter::Jump(); // Calls the base class jump function
    }
}


bool APlayerControllerBase::MovementMarkedLocked(){
    return isMovementLocked;
}

void APlayerControllerBase::SetMovementLocked(bool flag){
    isMovementLocked = flag;
}

void APlayerControllerBase::sprint(){
    sprinting = !sprinting;
}

/**
 * allows the player to interact (for example picking up a weapon by pressing "E")
 */
void APlayerControllerBase::interact(){
	playerInputContainer.setInteractKeyPressedTrue(); //flag pressed once
    playerInputContainer.setInteractKeyHold(true); //flag holding down, on release: remove flag

    interactedActorPointer = nullptr; //reset!
    interactedActorPointer = performRaycast();

    if(interactedActorPointer){
        IInteractinterface *interactable = Cast<IInteractinterface>(interactedActorPointer);
        if(interactable){
            interactable->interact();

            //reset ptr (?)
            interactedActorPointer = nullptr;
        }
    }
    
}

void APlayerControllerBase::interactReleased(){
    playerInputContainer.setInteractKeyHold(false);
}



AActor* APlayerControllerBase::performRaycast()
{
	// Get the camera location and rotation
    FVector CameraLocation = CameraComponent->GetComponentLocation();
    FRotator CameraRotation = CameraComponent->GetComponentRotation();

    // Define the start and end vectors for the raycast
    FVector Start = CameraLocation;

    //100 = 1m
    //500m = 
    FVector End = Start + (CameraRotation.Vector() * 200.0f); //2 meter in front of the camera

    // Perform the raycast
    FHitResult HitResult;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this); // Ignore the character itself

    bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, Params);



    // If the raycast hit something, log the hit actor's name
    if (bHit)
    {
		AActor* actor = HitResult.GetActor();
        return actor;
    }
    return nullptr;
}


// VIRTUAL !
void APlayerControllerBase::drop(){
    
}

void APlayerControllerBase::reload(){
    
}

void APlayerControllerBase::aim(){
    aiming = !aiming;
}
//VITRUAL END!



/// @brief sets the left mouse holding status for the weapon
/// @param h 
void APlayerControllerBase::setHolding(bool h){
    holding = h;
}


void APlayerControllerBase::leftMouseDown(){
    holding = true;
    released = false;
}

void APlayerControllerBase::leftMouseUp(){
    holding = false;
    released = true;
}

void APlayerControllerBase::setTeam(teamEnum teamIn){
    this->team = teamIn;
}

teamEnum APlayerControllerBase::getTeam(){
    return team;
}


FRotator APlayerControllerBase::cameraRotation(){
    FRotator rotator;
    if(CameraComponent){
        return CameraComponent->GetComponentRotation(); //world rotation
    }
    return rotator;
}

FVector APlayerControllerBase::playerLookDir(){
    if(CameraComponent){
        FVector forward(1, 0, 0);
        FRotator r = cameraRotation();
        forward = r.RotateVector(forward);
        return forward;

        //return CameraComponent->GetForwardVector();
    }
    return FVector(0, 0, 0);
}

FVector APlayerControllerBase::CameraLocation(){
    if(CameraComponent){
        return CameraComponent->GetComponentLocation(); //is World Location
    }
    return GetActorLocation(); //fallback
}

/**
 * --- helper ---
 */
void APlayerControllerBase::showCursor(bool show){
    // Assuming you're inside your ACharacter or subclass (e.g., AMyCharacter)
    APlayerController* PlayerController = Cast<APlayerController>(GetController());
    if (PlayerController)
    {
        // Toggle mouse cursor visibility
        PlayerController->bShowMouseCursor = show;

        //game only custom dispatch no ui - CUSTOM DIPATCH CLICKS
        FInputModeGameOnly InputMode;
        PlayerController->SetInputMode(InputMode);
        
        cursorVisibleFlag = show;
    }
}

void APlayerControllerBase::UpdateCursorVisibilityBasedOnPause(){
    //based whether is paused or not
    bool isPausedCurrent = IsPaused();
    bool changed = isPausedCurrent != cursorVisibleFlag;

    if(changed){
        showCursor(!cursorVisibleFlag);
        //cursorVisibleFlag = !cursorVisibleFlag;
    }
}

void APlayerControllerBase::EjectMouse(){
    showCursor(true);
}

void APlayerControllerBase::setPaused(bool in){
    isPausedFlag = in;
}

void APlayerControllerBase::openPauseMenu(){
    //to be overriden!
}


/**
 * player steering
 */
InputContainer &APlayerControllerBase::input(){
    return playerInputContainer;
}
void APlayerControllerBase::setDriverLocation(FVector &location){
    SetActorLocation(location);
}

void APlayerControllerBase::SetSeatedStatus(bool flag){
    cachedSeatedState = flag;
}

bool APlayerControllerBase::IsSeated() const {
    return cachedSeatedState;
}