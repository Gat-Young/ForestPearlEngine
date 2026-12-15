#include "FPViewPortClient.h"
#include "FPGameInstance.h"
#include "FPGameProjectSetting.h"
#include "Renderers/FPRenderingCommon.h"
#include <iostream>

FPViewPortClient::FPViewPortClient()
{

}

std::vector<FPViewPort*> FPViewPortClient::GetViewPort(FPViewPortName ViewPortName)
{
	return ViewPortArray[static_cast<size_t>(ViewPortName)];
}

void FPViewPortClient::CreateViewPort()
{
	FPGameProjectSetting* ProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());

	//ViewPort 생성
	float Aspect = ProjectSetting->GetDisplayAspect();

	int DisplayWidth = ProjectSetting->GetDisplayWidth();
	int DisplayHeight = ProjectSetting->GetDeisplayHeight();

	//MainGameViewPort
	std::vector<FPViewPort*> MainGame;
	MainGame.resize(1);
	MainGame[0] = new FPViewPort();

	VertexConst View1Const;
	MainGame[0]->VertexConstBuffer = new FPConstantBufferRenderData();
	FPConstantBufferRenderDataUtil::AddConstantBuffer(*(MainGame[0]->VertexConstBuffer), 1,View1Const);

	CalculateViewPortSize(MainGame, DisplayWidth, DisplayHeight, Aspect);

	ViewPortArray[static_cast<size_t>(FPViewPortName::MainGameViewPort)] = std::move(MainGame);

	//UIViewPort
	std::vector<FPViewPort*> UIViewPort;
	UIViewPort.resize(1);
	UIViewPort[0] = new FPViewPort();

	UIViewPort[0]->Width = static_cast<float>(ProjectSetting->GetDisplayWidth());
	UIViewPort[0]->Height = static_cast<float>(ProjectSetting->GetDeisplayHeight());

	ViewPortArray[static_cast<size_t>(FPViewPortName::UIViewPort)] = std::move(UIViewPort);

	//TripleWaySplitViewPort

	std::vector<FPViewPort*> TripleWaySplitViewPort;
	TripleWaySplitViewPort.resize(3);
	TripleWaySplitViewPort[0] = new FPViewPort();

	VertexConst Cam1VertexConst;
	Cam1VertexConst.AniOn = 0.0f;
	Cam1VertexConst.BlendOn = 0.0f;
	TripleWaySplitViewPort[0]->VertexConstBuffer = new FPConstantBufferRenderData();
	FPConstantBufferRenderDataUtil::AddConstantBuffer(*(TripleWaySplitViewPort[0]->VertexConstBuffer), 1, Cam1VertexConst);

	VertexConst Cam2VertexConst;
	Cam2VertexConst.AniOn = 1.0f;
	Cam2VertexConst.BlendOn = 0.0f;
	TripleWaySplitViewPort[1] = new FPViewPort();
	TripleWaySplitViewPort[1]->VertexConstBuffer = new FPConstantBufferRenderData();
	FPConstantBufferRenderDataUtil::AddConstantBuffer(*(TripleWaySplitViewPort[1]->VertexConstBuffer), 1, Cam2VertexConst);

	TripleWaySplitViewPort[2] = new FPViewPort();

	VertexConst Cam3VertexConst;
	TripleWaySplitViewPort[2]->VertexConstBuffer = new FPConstantBufferRenderData();
	FPConstantBufferRenderDataUtil::AddConstantBuffer(*(TripleWaySplitViewPort[2]->VertexConstBuffer), 1, Cam3VertexConst);

	CalculateViewPortSize(TripleWaySplitViewPort, DisplayWidth, DisplayHeight, Aspect);
	ViewPortArray[static_cast<size_t>(FPViewPortName::TripleWaySplitViewPort)] = std::move(TripleWaySplitViewPort);
}

void FPViewPortClient::CalculateViewPortSize(std::vector<FPViewPort*> ViewPort, int Width, int Heigth, float Aspect)
{
	int ViewPortLength = static_cast<int>(ViewPort.size());
	if (ViewPortLength == 0) return;

	bool LongAxisVertical = Heigth >= Width;

	int NewViewPortWidth = 0;
	int NewViewPortHeight = 0;

	if (LongAxisVertical)
	{
		NewViewPortHeight = Heigth / ViewPortLength;
		NewViewPortWidth = static_cast<int>(NewViewPortHeight * Aspect);

		for (int i = 0; i < ViewPortLength; ++i)
		{
			ViewPort[i]->TopLeftX = static_cast<float>(Width/2 - NewViewPortWidth/2);
			ViewPort[i]->TopLeftY = 0.0f + (NewViewPortHeight * i);
			ViewPort[i]->Width = static_cast<float>(NewViewPortWidth);
			ViewPort[i]->Height = static_cast<float>(NewViewPortHeight);
		}
	}
	else
	{
		NewViewPortWidth = Width / ViewPortLength;
		NewViewPortHeight = static_cast<int>(NewViewPortWidth * (1 / Aspect));




		for (int i = 0; i < ViewPortLength; ++i)
		{
			ViewPort[i]->TopLeftX = 0.0f + (NewViewPortWidth * i);
			ViewPort[i]->TopLeftY = static_cast<float>(Heigth/2 - NewViewPortHeight/2);
			ViewPort[i]->Width = static_cast<float>(NewViewPortWidth);
			ViewPort[i]->Height = static_cast<float>(NewViewPortHeight);
		}
	}
}

void FPViewPortClient::CalculateAllViewPortSize()
{
	FPGameProjectSetting* ProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());

	//ViewPort 생성
	float Aspect = ProjectSetting->GetDisplayAspect();

	int DisplayWidth = ProjectSetting->GetDisplayWidth();
	int DisplayHeight = ProjectSetting->GetDeisplayHeight();
	


	for (int i = 0; i < static_cast<size_t>(FPViewPortName::FPViewPort_MAX_SIZE); ++i)
	{
		if (i == static_cast<size_t>(FPViewPortName::UIViewPort))
		{
			CalculateUIViewPortSize(ViewPortArray[i], DisplayWidth, DisplayHeight, Aspect);
			continue;
		}
		CalculateViewPortSize(ViewPortArray[i], DisplayWidth, DisplayHeight, Aspect);
	}
}

void FPViewPortClient::CalculateUIViewPortSize(std::vector<FPViewPort*> ViewPort, int Width, int Heigth, float Aspect)
{
	int ViewPortLength = static_cast<int>(ViewPort.size());
	if (ViewPortLength == 0) return;

	ViewPort[0]->Width = static_cast<float>(Width);
	ViewPort[0]->Height = static_cast<float>(Heigth);
}
