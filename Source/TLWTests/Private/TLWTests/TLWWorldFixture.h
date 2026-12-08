#pragma once

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

namespace TLW
{
	namespace Test
	{
		/**
		 * 自动化测试用的临时 UWorld。
		 * GAS 的属性读写发生在 Actor 上，纯结构体测不了，所以从这一阶段起这类用例进世界。
		 */
		class FWorldFixture
		{
		public:
			FWorldFixture()
			{
				World = UWorld::CreateWorld(EWorldType::Game, false);
				if (World != nullptr && GEngine != nullptr)
				{
					FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
					Context.SetCurrentWorld(World);
					World->InitializeActorsForPlay(FURL());
					World->BeginPlay();
				}
			}

			~FWorldFixture()
			{
				if (World != nullptr && GEngine != nullptr)
				{
					GEngine->DestroyWorldContext(World);
					World->DestroyWorld(false);
				}
			}

			UWorld* Get() const { return World; }

		private:
			UWorld* World = nullptr;
		};
	}
}
