#include "Misc/AutomationTest.h"
#include "PanelakGameMode.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPanelakSmokeTest, "Panelak.Smoke",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPanelakSmokeTest::RunTest(const FString& Parameters)
{
	TestNotNull(TEXT("GameMode class is registered"), APanelakGameMode::StaticClass());
	return true;
}

#endif
