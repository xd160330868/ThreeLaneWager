#include "TLWGame/TLWUiFanLayout.h"

namespace TLW
{
	namespace UI
	{
		void ComputeFanLayout(int32 Count, const FTLWFanLayoutParams& Params, TArray<FTLWFanCardTransform>& OutTransforms)
		{
			OutTransforms.Reset();
			if (Count <= 0)
			{
				return;
			}

			const float MaxSpread = FMath::Max(0.0f, Params.MaxSpreadDegrees);
			const float Step = FMath::Max(0.0f, Params.StepDegrees);
			const float Spread = (Count > 1)
				? FMath::Min(MaxSpread, Step * static_cast<float>(Count - 1))
				: 0.0f;

			OutTransforms.Reserve(Count);
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const float Alpha = (Count > 1) ? static_cast<float>(Index) / static_cast<float>(Count - 1) : 0.5f;
				const float Angle = -Spread * 0.5f + Spread * Alpha;
				const float Radians = FMath::DegreesToRadians(Angle);

				FTLWFanCardTransform Transform;
				Transform.AngleDegrees = Angle;
				Transform.Position.X = Params.Radius * FMath::Sin(Radians);
				Transform.Position.Y = -Params.Radius * (1.0f - FMath::Cos(Radians));
				Transform.Scale = 1.0f;
				OutTransforms.Add(Transform);
			}
		}

		FTLWFanCardTransform MakeHoveredTransform(const FTLWFanCardTransform& Base, const FTLWFanLayoutParams& Params)
		{
			FTLWFanCardTransform Hovered = Base;
			Hovered.Position.Y -= Params.HoverLiftPx;
			Hovered.Scale = Params.HoverScale;
			return Hovered;
		}
	}
}
