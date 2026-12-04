#pragma once
#include <memory>
#include <typeindex>
#include <unordered_map>
#include <string>
#include "FPGameInstanceSubSystem.h"
#include "FPEffectSystem.h"
#include "FPGameInstance.h"
#include "FPGameProjectClassRegistry.h"

class FPEffectRenderList;

//////////////////////////////////////////////////////////////////////////////
//
// FPEffectSystemManager : Custom EffectSystem의 생성 · 소유 · 생명주기를 담당
//
//  - ClassRegistry(FPGameProjectClassRegistry)에 등록된 Factory를 통해 EffectSystem을 생성한다.
//  - 최초 참조(GetOrCreate) 시점에 생성 및 Initialize()를 수행하고, 이후에는 기존 Instance를 재사용한다.
//  - 동일한 EffectSystem 타입은 항상 하나의 Instance만 존재하며, 타입 기준으로 소유한다.
//  - 개별 Effect(파티클 등)의 Instance는 각 Custom EffectSystem 내부에서 관리하며, Manager는 관여하지 않는다.
//
class FPEffectSystemManager : public FPGameInstanceSubSystem
{
	private:
		std::unordered_map<std::type_index, std::unique_ptr<FPEffectSystem>> EffectSystems;

	public:
		FPEffectSystemManager() = default;
		~FPEffectSystemManager() = default;

		//클래스 이름을 통한 동적 참조 : ClassRegistry에 등록되어 있지 않거나 생성에 실패하면 nullptr
		FPEffectSystem* GetOrCreate(const std::string& ClassName);

		//타입 기반 참조 : Client의 기본 사용 방식. 반환 타입을 바로 사용할 수 있다.
		template <typename T>
		T* GetOrCreate()
		{
			static_assert(std::is_base_of_v<FPEffectSystem, T>);

			std::type_index ClassType = std::type_index(typeid(T));

			auto It = EffectSystems.find(ClassType);
			if (It != EffectSystems.end())
			{
				return static_cast<T*>(It->second.get());
			}

			FPGameProjectClassRegistry* ClassRegistry =
				static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());

			std::unique_ptr<FPEffectSystem> NewSystem = ClassRegistry->CreateEffectSystem<T>();
			if (NewSystem == nullptr) return nullptr;

			NewSystem->Initialize();

			T* RawPtr = static_cast<T*>(NewSystem.get());
			EffectSystems.insert_or_assign(ClassType, std::move(NewSystem));
			return RawPtr;
		}

		//World Tick 이후, 등록된 모든 EffectSystem의 Update 수행
		void Update(float DeltaTime);

		//Render Data 수집 단계에서, 등록된 모든 EffectSystem의 CollectRenderData 수행
		void CollectRenderData(FPEffectRenderList& RenderList);

		//World 전환 시, 등록된 모든 EffectSystem의 Reset 수행
		void Reset();

		//Engine 종료 시, Finalize 수행 후 EffectSystem Instance 해제
		void Finalize();
};
