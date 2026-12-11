#pragma once
class FPObject
{
	protected:
		FPObject* Outer = nullptr;

	public:

		virtual ~FPObject() = default;

		//GetWorld용
		void SetOuter(FPObject* Outer) { this->Outer = Outer; }

		virtual class FPWorld* GetWorld()
		{
			if (FPObject* Outer = GetOuter())
			{
				return Outer->GetWorld();
			}

			return nullptr;
		}

		virtual FPObject* GetOuter()
		{
			return Outer;
		}
};