#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UStaticMesh;
class UInstancedStaticMeshComponent;

/** One-shot construction. The world owns the resulting components, with no per-instance ticks. */
class FProject2090Scenery
{
public:
	explicit FProject2090Scenery(UWorld& InWorld);
	void Build(bool bDepths);

private:
	UWorld& World;
	FRandomStream Random{2090};
	AActor* Owner = nullptr;
	UMaterialInterface* Surface = nullptr;
	UStaticMesh* Cube = nullptr;
	UStaticMesh* Pipe = nullptr;
	UStaticMesh* Growth = nullptr;
	struct FBatch
	{
		UStaticMesh* Mesh;
		FLinearColor Tint;
		float Emission;
		TArray<FTransform> Instances;
	};
	TArray<FBatch> Batches;
	void Add(UStaticMesh* Mesh, const FTransform& Transform, FLinearColor Color, float Glow = 0);
	void Box(FVector Center, FVector Size, FLinearColor Color, FRotator Rot = FRotator::ZeroRotator, float Glow = 0);
	void Tube(FVector A, FVector B, double Diameter, FLinearColor Color);
	void Rock(FVector Center, FVector Size, FLinearColor Color, FRotator Rot = FRotator::ZeroRotator);
	void Light(FVector Center, FLinearColor Color, float Radius, float Intensity);
	void Sign(FVector Center, float Yaw, const TCHAR* Text, float Size, FColor Color);
	void DressCity();
	void DressDepths();
	void Verge(FVector Base, bool bTree);
};
