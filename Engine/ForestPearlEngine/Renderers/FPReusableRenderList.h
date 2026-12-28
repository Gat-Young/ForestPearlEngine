#pragma once
#include <vector>
#include <cstddef>
#include <cassert>

//////////////////////////////////////////////////////////////////////////////
//
// FPReusableRenderList : 매 Frame 다시 채우는 목록의 객체를 소멸시키지 않고 재사용
//
//  - RenderList.size() : 실제로 생성해 둔 객체 수, ValidCount : 이번 Frame 에 유효한 객체 수
//  - 순회 · 정렬 · 인덱스 접근은 [0, ValidCount) 범위만 대상으로 함
//  - 재사용하는 객체에는 이전 Frame 의 값이 남아 있으므로, Acquire 로 받은 쪽은 모든 멤버를 다시 써야 함
//    (선택적으로 채우는 Vector · Pointer · Flag 는 else 에서 비우거나 기본값을 넣음)
//  - Acquire 가 돌려준 참조는 다음 Acquire / Add 에서 Vector 가 재할당되면 무효가 됨
//
template<typename T>
class FPReusableRenderList
{
	private:
		std::vector<T> RenderList;
		size_t ValidCount = 0;

		//디버그용 통계
		size_t PeakValidCount = 0;		//ValidCount 의 최댓값
		size_t CreatedCount = 0;		//객체를 새로 만든 횟수

	public:
		using iterator = typename std::vector<T>::iterator;
		using const_iterator = typename std::vector<T>::const_iterator;

		//객체와 내부 메모리는 그대로 두고 유효 개수만 초기화
		void Reset()
		{
			ValidCount = 0;
		}

		//다음 슬롯을 돌려줌. 생성해 둔 객체가 모자랄 때만 새로 만듦
		T& Acquire()
		{
			if (ValidCount >= RenderList.size())
			{
				RenderList.emplace_back();
				++CreatedCount;
			}

			T& Item = RenderList[ValidCount++];
			if (ValidCount > PeakValidCount) PeakValidCount = ValidCount;
			return Item;
		}

		//Data 는 이 목록 안의 객체를 가리키면 안 됨 (Acquire 에서 재할당될 수 있음)
		void Add(const T& Data)
		{
			T& Item = Acquire();
			Item = Data;
		}

		size_t GetValidCount() const { return ValidCount; }
		size_t GetAllocatedCount() const { return RenderList.size(); }
		size_t GetCapacity() const { return RenderList.capacity(); }
		size_t GetPeakValidCount() const { return PeakValidCount; }
		size_t GetCreatedCount() const { return CreatedCount; }
		bool IsEmpty() const { return ValidCount == 0; }

		void Reserve(size_t Count)
		{
			RenderList.reserve(Count);
		}

		//모든 객체(유효 범위 밖 포함)에 Cleanup 을 적용해 외부 참조를 끊고 유효 개수를 초기화 (저장 공간은 유지)
		template<typename TCleanup>
		void Invalidate(TCleanup Cleanup)
		{
			for (T& Item : RenderList) Cleanup(Item);
			ValidCount = 0;
		}

		//모든 객체와 저장 공간을 실제로 해제 (엔진 종료 · 명시적인 정리 시점에만 사용)
		void Release()
		{
			std::vector<T>().swap(RenderList);
			ValidCount = 0;
			PeakValidCount = 0;
		}

		iterator begin() { return RenderList.begin(); }
		iterator end() { return RenderList.begin() + ValidCount; }
		const_iterator begin() const { return RenderList.begin(); }
		const_iterator end() const { return RenderList.begin() + ValidCount; }

		T& operator[](size_t Index)
		{
			assert(Index < ValidCount);
			return RenderList[Index];
		}

		const T& operator[](size_t Index) const
		{
			assert(Index < ValidCount);
			return RenderList[Index];
		}
};
