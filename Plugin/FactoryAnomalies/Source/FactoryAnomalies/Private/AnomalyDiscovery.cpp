#include "AnomalyDiscovery.h"
#include "FactorySettings.h"
#include "FactoryWorldPlan.h"
#include "Components/StaticMeshComponent.h"
#include "Command/CommandSender.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "FGCharacterPlayer.h"
#include "FGPlayerController.h"
#include "FGPlayerState.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Patching/NativeHookManager.h"
#include "Subsystem/SubsystemActorManager.h"
#include "Modules/ModuleManager.h"
#include "TimerManager.h"

namespace
{
    constexpr TCHAR SphereActor[] = TEXT("/Game/FactoryGame/Prototype/WAT/BP_WAT2.BP_WAT2_C");
    constexpr TCHAR SphereMesh[] = TEXT("/Game/FactoryGame/World/Benefit/AlienArtifact/Mesh/AlienArtifact_03_static.AlienArtifact_03_static");
}

AAnomalyDiscoveryState::AAnomalyDiscoveryState()
{
    ReplicationPolicy = ESubsystemReplicationPolicy::SpawnOnServer_Replicate;
    bReplicates = true;
    bAlwaysRelevant = true;
}

AAnomalyDiscoveryState* AAnomalyDiscoveryState::Get(const UObject* Context)
{
    auto* World = Context ? Context->GetWorld() : nullptr;
    auto* Manager = World ? World->GetSubsystem<USubsystemActorManager>() : nullptr;
    return Manager ? Manager->GetSubsystemActor<AAnomalyDiscoveryState>() : nullptr;
}

void AAnomalyDiscoveryState::GatherDependencies_Implementation(TArray<UObject*>& Dependencies)
{
    for (const auto& Pair : Claims)
        if (IsValid(Pair.Value.Player)) Dependencies.AddUnique(Pair.Value.Player);
}

bool AAnomalyDiscoveryState::ValidateSavedClaims(FString& Error) const
{
    for (const auto& [Id, Claim] : Claims)
    {
        const bool bLoadedPlayer = IsValid(Claim.Player) && Claim.Player->GetWorld() == GetWorld();
        const bool bPlayerMismatch = Claim.Player && (!bLoadedPlayer ||
            (!Claim.PlayerPath.IsNull() && Claim.PlayerPath != FSoftObjectPath(Claim.Player.Get())));
        if (!Id.IsValid() || Claim.Discovery.IsNone() || Claim.Outstanding < 0 || bPlayerMismatch ||
            (Claim.Outstanding > 0 && (!Claim.Reward || (!bLoadedPlayer && !Claim.PlayerPath.IsValid()))))
        {
            Error = FString::Printf(TEXT("Discovery %s has an unsupported saved claim or reward balance."), *Id.ToString());
            return false;
        }
    }
    return true;
}

void AAnomalyDiscoveryState::BeginPlay()
{
    Super::BeginPlay();
    auto* Plan=GetWorld()->GetSubsystem<UFactoryWorldPlan>();
    if (!Plan || !Plan->HasApplied()) return;
    FString Error;
    if (HasAuthority() && !ValidateSavedClaims(Error))
    {
        UE_LOG(LogTemp, Error, TEXT("%s"), *Error);
        return;
    }
    if (auto* Settings = GetWorld()->GetSubsystem<UFactorySettings>())
    {
        Settings->AddStartupSelection();
        const auto Register = [this, Settings](FName Id, const TCHAR* Label, const TCHAR* Help,
            bool AAnomalyDiscoveryState::* Value, bool (AAnomalyDiscoveryState::* Set)(bool))
        {
            const TWeakObjectPtr<AAnomalyDiscoveryState> State(this);
            FFactorySetting Field;
            Field.Id = Id;
            Field.Section = TEXT("Anomalies");
            Field.Label = Label;
            Field.Help = Help;
            Field.Default = TEXT("false");
            Field.Read = [State, Value] { return State.IsValid() && State.Get()->*Value ? FString(TEXT("true")) : FString(TEXT("false")); };
            Field.Write = [State, Set](const FString& Input, FString& Error)
            {
                if (State.IsValid() && (State.Get()->*Set)(Input == TEXT("true"))) return true;
                Error = TEXT("The discovery state is unavailable.");
                return false;
            };
            Field.Restore = [Write = Field.Write](const FString& Prior) { FString Error; Write(Prior, Error); };
            Settings->Add(MoveTemp(Field));
        };
        Register(TEXT("FactoryAnomalies.Appearance.Metallic"), TEXT("Metallic discoveries"),
            TEXT("Use the metallic appearance on eligible pickups in this world."),
            &AAnomalyDiscoveryState::Metallic, &AAnomalyDiscoveryState::SetAppearance);
        Register(TEXT("FactoryAnomalies.Progression.Rewards"), TEXT("Discovery rewards"),
            TEXT("New discoveries can grant their registered reward. Previously collected discoveries retain their ledger entries."),
            &AAnomalyDiscoveryState::RewardsEnabled, &AAnomalyDiscoveryState::SetDiscoveryRewards);
    }
    FAnomalyDefinition Sphere;
    Sphere.Id = TEXT("FactoryAnomalies.Discovery.MercerSphere");
    Sphere.Pickup = LoadClass<AFGItemPickup>(nullptr, SphereActor);
    Sphere.Preview = TSoftObjectPtr<UTexture2D>(FSoftObjectPath(TEXT("/FactoryAnomalies/Discovery/MercerSphere.MercerSphere")));
    Sphere.Reward = LoadClass<UFGItemDescriptor>(nullptr,
        TEXT("/Game/FactoryGame/Resource/Parts/IronPlate/Desc_IronPlate.Desc_IronPlate_C"));
    Sphere.RewardCount = Sphere.Reward ? 5 : 0;
    if (Sphere.Pickup && !Definitions.Contains(Sphere.Pickup)) Definitions.Add(Sphere.Pickup, Sphere);
    if (GetNetMode() == NM_DedicatedServer) return;
    for (TActorIterator<AFGItemPickup> It(GetWorld()); It; ++It) Observe(*It);
    SpawnHandle = GetWorld()->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &AAnomalyDiscoveryState::Observe));
    RefreshAppearance();
}

