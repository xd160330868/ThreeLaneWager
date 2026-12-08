#include "Modules/ModuleManager.h"

// 纯 C++ 模块也需要 IMPLEMENT_MODULE，否则编辑器加载模块时会报「无法初始化」
IMPLEMENT_MODULE(FDefaultModuleImpl, TLWSaveLoad);
