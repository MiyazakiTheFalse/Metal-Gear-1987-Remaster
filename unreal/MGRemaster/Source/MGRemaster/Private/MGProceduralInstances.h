#pragma once
#include "CoreMinimal.h"

class AActor;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;

namespace MGProceduralInstances
{
    // Command-line A/B switch. The project's existing actor-local ISMs remain
    // functional when the new fixed-world optimisation is disabled.
    bool Enabled();
    UInstancedStaticMeshComponent* CreateVisualGroup(AActor* Owner, int32 Count, bool bFixed);

    // Explicitly queued, immutable, independently spawned scene pieces only.
    // Generation still owns original transforms, collision, tags and actor
    // identity. This creates a render-only layer once, before play advances.
    void BuildFixedVisuals(AActor* Owner, TArray<TWeakObjectPtr<UStaticMeshComponent>>& Pending);
}
