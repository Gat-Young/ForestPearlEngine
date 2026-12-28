#pragma once
#include <vector>
#include <algorithm>
#include <cstddef>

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
