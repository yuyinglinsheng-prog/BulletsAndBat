#include "BNB_UI/BNB_PrimaryLayout.h"
#include "BNB_UI/DataModels/BNB_EnemyHealthBarDataModel.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Blueprint/WidgetTree.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

void UBNB_PrimaryLayout::NativeConstruct()
{
	Super::NativeConstruct();

	if (!HealthBarDataModel)
	{
		HealthBarDataModel = NewObject<UBNB_EnemyHealthBarDataModel>(this);
		HealthBarDataModel->Initialize(this);
	}
}

void UBNB_PrimaryLayout::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (HealthBarDataModel)
	{
		HealthBarDataModel->TickUpdate();
	}

	UpdateHealthBars();
}

void UBNB_PrimaryLayout::RegisterWidgetStack(
	FGameplayTag StackTag,
	UCommonActivatableWidgetContainerBase* StackWidget)
{
	if (!ensure(StackWidget))
	{
		return;
	}

	StackMap.Add(StackTag, StackWidget);
	UE_LOG(LogTemp, Log, TEXT("[PrimaryLayout] Registered stack [%s] (%d total)"), *StackTag.ToString(), StackMap.Num());
}

UCommonActivatableWidgetContainerBase* UBNB_PrimaryLayout::FindWidgetStack(FGameplayTag StackTag) const
{
	if (const TObjectPtr<UCommonActivatableWidgetContainerBase>* Found = StackMap.Find(StackTag))
	{
		return *Found;
	}

	return nullptr;
}

// ═══════════════════════════════════════════════════════
// 血条池化 + Canvas 更新
// ═══════════════════════════════════════════════════════

UUserWidget* UBNB_PrimaryLayout::AcquireHealthBarEntry(int32 Index)
{
	// 池中已有 → 复用
	if (Index < HealthBarPool.Num())
	{
		return HealthBarPool[Index].Get();
	}

	// 池满 → 不再创建
	if (HealthBarPool.Num() >= MaxHealthBarPoolSize)
	{
		return nullptr;
	}

	// 无可用类 → 无法创建
	if (!HealthBarEntryClass)
	{
		return nullptr;
	}

	UUserWidget* NewEntry = CreateWidget<UUserWidget>(this, HealthBarEntryClass);
	if (!NewEntry)
	{
		return nullptr;
	}

	// 初始化：设为 Collapsed，加到 Canvas
	NewEntry->SetVisibility(ESlateVisibility::Collapsed);
	HealthBarCanvas->AddChild(NewEntry);

	// CanvasPanelSlot 只需设置一次 anchor 即可
	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(NewEntry->Slot))
	{
		CanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
		CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	}

	HealthBarPool.Add(NewEntry);
	return NewEntry;
}

void UBNB_PrimaryLayout::UpdateHealthBars()
{
	if (!HealthBarDataModel || !HealthBarCanvas)
	{
		return;
	}

	const TArray<FBNB_HealthBarScreenEntry>& Entries = HealthBarDataModel->HealthBarEntries;

	// Step 1: 确保池中有足够的 Widget
	int32 ActiveCount = 0;
	for (int32 i = 0; i < Entries.Num(); ++i)
	{
		const FBNB_HealthBarScreenEntry& Entry = Entries[i];
		if (!Entry.bOnScreen)
		{
			continue;
		}

		UUserWidget* Widget = AcquireHealthBarEntry(ActiveCount);
		if (!Widget)
		{
			break;
		}

		// 设置位置（将 Viewport 绝对坐标转换为 Canvas 本地坐标）
		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Widget->Slot))
		{
			const FGeometry CanvasGeo = HealthBarCanvas->GetCachedGeometry();

			// 诊断：打印 Canvas 几何信息（仅一次）
			static bool bCanvasGeoLogged = false;
			if (!bCanvasGeoLogged)
			{
				const FVector2D CanvasAbsPos = CanvasGeo.GetAbsolutePosition();
				const FVector2D CanvasSize = CanvasGeo.GetAbsoluteSize();
				UE_LOG(LogTemp, Log, TEXT("[HealthBar] Canvas AbsPos=(%.0f,%.0f) Size=(%.0f,%.0f) LocalSize=(%.0f,%.0f)"),
					CanvasAbsPos.X, CanvasAbsPos.Y,
					CanvasSize.X, CanvasSize.Y,
					CanvasGeo.GetLocalSize().X, CanvasGeo.GetLocalSize().Y);
				bCanvasGeoLogged = true;
			}

			const FVector2D LocalPos = CanvasGeo.AbsoluteToLocal(FVector2D(Entry.ScreenPosition.X, Entry.ScreenPosition.Y));
			CanvasSlot->SetPosition(LocalPos);
		}

		// 更新 ProgressBar 填充
		// 尝试顺序：1. 子控件名为 "HealthBar"  2. 遍历子控件找任意第一个 ProgressBar
		UProgressBar* ProgressBar = nullptr;

		// 先按名字找
		if (UWidget* NamedChild = Widget->GetWidgetFromName(TEXT("HealthBar")))
		{
			ProgressBar = Cast<UProgressBar>(NamedChild);
		}

		// 还是没找到 → 遍历子控件找任意 ProgressBar
		if (!ProgressBar)
		{
			Widget->WidgetTree->ForEachWidget([&ProgressBar](UWidget* Child)
			{
				if (!ProgressBar)
				{
					ProgressBar = Cast<UProgressBar>(Child);
				}
			});
		}

		if (ProgressBar)
		{
			ProgressBar->SetPercent(Entry.HPPercent);

			// 诊断：前 5 帧打印
			static int32 DebugBarCount = 0;
			if (DebugBarCount < 5)
			{
				const FGeometry CanvasGeo = HealthBarCanvas->GetCachedGeometry();
				const FVector2D LocalPos = CanvasGeo.AbsoluteToLocal(FVector2D(Entry.ScreenPosition.X, Entry.ScreenPosition.Y));
				UE_LOG(LogTemp, Log, TEXT("[HealthBar] Entry[%d] Widget[%s] Bar[%s] HP=%.2f Screen=(%.0f,%.0f) LocalPos=(%.0f,%.0f)"),
					ActiveCount, *Widget->GetName(), *ProgressBar->GetName(),
					Entry.HPPercent, Entry.ScreenPosition.X, Entry.ScreenPosition.Y,
					LocalPos.X, LocalPos.Y);
				++DebugBarCount;
			}
		}
		else
		{
			// 找不到 ProgressBar → 发一次警告
			static bool bWarnOnce = false;
			if (!bWarnOnce)
			{
				UE_LOG(LogTemp, Warning, TEXT("[HealthBar] W_EnemyHealthBar 中没有找到 ProgressBar！请在蓝图中添加一个 ProgressBar，并命名为 HealthBar"));
				bWarnOnce = true;
			}
		}

		Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
		++ActiveCount;
	}

	// Step 2: 未使用的池中 Widget 隐藏
	for (int32 i = ActiveCount; i < HealthBarPool.Num(); ++i)
	{
		if (IsValid(HealthBarPool[i]))
		{
			HealthBarPool[i]->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}
