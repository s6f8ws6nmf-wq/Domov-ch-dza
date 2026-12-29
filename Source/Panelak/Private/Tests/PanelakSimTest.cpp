#include "Misc/AutomationTest.h"
#include "Core/PanelakSim.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPanelakSimTest, "Panelak.Sim",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPanelakSimTest::RunTest(const FString& Parameters)
{
	panelak::Game Game(1);
	TestEqual(TEXT("Pocet bytov"), static_cast<int32>(Game.Residents.size()), panelak::FlatCount);
	bool bMeeting = false;
	for (int32 Month = 0; Month < 6; ++Month)
	{
		bMeeting = Game.AdvanceMonth();
	}
	TestTrue(TEXT("Po polroku je schodza"), bMeeting);
	return true;
}

#endif
