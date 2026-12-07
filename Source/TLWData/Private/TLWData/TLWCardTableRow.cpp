#include "TLWData/TLWCardTableRow.h"

TLW::FCardDefinition FTLWCardTableRow::ToCardDefinition() const
{
	// TODO(第 2 天): 逐字段映射，EffectId / TargetKindId 用 ID 表转成 EEffectKind / ETargetKind
	return TLW::FCardDefinition();
}
