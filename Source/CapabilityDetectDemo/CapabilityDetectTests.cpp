#include "CapabilityDetectBPLib.h"
#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"

#if WITH_DEV_AUTOMATION_TESTS

#define CAPABILITY_TEST(Name) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCapabilityDetect##Name##Test, "CapabilityDetect." #Name, \
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter) \
	bool FCapabilityDetect##Name##Test::RunTest(const FString&)

using Lib = UCapabilityDetectBPLib;

CAPABILITY_TEST(Module)
{
	TestTrue(TEXT("Module loaded"), FModuleManager::Get().IsModuleLoaded(TEXT("CapabilityDetect")));
	return true;
}

CAPABILITY_TEST(Cores)
{
	const int32 Physical = Lib::GetNumPhysicalCores();
	const int32 Logical = Lib::GetNumLogicalCores();
	TestTrue(TEXT("Physical cores > 0"), Physical > 0);
	TestTrue(TEXT("Logical >= physical"), Logical >= Physical);
	TestEqual(TEXT("HyperThreading"), Lib::IsHyperThreadingEnabled(), Logical > Physical);
	return true;
}

CAPABILITY_TEST(Memory)
{
	TestTrue(TEXT("Usable GB > 0"), Lib::GetUsablePhysMemoryGB() > 0.f);
	TestTrue(TEXT("Committed MB > 0"), Lib::GetComittedMemoryMB() > 0.f);
	TestTrue(TEXT("Available MB > 0"), Lib::GetAvailableMemoryMB() > 0.f);
	TestTrue(TEXT("L3 cache MB > 0"), Lib::GetCacheSizeMB() > 0.f);
	return true;
}

CAPABILITY_TEST(Frequency)
{
	TestTrue(TEXT("Core frequency > 0"), Lib::GetCoreFrequency() > 0.f);
	TestTrue(TEXT("Percent of max > 0"), Lib::GetCorePercMaxFrequency() > 0.f);
	const float Base = Lib::GetMaxBaseFrequency();
	TestTrue(TEXT("Base frequency finite and > 0"), FMath::IsFinite(Base) && Base > 0.f);
	return true;
}

CAPABILITY_TEST(Names)
{
	TestFalse(TEXT("Full processor name"), Lib::GetFullProcessorName().IsEmpty());
	TestFalse(TEXT("CPU vendor"), Lib::GetCPUVendorName().IsEmpty());
	TestEqual(TEXT("IsIntelCPU matches vendor"), Lib::IsIntelCPU(), Lib::GetCPUVendorName().Contains(TEXT("Intel")));
	return true;
}

CAPABILITY_TEST(RHI)
{
	TestFalse(TEXT("Adapter description"), Lib::GetRHIAdapterDescription().IsEmpty());
	TestFalse(TEXT("Shader platform"), Lib::GetRHIShaderPlatformName().IsEmpty());
	TestFalse(TEXT("Vendor name"), Lib::RHIVendorName().IsNone());
	const int32 Vendors = int32(Lib::IsRHIIntel()) + int32(Lib::IsRHIAMD()) + int32(Lib::IsRHINVIDIA());
	TestTrue(TEXT("At most one GPU vendor"), Vendors <= 1);
	return true;
}

CAPABILITY_TEST(Lifecycle)
{
	const int32 Cores = Lib::GetNumLogicalCores();
	Lib::InitializeResources(); // second init must be harmless
	TestEqual(TEXT("Cores after re-init"), Lib::GetNumLogicalCores(), Cores);

	Lib::FreeResources();
	Lib::FreeResources();
	TestEqual(TEXT("Cores after free"), Lib::GetNumLogicalCores(), 0);
	TestEqual(TEXT("Name after free"), Lib::GetFullProcessorName(), FString());
	TestEqual(TEXT("Short name after free"), Lib::GetProcessorName(), FString());
	TestEqual(TEXT("Base frequency after free"), Lib::GetMaxBaseFrequency(), 0.f);

	Lib::InitializeResources();
	TestEqual(TEXT("Cores after restore"), Lib::GetNumLogicalCores(), Cores);
	return true;
}

CAPABILITY_TEST(Benchmark)
{
	TestTrue(TEXT("CPU perf index > 0"), Lib::ComputeCPUPerfIndex() > 0.f);
	TestTrue(TEXT("GPU perf index > 0"), Lib::ComputeGPUPerfIndex() > 0.f);
	return true;
}

#endif
