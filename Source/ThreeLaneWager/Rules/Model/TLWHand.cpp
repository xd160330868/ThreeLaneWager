#include "Rules/Model/TLWHand.h"
#include "Rules/Framework/TLWRulesConstants.h"

namespace TLW
{
	int32 FHand::Num() const { return 0; }
	bool FHand::IsFull() const { return false; }
	bool FHand::IsEmpty() const { return true; }
	const TArray<FCardInstance>& FHand::GetCards() const { return Cards; }
	const FCardInstance* FHand::GetAt(int32 Index) const { return nullptr; }
	bool FHand::AddCard(const FCardInstance& Card) { return false; }
	bool FHand::RemoveAt(int32 Index, FCardInstance& OutCard) { return false; }
	void FHand::Reset() {}
}
