#include "ActorManager.h"
#include "terrainPlugin/Storage/chunkMapHeaderLoading/ChunkMapStorageInterface.h"
#include "GameCore/EntityGC/EntityManagerBase.h"
#include "GameCore/PlayerInfo/PlayerInfo.h"
#include "DebugPlugin/DebugHelper.h"
#include "GameCore/MeshGenBase/lodHelper/LodConstants.h"
#include "GameCore/world/worldLevelBase.h"
#include "terrainPluginBase/BaseTerrainInterface/terrainConstants.h"

#include "terrainPluginBase/BaseTerrainInterface/externalActorTask/storageInterface/ExternalActorSpawnCollectionStorageInterface.h"
#include "LoadingScreenPlugin/Public/LoadingScreen/LoadingScreenGameInstance.h"

ActorManager::ActorManager(){
    worldContext = nullptr;
}

ActorManager::~ActorManager(){
    worldContext = nullptr;
}

void ActorManager::BeginPlay(
    FString worldLevelString, 
    UWorld *world, 
    const ExternalActorSpawnCollection &collectionOverrideParameters
){
    //override the actor collection before terrain generation / hook before
    OverrideExternalActors(collectionOverrideParameters, worldLevelString);
    BeginPlay(worldLevelString, world);
}

void ActorManager::BeginPlay(FString worldLevelString, UWorld *world){
    findMaxChunkViewDistanceOnBeginPlay();
    worldContext = world;

    chunkMeshDataParserMap.setWorldLevelName(worldLevelString);
    externalActors.SetWorldName(worldLevelString);

    //load header map (not all chunks may be generated all at once, header map needed)
    terrainHeaderFileWasFound = chunkHeaderMap.Load(worldLevelString);

    if(!terrainHeaderFileWasFound){
        chunkHeaderMap.createChunkMap(chunksForGame);
        generateTerrain();
    }
    else
    {
        //load external actors
        externalActors.Load(worldLevelString); //fraglich ob das hier dann noch sein darf!

        //Option 1:
        //handled in tick to load proper chunk data / meshdata obj stuff.

        //Option 2: (for now)
        //load all mesh data into chunk parser map,
        //used by custom mesh actor later
        loadWorldMeshData(worldLevelString);

    }
}

// Override EndPlay
void ActorManager::EndPlay(){

    //save world header
    chunkHeaderMap.Save();

    //save world
    chunkMeshDataParserMap.saveWorldLevel();

    //save external actors collection
    SaveAndClearExternalActors();

    //clear actors and chunk parser pointers
    markAllActorsAsFree();

    //reset map
    ClearChunkHeaderAndParserMap();

    //mark all pointers as free, game doesnt need to end,
    //just terrain cleared.
    
}

/// will save the current collection if overriden 
/// and replace it.
/// if one by world name can be found, it will NOT replace the current one
void ActorManager::OverrideExternalActors(const ExternalActorSpawnCollection &other, FString worldName){
    if(!externalActors.Load(worldName)){
        //since the collection was not found from disk -
        //not existent yet, a new one is created / overriden
        OverrideExternalActors(other);
        externalActors.SetWorldName(worldName);
    }
}

void ActorManager::OverrideExternalActors(const ExternalActorSpawnCollection &other){
    SaveAndClearExternalActors();
    externalActors = other; 
}

void ActorManager::SaveAndClearExternalActors(){
     //save external actors collection
    externalActors.Save();
    externalActors.Clear();
}

const ExternalActorSpawnCollection &ActorManager::GetExternalActorCollection(){
    return externalActors;
}

void ActorManager::ClearChunkHeaderAndParserMap(){
    chunkMeshDataParserMap.Clear();
}

void ActorManager::loadWorldMeshData(FString worldLevelString){

    ULoadingScreenGameInstance::UpdateLoadingEntry(
        "ActorManager::loadTerrain", 
        "Load Terrain chunks...",
        [this](){
            
        }
    );

    //try to load Chunk Data into chunkparser map.
    if(chunkMeshDataParserMap.loadWorldLevel(worldLevelString, chunkHeaderMap)){
        DebugHelper::logMessage("ActorManager: Chunks loaded from SSD ", worldLevelString);

        
        ULoadingScreenGameInstance::UpdateLoadingEntry(
            "ActorManager::loadTerrain", 
            "Apply Terrain chunks...",
            [this, worldLevelString](){
                applyChunkmeshDataCompletly();
                DebugHelper::logMessage("ActorManager: terrain loading from SSD finished!", worldLevelString);
            }
        );
        
        
        /*if(instantTerrainActorApply){
            applyChunkmeshDataCompletly();
            DebugHelper::logMessage("ActorManager: terrain loading from SSD finished!", worldLevelString);
        }*/

        

    }else{
        //since the chunks could not be loaded: generate terrain
        DebugHelper::logMessage("ActorManager: terrain generation needed!", worldLevelString);
        generateTerrain();
    }
}

