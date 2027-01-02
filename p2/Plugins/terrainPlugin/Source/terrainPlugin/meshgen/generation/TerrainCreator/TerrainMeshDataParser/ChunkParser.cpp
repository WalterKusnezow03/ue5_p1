
#include "ChunkParser.h"
#include "GameCore/MeshGenBase/materialHelper/MaterialEnumHelper.h"
#include "PathFinder/pathFinding/PathFinder.h"
#include "terrainPlugin/meshgen/customMeshActor.h"
#include "GameCore/MeshGenBase/lodHelper/LodConstants.h"

ChunkParser::ChunkParser(){

}

ChunkParser::~ChunkParser(){

}

FVector ChunkParser::GetActorLocation(){
    return actorLocation;
}

//loading interface for later
void ChunkParser::setChunkId(int inId){
    chunkId = inId;
}

int ChunkParser::getChunkId(){
    return chunkId;
}

MeshDataMap *ChunkParser::findMeshDataMap(ELod lod){
    if(meshLodContainers.find(lod) != meshLodContainers.end()){
        return &meshLodContainers[lod];
    }
    return nullptr;
}

void ChunkParser::createTerrainFrom2DMap(FVector &positionChunk, TerrainChunkSetup &package){
    SetActorLocation(positionChunk);
    thisTerrainType = package.getTerrainType();   // must be set before mesh gen!
    flagOutpostNeeded = package.OutPostFlagged(); //save outpost flag for later creation!

    createTerrainFrom2DMap(package.mapReference());
    
    TArray<FVectorTouple> &touples = package.freeFoliagePositionsRef();

    if(package.createTrees() && (thisTerrainType != ETerrainType::EOcean)){ 
        float percentDensity = package.treeDensitySkalar();
        createFoliageAndPushNodesAroundFoliageToNavMesh(touples, percentDensity);
    }else{
        addRandomNodesToNavmesh(touples);
    }


    //package.createOutPostIfFlagged(GetWorld());
}



/// @brief process a 2D map of local coordinates
/// correct position of the chunk must be set before!
/// @param map 2D vector of LOCAL coordinates!
void ChunkParser::createTerrainFrom2DMap(
    std::vector<std::vector<FVector>> &map
){
   

    int distanceBetweenNodesMin = 300;
    
    
    FVector originVec(0, 0, 0);

    std::vector<ELod> lods = LodConstants::lodVector();
    int prevLodStep = 1; //x++ y++ default as expected
    for (int lodStep = 0; lodStep < lods.size(); lodStep++)
    {
        ELod lodNow = lods[lodStep];


        materialEnum groundMaterial = MaterialEnumHelper::groundMaterialFor(thisTerrainType);
        MeshData &grassLayer = findMeshDataReference(groundMaterial, lodNow, true);
        MeshData &stoneLayer = findMeshDataReference(materialEnum::stoneMaterial, lodNow, true);

        appendLodTerrain(
            map,
            grassLayer,
            stoneLayer,
            prevLodStep // index increase
        );
        grassLayer.calculateNormals();
        stoneLayer.calculateNormals();

        //go to next lod and clamp if needed
        prevLodStep *= 2;
        if(prevLodStep >= map.size()){
            prevLodStep = map.size() - 1;
        }
    }


}

