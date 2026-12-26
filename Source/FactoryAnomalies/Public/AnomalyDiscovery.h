#pragma once

#include "CoreMinimal.h"
#include "FactoryCapabilities.h"
#include "FGItemPickup.h"
#include "FGSaveInterface.h"
#include "Module/GameWorldModule.h"
#include "Module/GameInstanceModule.h"
#include "Subsystem/ModSubsystem.h"
#include "Command/ChatCommandInstance.h"
#include "AnomalyDiscovery.generated.h"

USTRUCT(BlueprintType)
struct FACTORYANOMALIES_API FAnomalyDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Id;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSubclassOf<AFGItemPickup> Pickup;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<class UMaterialInterface> Finish;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<class UTexture2D> Preview;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSubclassOf<UFGItemDescriptor> Reward;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 RewardCount = 0;
};

USTRUCT()
struct FAnomalyClaim
{
    GENERATED_BODY()

    UPROPERTY(SaveGame) FName Discovery;
    UPROPERTY(SaveGame) TObjectPtr<class APlayerState> Player;
    UPROPERTY(SaveGame) FSoftObjectPath PlayerPath;
    UPROPERTY(SaveGame) TSubclassOf<UFGItemDescriptor> Reward;
    UPROPERTY(SaveGame) int32 Outstanding = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAnomalyCollected, const FFactoryCommittedEvent&, Event);

UCLASS(BlueprintType)
class FACTORYANOMALIES_API AAnomalyDiscoveryState : public AModSubsystem, public IFGSaveInterface
{
    GENERATED_BODY()

public:
    AAnomalyDiscoveryState();
    static AAnomalyDiscoveryState* Get(const UObject* Context);
    bool ValidateSavedClaims(FString& Error) const;
    virtual bool ShouldSave_Implementation() const override { return true; }
    virtual bool NeedTransform_Implementation() override { return false; }
    virtual void GatherDependencies_Implementation(TArray<UObject*>& Dependencies) override;
    virtual void BeginPlay() override;
    virtual void EndPlay(EEndPlayReason::Type Reason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Factory Anomalies")
    bool RegisterDiscovery(const FAnomalyDefinition& Definition);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Factory Anomalies")
    bool SetAppearance(bool Enabled);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Factory Anomalies")
    bool SetDiscoveryRewards(bool Enabled);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Factory Anomalies")
    int32 DeliverPending(AFGCharacterPlayer* Player);
    UPROPERTY(BlueprintAssignable) FAnomalyCollected OnCollected;
    void RecordCollection(AFGItemPickup* Pickup, AFGCharacterPlayer* Player);

private:
    void Observe(AActor* Actor);
    UFUNCTION() void ReceiveDiscoveries();
    UFUNCTION() void RefreshAppearance();
    UPROPERTY(SaveGame, ReplicatedUsing=RefreshAppearance) bool Metallic = false;
    UPROPERTY(SaveGame) bool RewardsEnabled = false;
    UPROPERTY(SaveGame) TMap<FGuid, FAnomalyClaim> Claims;
    UPROPERTY(Transient) TMap<TSubclassOf<AFGItemPickup>, FAnomalyDefinition> Definitions;
    UPROPERTY(ReplicatedUsing=ReceiveDiscoveries) TArray<FAnomalyDefinition> ProviderDiscoveries;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> MetallicFinish;
    UPROPERTY(Transient) TMap<TObjectPtr<class UStaticMeshComponent>, TObjectPtr<UMaterialInterface>> OriginalFinishes;
    TSet<TWeakObjectPtr<AFGItemPickup>> Pickups;
    FDelegateHandle SpawnHandle;
    FTimerHandle RefreshTimer;
};

UCLASS()
class AAnomalySettingsCommand : public AChatCommandInstance
{
    GENERATED_BODY()
public:
    AAnomalySettingsCommand();
    virtual EExecutionStatus ExecuteCommand_Implementation(UCommandSender* Sender,
        const TArray<FString>& Arguments, const FString& Label) override;
};

UCLASS()
class UAnomalyWorldModule : public UGameWorldModule
{
    GENERATED_BODY()
public:
    UAnomalyWorldModule();
    void DispatchLifecycleEvent(ELifecyclePhase Phase) override;
};

UCLASS()
class UAnomalyGameInstanceModule : public UGameInstanceModule
{
    GENERATED_BODY()
public:
    UAnomalyGameInstanceModule() { bRootModule = true; }
    void DispatchLifecycleEvent(ELifecyclePhase Phase) override;
};
