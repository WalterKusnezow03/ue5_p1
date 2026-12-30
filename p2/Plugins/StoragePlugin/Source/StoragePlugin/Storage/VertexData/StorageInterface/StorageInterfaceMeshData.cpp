#include "StorageInterfaceMeshData.h"

#include "Misc/FileHelper.h"

#include "DebugPlugin/DebugHelper.h"


//-------- SAVING --------


void StorageInterfaceMeshData::SaveMeshData(
    TArray<FVector> &Vertecies,
    TArray<FVector> &Normals,
    TArray<FVector2D> &UV0,
    TArray<int32> &Triangles,
    TArray<FColor> &Colors,
    int chunkId,
    int layer,
    int lod,
    FString nameIn
){
    SaveMeshData(
        Vertecies,
        Normals,
        UV0,
        Triangles,
        Colors,
        makePath(chunkId, layer, lod),
        nameIn
    );
}

void StorageInterfaceMeshData::SaveMeshData(
    TArray<FVector> &Vertecies,
    TArray<FVector> &Normals,
    TArray<FVector2D> &UV0,
    TArray<int32> &Triangles,
    TArray<FColor> &Colors,
    FString path,
    FString nameIn
){
    
    TArray<uint8> Bytes;
    AppendIntoByteBuffer(Bytes, Vertecies, Normals, UV0, Triangles, Colors, nameIn);

    DebugHelper::logMessage(FString::Printf(
    TEXT("StorageInterfaceMeshData::SaveMeshData: %s vertexCount=%d, normalCount=%d, uvCount=%d, triangleCount=%d, Bytes.Num()=%d"),
    *path, Vertecies.Num(), Normals.Num(), UV0.Num(), Triangles.Num(), Bytes.Num()));

    //debug
    //PrintBinary(Bytes, "MeshData Saved");

    // Save
    SaveBinaryData(
        path,
        Bytes
    );
}

/// @brief will append the given data into the byte buffer, including the header info!
/// If writing later to the buffer: Use Ptr = bytes.GetData() + bytes.Num()
void StorageInterfaceMeshData::AppendIntoByteBuffer(
    TArray<uint8> &Bytes, //buffer size is increased after append!
    TArray<FVector> &Vertecies,
    TArray<FVector> &Normals,
    TArray<FVector2D> &UV0,
    TArray<int32> &Triangles,
    TArray<FColor> &Colors,
    FString nameIn
){

    int32 vertexCount = Vertecies.Num();
    int32 normalCount = Normals.Num();
    int32 uvCount = UV0.Num();
    int32 triangleCount = Triangles.Num();
    int32 colorCount = Colors.Num();

    const TArray<TCHAR>& chars = nameIn.GetCharArray();
    int32 charCount = nameIn.Len(); // chars.Num(); //no.


    //const TArray<TCHAR>& chars = nameIn.GetCharArray();
    //int32 charCount = chars.Num(); // inklusive Nullterminator
   




    if(false && debugLog){
        FString message = FString::Printf(
            TEXT("Storage Interface MeshData write buffer sizes (%d), (%d), (%d), (%d), (%d)"),
            vertexCount, normalCount, uvCount, triangleCount, charCount
        );
        DebugHelper::logMessage(message);
    }
    

    //int32 is 4 bytes
    //MUST BE THE SAME IN LOADING METHOD!
    int infoBytesSize = getInfoBytesSize(); 
    int verteciesByteSize = getVertexBytesSize(Vertecies.Num());
    int normalsByteSize = getNormalsBytesSize(Normals.Num());
    int uv0ByteSize = getUVBytesSize(UV0.Num());
    int trianglesByteSize = getTrianglesBytesSize(Triangles.Num());
    int colorByteSize = getColorsBytesSize(colorCount);
    int charsByteSize = getCharsBytesSize(charCount);

    int completeSize =
        infoBytesSize +
        verteciesByteSize +
        normalsByteSize +
        uv0ByteSize +
        trianglesByteSize + 
        charsByteSize +
        colorByteSize;

    //write info and data size
    int32 previousSize = Bytes.Num();
    Bytes.SetNumUninitialized(previousSize + completeSize); // SET SIZE VERY IMPORTANT, previous data is NOT overriden.
    
    //pointer erst nach set num machen, da Array UMKOPIERT WIRD!
    uint8* Ptr = Bytes.GetData(); //get data pointer to work with (starts at front)
    Ptr += previousSize;

    //write info data
    writeInfoData(
        Vertecies.Num(), 
        Normals.Num(),
        UV0.Num(),
        Triangles.Num(),
        Colors.Num(),
        charCount,
        Ptr //at offset of previous bytes but increased!
    ); 
    

    // ---- write mesh data ---- 
    
    /*
    FMemory::Memcpy ( 
        void* Dest,
        const void* Src,
        SIZE_T Count (in bytes if using unit8*)
    )
    */
    FMemory::Memcpy(Ptr, (uint8 *)Vertecies.GetData(), verteciesByteSize); //copy casted data
    Ptr += verteciesByteSize; //increase pointer adress

    FMemory::Memcpy(Ptr, (uint8 *)Normals.GetData(), normalsByteSize); //copy
    Ptr += normalsByteSize; //increase pointer adress

    FMemory::Memcpy(Ptr, (uint8 *)UV0.GetData(), uv0ByteSize); //copy
    Ptr += uv0ByteSize; //increase pointer adress

    FMemory::Memcpy(Ptr, (uint8 *)Triangles.GetData(), trianglesByteSize); //copy
    Ptr += trianglesByteSize; //increase pointer adress



    FMemory::Memcpy(Ptr, (uint8 *)Colors.GetData(), colorByteSize); //copy
    Ptr += colorByteSize; //increase pointer adress


    FMemory::Memcpy(Ptr, (uint8 *)chars.GetData(), charsByteSize); //copy
    Ptr += charsByteSize;//increase pointer adress not be needed, end of data!!
    

}



