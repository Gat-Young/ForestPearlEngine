#pragma once

#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPImage.h"
#include "ForestPearlEngine/FPTextBlock.h"
#include <list>
#include <string>
#include <vector>

class Ship;
class EnemyShip;

class CompassUIWidget final : public FPCanvasPanel
{
public:
	CompassUIWidget();
	~CompassUIWidget() override;
	float Update(const FPVector2& ScreenSize, Ship& Player, const std::vector<EnemyShip*>& Enemies);
	void Hide();

private:
	struct Marker
	{
		FPImage Icon, BearingTick, Connector;
		FPTextBlock Distance;
		std::string TextureName;
		int DistanceValue = -1;
		bool bKilometers = false;
	};

	FPImage CenterTick;
	FPImage Ticks[24];
	FPTextBlock Directions[8], HeadingText;
	std::list<Marker> Markers;
	float Heading = 0.0f;
	int DisplayedHeading = -1;
	bool bHasHeading = false;
	bool bShown = false;

	void AddMarker();
};