void ChunkParser::appendLodTerrain(
    std::vector<std::vector<FVector>> &map,
    MeshData &grassLayer,
    MeshData &stoneLayer,
    int stepSize
){
    int distanceBetweenNodesMin = 300;
    FVector originVec(0, 0, 0);

    int xstep = stepSize;
    for (int x = 0; x < map.size(); x += stepSize)
    { // -1 for inbounce connect to next

        while (x + xstep >= map.size())
        {
            xstep--;
            if(xstep <= 0){
                return;
            }
        }

        int ystep = stepSize;



        for (int y = 0; y < map.at(x).size(); y += ystep)
        {
            bool quit = false;
            while (y + ystep >= map.size())
            {
                ystep--;
                if(ystep <= 0){
                    quit = true;
                    break;
                }
            }
            if(quit){
                break;
            }
            // 
            //    1--2
            //    |  |
            //    0<-3
            //

            if (x + xstep < map.size() && y + ystep < map.at(x + xstep).size())
            {
                
                // get the vertecies
                FVector vzero = map.at(x).at(y);
                FVector vone = map.at(x).at(y + ystep);
                FVector vtwo = map.at(x + xstep).at(y + ystep);
                FVector vthree = map.at(x + xstep).at(y);

                // add to standard output
                // buildQuad(vzero, vone, vtwo, vthree, output, newtriangles);

                FVector normal = FVectorUtil::calculateNormal(vzero, vone, vtwo); // direction obviously
                if (FVectorUtil::directionIsVertical(normal))
                {
                    grassLayer.appendEfficent(vzero, vone, vtwo, vthree);
                }
                else
                {
                    stoneLayer.appendEfficent(vzero, vone, vtwo, vthree);
                }


                    
            }
        }
    }
}









void ChunkParser::filterTouplesForVerticalVectors(
    TArray<FVectorTouple> &touples,
    TArray<FVectorTouple*> &validTouples
){
    // iterate over touples
    // determine normal angle and apply foliage, rocks, trees accordingly
    if (touples.Num() < 1){
        return;
    }

    //if normal faces towards up: flat area, create something
    for (int i = 0; i < touples.Num(); i++){
        FVectorTouple &t = touples[i];
        FVector &location = t.first();
        FVector &normal = t.second();
        //if is facing upwards
        if(FVectorUtil::directionIsVertical(normal)){
            //potentialLocations.push_back(location);
            validTouples.Add(&t);
        }
    }
}

void ChunkParser::PickRandomLocations(TArray<FVectorTouple*> &validTouples, int limit){
    int remove = validTouples.Num() - limit;

    for (int i = 0; i < remove; i++){

        int index = FVectorUtil::randomNumber(0, validTouples.Num() - 1);
        if(index >= 0 && index < validTouples.Num()){
            FVectorTouple *last = validTouples.Last();
            validTouples[index] = last;
            validTouples.Pop();
        }
    }
}




/// @brief create foliage and append it to the output mesh data, the output mesh data will
/// get its position from the actor. The touples expected to be in local coordinate system
/// @param touples lcoation and normal in a touple
/// @param outputAppend for example a terrain mesh to create trees on
void ChunkParser::createFoliageAndPushNodesAroundFoliageToNavMesh(
    TArray<FVectorTouple> &touples,
    float treeDensitySkalar
){
    //create trees if not in skelleton record debug mode.
    if(AworldLevelBase::DebugSkelletonRecordMode()){
        return;
    }

    // iterate over touples
    // determine normal angle and apply foliage, rocks, trees accordingly
    if (touples.Num() < 1){
        return;
    }

    //saves the vertical locations to later choose random once and remove from list
    TArray<FVectorTouple *> validTouples;
    filterTouplesForVerticalVectors(touples, validTouples);
    int limit = treeDensitySkalar * touples.Num();
    PickRandomLocations(validTouples, limit);
    createTreesAndSaveToMesh(validTouples);

    //add all points around foliage to navmesh to allow the bots to move over the terrain better
    //um um 90 grad zu drehen, x und y tauschen, einen negieren
    //(a,b) (-b,a) (-a,-b) (b, -a)
    TArray<FVector> offsets = {
        FVector(50, 50, 70),
        FVector(-50, 50, 70),
        FVector(50, -50, 70),
        FVector(-50, -50, 70),
    };

    AddLocationsWithHullToPathFinderGeometry(validTouples, offsets);

    /*
    //create trees at random valid locations
    std::vector<FVector> pickedLocationsForNavmesh;


    int limit = treeDensitySkalar * touples.Num();
    DebugHelper::logMessage("tree density limit: ", limit);
    //limit = 10;

    for (int i = 0; i < limit; i++){

        int index = FVectorUtil::randomNumber(0, potentialLocations.size() - 1);
        if (index < potentialLocations.size() && index >= 0)
        {
            FVector vertex = potentialLocations[index];
            pickedLocationsForNavmesh.push_back(vertex); //tree position added to navmesh
            createTreeAndSaveToMesh(vertex);
            
            
            //potentialLocations.erase(potentialLocations.begin() + index);
            potentialLocations[index] = potentialLocations.back();
            potentialLocations.pop_back();
        }
    }


    //add all points around foliage to navmesh to allow the bots to move over the terrain better
    //um um 90 grad zu drehen, x und y tauschen, einen negieren
    //(a,b) (-b,a) (-a,-b) (b, -a)
    std::vector<FVector> offsets = {
        FVector(50, 50, 70),
        FVector(-50, 50, 70),
        FVector(50, -50, 70),
        FVector(-50, -50, 70),
    };

    //f->addNewNodeVector(pickedLocationsForNavmesh, offsets);
    FVector ownLocationOffset = GetActorLocation();
    for (int i = 0; i < pickedLocationsForNavmesh.size(); i++)
    {
        TArray<FVector> convexHull;
        FVector &currentLocation = pickedLocationsForNavmesh[i];
        for (int j = 0; j < offsets.size(); j++)
        {
            convexHull.Add(offsets[j] + currentLocation + ownLocationOffset);
        }

        //navmeshConvexHulls.Add(convexHull);
        pathFinderGeomtry.AddConvexHull(convexHull);
    }
    */

    DebugHelper::logMessage("debugPathfinder added nodes to mesh", validTouples.Num() * 4);    


}

