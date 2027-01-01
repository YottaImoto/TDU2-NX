// tdu2-nx 1.1.1: convert a disc's retail TestDrive2_DLL.xex (2010, v0x3) to Mandatory 04 (2012, v0x100) at load.
#pragma once

namespace tdu2::m04_convert {
// Called in OnPreSetup before any XEX is loaded: registers the converter with UserModule::SetXexConverter.
void Install();
}  // namespace tdu2::m04_convert