//chunkMap must be already loaded / setup!
void ActorManager::generateTerrain(){
    //push data into terrain generator
    DebugHelper::logMessage("ActorManager: terrain generation started!");

    FString tag = "ActorManager::generateTerrain";
    ULoadingScreenGameInstance::UpdateLoadingEntrySlateTick(
        tag,
        "Generate Terrain"
    );

    //setup chunk parser map
    chunkMeshDataParserMap.createArray(chunksForGame);
    terraincreator.createTerrainAndSetupChunkParserMap(
        chunkHeaderMap, 
        chunkMeshDataParserMap,
        externalActors
    );

    //debug wise gen all at once
    //later with updates.
    if(instantTerrainActorApply){
        applyChunkmeshDataCompletly();
        DebugHelper::logMessage("ActorManager: terrain generation finished!");
    }
    ULoadingScreenGameInstance::HideLoadingEntrySlateTick(tag);
    

    //external actors will NOT be automatically replaced!
}

void ActorManager::applyChunkmeshDataCompletly(){

    //run through chunk parser map
    //make custom mesh actor instance for each chunk parser
    //apply data
    //actor location is stored in chunk parser!

    //void AcustomMeshActor::UpdateMeshDataAndPosition(ChunkParser &parser)

    
    TArray<ChunkParser *> setupChunks = chunkMeshDataParserMap.allChunksForSetup();
    for (int i = 0; i < setupChunks.Num(); i++)
    {
        ChunkParser *currentParserPackage = setupChunks[i];
        /*ULoadingScreenGameInstance::UpdateLoadingEntry(
            "ActorManager::applyChunkmeshDataCompletly",
            FString::Printf(TEXT("Load Chunk %d of %d"), i + 1, setupChunks.Num()),
            [this, currentParserPackage]()
            {
                applyChunkmeshDataCompletlyToNextFreeActor(currentParserPackage);
            }
        );*/
        ULoadingScreenGameInstance::UpdateLoadingEntrySlateTick(
            "ActorManager::applyChunkmeshDataCompletly",
            FString::Printf(TEXT("Apply Chunk MeshData %d of %d"), i + 1, setupChunks.Num())
        );
        applyChunkmeshDataCompletlyToNextFreeActor(currentParserPackage);
        
    }
    ULoadingScreenGameInstance::HideLoadingEntrySlateTick("ActorManager::applyChunkmeshDataCompletly");
}

void ActorManager::applyChunkmeshDataCompletlyToNextFreeActor(
    ChunkParser *currentParserPackage
){
    if(currentParserPackage){
        //create terrain mesh actor
        AcustomMeshActor *actor = PopMeshActorFromFreeList();
        if (actor){
            actor->UpdateMeshDataAndPosition(*currentParserPackage);
        }

        // -- to be refactured for external actors --
        //create outposts
        //single fire create outpost, once!
        if(currentParserPackage->OutpostFlagCreationNeeded()){
            FVector outpostLocation = currentParserPackage->GetActorLocation();
            AworldLevelBase::addOutpostAt(outpostLocation);
        }

        //create water
        if(currentParserPackage->WaterActorNeededFlagged()){
            FVector waterLocation = currentParserPackage->GetWaterActorLocation();
            AcustomWaterActor::createWaterPane(
                worldContext,
                waterLocation,
                terrainConstants::CHUNKSIZE * terrainConstants::ONEMETER
            );
        }
    }
}


void ActorManager::findMaxChunkViewDistanceOnBeginPlay(){
    //constant meters
    int maxViewDistance = LodConstants::metersLodFarUntil * terrainConstants::ONEMETER;
    chunkViewDistance = maxViewDistance / terrainConstants::CHUNKSIZE;
}


