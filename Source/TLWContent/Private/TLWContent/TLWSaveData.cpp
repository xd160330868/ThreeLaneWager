#include "TLWContent/TLWSaveData.h"

namespace TLW
{
	bool FRunSaveData::Serialize(FArchive& Ar)
	{
		// TODO(第 4 天): 逐字段 << 进出；写入后读回必须等价（第 11 节第 11 条）
		return false;
	}

	bool FRunSaveData::IsCompatible() const
	{
		return SaveVersion == CurrentVersion;
	}
}