void AAnomalyDiscoveryState::Observe(AActor* Actor)
{
    auto* Pickup = Cast<AFGItemPickup>(Actor);
    if (!IsValid(Pickup) || !Definitions.Contains(Pickup->GetClass())) return;
    Pickups.Add(Pickup);
    if (Metallic && !GetWorldTimerManager().IsTimerActive(RefreshTimer))
        RefreshTimer = GetWorldTimerManager().SetTimerForNextTick(this, &AAnomalyDiscoveryState::RefreshAppearance);
}

void AAnomalyDiscoveryState::RefreshAppearance()
{
    if (!GetWorld() || GetNetMode() == NM_DedicatedServer) return;
    if (Metallic && !MetallicFinish)
    {
        MetallicFinish = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/FactoryAnomalies/Discovery/M_MercerAlloy.M_MercerAlloy"));
        if (!MetallicFinish)
            if (auto* Mesh = LoadObject<UStaticMesh>(nullptr, SphereMesh)) MetallicFinish = Mesh->GetMaterial(0);
    }
    for (auto It = Pickups.CreateIterator(); It; ++It)
    {
        auto* Pickup = It->Get();
        if (!IsValid(Pickup))
        {
            It.RemoveCurrent();
            continue;
        }
        if (!Metallic || Pickup->IsPickedUp()) continue;
        auto* Root = Cast<UStaticMeshComponent>(Pickup->GetRootComponent());
        if (!IsValid(Root) || !Root->IsRegistered() || !Root->GetStaticMesh()) continue;
        const auto* Definition = Definitions.Find(Pickup->GetClass());
        auto* Finish = Definition && !Definition->Finish.IsNull() ? Definition->Finish.LoadSynchronous() : MetallicFinish.Get();
        if (Finish && !OriginalFinishes.Contains(Root))
        {
            OriginalFinishes.Add(Root, Root->GetMaterial(0));
            Root->SetMaterial(0, Finish);
        }
    }
    for (auto It = OriginalFinishes.CreateIterator(); It; ++It)
    {
        auto* Root = It.Key().Get();
        if (!IsValid(Root)) It.RemoveCurrent();
        else if (!Metallic)
        {
            const auto* Definition = Root->GetOwner() ? Definitions.Find(Root->GetOwner()->GetClass()) : nullptr;
            auto* Applied = Definition && !Definition->Finish.IsNull() ? Definition->Finish.Get() : MetallicFinish.Get();
            if (Root->GetMaterial(0) == Applied) Root->SetMaterial(0, It.Value());
            It.RemoveCurrent();
        }
    }
}

void AAnomalyDiscoveryState::EndPlay(EEndPlayReason::Type Reason)
{
    if (GetWorld())
    {
        GetWorld()->RemoveOnActorSpawnedHandler(SpawnHandle);
        GetWorldTimerManager().ClearTimer(RefreshTimer);
    }
    Metallic = false;
    RefreshAppearance();
    Super::EndPlay(Reason);
}

