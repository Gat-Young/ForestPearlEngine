#pragma once
#include <vector>
#include <memory>
#include <algorithm>
#include <cstddef>

//////////////////////////////////////////////////////////////////////////////
//
// FPRenderProxyPool : Component 가 등록하는 RenderProxy 객체를 해제 후에도 남겨 두고 재사용
//
//  - [0, ValidCount) : 등록 중인 Proxy, 그 뒤 : 재사용 대기
//  - unique_ptr 만 옮기므로 Component 가 보관하는 Proxy 주소는 바뀌지 않음
//  - 해제한 Proxy 는 다음 등록에서 다른 Component 에게 갈 수 있으므로,
//    해제한 쪽은 보관하던 Pointer 를 반드시 버려야 함 (다시 해제하면 남의 Proxy 가 해제됨)
//
template<typename T>
class FPRenderProxyPool
{
	private:
		std::vector<std::unique_ptr<T>> Proxies;
		size_t ValidCount = 0;
		size_t ReuseCount = 0;		//디버그용 : 기존 객체를 재사용한 횟수

	public:
		using const_iterator = typename std::vector<std::unique_ptr<T>>::const_iterator;

		T* Regist()
		{
			if (ValidCount >= Proxies.size()) Proxies.push_back(std::make_unique<T>());
			else ++ReuseCount;

			return Proxies[ValidCount++].get();
		}

		//bKeepOrder : 남은 Proxy 의 등록 순서를 유지 (순서가 결과에 영향을 주는 목록). false 면 마지막 유효 슬롯과 교환
		void Unregist(const T* Proxy, bool bKeepOrder = true)
		{
			if (Proxy == nullptr) return;

			auto ValidEnd = Proxies.begin() + ValidCount;
			auto It = std::find_if(Proxies.begin(), ValidEnd, [Proxy](const std::unique_ptr<T>& Item) { return Item.get() == Proxy; });
			if (It == ValidEnd) return;

			//Component · Material · Transform 참조를 모두 무효화
			**It = T{};

			if (bKeepOrder) std::rotate(It, It + 1, ValidEnd);
			else std::iter_swap(It, ValidEnd - 1);

			--ValidCount;
		}

		//재사용 대기 중인 객체를 해제 (등록 중인 Proxy 에는 영향 없음)
		void ReleaseUnused()
		{
			Proxies.resize(ValidCount);
		}

		size_t GetValidCount() const { return ValidCount; }
		size_t GetAllocatedCount() const { return Proxies.size(); }
		size_t GetReuseCount() const { return ReuseCount; }
		bool IsEmpty() const { return ValidCount == 0; }

		const_iterator begin() const { return Proxies.begin(); }
		const_iterator end() const { return Proxies.begin() + ValidCount; }
};

//////////////////////////////////////////////////////////////////////////////
//
// FPReusablePointerList : 객체를 소유하지 않고 Pointer 만 등록하는 목록 (Canvas · WidgetComponent)
// 저장 공간을 재사용하고, 비워진 슬롯에는 nullptr 을 넣음. 등록 순서(= 그리는 순서)를 유지함
//
template<typename T>
class FPReusablePointerList
{
	private:
		std::vector<T*> Items;
		size_t ValidCount = 0;

	public:
		using const_iterator = typename std::vector<T*>::const_iterator;

		//nullptr 과 중복 등록은 무시
		void Regist(T* Item)
		{
			if (Item == nullptr) return;
			if (std::find(begin(), end(), Item) != end()) return;

			if (ValidCount < Items.size()) Items[ValidCount] = Item;
			else Items.push_back(Item);

			++ValidCount;
		}

		void Unregist(T* Item)
		{
			auto ValidEnd = Items.begin() + ValidCount;
			auto It = std::find(Items.begin(), ValidEnd, Item);
			if (It == ValidEnd) return;

			std::rotate(It, It + 1, ValidEnd);
			Items[--ValidCount] = nullptr;
		}

		size_t GetValidCount() const { return ValidCount; }
		size_t GetAllocatedCount() const { return Items.size(); }
		bool IsEmpty() const { return ValidCount == 0; }

		const_iterator begin() const { return Items.begin(); }
		const_iterator end() const { return Items.begin() + ValidCount; }
};