AcustomMeshActor *ActorManager::PopMeshActorFromFreeList(){
    AcustomMeshActor *actor = nullptr;
    while(actor == nullptr){
        if(markedFreeForUse.Num() <= 0){
            break;
        }
        actor = markedFreeForUse.Pop();
    }
    //found a actor for use: return
    if(actor != nullptr){
        //add to used list!
        actor->ClearAllMeshData();

        inUse.Add(actor);
        return actor;
    }

    //create terrain mesh actor
    actor = AcustomMeshActor::makeInstance(worldContext);
    if(actor){
        inUse.Add(actor);
    }
    return actor;
}

void ActorManager::markAllActorsAsFree(){
    for (int i = 0; i < inUse.Num(); i++){
        AcustomMeshActor *current = inUse[i];
        if(current){

            //and releases chunk parser pointer!
            current->ClearAllMeshData();

            if(!markedFreeForUse.Contains(current)){
                markedFreeForUse.Add(current);
            }
        }
    }
    DebugHelper::logMessage(
        FString::Printf(
            TEXT("Terrain::ActorManager::Free(%d)<-FromUsed(%d)"),
            markedFreeForUse.Num(),
            inUse.Num()
        )
    );

    inUse.Empty();
}

void ActorManager::Tick(float deltatime){

    //listen for player location and load mesh data if needed
    FVector playerLocation = PlayerInfo::playerLocation();
    FVector2D playerLocationChunkSpace = inChunkSpace(playerLocation);

    //player location muss in chunks space umgewandelt werden
    //dann müssen alle chunk ids abgeholt werden die gebraucht werden
    
    //die information ob der chunk generiert wurde muss auch 
    //vorliegen, das muss im selben struct gespeichert werden, damit ich 
    //nicht von der festplatte lese ob da, wenn nicht, gen, speichern, laden. DOOF

    //es wird sofort ermittelt ob schonmal generiert,
    //und auch diese info muss gepsichert werden, der chunk map als minimale info
    //muss auch auf der festplatte gespeichert werden wie ein world header
    //terrain/worldHeader_1 (darin die map Binary!)

    //--> create derived storage interface class!


    //schonmal gespeichert bool true: load
    //else: generate and save, also add to some sort of 
    //request list as TArray<ChunkParser> request list -----> will provide mesh data map 
    //to ameshactor instance!

    //is not tested at all
    if(!instantTerrainActorApply){
        UpdateMeshActorLists();
        updateMeshActorsBasedOnPlayerLocation(playerLocationChunkSpace);
    }
    
}

FVector2D ActorManager::inChunkSpace(FVector &playerLocation){
    FVector2D output(
        terraincreator.cmToChunkIndex(playerLocation.X), 
        terraincreator.cmToChunkIndex(playerLocation.Y)
    );
    return output;
}



// could be refactured to notify pattern: AcustommeshActor could know Actor Manager!
// on switch to far lod: release.
void ActorManager::UpdateMeshActorLists(){

    //es muss die e lod abegefragt werden
    //dann in die free use list gepackt,


    // ---- terrain update ----
    //der chunk parser muss sich merken ob ein mesh data cache (er selbst) aktuell aktiv ist
    //nur wenn nicht, wird ein neuer mesh actor befüllt
    TArray<AcustomMeshActor *> updatedArrayInUse;
    for (int i = 0; i < inUse.Num(); i++)
    {
        AcustomMeshActor *current = inUse[i];
        if(current && current->GetCurrentLodLevel() == ELod::lodFar){
            if(!markedFreeForUse.Contains(current)){
                current->releaseChunkParserPointer(); //remove chunk parser pointer, free use chunk is marked in parser
                markedFreeForUse.Add(current);
            }
        }else{
            //add to updated list
            updatedArrayInUse.Add(current);
        }
    }
    inUse = updatedArrayInUse;
}



void ActorManager::updateMeshActorsBasedOnPlayerLocation(FVector2D &playerLocationChunkSpace){
    TArray<ChunkParser *> arrayToApplyToActor = 
    chunkMeshDataParserMap.findQuadAreaFromCenterWhichAreNotInUseFlagged(
        playerLocationChunkSpace,
        chunkViewDistance
    );
    for (int i = 0; i < arrayToApplyToActor.Num(); i++){
        //apply data
        ChunkParser *currentParserPackage = arrayToApplyToActor[i];
        if(currentParserPackage){
            AcustomMeshActor *actor = PopMeshActorFromFreeList();
            if(actor){
                actor->UpdateMeshDataAndPosition(*currentParserPackage);

                //move actors to used list
                inUse.Add(actor);
            }
        }
    }
}