void AAnomalyDiscoveryState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AAnomalyDiscoveryState, Metallic);
    DOREPLIFETIME(AAnomalyDiscoveryState, ProviderDiscoveries);
}

bool AAnomalyDiscoveryState::RegisterDiscovery(const FAnomalyDefinition& Definition)
{
    if (!HasAuthority() || Definition.Id.IsNone() || !Definition.Pickup || Definitions.Contains(Definition.Pickup) ||
        Definition.RewardCount < 0 || Definition.RewardCount > 100 ||
        (Definition.RewardCount > 0 && (!Definition.Reward ||
            UFGItemDescriptor::GetForm(Definition.Reward) != EResourceForm::RF_SOLID)))
        return false;
    for (const auto& Pair : Definitions)
        if (Pair.Value.Id == Definition.Id) return false;
    Definitions.Add(Definition.Pickup, Definition);
    ProviderDiscoveries.Add(Definition);
    ReceiveDiscoveries();
    ForceNetUpdate();
    return true;
}

void AAnomalyDiscoveryState::ReceiveDiscoveries()
{
    for (const auto& Definition : ProviderDiscoveries)
        if (Definition.Pickup) Definitions.FindOrAdd(Definition.Pickup,Definition);
    if (GetNetMode()==NM_DedicatedServer) return;
    for (TActorIterator<AFGItemPickup> It(GetWorld()); It; ++It) Observe(*It);
    RefreshAppearance();
}

bool AAnomalyDiscoveryState::SetAppearance(bool Enabled)
{
    if (!HasAuthority()) return false;
    Metallic = Enabled;
    RefreshAppearance();
    ForceNetUpdate();
    return true;
}

bool AAnomalyDiscoveryState::SetDiscoveryRewards(bool Enabled)
{
    if (!HasAuthority()) return false;
    RewardsEnabled = Enabled;
    return true;
}

void AAnomalyDiscoveryState::RecordCollection(AFGItemPickup* Pickup, AFGCharacterPlayer* Player)
{
    auto* Plan=GetWorld()->GetSubsystem<UFactoryWorldPlan>();
    if (!HasAuthority() || !IsValid(Pickup) || !IsValid(Player) ||
        !Plan || !Plan->HasApplied() ||
        Pickup->GetWorld() != GetWorld() || Player->GetWorld() != GetWorld()) return;
    const auto* Definition = Definitions.Find(Pickup->GetClass());
    const FGuid Id = Pickup->GetItemPickupGuid();
    if (!Definition || !Id.IsValid() || Claims.Contains(Id) || !Player->GetPlayerState()) return;
    auto& Claim = Claims.Add(Id);
    Claim.Discovery = Definition->Id;
    Claim.Player = Player->GetPlayerState();
    Claim.PlayerPath = FSoftObjectPath(Claim.Player.Get());
    Claim.Reward = Definition->Reward;
    Claim.Outstanding = RewardsEnabled ? Definition->RewardCount : 0;
    DeliverPending(Player);
    FFactoryCommittedEvent Event;
    Event.Id = Definition->Id;
    Event.Source = Id;
    Event.Transaction = Id;
    OnCollected.Broadcast(Event);
    Plan->PublishCommitted(Event);
}

int32 AAnomalyDiscoveryState::DeliverPending(AFGCharacterPlayer* Player)
{
    const auto* Plan=GetWorld()->GetSubsystem<UFactoryWorldPlan>();
    if (!HasAuthority() || !IsValid(Player) || Player->GetWorld() != GetWorld() ||
        !Plan || !Plan->HasApplied() ||
        !Player->GetPlayerState() || !Player->GetInventory()) return 0;
    int32 Total = 0;
    TArray<FGuid> Collected;
    Claims.GetKeys(Collected);
    for (const FGuid& Id : Collected)
    {
        auto& Claim = Claims.FindChecked(Id);
        auto* PlayerState = Player->GetPlayerState();
        if ((Claim.Player != PlayerState && (Claim.Player || Claim.PlayerPath != FSoftObjectPath(PlayerState))) ||
            !Claim.Reward || Claim.Outstanding <= 0) continue;
        const int32 Pending = Claim.Outstanding;
        const auto Reward = Claim.Reward;
        Claim.Outstanding = 0;
        const int32 Paid = FMath::Clamp(Player->GetInventory()->AddStack(FInventoryStack(Pending, Reward), true), 0, Pending);
        Claims.FindChecked(Id).Outstanding = Pending - Paid;
        Total += Paid;
    }
    return Total;
}

