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
class FPSceneComponent;

//Component 계층 변경 작업 종류
enum class EComponentAttachmentOperation
{
	Attach,
	Detach
};

//지연된 계층 변경 작업 (Attach · Detach 를 한 목록에 두어 요청 순서를 유지)
struct FComponentAttachmentOperation
{
	EComponentAttachmentOperation Operation = EComponentAttachmentOperation::Attach;

	FPSceneComponent* Component = nullptr;			//nullptr = 무효화된 작업
	FPSceneComponent* ParentComponent = nullptr;	//Attach 인데 nullptr = 부모가 먼저 소멸함

	std::string SocketName;
};

class FPWorld : public FPObject
{
	protected:
		std::vector<FPActor*> GameActorList;
		unsigned ActorListVersion = 0;				//GameActorList 에 Actor 가 들어오거나 빠질 때마다 올라감 (개수가 같아도 구성이 바뀐 것을 알아채기 위함)
		bool bTicking = false;						//Tick() 순회 중
		bool bProcessingPendingOperations = false;	//대기 작업 처리 중
		bool bBeginningPlay = false;				//BeginPlay() 순회 중 (소멸만 지연하고 Attach · Detach 는 즉시 수행)
		bool bUnloading = false;					//UnLoadData() 중

		//대기 목록 : GameMode 가 소멸할 때도 참조되므로 GameMode 보다 먼저 선언해 나중에 해제되게 함
		std::vector<FPActor*> PendingDestroyActors;
		std::vector<FPSceneComponent*> PendingDestroyComponents;
		std::vector<FComponentAttachmentOperation> PendingAttachmentOperations;
		size_t ProcessedOperationCount = 0;			//한 번의 처리에서 수행한 작업 수 (무한 요청 방지)

		std::vector<FPActor*> TickSnapshot;			//Tick 순회용 (용량을 재사용)
		std::unique_ptr<FPAGameMode> GameMode;
		std::unordered_map<std::string, int> ActorNameCounterMap;

		//World Bounds (모든 Actor Bound를 합침)
		FPBoxSphereBounds Bounds{};

		void UpdateBounds();

		//ClassName 기준 유일한 Actor 이름 생성
		std::string GenerateUniqueActorName(const std::string& ClassName);

		//대기 중인 소멸 · Attach · Detach 를 일괄 처리
		void ProcessPendingOperations();
		void ProcessPendingDestroyActors();
		void ProcessPendingDestroyComponents();
		void ProcessPendingAttachmentOperations();

		void DestroyActorImmediate(FPActor* Actor);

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

		//Actor 를 GameActorList 에 등록
		void RegisterActor(FPActor* Actor);

		//런타임에 생성된 Actor 하나를 GameActorList에서 제거하고 delete함
		//(Tick · BeginPlay 도중에는 소멸 대기 상태로만 바꾸고, 순회가 끝난 뒤에 제거 · delete)
		void DestroyActor(FPActor* Actor);

		//Component 소멸 요청 (DestroyActor 와 같은 시점 규칙)
		void DestroyComponent(FPSceneComponent* Component);

		void RequestAttachComponent(FPSceneComponent* Component, FPSceneComponent* ParentComponent, const std::string& SocketName);
		void RequestDetachComponent(FPSceneComponent* Component);

		//객체를 순회하는 보호 구간 (Tick · BeginPlay · 대기 작업 처리) : 소멸 요청을 지연함
		bool ShouldDeferOperations() const { return IsTraversingHierarchy() || bBeginningPlay; }

		//Component 계층을 순회할 수 있는 구간 (Tick · 대기 작업 처리)
		bool IsTraversingHierarchy() const { return bTicking || bProcessingPendingOperations; }

		//Component 를 Parent 에 붙이는 (Parent = nullptr 이면 떼는) 요청을 지연해야 하는지
		bool ShouldDeferAttachment(const FPSceneComponent* Component, const FPSceneComponent* Parent) const;

		bool HasPendingAttachmentOperations() const { return !PendingAttachmentOperations.empty(); }

		//객체가 실제로 소멸할 때 대기 작업의 참조를 무효화 (소멸자에서 호출)
		void OnActorDestroyed(FPActor* Actor);
		void OnComponentDestroyed(FPSceneComponent* Component);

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