//immidiate byte offset for data Ptr, is increased!, POINTER MUST BE VALID! MUST BE REFERENCE TO TAKE EFFECT OF +=
void StorageInterfaceMeshData::writeInfoData(
    int32 vertexCount,
    int32 normalCount,
    int32 uvCount,
    int32 triangleCount,
    int32 colorCount,
    int32 charCount,
    uint8*& Ptr
){
    TArray<int32> info = {
        vertexCount,
        normalCount,
        uvCount,
        triangleCount,
        colorCount,
        charCount
    };
    for (int i = 0; i < info.Num(); i++){
        int32 *infoCurrent = &info[i];
        /*
        FMemory::Memcpy ( 
            void* Dest,
            const void* Src,
            SIZE_T Count
        )
        */
        FMemory::Memcpy(Ptr, infoCurrent, sizeof(int32)); //copy
        Ptr += sizeof(int32); //increase pointer adress
    }

    //how it works in theory:
    /*
    FMemory::Memcpy(Ptr, &vertexCount, sizeof(int32));
    Ptr += sizeof(int32);
    
    FMemory::Memcpy(Ptr, &normalCount, sizeof(int32));
    Ptr += sizeof(int32);

    FMemory::Memcpy(Ptr, &uvCount, sizeof(int32));
    Ptr += sizeof(int32);

    FMemory::Memcpy(Ptr, &triangleCount, sizeof(int32));*/
}


//------- SIZE OF HELPER ---------
int StorageInterfaceMeshData::getInfoBytesSize(){
    return sizeof(int32) * 6; //infos, 6 functions.
}

int StorageInterfaceMeshData::getVertexBytesSize(int count){
    return sizeof(FVector) * count;
}

int StorageInterfaceMeshData::getNormalsBytesSize(int count){
    return sizeof(FVector) * count;
}

int StorageInterfaceMeshData::getUVBytesSize(int count){
    return sizeof(FVector2D) * count;
}

int StorageInterfaceMeshData::getTrianglesBytesSize(int count){
    return sizeof(int32) * count;
}


int StorageInterfaceMeshData::getCharsBytesSize(int count){
    return sizeof(TCHAR) * count;
}

int StorageInterfaceMeshData::getColorsBytesSize(int count){
    return sizeof(FColor) * count;
}

//-------- LOADING --------

bool StorageInterfaceMeshData::LoadMeshData(
    TArray<FVector> &Vertecies,
    TArray<FVector> &Normals,
    TArray<FVector2D> &UV0,
    TArray<int32> &Triangles,
    TArray<FColor> &colors,
    int chunkId,
    int layer,
    int lod,
    FString &outName
){
    FString path = makePath(chunkId, layer, lod);
    return LoadMeshData(
        Vertecies,
        Normals,
        UV0,
        Triangles,
        colors,
        path,
        outName
    );
}

