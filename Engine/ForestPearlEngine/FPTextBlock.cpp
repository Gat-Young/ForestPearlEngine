#include "FPTextBlock.h"

void FPTextBlock::CreateRenderData()
{
	//SpriteFont는 좌상단 기준 Pixel 좌표를 받으므로, Quad2D용 GetLayoutTransformMatrix 대신 LayoutPosition을 그대로 사용한다
	CachedScreenPosition = LayoutPosition;
}