void ChunkParser::AddLocationsWithHullToPathFinderGeometry(
    TArray<FVectorTouple*> &touples,
    const TArray<FVector> &offsets
){
    if(offsets.Num() <= 0){
        return;
    }
    FVector ownLocationOffset = GetActorLocation();
    TArray<FVector> convexHull; //is reused and doesnt change size.
    convexHull.SetNum(offsets.Num());

    for (int i = 0; i < touples.Num(); i++){
        if(FVectorTouple *current = touples[i]){
            FVector &currentLocation = current->first();

            
            for (int j = 0; j < offsets.Num(); j++){
                convexHull[j] = offsets[j] + currentLocation + ownLocationOffset;
            }

            //navmeshConvexHulls.Add(convexHull);
            pathFinderGeomtry.AddConvexHull(convexHull);
        }
    }
}



FCustomGeometryCollection &ChunkParser::GetGeometryCollection(){
    return pathFinderGeomtry;
}

//new!

#include "terrainPlugin/meshgen/foliage/meshdataDerived/TreeMeshData.h"

void ChunkParser::createTreesAndSaveToMesh(TArray<FVectorTouple*> &touples){
    for (int i = 0; i < touples.Num(); i++){
        if(FVectorTouple *current = touples[i]){
            createTreeAndSaveToMesh(*current);
        }
    }
}

void ChunkParser::createTreeAndSaveToMesh(FVectorTouple &touple){
    FVector &location = touple.first();
    createTreeAndSaveToMesh(location);
}

void ChunkParser::createTreeAndSaveToMesh(FVector &location){
    
    tree.generate(thisTerrainType); 
    
    TreeMeshData &currentTreeStemMesh = tree.meshDataStemByReference();
    TreeMeshData &currentLeafMesh = tree.meshDataLeafByReference();

    currentTreeStemMesh.offsetAllvertecies(location);
    currentLeafMesh.offsetAllvertecies(location);

    materialEnum stemTargetMaterial = currentTreeStemMesh.targetMaterial(); //very important to have!
    materialEnum leafTargetMaterial = currentLeafMesh.targetMaterial();

    MeshData &meshDataStem = findMeshDataReference(stemTargetMaterial, ELod::lodNear, true);
    MeshData &meshDataLeaf = findMeshDataReference(leafTargetMaterial, ELod::lodNear, false); //noraycast

    meshDataStem.append(currentTreeStemMesh);
    meshDataLeaf.append(currentLeafMesh);
    
}