bool StorageInterfaceMeshData::LoadMeshData(
    TArray<FVector> &Vertecies,
    TArray<FVector> &Normals,
    TArray<FVector2D> &UV0,
    TArray<int32> &Triangles,
    TArray<FColor> &Colors,
    FString path,
    FString &outName
){
    /*
    FMemory::Memcpy ( 
        void* Dest,
        const void* Src,
        SIZE_T Count
    )
    */
    TArray<uint8> Bytes;
    if(!LoadBinaryData(path, Bytes)){
        DebugHelper::logMessage("Storage Interface mesh data ERROR LOADING BIN DATA");
        return false;
    }
    //PrintBinary(Bytes, "MeshData Loaded");
    if(Bytes.Num() <= 0){
        return false;
    }

    bool endReachedIgnore = false;
    uint8 *Ptr = Bytes.GetData(); // at 0 offset.
    if(LoadIntoMeshBuffers(
        Bytes,
        Ptr,
        Vertecies,
        Normals,
        UV0,
        Triangles,
        Colors,
        endReachedIgnore,
        outName
    )){

        int32 vertexCount = Vertecies.Num();
        int32 normalCount = Normals.Num();
        int32 uvCount = UV0.Num();
        int32 triangleCount = Triangles.Num();

        DebugHelper::logMessage(FString::Printf(
        TEXT("StorageInterfaceMeshData::LoadMeshData: %s vertexCount=%d, normalCount=%d, uvCount=%d, triangleCount=%d, Bytes.Num()=%d"),
        *path, vertexCount, normalCount, uvCount, triangleCount, Bytes.Num()));

        return true;
    }
    return false;
}

bool StorageInterfaceMeshData::LoadIntoMeshBuffers(
    TArray<uint8> &Bytes, //buffer size is increased after append!
    uint8*& Ptr, //is increased after append, must be at correct offset starting with header bytes!
    TArray<FVector> &Vertecies,
    TArray<FVector> &Normals,
    TArray<FVector2D> &UV0,
    TArray<int32> &Triangles,
    TArray<FColor> &Colors,
    bool &endReached,
    FString &outName
){
    //check if ptr valid
    uint8 *checkEnd = Bytes.GetData() + sizeof(uint8) * Bytes.Num();
    if (Ptr >= checkEnd){
        endReached = true;
        DebugHelper::logMessage(TEXT("StorageInterfaceMeshData Ptr already oob!"));
        return false;
    }

    // load info data
    int32 vertexCount = 0;
    int32 normalCount = 0;
    int32 uvCount = 0;
    int32 triangleCount = 0;
    int32 colorCount = 0;
    int32 charCount = 0;

    TArray<TCHAR> chars;

    loadInfoData(Ptr, vertexCount, normalCount, uvCount, triangleCount, colorCount, charCount);

    /*if(vertexCount > Bytes.Num() / sizeof(FVector)){
        return false;
    }*/

    //debug
    if(false && debugLog){
        FString message = FString::Printf(
            TEXT("Storage Interface MeshData loaded buffer sizes (%d), (%d), (%d), (%d), (%d)"),
            vertexCount, normalCount, uvCount, triangleCount, colorCount
        );
        DebugHelper::logMessage(message);
    }
    

    //SET SIZE VERY IMPORTANT
    Vertecies.SetNumUninitialized(vertexCount);
    Normals.SetNumUninitialized(normalCount);
    UV0.SetNumUninitialized(uvCount);
    Triangles.SetNumUninitialized(triangleCount);
    Colors.SetNumUninitialized(colorCount);
    chars.SetNum(charCount);

    //copy mesh data based on infoData
    int infoBytesSize = getInfoBytesSize();


    int verteciesByteSize = getVertexBytesSize(vertexCount);
    int normalsBytesSize = getNormalsBytesSize(normalCount);
    int uvBytesSize = getUVBytesSize(uvCount);
    int trianglesByteSize = getTrianglesBytesSize(triangleCount);
    int colorByteSize = getColorsBytesSize(colorCount);
    int charsByteSize = getCharsBytesSize(charCount);

    //verify size
    int totalSize =
        infoBytesSize +
        verteciesByteSize +
        normalsBytesSize +
        uvBytesSize +
        trianglesByteSize +
        colorByteSize +
        charsByteSize;

    //if bytes exceeded, mesh data is broken.
    //if(totalSize != sizeof(uint8) * Bytes.Num()){
    if(totalSize > sizeof(uint8) * Bytes.Num()){ //check if reaching out of bounds with Pointer.
        DebugHelper::logMessage("Storage Interface MeshData Exceeded byte size");
        endReached = true;
        return false;
    }
    //end of data reached
    if(totalSize == sizeof(uint8) * Bytes.Num()){
        endReached = true;
        //DO NOT RETURN HERE !//return true;
    }

    /*
    FMemory::Memcpy (
        void* Dest,
        const void* Src,
        SIZE_T Count
    )
    */

    //TODO:
    //if Data is completly empty, dont even copy.




    FMemory::Memcpy((uint8 *)Vertecies.GetData(), Ptr, verteciesByteSize); // copy casted data
    Ptr += verteciesByteSize;                                             // increase pointer adress


    FMemory::Memcpy((uint8 *)Normals.GetData(), Ptr, normalsBytesSize); // copy casted data
    Ptr += normalsBytesSize;                                            // increase pointer adress

    FMemory::Memcpy((uint8 *)UV0.GetData(), Ptr, uvBytesSize); // copy casted data
    Ptr += uvBytesSize;                                        // increase pointer adress

    FMemory::Memcpy((uint8 *)Triangles.GetData(), Ptr, trianglesByteSize); // copy casted data
    Ptr += trianglesByteSize; // increase pointer adress (if next data loading needed)


    FMemory::Memcpy((uint8 *)Colors.GetData(), Ptr, colorByteSize); //copy
    Ptr += colorByteSize; //increase pointer adress


    FMemory::Memcpy((uint8 *)chars.GetData(), Ptr, charsByteSize); //copy
    Ptr += charsByteSize;//increase pointer adress not be needed, end of data!!

    for (int i = 0; i < chars.Num(); i++){
        outName.AppendChar(chars[i]);
    }
    return true;
}

