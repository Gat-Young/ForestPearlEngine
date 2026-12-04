#pragma once
#include <functional>
#include <typeindex>
#include <memory>
#include <string>
#include <unordered_map>
#include <cassert>
#include "./Object/Object.h"
#include "FPGameInstanceSubSystem.h"

class FPEffectSystem;

class FPGameProjectClassRegistry : public FPGameInstanceSubSystem
{
public:
	using CreateFunc = std::function<std::unique_ptr<FPObject>()>;
	using EffectSystemCreateFunc = std::function<std::unique_ptr<FPEffectSystem>()>;

	template <typename T>
	void Register(const std::string& ClassName)
	{
		static_assert(std::is_base_of_v<FPObject, T>);

		factories[ClassName] = []()
			{
				return std::make_unique<T>();
			};

		ClassTypeMap.insert_or_assign(
			ClassName,
			std::type_index(typeid(T))
		);
	};

	std::unique_ptr<FPObject> Create(const std::string& ClassName) const;
	const std::type_index* GetClassType(const std::string& ClassName) const;

	bool HasFactory(std::string ClassName);

	// FPEffectSystem Factory 등록 : 등록 시점에는 Instance를 생성하지 않으며, 생성은 EffectSystemManager의 요청으로 수행된다.
	template <typename T>
	void RegisterEffectSystem(const std::string& ClassName)
	{
		static_assert(std::is_base_of_v<FPEffectSystem, T>);

		//중복 클래스 이름 / 타입 등록 검증
		assert(EffectSystemFactories.find(ClassName) == EffectSystemFactories.end() && "Duplicate EffectSystem class name registration");
		assert(EffectSystemTypeToClassName.find(std::type_index(typeid(T))) == EffectSystemTypeToClassName.end() && "Duplicate EffectSystem type registration");

		EffectSystemFactories[ClassName] = []()
			{
				return std::make_unique<T>();
			};

		EffectSystemClassTypeMap.insert_or_assign(
			ClassName,
			std::type_index(typeid(T))
		);

		EffectSystemTypeToClassName.insert_or_assign(
			std::type_index(typeid(T)),
			ClassName
		);
	};

	std::unique_ptr<FPEffectSystem> CreateEffectSystem(const std::string& ClassName) const;

	// 타입 T로 등록된 ClassName을 역으로 찾아 생성 (FPEffectSystemManager::GetOrCreate<T>() 전용)
	template <typename T>
	std::unique_ptr<FPEffectSystem> CreateEffectSystem() const
	{
		static_assert(std::is_base_of_v<FPEffectSystem, T>);

		auto It = EffectSystemTypeToClassName.find(std::type_index(typeid(T)));
		if (It == EffectSystemTypeToClassName.end()) return nullptr;

		return CreateEffectSystem(It->second);
	}

	const std::type_index* GetEffectSystemClassType(const std::string& ClassName) const;

	bool HasEffectSystemFactory(const std::string& ClassName) const;

	FPGameProjectClassRegistry() = default;
	~FPGameProjectClassRegistry() = default;

private:
	std::unordered_map<std::string, CreateFunc> factories;
	std::unordered_map<std::string, std::type_index> ClassTypeMap;

	std::unordered_map<std::string, EffectSystemCreateFunc> EffectSystemFactories;
	std::unordered_map<std::string, std::type_index> EffectSystemClassTypeMap;
	std::unordered_map<std::type_index, std::string> EffectSystemTypeToClassName;

	FPGameProjectClassRegistry(const FPGameProjectClassRegistry&) = delete;
	FPGameProjectClassRegistry& operator=(const FPGameProjectClassRegistry&) = delete;
};
