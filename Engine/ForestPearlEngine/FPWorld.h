#pragma once
#include "./Object/Object.h"
#include "FPGameProjectClassRegistry.h"
#include "FPGameInstance.h"
#include "Define/FPMath.h"
#include <memory>
#include <vector>
#include <unordered_map>
#include <unordered_set>

class FPAGameMode;
class FPGameTimer;
class FPActor;

class FPWorld : public FPObject
{
	protected:
		std::vector<FPActor*> GameActorList;
		unsigned ActorListVersion = 0;				//GameActorList 에 Actor 가 들어오거나 빠질 때마다 올라감 (개수가 같아도 구성이 바뀐 것을 알아채기 위함)
		bool bTicking = false;						//Tick() 순회 중 (이때 DestroyActor 는 delete 를 순회가 끝난 뒤로 미룸)
		std::vector<FPActor*> PendingDestroy;		//순회 중 제거된 Actor (순회가 끝나면 delete)
		std::unique_ptr<FPAGameMode> GameMode;
		std::unordered_map<std::string, int> ActorNameCounterMap;

		//World Bounds (모든 Actor Bound를 합침)
		FPBoxSphereBounds Bounds{};

		void UpdateBounds();

		//ClassName 기준 유일한 Actor 이름 생성
		std::string GenerateUniqueActorName(const std::string& ClassName);

	public:
		FPWorld();
		virtual ~FPWorld() override;

		//상속 후 Super를 반드시 할 것
		virtual void Initialize();
		virtual void BeginPlay();
		virtual void Tick();

		//월드 반환
		virtual FPWorld* GetWorld() override final { return this; };

		//필요한 경우 수행
		virtual void UnLoadData();
		virtual void Finalize();

		//레벨 전환 멤버 함수
		void OpenLevel(std::string LevelPath);

		//GameController 반환
		class FPAController* GetController(int index);

		//GameMode 반환
		FPAGameMode* GetAuthGameMode();

		//GameTimer 반환
		FPGameTimer* GetGameTimer();

		//Actor 생성
		FPActor* SpawnActor(std::string ActorClassName, std::string ActorName = "");

		//ActorList 참조 전달
		std::vector<FPActor*>& GetGameActorList();

		//GameActorList 구성이 바뀔 때마다 올라가는 값 : Actor 포인터를 모아 둔 쪽이 이 값이 달라졌는지로 목록을 다시 모음
		unsigned GetActorListVersion() const { return ActorListVersion; }

		//런타임에 생성된 Actor 하나를 GameActorList에서 제거하고 delete함
		//(Tick 도중 호출되어도 안전: 다른 Actor 를 제거해도 delete 는 Tick 순회가 끝난 뒤에 하고, 제거된 Actor 의 Tick 은 건너뜀)
		void DestroyActor(FPActor* Actor);

		//GameMode · Actor Tick 도중인지 여부
		bool IsTicking() const { return bTicking; }

		//가장 최신의 World Bounds 정보를 가져옴 (즉시 재계산)
		FPBoxSphereBounds GetBounds();

		//Class Instance 생성 템플릿 함수
		template <typename T>
		T* CreateClassInstnce(std::string ClassName)
		{
			FPGameInstance* GameInstance = static_cast<FPGameInstance*>(GetOuter());

			FPGameProjectClassRegistry* ClassRegistry = static_cast<FPGameProjectClassRegistry*>(GameInstance->GetClassRegister());

			if (!ClassRegistry->HasFactory(ClassName)) { return nullptr; }

			std::unique_ptr<FPObject> ClassObject = ClassRegistry->Create(ClassName);

			T* ClassInstance = dynamic_cast<T*>(ClassObject.get());

			ClassObject.release();

			return ClassInstance;
		}
};