void StorageInterfaceMeshData::loadInfoData(
    uint8 *& Ptr, //Ptr already at given offset
    int32 &vertexCount,
    int32 &normalCount,
    int32 &uvCount,
    int32 &triangleCount,
    int32 &colorCount,
    int32 &charCount
){
    TArray<int32 *> infoData = {
        &vertexCount,
        &normalCount,
        &uvCount,
        &triangleCount,
        &colorCount,
        &charCount
    };

    /*
    FMemory::Memcpy ( 
        void* Dest,
        const void* Src,
        SIZE_T Count
    )
    */
    for (int i = 0; i < infoData.Num(); i++){
        FMemory::Memcpy(infoData[i], Ptr, sizeof(int32));
        Ptr += sizeof(int32);
    }
    

    //DEBUG
    // Validate sizes to prevent memory corruption
    // Max reasonable size: 50 million vertices/entries per array
    const int32 MAX_ARRAY_SIZE = 50000000;
    
    if (vertexCount < 0 || vertexCount > MAX_ARRAY_SIZE ||
        normalCount < 0 || normalCount > MAX_ARRAY_SIZE ||
        uvCount < 0 || uvCount > MAX_ARRAY_SIZE ||
        triangleCount < 0 || triangleCount > MAX_ARRAY_SIZE ||
        colorCount < 0 || colorCount > MAX_ARRAY_SIZE ||
        charCount < 0 || charCount > MAX_ARRAY_SIZE)
    {
        DebugHelper::logMessage(FString::Printf(
            TEXT("INVALID ARRAY SIZES READ FROM BIN FILE - Possible corruption! vertex=%d, normal=%d, uv=%d, triangle=%d, color=%d, char=%d"),
            vertexCount, normalCount, uvCount, triangleCount, colorCount, charCount));
        
        // Reset to safe values
        vertexCount = 0;
        normalCount = 0;
        uvCount = 0;
        triangleCount = 0;
        colorCount = 0;
        charCount = 0;
    }
}









// ------- MAKE PATH ------
FString StorageInterfaceMeshData::makePath(
    int chunkId,
    int layer,
    int lod
){
    FString fileName = FString::Printf(TEXT("Terrain/Chunk_%.d_Layer_%.d_Lod_%d.bin"), chunkId, layer, lod);
    FString Path = BaseDir(TEXT("debugPathfromMeshData")) + fileName;
    return Path;
}


