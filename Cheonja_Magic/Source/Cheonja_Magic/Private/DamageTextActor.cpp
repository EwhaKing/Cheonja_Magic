#include "DamageTextActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"

ADamageTextActor::ADamageTextActor()
{
	PrimaryActorTick.bCanEverTick = true;
	Text = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Text"));
	Text->SetHorizontalAlignment(EHTA_Center);
	Text->SetWorldSize(30.f);
	RootComponent = Text;
	InitialLifeSpan = 1.f;
}

void ADamageTextActor::SetMessage(const FText& Message, const FColor& Color)
{
	Text->SetText(Message);
	Text->SetTextRenderColor(Color);
}

void ADamageTextActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AddActorWorldOffset(FVector(0.f, 0.f, RiseSpeed * DeltaTime));
	if (const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		SetActorRotation((Camera->GetCameraLocation() - GetActorLocation()).Rotation());
	}
}
