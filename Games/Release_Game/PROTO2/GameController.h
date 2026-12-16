#pragma once
#include "AOcean.h"
#include "ForestPearlEngine/FPAController.h"

#include <vector>

class FPPawn;
class FPInputMappingContext;
class FPInputAction;
struct FInputValue;

class GameController : public FPAController
{
	private:
		std::vector<FPPawn*> ControllPawn;
		int ControllPawnIndex = 0;
		int ControllPawnSize = 0;

		bool bisFill = true;
		bool bisCull = true;
		bool bNormal = false;

		int SeasonCnt = 0;

		void ToggleBloom(FInputValue Value);

		// F11 : 현재 BumpWater(AWater) <-> Ocean(AOcean) 토글. true면 Ocean을 보여줌
		bool bShowOcean = true;	//시작 = Ocean
		EOceanWaveMode WaveMode = EOceanWaveMode::Rough;

		// F10 : Ocean을 평평하게(Bump/Wave Off) 토글
		bool bOceanFlat = false;

	public :
		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;

		void NextPawn(FInputValue value);
		void PrevPawn(FInputValue value);

		void SetFillTriangel(FInputValue Value);
		void SetCullTriangle(FInputValue Value);
		void SetNormalLine(FInputValue Value);

		void SetActiveViewHelp(FInputValue Value);
		void SetActiveDepthStencilBuffer(FInputValue Value);
		void SetGridOn(FInputValue Value);
		void SetAxisOn(FInputValue Value);

		void SetDirectionalLight(FInputValue Value);

		// F11 : BumpWater(AWater) <-> Ocean(AOcean) 토글
		void ToggleWaterOcean(FInputValue Value);
		void CycleWaveMode(FInputValue Value);

		// F10 : Ocean을 평평하게 토글
		void ToggleOceanFlat(FInputValue Value);

};