// ------- TEST ---------
void StorageInterfaceMeshData::Test(){
    TArray<FVector> vertexBuffer = {
        FVector(0, 0, 1),
        FVector(1, 0, 2),
        FVector(2, 0, 3)
    };

    TArray<FVector> normalBuffer = {
        FVector(0, 2, 0),
        FVector(0, 3, 0),
        FVector(0, 4, 0)
    };

    TArray<FVector2D> uvBuffer = {
        FVector2D(0,0),
        FVector2D(0,1),
        FVector2D(1,0)
    };

    TArray<int32> triangleBuffer = {
        0,1,2,
        0,2,1
    };

    TArray<FColor> colorBuffer = {
        FColor::Red,
        FColor::Green,
        FColor::Blue
    };

    //before save
    FString nameA = TEXT("lol");
    PrintBuffers(vertexBuffer, normalBuffer, uvBuffer, triangleBuffer, nameA);

    //save
    SaveMeshData(
        vertexBuffer,
        normalBuffer,
        uvBuffer,
        triangleBuffer,
        colorBuffer,
        0,
        0,
        0,
        nameA
    );
    

    vertexBuffer.Empty();
    normalBuffer.Empty();
    uvBuffer.Empty();
    triangleBuffer.Empty();
    colorBuffer.Empty();

    //debug
    if(false){
        return;
    }

    //load
    FString name;
    LoadMeshData(
        vertexBuffer,
        normalBuffer,
        uvBuffer,
        triangleBuffer,
        colorBuffer,
        0,
        0,
        0,
        name
    );

    //CAUTION: EMPTY

    //print
    PrintBuffers(vertexBuffer, normalBuffer, uvBuffer, triangleBuffer, name);

}













void StorageInterfaceMeshData::PrintBuffers(
    TArray<FVector> &Vertecies,
    TArray<FVector> &Normals,
    TArray<FVector2D> &UV0,
    TArray<int32> &Triangles,
    FString name
){
    FString output = TEXT("StorageInterfaceMeshData: ");
    output += TEXT("Name: ");
    output += name;

    output += TEXT("VertexBuffer: ");
    for (int i = 0; i < Vertecies.Num(); i++)
    {
        FVector &vertex = Vertecies[i];
        FString part = FString::Printf(TEXT("(%.2f %.2f %2f)"), vertex.X, vertex.Y, vertex.Z);
        output += part;
    }
    output += TEXT("NormalBuffer: ");
    for (int i = 0; i < Normals.Num(); i++)
    {
        FVector &normal = Normals[i];
        FString part = FString::Printf(TEXT("(%.2f %.2f %2f)"), normal.X, normal.Y, normal.Z);
        output += part;
    }

    output += TEXT("UVBuffer: ");
    for (int i = 0; i < UV0.Num(); i++)
    {
        FVector2D &uv = UV0[i];
        FString part = FString::Printf(TEXT("(%.2f %.2f)"), uv.X, uv.Y);
        output += part;
    }

    output += TEXT("triangleBuffer: ");
    for (int i = 0; i < Triangles.Num(); i++)
    {
        int32 &t = Triangles[i];
        FString part = FString::Printf(TEXT("(%d)"), t);
        output += part;
    }

    DebugHelper::logMessage(output);
}



/// ----- nachschlage werk -------
/*
void StorageInterface::SaveVertexData(
    FString Path, 
    TArray<FVector> &Vertices
){
    // Save
    int byteSize = Vertices.Num() * sizeof(FTerrainVertex);
    FFileHelper::SaveArrayToFile(
        TArrayView<uint8>((uint8 *)Vertices.GetData(), byteSize),
        *Path
    );
}

void StorageInterface::LoadVertexData(
    FString Path,
    TArray<FVector> &Vertices
){
    // Load
    TArray<uint8> Bytes;
    FFileHelper::LoadFileToArray(Bytes, *Path);
    int sizeAsFVector = Bytes.Num() / sizeof(FTerrainVertex);
    Vertices.SetNum(sizeAsFVector); // zurück zu FVector size
    FMemory::Memcpy(Vertices.GetData(), Bytes.GetData(), Bytes.Num());
}*/