// Testy pravidiel bez Unrealu. Spustenie: Tests/core/run.sh
#include "Core/PanelakSim.h"

#include <cstdio>
#include <algorithm>
#include <fstream>
#include <iterator>
#include <string>

using namespace panelak;

static int Failures = 0;
#define EXPECT(Cond) do { if (!(Cond)) { ++Failures; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #Cond); } } while (0)

static void Everyone(Game& G, double Sympathy)
{
	for (Resident& R : G.Residents) { R.Sympathy = Sympathy; R.LikesCake = false; }
}

static void Hire(Game& G, Staff Which) { G.Hired[static_cast<int>(Which)] = true; }  // zmluva bez konca

int main()
{
	{
		Game G(1);
		EXPECT(static_cast<int>(G.Residents.size()) == 56);
		EXPECT(G.Fund == 9000 && G.ActionPoints == 3);
		for (int I = 0; I < FlatCount; ++I)
		{
			const Resident& R = G.Residents[I];
			EXPECT(Game::FlatIndex(R.Entrance, R.Floor, R.Flat) == I);
			EXPECT(R.Sympathy >= 40 && R.Sympathy <= 70);
		}
		EXPECT(G.Neighbours(Game::FlatIndex(0, 1, 0)).size() == 3);
		EXPECT(G.Neighbours(Game::FlatIndex(0, 4, 0)).size() == 5);
	}
	{
		Game G(2);
		G.Residents[0].Grumpy = false;
		G.Residents[0].Sympathy = 50;
		EXPECT(G.Visit(0) == ActionResult::Ok);
		EXPECT(G.Residents[0].Sympathy == 59 && G.Residents[0].Visited);
		EXPECT(G.Visit(0) == ActionResult::AlreadyDone && G.ActionPoints == 2);
		G.Month = 1;
		EXPECT(G.Visit(0) == ActionResult::Ok);
		EXPECT(G.Residents[0].Sympathy == 62);
		EXPECT(G.Poster() == ActionResult::Ok);
		G.Month = 2;
		EXPECT(G.Visit(0) == ActionResult::NoActionPoints);
		EXPECT(G.Visit(-1) == ActionResult::NoFlatSelected);
		// nocny klud schvaluje schodza, navrh sa da aj stiahnut
		EXPECT(G.ProposeRules() == ActionResult::Ok && G.RulesProposed && !G.Rules);
		EXPECT(G.ProposeRules() == ActionResult::Ok && !G.RulesProposed && G.ProposeRules() == ActionResult::Ok);
		{
			Game Happy = G;
			Everyone(Happy, 100);
			Happy.RunMeeting();
			EXPECT(Happy.LastMeeting.RulesVoted && Happy.LastMeeting.RulesPassed && Happy.Rules && !Happy.RulesProposed);
			EXPECT(Happy.ProposeRules() == ActionResult::AlreadyDone);
			Game Again(1);
			EXPECT(Again.Load(G.Save()) && Again.RulesProposed);
		}
		G.Fund = 1000;
		EXPECT(G.Coffee() == ActionResult::Ok);
		EXPECT(G.Coffee() == ActionResult::AlreadyDone && G.Fund == 850);
		G.CakeBonus = 0;
		G.Fund = 100;
		EXPECT(G.Coffee() == ActionResult::NoMoney);
	}
	{
		Game G(3);
		EXPECT(G.ToggleAgenda(Project::Lift, 0));
		EXPECT(!G.ToggleAgenda(Project::Door, 0));
		EXPECT(G.ToggleAgenda(Project::Insulation, 0));
		EXPECT(G.ToggleAgenda(Project::Roof, 0));
		EXPECT(!G.ToggleAgenda(Project::Solar, 0));
		EXPECT(!G.ToggleAgenda(Project::Roof, 0));
		EXPECT(G.Agenda.size() == 2);
	}
	{
		// nikto nepride: najprv opakovanie, potom koniec
		Game G(4);
		for (int Try = 0; Try < 2; ++Try)
		{
			Everyone(G, 0);
			const Meeting M = G.RunMeeting();
			EXPECT(M.Present < M.Needed);
			EXPECT(M.Needed == (Try == 0 ? 28 : 17));
			EXPECT(M.Outcome == (Try == 0 ? MeetingOutcome::NoQuorum : MeetingOutcome::Collapsed));
		}
		EXPECT(G.Over && G.Visit(0) == ActionResult::GameOver);
	}
	{
		Game G(5);
		Everyone(G, 100);
		G.Fund = 55000;
		G.PosterBonus = 30;
		G.ToggleAgenda(Project::Insulation, 0);
		G.ToggleAgenda(Project::Roof, 0);
		const Meeting M = G.RunMeeting();
		EXPECT(M.Outcome == MeetingOutcome::Held && M.Votes.size() == 2);
		EXPECT(M.Votes[0].Outcome == VoteOutcome::Approved);
		EXPECT(M.Votes[1].Outcome == VoteOutcome::NoMoney);
		EXPECT(G.Fund == 10000 && G.ProjectsNet() == 400);
		EXPECT(M.FacadeContest && G.Contest.Active && G.Facade == -1);
		EXPECT(G.Agenda.empty());
		EXPECT(!G.ToggleAgenda(Project::Insulation, 0));
	}
	{
		// protinavrh: nespokojny dom schvali nezmysel a potom ho treba zrusit
		Game G(21);
		Everyone(G, 90);
		G.HangCounter();
		EXPECT(!G.Counter.Active);  // na tabuli nic nevisi
		G.ToggleAgenda(Project::Solar, 0);
		const double Clear = G.Support(Project::Solar);
		G.HangCounter();
		EXPECT(G.Counter.Active && G.Counter.Against == Project::Solar && G.Support(Project::Solar) < Clear);
		const int Leader = G.Counter.Leader;
		EXPECT(G.CounterChance(G.Residents[Leader]) == 1.0 && G.TalkDown((Leader + 1) % FlatCount) == ActionResult::NothingToDo);
		for (int Try = 0; Try < 60 && G.Counter.Active; ++Try) { G.ActionPoints = 1; G.Residents[Leader].LastLobby = -1; G.TalkDown(Leader); }
		EXPECT(!G.Counter.Active);
		G.HangCounter();
		Everyone(G, 26);
		const double Angry = G.CounterSupport();
		Everyone(G, 90);
		EXPECT(Angry > G.CounterSupport() + 0.2);
		int Passed = 0, Lost = 0;
		for (std::uint32_t Seed = 0; Seed < 60; ++Seed)
			for (const int Mood : {30, 85})
			{
				Game A(Seed);
				Everyone(A, Mood);
				A.Fund = 50000;
				A.Retry = true;
				A.PosterBonus = 30;
				A.ToggleAgenda(Project::Solar, 0);
				A.HangCounter();
				A.RunMeeting();
				(Mood == 30 ? Passed : Lost) += A.Folly.Active;
				if (!A.Folly.Active) continue;
				EXPECT(!A.Done[3] && A.LastMeeting.Votes[0].Outcome == VoteOutcome::Countered && !A.Counter.Active);
				EXPECT(!A.ToggleAgenda(Project::Solar, 0) && A.ProjectsNet() == 300);
				Game B(1);
				EXPECT(B.Load(A.Save()) && B.Folly.Active && B.Folly.Talks == CancelTalksPerMonth && B.CancelVotes() == A.CancelVotes());
				Everyone(A, 70);
				int Talked = 0;
				for (int I = 0; I < FlatCount; ++I)
				{
					const ActionResult R = A.AdviseCancel(I);
					if (R == ActionResult::Ok || R == ActionResult::Refused) ++Talked;
				}
				EXPECT(Talked == CancelTalksPerMonth && A.CancelVotes() > B.CancelVotes());
				for (int M = 0; M < 40 && A.Folly.Active; ++M) { ++A.Month; A.VoteFolly(); }
				EXPECT(!A.Folly.Active && A.CancelVotes() == 0 && A.ToggleAgenda(Project::Solar, 0));
			}
		std::printf("protinavrh presiel: nespokojny dom %d zo 60, spokojny %d zo 60\n", Passed, Lost);
		EXPECT(Passed > 15 && Lost == 0);
	}
	{
		// zmluva s firmou plati rok, potom treba nove ponuky
		Game G(31);
		Everyone(G, 80);
		const auto Offers = G.OffersFor(Staff::Handyman);
		EXPECT(Offers[0].Price < Offers[1].Price && Offers[1].Price < Offers[2].Price && Offers[2].Quality == 2);
		EXPECT(G.SignStaff(Staff::Handyman, 2) == ActionResult::Ok && G.StaffCost(Staff::Handyman) == Offers[2].Price);
		EXPECT(G.SignStaff(Staff::Handyman, 0) == ActionResult::NotYet && G.ToggleStaffVote(Staff::Handyman) == ActionResult::NotYet);
		for (int M = 0; M < 10; ++M) { Everyone(G, 80); G.Fund = 20000; G.PosterBonus = 30; G.AdvanceMonth(); }
		EXPECT(G.Hired[0] && G.Notes.back().A >= -1);
		Game Copy(1);
		EXPECT(Copy.Load(G.Save()) && Copy.Deals[0].Until == 12 && Copy.OffersFor(Staff::Cleaner)[1].Price == G.OffersFor(Staff::Cleaner)[1].Price);
		EXPECT(Copy.SignStaff(Staff::Handyman, 1) == ActionResult::Ok && Copy.Deals[0].Until == 24);
		for (int M = 0; M < 2; ++M) { Everyone(G, 80); G.Fund = 20000; G.PosterBonus = 30; G.AdvanceMonth(); }
		EXPECT(!G.Hired[0]);
		// bez dovery domu firmu vyberie az schodza
		Everyone(G, 40);
		EXPECT(G.SignStaff(Staff::Handyman, 1) == ActionResult::NeedVote && G.ToggleStaffVote(Staff::Handyman) == ActionResult::Ok);
		EXPECT(G.Board().size() == 1 && G.Board()[0] == Game::BoardStaff);
		Everyone(G, 90);
		G.PosterBonus = 30;
		const Meeting M = G.RunMeeting();
		EXPECT(M.StaffChosen[0] >= 0 && M.StaffYes[0] > 0 && G.Hired[0] && !G.StaffVote[0]);
		const int Before = G.Fund;
		EXPECT(G.DismissStaff(Staff::Handyman) == ActionResult::Ok && G.Fund == Before - 2 * G.StaffCost(Staff::Handyman) && !G.Hired[0]);
	}
	{
		// levely: stavba sa schvali, splati a prichadza dalsia; desiaty je koniec
		Game G(32);
		G.Level = 2;
		G.Deadline = 36;
		EXPECT(G.LoanLimit() == MaxLoan + 10000);
		for (int L = 2; L <= LevelCount; ++L)
		{
			EXPECT(G.Level == L && !G.Won && G.LevelsNet() == (L > 2 ? 16 * G.Fee : 0) + (L > 3 ? 28 * G.Fee : 0) + [&] { int N = 0; for (int I = 4; I < L; ++I) N += Game::LevelData(I).Monthly; return N; }());
			EXPECT(G.ToggleLevel() == ActionResult::Ok && G.Board().back() == Game::BoardLevel);
			for (int Try = 0; Try < 20 && !G.LevelBuilt; ++Try)
			{
				Everyone(G, 95);
				G.Fund = 200000;
				G.PosterBonus = 30;
				G.LevelProposed = true;
				const Meeting M = G.RunMeeting();
				EXPECT(M.LevelVoted || M.Outcome != MeetingOutcome::Held);
			}
			EXPECT(G.LevelBuilt && G.ToggleLevel() == ActionResult::NothingToDo);
			G.Loan = 5000;
			G.Retry = false;
			G.Month = (G.Month / 6) * 6;
			Everyone(G, 80);
			G.AdvanceMonth();
			EXPECT(G.Level == L && !G.Over);
			G.Loan = 0;
			Everyone(G, 80);
			G.AdvanceMonth();
			EXPECT(!G.Over && (L == LevelCount ? G.Won : G.Level == L + 1));
		}
		Game Late(33);
		Late.Level = 3;
		Late.Month = Late.Deadline = 41;
		Everyone(Late, 90);
		Late.AdvanceMonth();
		EXPECT(Late.Over);
	}
	{
		// dom starne: porucha je castejsia aj drahsia, generalna oprava to vrati
		Game G(34);
		const double Young = G.BreakChance(Device::Pipes);
		const int Cheap = G.RepairPrice(Device::Pipes);
		EXPECT(Cheap == Game::RepairCost(Device::Pipes) && G.Overhaul() == ActionResult::NothingToDo);
		G.Wear = 80;
		EXPECT(G.BreakChance(Device::Pipes) > Young * 2 && G.RepairPrice(Device::Pipes) > Cheap && G.OffersFor(Staff::Cleaner)[1].Price > 400);
		G.Fund = 20000;
		EXPECT(G.Overhaul() == ActionResult::Ok && G.Wear == 50 && G.Fund == 15000 && G.ActionPoints == 2);
	}
	{
		// s uverom sa vyhrat neda; po splateni ano, a termin uz nehrozi
		Game G(12);
		Everyone(G, 80);
		G.Done = {true, false, true, true, true, true, false};
		G.Fund = 20000;
		G.Month = G.Deadline;
		EXPECT(G.TakeLoan() == ActionResult::Ok);
		G.AdvanceMonth();
		EXPECT(!G.Won && !G.Over);
		while (G.Loan > 0) EXPECT(G.RepayLoan() == ActionResult::Ok);
		G.AdvanceMonth();
		EXPECT(G.Level == 2 && !G.Won && !G.Over && G.Deadline >= G.Month + LevelMonths);
	}
	{
		// jeden program pre vsetko, najviac 3 body; tabula hybe naladou a hlasmi
		Game G(8);
		Everyone(G, 50);
		G.Requests.clear();
		G.AddRequest(3, RequestKind::HeatedBench);
		G.Requests[0].State = RequestState::Collected;
		const int Id = G.Requests[0].Id;
		EXPECT(G.ToggleAgenda(Project::Solar, 0) && G.ProposeRules() == ActionResult::Ok && G.ToggleRequest(Id));
		EXPECT(G.Board().size() == 3 && G.BoardFull());
		EXPECT(G.ProposeWall() == ActionResult::AgendaFull && G.ProposeTenant(Tenant::Aliens) == ActionResult::AgendaFull && !G.ToggleAgenda(Project::Roof, 0));
		EXPECT(!G.ToggleRequest(Id) && G.ProposeTenant(Tenant::Aliens) == ActionResult::Ok && G.ProposeTenant(Tenant::Shelter) == ActionResult::Ok);
		EXPECT(!G.ToggleRequest(Id) && G.Board().size() == 3);
		G.ProposeTenant(Tenant::Shelter);
		G.ProposeRules();
		Resident Senior = G.Residents[0], Young = G.Residents[0];
		Senior.Grumpy = Young.Grumpy = false;
		Senior.Type = ResidentType::Senior;
		Young.Type = ResidentType::Young;
		const double Before = G.VoteChance(Senior, 3), BeforeYoung = G.VoteChance(Young, 3), Come = G.AttendChance(0);
		G.ProposeRules();
		EXPECT(G.VoteChance(Senior, 3) > Before && G.VoteChance(Young, 3) < BeforeYoung && G.AttendChance(0) >= Come);
		EXPECT(G.BoardMood(Senior) > 0 && G.BoardMood(Young) < 0);
		EXPECT(G.BoardReaction(Game::BoardRules)[0] + G.BoardReaction(Game::BoardRules)[1] == FlatCount);
	}
	{
		// kazdy projekt meni mesacne naklady; antena na Mars je navyse a nepatri do ciela
		Game G(5);
		int Net = G.MonthlyNet();
		for (int I = 0; I < ProjectCount; ++I)
		{
			const Project P = static_cast<Project>(I);
			G.Done[I] = true;
			EXPECT(G.MonthlyNet() == Net + G.ProjectAmount(P) && (P == Project::Door || P == Project::MarsAntenna) == (G.ProjectAmount(P) == 0));
			Net = G.MonthlyNet();
		}
		EXPECT(G.ProjectsDone() == GoalCount);
		G.Done[static_cast<int>(Project::Lift)] = false;
		EXPECT(G.ProjectsDone() == GoalCount);  // k vyhre staci zateplenie
		G.Done[static_cast<int>(Project::Insulation)] = false;
		EXPECT(G.ProjectsDone() == GoalCount - 1);
		G.Done[static_cast<int>(Project::Insulation)] = true;
		EXPECT(G.AlienVisitChance() > 10 * Game(5).AlienVisitChance());
		const double Alone = G.AlienVisitChance();
		G.Basement = Tenant::Aliens;
		EXPECT(G.AlienVisitChance() > Alone && G.AlienVisitChance() < 1);
		Game M(9);
		Everyone(M, 100);
		M.Fund = 20000;
		EXPECT(!M.TopicOpen(LobbyRules + 100) && M.TopicOpen(LobbyMars) && M.ToggleAgenda(Project::MarsAntenna, 0));
		EXPECT(M.RunMeeting().Votes[0].Outcome == VoteOutcome::Approved && M.Fund == 11000 && !M.TopicOpen(LobbyMars) && M.TopicOpen(LobbyRules));
		M.Notes.clear();
		std::array<int, AlienVisitCount> Calls{};
		for (int I = 0; I < 40; ++I)
		{
			Everyone(M, 80);
			M.Fund = 50000; M.Over = false; M.Trial = {}; M.Deadline = 9999;
			M.AdvanceMonth();
			for (const Note& N : M.Notes)
				if (N.Kind == NoteKind::AlienLanded) ++Calls[N.A];
			M.Notes.clear();
		}
		int Kinds = 0;
		for (int N : Calls) Kinds += N > 0;
		EXPECT(Kinds >= 5);
		Game Copy(1);
		EXPECT(Copy.Load(M.Save()) && Copy.Done == M.Done && Copy.MonthlyNet() == M.MonthlyNet());
	}
	{
		Game G(6);
		G.Residents[0].Visited = G.Residents[1].Visited = true;
		G.Residents[0].Sympathy = G.Residents[1].Sympathy = 100;
		G.Residents[0].Type = G.Residents[1].Type = ResidentType::Young;
		G.NeighbourTick();
		EXPECT(!G.Residents[0].Friends.empty());
		G.Turnover(1);
		for (int F : G.Residents[0].Friends) EXPECT(F != 1);
	}
	{
		Game G(7);
		Resident Low = G.Residents[0], High = G.Residents[0];
		Low.Floor = 1;
		High.Floor = Floors;
		EXPECT(Game::Interest(High, Project::Lift) > Game::Interest(Low, Project::Lift));
		EXPECT(Game::Interest(High, Project::Roof) > Game::Interest(Low, Project::Roof));
		EXPECT(Game::Interest(Low, Project::Door) > Game::Interest(High, Project::Door));
		for (Resident& R : G.Residents) R.Tension = 0;
		EXPECT(G.Mediate(0) == ActionResult::NoDispute && G.ActionPoints == 3);
		G.Done[static_cast<int>(Project::Lift)] = true;
		G.ApplyEvent(HouseEvent::LiftBroken);
		EXPECT(G.Notes.empty());
	}
	{
		EXPECT(Game::SeasonOf(0) == Season::Winter && Game::SeasonOf(2) == Season::Spring);
		EXPECT(Game::SeasonOf(6) == Season::Summer && Game::SeasonOf(9) == Season::Autumn);
		EXPECT(Game::SeasonOf(23) == Season::Winter);
		EXPECT(Game::HeatRate(0) > Game::HeatRate(6));
	}
	{
		// nenahlasena osoba: ostatni doplacaju, po prevereni uz nie
		for (int Check = 0; Check < 2; ++Check)
		{
			Game G(8);
			for (Resident& R : G.Residents)
			{
				R.Persons = R.Reported = 2;
				R.Honest = false;
				R.Sympathy = 50;
			}
			G.ChangePersons(0, 3);
			EXPECT(G.Residents[0].Persons == 5 && G.Residents[0].Reported == 2);
			for (G.Month = 0; G.Month < 12; ++G.Month) G.AccrueMonth();
			if (Check)
			{
				EXPECT(G.Verify(0) == ActionResult::Ok);
				EXPECT(G.Verify(1) == ActionResult::NoMismatch);
			}
			G.SettleYear();
			const Settlement& S = G.LastSettlement;
			EXPECT(S.Year == 2027);
			double Sum = 0;
			for (double D : S.Difference) Sum += D;
			EXPECT(Sum < 0.01 && Sum > -0.01);
			if (Check)
				EXPECT(S.WrongFlats == 0 && S.Overcharged == 0 && S.ReportedPersonMonths == S.RealPersonMonths);
			else
				EXPECT(S.WrongFlats == 1 && S.Overcharged == 55 && S.Difference[0] < 0 && G.Residents[1].Sympathy < 50);
			EXPECT(G.Residents[0].RealPersonMonths == 0 && G.YearCost == 0);
		}
	}
	{
		Game G(9);
		G.Done[static_cast<int>(Project::Roof)] = true;
		G.ApplyEvent(HouseEvent::RoofLeak);
		EXPECT(G.Notes.empty());
		for (int M = 0; M < 12; ++M) { Everyone(G, 100); G.AdvanceMonth(); }
		EXPECT(G.LastSettlement.Year == 2027 && G.LastSettlement.Cost > 0);
	}
	{
		Game G(10);
		// na zaciatku nic nie je pokazene; porucha hned zhorsi naladu a oprava ju vrati
		for (const DeviceState& D : G.Devices) EXPECT(!D.Broken);
		Everyone(G, 60);
		G.ApplyEvent(HouseEvent::LiftBroken);
		const int E = G.Devices[0].Entrance, Flat = Game::FlatIndex(E, 7, 0);
		EXPECT(G.Devices[0].Broken && G.ThoughtOf(Flat) == Thought::LiftBroken && G.AffectedCount(Device::Lift) == 10);
		EXPECT(G.Residents[Flat].Sympathy == 54 && G.Residents[Game::FlatIndex((E + 1) % 4, 7, 0)].Sympathy == 60);
		EXPECT(G.AttendChance(Flat) < 0.1);
		EXPECT(G.Repair(Device::Lift) == ActionResult::Ok && !G.Devices[0].Broken && G.Fund == 8200 && G.Residents[Flat].Sympathy == 60);
		G.Devices[1].Condition = 100;
		EXPECT(G.Repair(Device::Door) == ActionResult::NothingToDo && G.ActionPoints == 2);
		for (int I = 0; I < 8; ++I) EXPECT(G.TakeLoan() == ActionResult::Ok);
		EXPECT(G.TakeLoan() == ActionResult::LoanLimit && G.Loan == MaxLoan);
		EXPECT(G.RepayLoan() == ActionResult::Ok && G.Loan == 35000);
		EXPECT(G.SetFee(1000) == ActionResult::NeedVote && G.Fee == DefaultFee);
		G.Fee = MaxFee;
		Hire(G, Staff::Cleaner);
		G.AdvanceMonth();
		EXPECT(G.LastFinances.Fees == FlatCount * MaxFee && G.LastFinances.Wages == 400);
		EXPECT(G.LastFinances.Interest == 350 && G.Cleanliness >= 72);
	}
	{
		// zamestnanci musia byt citit: menej poruch, ziadna neostane, dom je cisty a ludia spokojnejsi
		int Breaks[2] = {}, Left[2] = {}, Doors = 0, All = 0;
		double Clean[2] = {}, Mood[2] = {};
		for (int With = 0; With < 2; ++With)
			for (int Seed = 1; Seed <= 40; ++Seed)
			{
				Game G(static_cast<std::uint32_t>(Seed));
				G.Fund = 90000;
				if (With == 1) Hire(G, Staff::Handyman);
				if (With == 1) Hire(G, Staff::Cleaner);
				for (int M = 0; M < 5; ++M)
				{
					G.AdvanceMonth();
					for (const Note& X : G.Notes)
						if (X.Kind == NoteKind::Breakdown) { ++Breaks[With]; if (!With) { ++All; Doors += X.A == 1; } }
					G.Notes.clear();
				}
				for (const DeviceState& D : G.Devices) Left[With] += D.Broken;
				Clean[With] += G.Cleanliness / 40;
				Mood[With] += G.AverageSympathy() / 40;
			}
		std::printf("bez ludi: poruch %d, ostalo %d, cistota %.0f, nalada %.0f | s ludmi: %d, %d, %.0f, %.0f | dvere %d z %d\n",
			Breaks[0], Left[0], Clean[0], Mood[0], Breaks[1], Left[1], Clean[1], Mood[1], Doors, All);
		EXPECT(Breaks[1] * 2 < Breaks[0] && Left[1] == 0 && Left[0] > 40);
		EXPECT(Clean[1] > 90 && Clean[0] < 25 && Mood[1] > Mood[0] + 10 && Doors * 3 > All);
	}
	{
		// vyssi prispevok schvaluje schodza a treba on presviedcat
		Game G(3);
		EXPECT(G.AdviseFee(0) == ActionResult::NothingToDo && !G.TopicOpen(LobbyFee) && G.ProposeFee(DefaultFee) == ActionResult::NothingToDo);
		EXPECT(G.ProposeFee(25) == ActionResult::Ok && G.TopicOpen(LobbyFee) && G.Board().back() == Game::BoardFee && G.Fee == DefaultFee);
		const double Small = G.FeeChance(0), Vote = G.BoardSupport(Game::BoardFee);
		int Asked = 0;
		for (int I = 0; I < FlatCount; ++I)
		{
			const ActionResult R = G.AdviseFee(I);
			if (R == ActionResult::Ok || R == ActionResult::Refused) ++Asked;
			else EXPECT(R == ActionResult::NoTalks);
		}
		EXPECT(Asked == FeeTalksPerMonth && G.FeeTalks == 0 && G.FeeVotes() > 0 && G.BoardSupport(Game::BoardFee) > Vote);
		Game Copy(9);
		EXPECT(Copy.Load(G.Save()) && Copy.FeeProposed == 25 && Copy.FeeTalks == 0 && Copy.FeeVotes() == G.FeeVotes());
		EXPECT(G.ProposeFee(35) == ActionResult::Ok && G.FeeVotes() == 0 && G.FeeChance(0) <= Small);  // o vyssej sume odznova
		EXPECT(G.ProposeFee(35) == ActionResult::Ok && !G.FeeProposed);
		int Cold = 0, Warm = 0;
		for (int Seed = 1; Seed <= 40; ++Seed)
			for (int Talked = 0; Talked < 2; ++Talked)
			{
				Game A(static_cast<std::uint32_t>(Seed));
				for (Resident& R : A.Residents) { R.Sympathy = 55; if (Talked) R.Convinced = 1 << LobbyFee; }
				A.Folly.Active = false;
				A.ProposeFee(30);
				if (Talked) for (Resident& R : A.Residents) R.Convinced |= 1 << LobbyFee;
				const Meeting M = A.RunMeeting();
				if (M.FeeVoted) EXPECT(M.FeeVoted == 30 && A.FeeProposed == 0 && A.Fee == (M.FeePassed ? 30 : 20) && !(A.Residents[0].Convinced >> LobbyFee & 1));
				(Talked ? Warm : Cold) += M.FeePassed;
			}
		std::printf("vyssi prispevok presiel: bez presviedcania %d zo 40, s presviedcanim %d zo 40\n", Cold, Warm);
		EXPECT(Cold <= 6 && Warm >= 20);
	}
	{
		// bez penazi personal odide a fond neklesne pod nulu
		Game G(11);
		Hire(G, Staff::Handyman);
		Hire(G, Staff::Cleaner);
		G.SetFee(MinFee);
		G.Fund = 0;
		G.AdvanceMonth();
		EXPECT(G.Fund >= 0 && !G.Hired[0]);
		EXPECT(G.Rating() >= 0 && G.Rating() <= 999);
	}
	{
		// poziadavka: podana -> vyzbierana -> na programe -> odhlasovana
		Game G(12);
		EXPECT(G.CollectRequests() == ActionResult::NothingToDo);
		G.AddRequest(3, RequestKind::HeatedBench);
		G.AddRequest(4, RequestKind::HeatedBench);
		EXPECT(G.Requests.size() == 1);
		const int Id = G.Requests[0].Id;
		EXPECT(!G.ToggleRequest(Id));
		EXPECT(G.CollectRequests() == ActionResult::Ok && G.ActionPoints == 2);
		EXPECT(G.ToggleRequest(Id));
		Everyone(G, 100);
		const Meeting M = G.RunMeeting();
		EXPECT(M.Requests.size() == 1 && M.Requests[0].Outcome == VoteOutcome::Approved);
		EXPECT(G.Fund == 8100 && G.Requests.empty());
		G.AddRequest(5, RequestKind::TelenovelaDish);
		EXPECT(G.Visit(5) == ActionResult::Ok && G.Requests[0].State == RequestState::Collected);
		G.Turnover(5);
		EXPECT(G.Requests.empty());
	}
	{
		Game G(13);
		G.AddRequest(0, RequestKind::LawnGoat);
		G.CollectRequests();
		G.ToggleRequest(G.Requests[0].Id);
		Everyone(G, 100);
		G.RunMeeting();
		EXPECT(G.Cleanliness == 45);
	}
	{
		// ciel: zateplenie bez dlhu vyhra, inak odvolanie v termine
		for (int Case = 0; Case < 2; ++Case)
		{
			Game G(30);
			G.Month = G.Deadline - 2;
			for (bool& D : G.Done) D = true;
			if (Case) G.Done[static_cast<int>(Project::Insulation)] = false; else G.Done[2] = false;
			for (int M = 0; M < 2; ++M) { Everyone(G, 100); G.AdvanceMonth(); }
			EXPECT((G.Level == 2) == (Case == 0) && G.Over == (Case == 1));
			if (!Case) { G.LevelBuilt = true; G.Loan = 5000; G.Month = G.Deadline + 3; Everyone(G, 100); G.AdvanceMonth(); EXPECT(!G.Over); }
		}
	}
	// nahnevani susedia spisu peticiu a schodza vie reklamu zvesit a zakazat
	{
		Game G(8);
		EXPECT(G.SetAdvert(Advert::VelvetSalon) == ActionResult::NotApproved);
		G.WallAllowed = true;
		G.SetAdvert(Advert::VelvetSalon);
		for (int M = 0; M < 60 && !G.Petition; ++M) { Everyone(G, 70); G.Month = 1; G.AdvanceMonth(); }
		EXPECT(G.Petition);
		Game Swap(1);
		EXPECT(Swap.Load(G.Save()) && Swap.Petition);
		EXPECT(Swap.SetAdvert(Advert::Milk) == ActionResult::Ok && !Swap.Petition);
		for (Resident& R : G.Residents) { R.Sympathy = 40; R.Type = ResidentType::Senior; }
		G.PosterBonus = 30;
		G.CakeBonus = 100;
		for (Resident& R : G.Residents) R.LikesCake = true;
		G.RunMeeting();
		EXPECT(G.LastMeeting.AdvertVoted && G.LastMeeting.AdvertRemoved && !G.Petition);
		EXPECT(!G.Contracts[static_cast<int>(Contract::Banner)]);
		// rok ziadna reklama, potom musi dom znova suhlasit
		EXPECT(G.SetAdvert(Advert::Milk) == ActionResult::Banned && G.ProposeWall() == ActionResult::Banned);
		G.Month += AdvertBanMonths;
		EXPECT(G.SetAdvert(Advert::Milk) == ActionResult::NotApproved && G.ProposeWall() == ActionResult::Ok);
		for (Resident& R : G.Residents) { R.Sympathy = 95; R.Grumpy = false; }
		G.RunMeeting();
		EXPECT(G.LastMeeting.WallPassed && G.WallAllowed && G.SetAdvert(Advert::Milk) == ActionResult::Ok);
	}
	// kontrola suseda urazi a jeho sluby prestanu platit
	{
		Game G(41);
		G.Residents[2].Convinced = G.Residents[5].Convinced = 1 << LobbyWall;
		G.Residents[2].Reported = G.Residents[2].Persons;
		G.Residents[5].Persons = 4;
		G.Residents[5].Reported = 2;
		EXPECT(G.Verify(2) == ActionResult::NoMismatch && G.Residents[2].Convinced == 0);
		EXPECT(G.Verify(5) == ActionResult::Ok && G.Residents[5].Convinced == 0);
	}
	// odmietnutie ma dovod; ked pominie, sused suhlasi
	{
		Game G(40);
		G.Fund = 9000;
		G.Cleanliness = 80;
		Everyone(G, 60);
		for (Resident& R : G.Residents) R.Tension = 0;
		const auto Refuse = [&G](int Flat) {
			for (int I = 0; I < 200; ++I)
			{
				Resident& R = G.Residents[Flat];
				R.LastVisitMonth = G.Month; R.LastLobby = -1; R.Convinced = 0; R.Friends.clear();
				if (G.Lobby(Flat, LobbyWall) == ActionResult::Refused) return;
				R.Sympathy = 60;
			}
			EXPECT(false);
		};
		G.Residents[8].Tension = 60;
		Refuse(8);
		EXPECT(G.ObjectionOf(8) == LobbyWall && G.Residents[8].Why == Reason::Noise && G.Reconsider(8) == ActionResult::NotYet);
		Game Copy(1);
		EXPECT(Copy.Load(G.Save()) && Copy.ObjectionOf(8) == LobbyWall && Copy.Residents[8].Why == Reason::Noise);
		G.Residents[8].Tension = 10;
		const auto Return = [&G](int Flat) {
			for (int I = 0; I < 200; ++I)
			{
				G.ActionPoints = 3; G.Residents[Flat].LastLobby = -1; G.Residents[Flat].Sympathy = 60;
				const ActionResult R = G.Reconsider(Flat);
				EXPECT(G.ActionPoints == 2);
				if (R == ActionResult::Ok) return true;
				EXPECT(R == ActionResult::Softened && G.Residents[Flat].Sympathy == 66 && G.Reconsider(Flat) == ActionResult::AlreadyDone);
			}
			return false;
		};
		EXPECT(Return(8));
		EXPECT(G.ObjectionOf(8) == -1 && (G.Residents[8].Convinced >> LobbyWall & 1));
		G.Devices[3].Broken = true;
		Refuse(9);
		EXPECT(G.Residents[9].Why == Reason::Broken && G.Repair(Device::Pipes) == ActionResult::Ok && Return(9));
		G.ActionPoints = 3;
		Everyone(G, 60);
		Refuse(10);
		EXPECT(G.Residents[10].Why == Reason::Principle);
		// podla spokojnosti: ospravedlnit sa, pomoct, poprosit; ziadny kolac to nevybavi
		G.ActionPoints = 3;
		Resident& Ten = G.Residents[10];
		Ten.Sympathy = 20; Ten.LastLobby = -1;
		EXPECT(G.ApproachTo(10) == Approach::Apologise && G.ReconsiderChance(10) == 0 && G.Reconsider(10) == ActionResult::Softened);
		EXPECT(Ten.Sympathy == 28 && G.ObjectionOf(10) == LobbyWall);
		Ten.Sympathy = 60;
		const double Lukewarm = G.ReconsiderChance(10);
		EXPECT(G.ApproachTo(10) == Approach::Help);
		Ten.Sympathy = 90;
		EXPECT(G.ApproachTo(10) == Approach::Ask && G.ReconsiderChance(10) > Lukewarm && G.ReconsiderChance(10) < 1);
		Everyone(G, 45);
		Refuse(11);
		EXPECT(G.Residents[11].Why != Reason::Noise && G.ObjectionOf(11) == LobbyWall);
		// obalka: podpora vo vsetkom a prehovoreni susedia, po 6 mesiacoch koniec
		EXPECT(G.Bribe(11) == ActionResult::Ok && G.IsAlly(G.Residents[11]) && G.ObjectionOf(11) == -1);
		for (int T = 0; T < LobbyCount; ++T) EXPECT(G.Backs(G.Residents[11], T));
		EXPECT(G.AttendChance(11) == 0.95 && G.FacadeChance(11, 3) == 1.0 && G.RequestSupport(RequestKind::BeerPipe) > 0);
		{
			Game A(50);
			A.Fund = 90000;
			A.ToggleAgenda(Project::Roof, 0);
			A.ProposeWall();
			const int Me = Game::FlatIndex(1, 4, 0);
			A.Bribe(Me);
			for (int M = 0; M < 3; ++M) A.AllyTalk(Me);
			int Near = 0, Far = 0;
			for (int I = 0; I < FlatCount; ++I)
				if (A.Residents[I].Convinced) ++(std::abs(A.Residents[I].Floor - 4) <= 1 && A.Residents[I].Entrance == 1 ? Near : Far);
			EXPECT(Near >= 3 && Far == 0);
			A.Month += BribeMonths;
			EXPECT(A.IsAlly(A.Residents[Me]));
			++A.Month;
			EXPECT(!A.IsAlly(A.Residents[Me]));
		}
		Everyone(G, 40);
		G.Residents[11].LastBribe = -1;
		G.WallBan = G.Month + 5;
		EXPECT(G.ObjectionOf(11) == -1);
	}
	// obalka pre rodinu: vyhovorka na deti presvedci seniorov aj rodiny, inak sa pouzit neda
	{
		Game G(31);
		G.Residents[4].Type = ResidentType::Family;
		G.Residents[6].Type = ResidentType::Young;
		Game Other = G;
		G.StartRecall(4);
		Everyone(G, 10);
		EXPECT(G.Defend({Deed::ForKids}) == ActionResult::Ok);
		EXPECT(G.LastRecall.Against[0] == 0 && G.LastRecall.Against[1] == 0 && G.LastRecall.Keep[2] == 0);
		Other.StartRecall(6);
		EXPECT(Other.Defend({Deed::ForKids}) == ActionResult::NothingToDo);
	}
	// lobovanie: len pocas navstevy, presvedceny hlasuje za a reklame uz neskodi
	{
		Game G(12);
		Everyone(G, 100);
		for (Resident& R : G.Residents) R.Grumpy = false;
		EXPECT(G.Lobby(0, LobbyWall) == ActionResult::NeedVisit);
		int Yes = 0;
		for (int I = 0; I < FlatCount; ++I)
		{
			G.ActionPoints = 1;
			G.Visit(I);
			if (G.Residents[I].Convinced >> LobbyWall & 1) { ++Yes; continue; }
			const ActionResult R = G.Lobby(I, LobbyWall);
			EXPECT(R == ActionResult::Ok || R == ActionResult::Refused);
			EXPECT(G.Lobby(I, 0) == ActionResult::AlreadyDone);
			if (R == ActionResult::Ok) ++Yes;
		}
		EXPECT(Yes > 45);
		for (Resident& R : G.Residents) { R.Convinced = 1 << LobbyWall; R.Sympathy = 40; R.LikesCake = true; }
		G.PosterBonus = 30;
		G.CakeBonus = 100;
		EXPECT(G.ProposeWall() == ActionResult::Ok);
		G.RunMeeting();
		EXPECT(G.LastMeeting.WallPassed && G.LastMeeting.WallYes == G.LastMeeting.Present);
		EXPECT(G.SetAdvert(Advert::VelvetSalon) == ActionResult::Ok);
		G.Petition = true;
		for (Resident& R : G.Residents) R.Sympathy = 40;
		G.PosterBonus = 30;
		G.CakeBonus = 100;
		G.RunMeeting();
		EXPECT(G.LastMeeting.AdvertVoted && G.LastMeeting.AdvertYes == 0 && !G.LastMeeting.AdvertRemoved);
	}
	// najomnici v suterene: schvali ich schodza a kazdy meni dom inak
	for (int I = 1; I < TenantCount; ++I)
	{
		const Tenant T = static_cast<Tenant>(I);
		Game G(20 + I);
		G.Fund = 50000;
		G.SetContract(Contract::CellarBand, true);
		const int Net = G.MonthlyNet() - G.ContractAmount(Contract::CellarBand);
		EXPECT(G.ProposeTenant(T) == ActionResult::Ok && G.TenantProposed == T);
		for (Resident& R : G.Residents) { R.Sympathy = 90; R.Convinced = 1 << (LobbyTenant + I); }
		G.RunMeeting();
		EXPECT(G.LastMeeting.TenantVoted == T && G.LastMeeting.TenantPassed && G.Basement == T);
		EXPECT(G.MonthlyNet() == Net + Game::TenantIncome(T));
		EXPECT(G.SetContract(Contract::CellarBand, true) == ActionResult::Occupied);
		Game Copy(1);
		EXPECT(Copy.Load(G.Save()) && Copy.Basement == T && Copy.Residents[3].Convinced == G.Residents[3].Convinced);
		G.WallAllowed = true;
		G.SetAdvert(Advert::Milk);
		bool Hung = false, Fixed = false;
		for (int M = 0; M < 20; ++M)
		{
			Everyone(G, 70);
			G.Month = 1;
			G.AdvanceMonth();
			for (const Note& X : G.Notes) { Hung = Hung || X.Kind == NoteKind::PhotosHung; Fixed = Fixed || X.Kind == NoteKind::AlienRepair; }
			G.Notes.clear();
		}
		EXPECT(Hung == (T == Tenant::PhotoClub) && Fixed == (T == Tenant::Aliens));
		if (Hung)
		{
			EXPECT(G.PhotosUp && G.ContractAmount(Contract::Banner) == 0);
			EXPECT(G.RemovePhotos() == ActionResult::Ok && G.ActionPoints == 2 && G.ContractAmount(Contract::Banner) == 180);
		}
		EXPECT(G.StaffCost(Staff::Cleaner) == (T == Tenant::Shelter ? 650 : 400));
		EXPECT(G.EvictTenant() == ActionResult::Ok && G.Basement == Tenant::Nobody);
	}
	// kazda reklama vynasa a niekoho hneva; naraz visi len jedna
	for (int I = 0; I < AdvertCount; ++I)
	{
		const Advert A = static_cast<Advert>(I);
		Game G(5);
		G.WallAllowed = true;
		const int Net = G.MonthlyNet();
		EXPECT(G.SetAdvert(Advert::Car) == ActionResult::Ok);
		if (A != Advert::Car) EXPECT(G.SetAdvert(A) == ActionResult::Ok);
		EXPECT(G.Wall == A && G.MonthlyNet() == Net + Game::AdvertIncome(A));
		double Worst = 0;
		for (int Camp = 0; Camp < CampCount; ++Camp) Worst = std::min(Worst, Game::AdvertMood(A, Camp));
		EXPECT(Worst <= -0.2);
		Game Copy(1);
		EXPECT(Copy.Load(G.Save()) && Copy.Wall == A && Copy.MonthlyNet() == G.MonthlyNet());
		bool Complained = false;
		for (int M = 0; M < 40 && !Complained; ++M)
		{
			Everyone(G, 70);
			G.Month = 1;
			G.AdvanceMonth();
			for (const Note& X : G.Notes) Complained = Complained || (X.Kind == NoteKind::AdComplaint && X.B == I);
		}
		EXPECT(Complained);
		EXPECT(G.SetAdvert(A) == ActionResult::Ok && !G.Contracts[static_cast<int>(Contract::Banner)]);
	}
	// obalka najprv vyvola klebetu; svedok ma podmienku, ktoru treba na schodzi presadit
	{
		int Started = 0, Recalled = 0;
		for (std::uint32_t Seed = 0; Seed < 40; ++Seed)
		{
			Game G(Seed);
			G.Fund = 100000;
			for (int I = 0; I < 6; ++I) G.Bribe(I * 9);
			for (int M = 0; M < 3 && !G.Gossip.Active; ++M) { Everyone(G, 50); G.AdvanceMonth(); }
			if (!G.Gossip.Active || G.Month > 4) continue;
			++Started;
			const int Witness = G.Gossip.Witness;
			EXPECT(!G.Trial.Active && !G.Gossip.Known && G.AcceptDemand() == ActionResult::NothingToDo);
			Game Quiet = G;
			EXPECT(G.Visit(40) == ActionResult::Ok && G.Gossip.Known && G.Lobby(40, LobbyDemand) == ActionResult::NothingToDo);
			EXPECT(G.Bribe(Witness) == ActionResult::NothingToDo);
			EXPECT(G.AcceptDemand() == ActionResult::Ok && G.AcceptDemand() == ActionResult::AlreadyDone);
			const RequestKind Kind = G.Gossip.Demand;
			EXPECT(G.Requests.back().Kind == Kind && G.Requests.back().State == RequestState::OnAgenda && G.ToggleRequest(G.Requests.back().Id));
			Game Copy(1);
			EXPECT(Copy.Load(G.Save()) && Copy.Gossip.Agreed && Copy.Gossip.Demand == Kind && Copy.Gossip.Witness == Witness);
			const ActionResult Talk = G.Lobby(40, LobbyDemand);
			EXPECT(Talk == ActionResult::Ok || Talk == ActionResult::Refused);
			// vylobovany dom: schvalene a ticho; chudobny fond: odvolanie
			Game Broke = G;
			for (Resident& R : G.Residents) { R.Sympathy = 90; R.Convinced |= 1 << LobbyDemand; }
			EXPECT(G.RequestSupport(Kind) == 1.0);
			G.RunMeeting();
			EXPECT(G.LastMeeting.Requests.size() == 1 && G.LastMeeting.Requests[0].Outcome == VoteOutcome::Approved);
			EXPECT(!G.Gossip.Active && G.Built[static_cast<int>(Kind)] && !(G.Residents[3].Convinced >> LobbyDemand & 1));
			Everyone(Broke, 95);
			Broke.Fund = 0;
			Broke.RunMeeting();
			EXPECT(Broke.Gossip.Active && !Broke.Gossip.Agreed);
			Everyone(Broke, 95);
			Broke.AdvanceMonth();
			EXPECT(Broke.Trial.Active || !Broke.Gossip.Active);
			for (int M = 0; M < 2 && Quiet.Gossip.Active; ++M) { Everyone(Quiet, 50); Quiet.AdvanceMonth(); }
			if (Quiet.Trial.Active) { ++Recalled; EXPECT(Quiet.Trial.Snitch == Witness); }
		}
		EXPECT(Started > 15 && Recalled > Started / 2);
	}
	// uplatok sa casom prevali a vhodna obhajoba presvedci vsetkych, ziadna nie
	for (std::uint32_t Seed = 0; Seed < 40; ++Seed)
	{
		Game G(Seed);
		G.Fund = 100000;
		EXPECT(G.Visit(3) == ActionResult::Ok && G.Repair(Device::Roof) == ActionResult::Ok);
		EXPECT(G.Coffee() == ActionResult::Ok && G.ProposeRules() == ActionResult::Ok);
		G.Rules = true;
		EXPECT(G.BribeChance() == 0 && G.Defend({}) == ActionResult::NothingToDo);
		const double Before = G.Residents[5].Sympathy;
		for (int I = 0; I < 12; ++I) EXPECT(G.Bribe(I) == ActionResult::Ok);
		EXPECT(G.Residents[5].Sympathy > Before && G.Bribe(5) == ActionResult::AlreadyBribed);
		EXPECT(G.BribeChance() > 0.5);
		for (int I = 0; I < 30 && !G.Trial.Active && !G.Over; ++I) { Everyone(G, 50); G.AdvanceMonth(); }
		if (!G.Trial.Active) continue;
		const int Month = G.Month;
		EXPECT(!G.AdvanceMonth() && G.Month == Month && G.Bribe(20) == ActionResult::NothingToDo);
		Game Saved(1);
		EXPECT(Saved.Load(G.Save()) && Saved.Trial.Active && Saved.Trial.Wants == G.Trial.Wants);
		EXPECT(G.Defend({Deed::Solar}) == ActionResult::NothingToDo);  // to sa nestalo
		EXPECT(G.Defend({Deed::Visits, Deed::Visits}) == ActionResult::NothingToDo);
		std::vector<Deed> Best;
		for (Topic T : G.Trial.Wants)
			for (int D = 0; D < DeedCount; ++D)
			{
				const Deed X = static_cast<Deed>(D);
				if (X == Deed::Bribes || X == Deed::ForKids || !G.Achieved(X) || Game::TopicOf(X) != T) continue;
				if (std::find(Best.begin(), Best.end(), X) == Best.end()) Best.push_back(X);
				break;
			}
		EXPECT(static_cast<int>(Best.size()) == CampCount);
		EXPECT(G.Defend(Best) == ActionResult::Ok && G.LastRecall.Survived && !G.Over && !G.Trial.Active);
		int Keep = 0;
		for (int K : G.LastRecall.Keep) Keep += K;
		EXPECT(Keep == FlatCount && G.BribeChance() == 0);
		Everyone(Saved, 45);
		EXPECT(Saved.Defend({Deed::Bribes}) == ActionResult::Ok && !Saved.LastRecall.Survived && Saved.Over);
	}
	{
		// sutaz o fasadu: ciel je splneny az po hlasovani vsetkych bytov
		Game G(33);
		EXPECT(G.AdviseFacade(0, 1) == ActionResult::NothingToDo);
		for (bool& D : G.Done) D = true;
		G.Month = G.Deadline;
		G.Contest = {true, G.Month, FacadeTalksPerMonth};
		int Convinced = 0;
		for (int M = 0; M < FacadeMonths; ++M)
		{
			EXPECT(!G.Won && !G.Over && G.Contest.Active);
			Everyone(G, 90);
			for (int I = 0; I < FacadeTalksPerMonth; ++I)
			{
				const int Flat = (M * FacadeTalksPerMonth + I) % FlatCount;
				const ActionResult R = G.AdviseFacade(Flat, 4);
				EXPECT(R == ActionResult::Ok || R == ActionResult::Refused);
				EXPECT(G.Residents[Flat].FacadeKnown);
				if (R == ActionResult::Ok) ++Convinced;
			}
			EXPECT(G.AdviseFacade(M * FacadeTalksPerMonth % FlatCount, 4) == ActionResult::AlreadyDone);
			EXPECT(G.AdviseFacade((M * FacadeTalksPerMonth + 30) % FlatCount, 4) == ActionResult::NoTalks);
			G.AdvanceMonth();
		}
		int Votes = 0;
		for (int V : G.FacadeTally) Votes += V;
		EXPECT(Votes == FlatCount && Convinced > 28);
		EXPECT(G.Facade == 4 && G.Level == 2 && !G.Over && !G.Contest.Active);
		Resident& R = G.Residents[0];
		R.FacadeChoice = R.FavouriteFacade = 2;
		R.LikesCake = true;
		R.Grumpy = false;
		R.Sympathy = 20;
		EXPECT(G.FacadeChance(0, 2) == 1.0 && G.FacadeChance(0, 1) < 1.0);
	}
	{
		// vytopenie: tri sposoby riesenia a sud pri necinnosti
		const int Up = Game::FlatIndex(1, 4, 1), Down = Game::FlatIndex(1, 3, 1);
		Game G(31);
		Everyone(G, 50);
		G.StartFlood(Game::FlatIndex(1, 1, 0));
		EXPECT(!G.Leak.Active);
		G.StartFlood(Up);
		EXPECT(G.Leak.Active && G.Leak.Lower == Down && G.Residents[Down].Sympathy == 38);
		EXPECT(G.ResolveFlood(FloodFix::InsurancePays) == ActionResult::NothingToDo);
		EXPECT(G.ResolveFlood(FloodFix::CulpritPays) == ActionResult::Ok && G.ActionPoints == 2);
		EXPECT(G.Residents[Up].Sympathy == 38 && G.Residents[Down].Sympathy == 52 && G.Fund == 9000);
		EXPECT(G.ResolveFlood(FloodFix::FundPays) == ActionResult::NothingToDo);
		G.StartFlood(Up);
		EXPECT(G.ResolveFlood(FloodFix::FundPays) == ActionResult::Ok && G.Fund == 8200);
		G.SetContract(Contract::Insurance, true);
		G.StartFlood(Up);
		EXPECT(G.ResolveFlood(FloodFix::InsurancePays) == ActionResult::Ok && G.Fund == 8100);
		G.StartFlood(Up);
		G.Turnover(Down);
		EXPECT(!G.Leak.Active);
		G.StartFlood(Up);
		G.Leak.Since = -10;
		Everyone(G, 100);
		G.Notes.clear();
		G.AdvanceMonth();
		bool Settled = false;
		for (const Note& X : G.Notes)
			if (X.Kind == NoteKind::FloodCourt || X.Kind == NoteKind::Sold) Settled = true;
		EXPECT(Settled && !G.Leak.Active);
	}
	{
		// uctovna kniha sedi s fondom a odhad s pravidelnym pohybom
		Game G(32);
		int Before = G.Fund;
		G.SetContract(Contract::Banner, true);
		Hire(G, Staff::Cleaner);
		EXPECT(G.MonthlyNet() == 1120 + 250 - 400);
		for (int M = 0; M < 40 && !G.Over; ++M)
		{
			Everyone(G, 80);
			if (M % 5 == 0) G.TakeLoan();
			G.Repair(static_cast<Device>(M % DeviceCount));
			G.ToggleAgenda(static_cast<Project>(M % ProjectCount), 0);
			int Sum = 0;
			for (int V : G.ThisMonth) Sum += V;
			EXPECT(Before + Sum == G.Fund);
			Before = G.Fund;
			G.AdvanceMonth();
			EXPECT(G.History.size() <= 12);
		}
		const double P = G.Support(Project::Roof);
		EXPECT(P >= 0 && P <= 1);
	}
	{
		// hra ulozena starsou verziou sa stale nacita
		std::ifstream File(TEST_DIR "/save_v1.txt");
		const std::string Old((std::istreambuf_iterator<char>(File)), std::istreambuf_iterator<char>());
		Game G(1);
		EXPECT(G.Load(Old));
		EXPECT(G.Month == 10 && G.Loan > 0 && G.Deadline == GoalMonth && !G.Won);
		std::ifstream File2(TEST_DIR "/save_v2.txt");
		const std::string Old2((std::istreambuf_iterator<char>(File2)), std::istreambuf_iterator<char>());
		Game G2(1);
		EXPECT(G2.Load(Old2) && G2.Month == 10 && !G2.History.empty() && !G2.Contest.Active);
		EXPECT(G2.Residents[7].FacadeChoice == G2.Residents[7].FavouriteFacade);
		std::ifstream File3(TEST_DIR "/save_v3.txt");
		const std::string Old3((std::istreambuf_iterator<char>(File3)), std::istreambuf_iterator<char>());
		Game G3(1);
		EXPECT(G3.Load(Old3) && G3.Month == 10 && !G3.Trial.Active && G3.BribeChance() == 0);
		std::ifstream File4(TEST_DIR "/save_v4.txt");
		const std::string Old4((std::istreambuf_iterator<char>(File4)), std::istreambuf_iterator<char>());
		Game G4(1);
		EXPECT(G4.Load(Old4) && G4.Month == 10 && G4.Wall == Advert::Sausages);
		std::ifstream File5(TEST_DIR "/save_v5.txt");
		const std::string Old5((std::istreambuf_iterator<char>(File5)), std::istreambuf_iterator<char>());
		Game G5(1);
		EXPECT(G5.Load(Old5) && G5.Month == 10 && G5.WallAllowed == G5.Contracts[static_cast<int>(Contract::Banner)]);
		std::ifstream File6(TEST_DIR "/save_v6.txt");
		const std::string Old6((std::istreambuf_iterator<char>(File6)), std::istreambuf_iterator<char>());
		Game G6(1);
		EXPECT(G6.Load(Old6) && G6.Month == 10 && G6.Devices[0].Entrance == 2);
		for (Project P : G6.Agenda) EXPECT(P != Project::Door);
		std::ifstream File7(TEST_DIR "/save_v7.txt");
		const std::string Old7((std::istreambuf_iterator<char>(File7)), std::istreambuf_iterator<char>());
		Game G7(1);
		EXPECT(G7.Load(Old7) && G7.Month == 10 && !G7.Done[static_cast<int>(Project::MarsAntenna)]);
		Game H(2);
		EXPECT(H.Load(G.Save()) && H.Month == 10);
		{
			std::ifstream File9(TEST_DIR "/save_v9.txt");
			std::string Old9((std::istreambuf_iterator<char>(File9)), std::istreambuf_iterator<char>());
			Game G9(1);
			EXPECT(G9.Load(Old9) && G9.Month == 10 && G9.Level == 1 && G9.Hired[0] && G9.Deals[0].Until == 22);
		}
		{
			std::ifstream File10(TEST_DIR "/save_v10.txt");
			std::string Old10((std::istreambuf_iterator<char>(File10)), std::istreambuf_iterator<char>());
			Game G10(1);
			EXPECT(G10.Load(Old10) && G10.Month == 10 && G10.Fee == 30 && G10.FeeProposed == 0 && G10.FeeTalks == FeeTalksPerMonth);
		}
		std::ifstream File8(TEST_DIR "/save_v8.txt");
		const std::string Old8((std::istreambuf_iterator<char>(File8)), std::istreambuf_iterator<char>());
		Game G8(1);
		EXPECT(G8.Load(Old8) && G8.Month == 10);
		int NewOnes = 0;
		for (const Resident& R : G8.Residents) NewOnes += R.FacadeChoice >= 6;
		EXPECT(NewOnes > 15);
	}
	// ulozena hra pokracuje presne tak ako povodna
	for (std::uint32_t Seed = 0; Seed < 60; ++Seed)
	{
		Game A(Seed);
		const int Months = static_cast<int>(Seed % 30);
		auto Play = [](Game& G, int Step)
		{
			Everyone(G, 70);
			G.Visit(Step % FlatCount);
			G.CollectRequests();
			if (!G.Requests.empty()) G.ToggleRequest(G.Requests[0].Id);
			G.ToggleAgenda(static_cast<Project>(Step % ProjectCount), 1);
			G.AdvanceMonth();
		};
		for (int M = 0; M < Months; ++M) Play(A, M);
		const std::string Text = A.Save();
		Game Copy(999);
		EXPECT(Copy.Load(Text));
		for (int M = 0; M < 24; ++M) { Play(A, M); Play(Copy, M); }
		EXPECT(A.Save() == Copy.Save());
	}
	{
		// poskodeny kod sa odmietne a hra ostane, ako bola
		Game A(21), Other(22);
		for (int M = 0; M < 5; ++M) A.AdvanceMonth();
		const std::string Text = A.Save();
		Other.Fund = 1234;
		for (std::size_t Length = 0; Length < Text.size(); Length += 7) EXPECT(!Other.Load(Text.substr(0, Length)));
		EXPECT(!Other.Load("nieco uplne ine") && !Other.Load("PANELAK 99 1 "));
		EXPECT(Other.Fund == 1234);
		for (std::size_t I = 8; I < Text.size(); I += 5)
		{
			std::string Bad = Text;
			Bad[I] = '9';
			Game Victim(1);
			if (Victim.Load(Bad)) for (int M = 0; M < 3; ++M) Victim.AdvanceMonth();
		}
	}
	// vela nahodnych hier: hodnoty ostanu v medziach a hra sa nerozbije
	for (std::uint32_t Seed = 0; Seed < 500; ++Seed)
	{
		Game G(Seed);
		for (int Step = 0; Step < 120 && !G.Over; ++Step)
		{
			G.Visit(static_cast<int>(Seed + Step) % FlatCount);
			G.Poster();
			G.Mediate(Step % FlatCount);
			G.ToggleAgenda(static_cast<Project>(Step % ProjectCount), Step % Entrances);
			G.Verify((Step * 3) % FlatCount);
			G.Repair(static_cast<Device>(Step % DeviceCount));
			if (Step % 3) G.SignStaff(static_cast<Staff>(Step % StaffCount), Step % StaffOffers); else G.ToggleStaffVote(static_cast<Staff>(Step % StaffCount));
			if (Step % 11 == 0) G.DismissStaff(static_cast<Staff>(Step % StaffCount));
			if (Step % 13 == 0) { G.ToggleLevel(); G.Overhaul(); }
			G.SetFee(MinFee + (Step % 9) * 5);
			G.ProposeFee(MinFee + (Step % 9) * 5);
			G.AdviseFee(Step % FlatCount);
			if (Step % 7 == 0) G.TakeLoan();
			if (Step % 11 == 0) G.RepayLoan();
			G.CollectRequests();
			if (!G.Requests.empty()) G.ToggleRequest(G.Requests[Step % G.Requests.size()].Id);
			G.AdvanceMonth();
			for (const Resident& R : G.Residents)
				EXPECT(R.Sympathy >= 0 && R.Sympathy <= 100);
			EXPECT(G.Fund >= 0);
		}
	}
	std::printf("%s (%d chyb)\n", Failures ? "ZLYHALO" : "OK", Failures);
	return Failures ? 1 : 0;
}
