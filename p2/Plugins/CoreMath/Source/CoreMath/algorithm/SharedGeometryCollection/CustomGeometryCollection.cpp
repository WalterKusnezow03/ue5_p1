#include "CustomGeometryCollection.h"

FCustomGeometryCollection::FCustomGeometryCollection(){
    Clear();
}

FCustomGeometryCollection::~FCustomGeometryCollection(){
    Clear();
}


void FCustomGeometryCollection::Clear(){
    rawNodes.Empty();
    rawConvexHulls.Empty();
}

void FCustomGeometryCollection::AddConvexHull(TArray<FVector> &array){
    rawConvexHulls.Add(array);
}

void FCustomGeometryCollection::AddRawNodes(TArray<FVector> &array){
    if(array.Num() > 0){
        rawNodes.Append(array);
    }
}

void FCustomGeometryCollection::AddOffsetRawNodes(FVector offsetIn){
    for (int i = 0; i < rawNodes.Num(); i++){
        FVector &current = rawNodes[i];
        current += offsetIn;
    }
}

TArray<FVector> &FCustomGeometryCollection::GetRawNodes(){
    return rawNodes;
}



TArray<TArray<FVector>> &FCustomGeometryCollection::GetRawConvexHulls(){
    return rawConvexHulls;
}


