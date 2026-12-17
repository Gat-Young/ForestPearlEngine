#include "FPTextBlock.h"
#include "FPAssetManager.h"
#include "FPGameInstance.h"
#include <SpriteFont.h>

void FPTextBlock::CreateRenderData()
{
	//SpriteFont는 좌상단 기준 Pixel 좌표를 받으므로, Quad2D용 GetLayoutTransformMatrix 대신 LayoutPosition을 그대로 사용한다
	CachedScreenPosition = LayoutPosition;
	if (!bCenterHorizontally || Text.empty()) return;

	auto* Assets = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	if (auto* Font = Assets->GetFontOrDefault(FontName))
	{
		const float TextWidth = DirectX::XMVectorGetX(Font->MeasureString(Text.c_str())) * FontScale;
		CachedScreenPosition.x += (LayoutSize.x - TextWidth) * 0.5f;
	}
}