void ChunkParser::addRandomNodesToNavmesh(TArray<FVectorTouple> &touples){
    /**
     * ADD NODES TO NAVMESH
     */
    int size = touples.Num();
    if(size <= 0){
        return;
    }

    
    int count = touples.Num();
    std::set<int> indices;
    for (int i = 0; i < count; i++){
        int newIndex = FVectorUtil::randomNumber(0, size) % size;
        indices.insert(newIndex);
    }

    int limit = 30;
    
    TArray<FVector> picked;
    for (auto &ref : indices)
    {
        if(ref >= 0 && ref < size){
            picked.Add(touples[ref].first()); //first is location
            limit--;
            if(limit <= 0){
                break;
            }
        }
    }
    pathFinderGeomtry.AddRawNodes(picked);

    if(picked.Num() > 0){
        //navmeshNodes = picked;
        
    }
}



MeshData &ChunkParser::findMeshDataReference(
    FMeshDataIdentifier &identifier
){
    return findMeshDataReference(
        identifier.type,
        identifier.lodLevel,
        identifier.raycastOnLayer
    );
}


MeshData &ChunkParser::findMeshDataReference(
    materialEnum type,
    ELod lodLevel,
    bool raycastOnLayer
){
    if(meshLodContainers.find(lodLevel) == meshLodContainers.end()){
        meshLodContainers[lodLevel] = ProceduralMeshComponentPair();
    }
    return meshLodContainers[lodLevel].meshDataReference(type, raycastOnLayer);
}





void ChunkParser::addNodesToNavMeshIfNeeded(UWorld *world){
    if(NavMeshUpdated()){
        return;
    }

    DebugHelper::logMessage("ChunkParser::Add Nodes");
    // add all normal centers to navmesh to allow the bots to move over the terrain
    if (APathFinder *pathFinder = APathFinder::instance())
    {
        SetNavMeshUpdated(true);

        pathFinderGeomtry.AddOffsetRawNodes(FVector(0, 0, 70));
        pathFinder->addGeometryCollection(pathFinderGeomtry);

        /*FVector offset(0, 0, 70);
        pathFinder->addNewNodeVector(navmeshNodes, offset);
        //navmeshNodesAdded = true;


        //convex hulls
        for (int i = 0; i < navmeshConvexHulls.Num(); i++){
            pathFinder->addConvexHull(navmeshConvexHulls[i]);
            DebugHelper::logMessage("ChunkParser::Added Convex Hull");
        }*/

        //convex hulls from meshed grid / hull indices

    }
}





/// ----- WATER ACTOR FLAGS ------
void ChunkParser::flagWaterActorNeeded(FVector &location){
    waterActorNeeded = true;
    waterActorLocation = location;
}

bool ChunkParser::WaterActorNeededFlagged(){
    return waterActorNeeded;
}

FVector ChunkParser::GetWaterActorLocation(){
    return waterActorLocation;
}

bool ChunkParser::OutpostFlagCreationNeeded(){
    bool copy = flagOutpostNeeded;
    flagOutpostNeeded = false;
    return copy;
}

bool ChunkParser::NavMeshUpdated(){
    return navmeshNodesAdded;
}

void ChunkParser::SetNavMeshUpdated(bool flag){
    navmeshNodesAdded = flag;
}

/// ---- API FOR APPLY DATA ----
void ChunkParser::SetUsedMeshDataByActorFlag(bool flag){
    currentlyUsedByActor = flag;
}

bool ChunkParser::IsUsedByActor(){
    return currentlyUsedByActor;
}


/// ---- API FOR STORAGE INTERFACE ----
void ChunkParser::SetActorLocation(FVector &location){
    actorLocation = location;
}
void ChunkParser::SetWaterActorNeededFlag(bool flag, FVector &location){
    waterActorLocation = location;
    waterActorNeeded = flag;
}
void ChunkParser::SetOutpostFlagNeeded(bool flag){
    flagOutpostNeeded = flag;
}