AAnomalySettingsCommand::AAnomalySettingsCommand()
{
    CommandName = TEXT("anomalies");
    Usage = NSLOCTEXT("FactoryAnomalies", "Command", "/anomalies settings | metal | stock | rewards-on | rewards-off | claim");
    bOnlyUsableByPlayer = true;
}

EExecutionStatus AAnomalySettingsCommand::ExecuteCommand_Implementation(UCommandSender* Sender,
    const TArray<FString>& Arguments, const FString& Label)
{
    auto* Controller = Sender ? Sender->GetPlayer() : nullptr;
    if (Controller && (Arguments.IsEmpty() || (Arguments.Num() == 1 && Arguments[0] == TEXT("settings"))))
    {
        UFactorySettings::Open(Controller, TEXT("Anomalies"));
        return EExecutionStatus::COMPLETED;
    }
    auto* State = AAnomalyDiscoveryState::Get(Controller);
    if (!State || Arguments.Num() != 1) return EExecutionStatus::UNCOMPLETED;
    if (Arguments[0] == TEXT("claim"))
    {
        const int32 Paid = State->DeliverPending(Cast<AFGCharacterPlayer>(Controller->GetPawn()));
        Sender->SendChatMessage(FString::Printf(TEXT("Discovery reward items delivered: %d."), Paid));
        return EExecutionStatus::COMPLETED;
    }
    const auto* PlayerState = Controller->GetPlayerState<AFGPlayerState>();
    if (!Controller->IsLocalController() && !(PlayerState && PlayerState->IsServerAdmin()))
        return EExecutionStatus::UNCOMPLETED;
    if (Arguments[0] == TEXT("metal") || Arguments[0] == TEXT("stock"))
        State->SetAppearance(Arguments[0] == TEXT("metal"));
    else if (Arguments[0] == TEXT("rewards-on") || Arguments[0] == TEXT("rewards-off"))
        State->SetDiscoveryRewards(Arguments[0] == TEXT("rewards-on"));
    else return EExecutionStatus::UNCOMPLETED;
    Sender->SendChatMessage(TEXT("Factory Anomalies settings updated."));
    return EExecutionStatus::COMPLETED;
}

UAnomalyWorldModule::UAnomalyWorldModule()
{
    bRootModule = true;
    ModSubsystems.Add(AAnomalyDiscoveryState::StaticClass());
    mChatCommands.Add(AAnomalySettingsCommand::StaticClass());
}

void UAnomalyGameInstanceModule::DispatchLifecycleEvent(ELifecyclePhase Phase)
{
    Super::DispatchLifecycleEvent(Phase);
    if (Phase == ELifecyclePhase::CONSTRUCTION) UFactorySettings::RegisterTransport(GetGameInstance());
}

void UAnomalyWorldModule::DispatchLifecycleEvent(ELifecyclePhase Phase)
{
    auto* Plan=GetWorld()->GetSubsystem<UFactoryWorldPlan>();
    FString Error;
    if (Plan && Phase==ELifecyclePhase::CONSTRUCTION)
        Plan->RegisterProvider(UFactoryWorldPlan::NativeProvider(GetOwnerModReference(),TEXT("FactoryAnomalies.Discoveries")),Error);
    if (Plan && Phase==ELifecyclePhase::INITIALIZATION && Plan->Freeze(UFactoryWorldPlan::StartupSelection(),Error))
        Plan->Apply(nullptr,Error);
    if (!Error.IsEmpty()) UE_LOG(LogTemp,Error,TEXT("Factory Anomalies world plan: %s"),*Error);
    Super::DispatchLifecycleEvent(Phase);
}

class FFactoryAnomaliesModule : public IModuleInterface
{
    FDelegateHandle PickupHandle;

    void StartupModule() override
    {
#if !WITH_EDITOR
        PickupHandle = SUBSCRIBE_METHOD_AFTER(AFGItemPickup::OnPickup,
            [](AFGItemPickup* Pickup, AFGCharacterPlayer* Player)
            {
                if (auto* State = AAnomalyDiscoveryState::Get(Pickup)) State->RecordCollection(Pickup, Player);
            });
#endif
    }

    void ShutdownModule() override
    {
#if !WITH_EDITOR
        if (PickupHandle.IsValid()) UNSUBSCRIBE_METHOD(AFGItemPickup::OnPickup, PickupHandle);
#endif
    }
};

IMPLEMENT_MODULE(FFactoryAnomaliesModule, FactoryAnomalies)
