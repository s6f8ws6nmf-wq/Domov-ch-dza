#include "Core/PanelakSim.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace panelak
{
namespace
{
double Clamp100(double Value) { return std::clamp(Value, 0.0, 100.0); }
}

const ProjectInfo& Info(Project Which)
{
	static const ProjectInfo Table[ProjectCount] = {
		{3500, 5, 0},     // vytah
		{2500, 3, 0},     // dvere
		{18000, 6, 0},    // strecha
		{12000, 0, 350},  // solar
		{6000, 2, 0},     // loggie
		{30000, 8, 150},  // zateplenie
	};
	return Table[static_cast<int>(Which)];
}

Game::Game(std::uint32_t Seed) : Engine(Seed)
{
	Residents.reserve(FlatCount);
	for (int E = 0; E < Entrances; ++E)
		for (int F = 1; F <= Floors; ++F)
			for (int K = 0; K < FlatsPerFloor; ++K)
				Residents.push_back(NewResident(E, F, K));
}

double Game::Roll() { return static_cast<double>(Engine()) / 4294967296.0; }

int Game::RollInt(int Count) { return static_cast<int>(Roll() * Count); }

int Game::FlatIndex(int Entrance, int Floor, int Flat)
{
	return (Entrance * Floors + (Floor - 1)) * FlatsPerFloor + Flat;
}

bool Game::IsFlat(int Flat) const { return Flat >= 0 && Flat < static_cast<int>(Residents.size()); }

Resident Game::NewResident(int Entrance, int Floor, int Flat)
{
	Resident R;
	R.Entrance = Entrance;
	R.Floor = Floor;
	R.Flat = Flat;
	R.FirstName = RollInt(FirstNameCount);
	R.LastName = RollInt(LastNameCount);
	R.Female = R.FirstName % 2 == 0;
	const double T = Roll();
	R.Type = T < 0.45 ? ResidentType::Senior : T < 0.75 ? ResidentType::Family : ResidentType::Young;
	const bool Senior = R.Type == ResidentType::Senior;
	R.Sympathy = (Senior ? 45.0 : 40.0) + Roll() * (Senior ? 25.0 : 30.0);
	R.Grumpy = Roll() < (Senior ? 0.3 : 0.15);
	R.LikesCake = Roll() < 0.25;
	R.FavouriteFacade = RollInt(FacadeCount);
	R.Persons = R.Type == ResidentType::Family ? 3 + RollInt(2) : 1 + RollInt(Senior ? 2 : 3);
	R.Honest = Roll() < 0.75;
	R.Reported = R.Honest ? R.Persons : std::max(1, R.Persons - 1);
	return R;
}

std::vector<int> Game::Neighbours(int Flat) const
{
	std::vector<int> Out;
	if (!IsFlat(Flat)) return Out;
	const Resident& Me = Residents[Flat];
	for (int I = 0; I < static_cast<int>(Residents.size()); ++I)
	{
		const Resident& Other = Residents[I];
		if (I != Flat && Other.Entrance == Me.Entrance && std::abs(Other.Floor - Me.Floor) <= 1)
			Out.push_back(I);
	}
	return Out;
}

double Game::Interest(const Resident& Who, Project Which)
{
	const bool Senior = Who.Type == ResidentType::Senior;
	switch (Which)
	{
	case Project::Lift:  // cim vyssie byva, tym viac ho potrebuje
		return (Who.Floor - 3) * 0.08 + (Senior && Who.Floor > 2 ? 0.15 : 0.0);
	case Project::Door:
		return Who.Floor == 1 ? 0.25 : 0.0;
	case Project::Roof:  // zateka hornym poschodiam
		return Who.Floor == Floors ? 0.4 : Who.Floor == Floors - 1 ? 0.15 : -0.05;
	case Project::Solar:
		return Senior ? -0.1 : 0.05;
	case Project::Loggia:
		return Who.Type == ResidentType::Family ? 0.2 : 0.0;
	case Project::Insulation:
		return Senior ? -0.05 : 0.1;
	}
	return 0.0;
}

double Game::AverageSympathy() const
{
	double Sum = 0;
	for (const Resident& R : Residents) Sum += R.Sympathy;
	return Sum / static_cast<double>(Residents.size());
}

ActionResult Game::Visit(int Flat)
{
	if (Over) return ActionResult::GameOver;
	if (!IsFlat(Flat)) return ActionResult::NoFlatSelected;
	Resident& R = Residents[Flat];
	if (R.LastVisitMonth == Month) return ActionResult::AlreadyDone;
	if (ActionPoints < 1) return ActionResult::NoActionPoints;
	--ActionPoints;
	R.LastVisitMonth = Month;
	R.Sympathy = Clamp100(R.Sympathy + (R.Visited ? 3 : R.Grumpy ? 4 : 9));
	R.Visited = true;
	return ActionResult::Ok;
}

ActionResult Game::Poster()
{
	if (Over) return ActionResult::GameOver;
	if (PosterBonus >= 30) return ActionResult::AlreadyDone;
	if (ActionPoints < 1) return ActionResult::NoActionPoints;
	--ActionPoints;
	PosterBonus = std::min(30, PosterBonus + 10);
	return ActionResult::Ok;
}

ActionResult Game::Mediate(int Flat)
{
	if (Over) return ActionResult::GameOver;
	if (!IsFlat(Flat)) return ActionResult::NoFlatSelected;
	if (ActionPoints < 1) return ActionResult::NoActionPoints;
	Resident& R = Residents[Flat];
	int Partner = -1;
	for (int I : Neighbours(Flat))
		if (Residents[I].Type != R.Type && (R.Tension > 0 || Residents[I].Tension > 0) && (Partner < 0 || Residents[I].Tension > Residents[Partner].Tension))
			Partner = I;
	if (Partner < 0) return ActionResult::NoDispute;
	--ActionPoints;
	Resident& P = Residents[Partner];
	R.Tension = Clamp100(R.Tension - 30);
	P.Tension = Clamp100(P.Tension - 30);
	R.Sympathy = Clamp100(R.Sympathy + 4);
	P.Sympathy = Clamp100(P.Sympathy + 4);
	return ActionResult::Ok;
}

ActionResult Game::HelpSenior(int Flat)
{
	if (Over) return ActionResult::GameOver;
	if (!IsFlat(Flat)) return ActionResult::NoFlatSelected;
	Resident& R = Residents[Flat];
	if (R.Type != ResidentType::Senior) return ActionResult::NotSenior;
	if (R.Helped) return ActionResult::AlreadyDone;
	if (Fund < 300) return ActionResult::NoMoney;
	Fund -= 300;
	R.Helped = true;
	R.Sympathy = Clamp100(R.Sympathy + 8);
	R.Tension = Clamp100(R.Tension - 15);
	return ActionResult::Ok;
}

ActionResult Game::HouseRules()
{
	if (Over) return ActionResult::GameOver;
	if (Rules) return ActionResult::AlreadyDone;
	if (Fund < 200) return ActionResult::NoMoney;
	Fund -= 200;
	Rules = true;
	for (Resident& R : Residents)
		if (R.Type == ResidentType::Young) R.Sympathy = Clamp100(R.Sympathy - 2);
	return ActionResult::Ok;
}

ActionResult Game::Coffee()
{
	if (Over) return ActionResult::GameOver;
	if (CakeBonus > 0) return ActionResult::AlreadyDone;
	if (Fund < 150) return ActionResult::NoMoney;
	Fund -= 150;
	CakeBonus = 20;
	for (Resident& R : Residents) R.Sympathy = Clamp100(R.Sympathy + 2);
	return ActionResult::Ok;
}

ActionResult Game::Verify(int Flat)
{
	if (Over) return ActionResult::GameOver;
	if (!IsFlat(Flat)) return ActionResult::NoFlatSelected;
	if (ActionPoints < 1) return ActionResult::NoActionPoints;
	--ActionPoints;
	Resident& R = Residents[Flat];
	R.Suspected = false;
	if (R.Reported == R.Persons && R.ReportedPersonMonths == R.RealPersonMonths)
	{
		R.Sympathy = Clamp100(R.Sympathy - 3);
		return ActionResult::NoMismatch;
	}
	R.Reported = R.Persons;
	R.ReportedPersonMonths = R.RealPersonMonths;
	R.Sympathy = Clamp100(R.Sympathy - 6);
	return ActionResult::Ok;
}

Season Game::SeasonOf(int MonthIndex)
{
	const int M = MonthIndex % 12;
	if (M == 11 || M <= 1) return Season::Winter;
	if (M <= 4) return Season::Spring;
	if (M <= 7) return Season::Summer;
	return Season::Autumn;
}

int Game::HeatRate(int MonthIndex)
{
	static const int Rates[12] = {45, 42, 30, 18, 5, 4, 4, 4, 8, 20, 32, 42};
	return Rates[MonthIndex % 12];
}

void Game::ChangePersons(int Flat, int Delta)
{
	if (!IsFlat(Flat)) return;
	Resident& R = Residents[Flat];
	const int Now = std::clamp(R.Persons + Delta, 1, MaxPersons);
	if (Now == R.Persons) return;
	const bool Decrease = Now < R.Persons;
	R.Persons = Now;
	// poctivy hlasi vsetko, nepoctivy len to, co mu znizi platby
	if (R.Honest || (Decrease && Now < R.Reported))
	{
		R.Reported = Now;
		Notes.push_back({NoteKind::PersonsReported, Flat, Now});
	}
}

void Game::LifeTick()
{
	for (int I = 0; I < FlatCount; ++I)
	{
		if (Roll() < 0.02) ChangePersons(I, Roll() < 0.55 ? 1 : -1);
		Resident& R = Residents[I];
		// susedia a vodomery obcas nieco prezradia, zriedka aj mylne
		const double Chance = R.Reported != R.Persons ? 0.08 : 0.002;
		if (!R.Suspected && Roll() < Chance)
		{
			R.Suspected = true;
			Notes.push_back({NoteKind::Suspicion, I, -1});
		}
	}
}

void Game::AccrueMonth()
{
	const double Heat = HeatRate(Month) * (Done[static_cast<int>(Project::Insulation)] ? 0.7 : 1.0);
	for (Resident& R : Residents)
	{
		R.RealPersonMonths += R.Persons;
		R.ReportedPersonMonths += R.Reported;
		YearCost += R.Persons * (Heat + WaterRate + WasteRate);
	}
}

void Game::SettleYear()
{
	Settlement S;
	S.Year = 2027 + Month / 12 - 1;
	S.Cost = YearCost;
	for (const Resident& R : Residents)
	{
		S.RealPersonMonths += R.RealPersonMonths;
		S.ReportedPersonMonths += R.ReportedPersonMonths;
	}
	if (S.RealPersonMonths == 0 || S.ReportedPersonMonths == 0) return;
	for (int I = 0; I < FlatCount; ++I)
	{
		const Resident& R = Residents[I];
		const double Paid = S.Cost * R.ReportedPersonMonths / S.ReportedPersonMonths;
		const double Fair = S.Cost * R.RealPersonMonths / S.RealPersonMonths;
		S.Difference[I] = Paid - Fair;
		if (R.ReportedPersonMonths != R.RealPersonMonths) ++S.WrongFlats;
		if (S.Difference[I] > 20) ++S.Overcharged;
		S.MaxOvercharge = std::max(S.MaxOvercharge, S.Difference[I]);
	}
	for (int I = 0; I < FlatCount; ++I)
	{
		Resident& R = Residents[I];
		if (S.Overcharged == 0) R.Sympathy = Clamp100(R.Sympathy + 4);
		else if (S.Difference[I] > 20) R.Sympathy = Clamp100(R.Sympathy - std::min(10.0, S.Difference[I] / 20));
		R.RealPersonMonths = 0;
		R.ReportedPersonMonths = 0;
	}
	YearCost = 0;
	LastSettlement = S;
	Notes.push_back({NoteKind::Settlement, -1, -1});
}

bool Game::ToggleAgenda(Project Which, int SelectedEntrance)
{
	const auto Found = std::find(Agenda.begin(), Agenda.end(), Which);
	if (Found != Agenda.end())
	{
		Agenda.erase(Found);
		return false;
	}
	if (Done[static_cast<int>(Which)] || static_cast<int>(Agenda.size()) >= MaxAgenda) return false;
	Agenda.push_back(Which);
	if (Which == Project::Loggia)
		LoggiaEntrance = std::clamp(SelectedEntrance, 0, Entrances - 1);
	return true;
}

int Game::RandomOfType(ResidentType Type)
{
	std::vector<int> Matching;
	for (int I = 0; I < static_cast<int>(Residents.size()); ++I)
		if (Residents[I].Type == Type) Matching.push_back(I);
	if (Matching.empty()) return -1;
	return Matching[RollInt(static_cast<int>(Matching.size()))];
}

void Game::ApplyEvent(HouseEvent Which)
{
	if (Which == HouseEvent::LiftBroken && Done[static_cast<int>(Project::Lift)]) return;
	const bool RoofDone = Done[static_cast<int>(Project::Roof)];
	const bool Insulated = Done[static_cast<int>(Project::Insulation)];
	if ((Which == HouseEvent::RoofLeak && RoofDone) || (Which == HouseEvent::ColdFlats && Insulated)) return;
	Notes.push_back({NoteKind::Event, static_cast<int>(Which), -1});
	switch (Which)
	{
	case HouseEvent::LiftBroken:
		for (Resident& R : Residents)
			if (R.Entrance == 2) R.Sympathy -= 5;
		break;
	case HouseEvent::DogComplaint:
		Residents[RollInt(FlatCount)].Sympathy -= 5;
		break;
	case HouseEvent::GreenGrant:
		Fund += 500;
		break;
	case HouseEvent::Cake:
	{
		const int E = RollInt(Entrances);
		for (Resident& R : Residents)
			if (R.Entrance == E) R.Sympathy += 5;
		break;
	}
	case HouseEvent::Parking:
		for (Resident& R : Residents) R.Sympathy -= 1;
		break;
	case HouseEvent::Bench:
		Residents[RollInt(FlatCount)].Sympathy += 2;
		break;
	case HouseEvent::Baby:
		for (int I : Neighbours(RandomOfType(ResidentType::Family)))
			if (Residents[I].Type == ResidentType::Senior) Residents[I].Tension += 6;
		break;
	case HouseEvent::Disco:
		for (int I : Neighbours(RandomOfType(ResidentType::Young)))
			if (Residents[I].Type == ResidentType::Senior) Residents[I].Tension += Rules ? 2 : 8;
		break;
	case HouseEvent::FrozenPavement:
		for (Resident& R : Residents)
			if (R.Type == ResidentType::Senior) R.Sympathy -= 2;
		break;
	case HouseEvent::Christmas:
		for (Resident& R : Residents) R.Sympathy += 2;
		break;
	case HouseEvent::ColdFlats:
		if (Done[static_cast<int>(Project::Insulation)]) break;
		for (Resident& R : Residents)
			if (R.Floor == 1 || R.Floor == Floors) R.Sympathy -= 3;
		break;
	case HouseEvent::CleanupDay:
	case HouseEvent::Barbecue:
	{
		// spolocna akcia: jeden vchod sa lepsie spozna
		const int E = RollInt(Entrances);
		for (Resident& R : Residents)
		{
			if (R.Entrance != E) continue;
			R.Sympathy += 3;
			R.Tension = std::max(0.0, R.Tension - 15);
		}
		break;
	}
	case HouseEvent::Flowers:
		for (Resident& R : Residents) R.Sympathy += 1;
		break;
	case HouseEvent::Heatwave:
		for (Resident& R : Residents)
			if (R.Floor == Floors) R.Sympathy -= Done[static_cast<int>(Project::Roof)] ? 1 : 3;
		break;
	case HouseEvent::RoofLeak:
		if (Done[static_cast<int>(Project::Roof)]) break;
		for (Resident& R : Residents)
			if (R.Floor == Floors) R.Sympathy -= 5;
		break;
	case HouseEvent::Preserves:
		Residents[RollInt(FlatCount)].Sympathy += 4;
		break;
	}
}

void Game::NeighbourTick()
{
	for (int I = 0; I < FlatCount; ++I)
	{
		Resident& R = Residents[I];
		R.Tension = std::max(0.0, R.Tension * 0.7 - 1);
		int Add = 0;
		int Who = -1;
		for (int J : Neighbours(I))
		{
			const ResidentType Theirs = Residents[J].Type;
			int Noise = 0;
			if (R.Type == ResidentType::Senior && Theirs == ResidentType::Young) Noise = Rules ? 2 : 8;
			if (R.Type == ResidentType::Senior && Theirs == ResidentType::Family) Noise = 4;
			if (R.Type == ResidentType::Family && Theirs == ResidentType::Young) Noise = Rules ? 1 : 5;
			if (std::find(R.Friends.begin(), R.Friends.end(), J) != R.Friends.end()) Noise = 0;  // kamaratom sa odpusta
			if (Noise > 0)
			{
				Add += Noise;
				if (Who < 0) Who = J;
			}
		}
		if (Add > 0)
		{
			R.Tension = Clamp100(R.Tension + Add);
			if (R.Tension >= 40 && !R.Complained)
			{
				R.Complained = true;
				Notes.push_back({NoteKind::NoiseComplaint, I, Who});
			}
		}
		R.Sympathy = Clamp100(R.Sympathy - R.Tension / 50);
		if (R.Tension < 20) R.Complained = false;
	}
	for (int I = 0; I < FlatCount; ++I)
	{
		Resident& R = Residents[I];
		for (int J : Neighbours(I))
		{
			Resident& Other = Residents[J];
			const bool Friends = std::find(R.Friends.begin(), R.Friends.end(), J) != R.Friends.end();
			if (R.Visited && Other.Visited && R.Sympathy >= 65 && Other.Sympathy >= 65 && !Friends)
			{
				R.Friends.push_back(J);
				Other.Friends.push_back(I);
				Notes.push_back({NoteKind::Friendship, I, J});
			}
		}
	}
}

void Game::Turnover(int Flat)
{
	if (!IsFlat(Flat)) return;
	const Resident Old = Residents[Flat];
	Residents[Flat] = NewResident(Old.Entrance, Old.Floor, Old.Flat);
	Residents[Flat].RealPersonMonths = Old.RealPersonMonths;
	Residents[Flat].ReportedPersonMonths = Old.ReportedPersonMonths;
	for (Resident& R : Residents)
		R.Friends.erase(std::remove(R.Friends.begin(), R.Friends.end(), Flat), R.Friends.end());
	Notes.push_back({NoteKind::Sold, Flat, -1});
}

bool Game::AdvanceMonth()
{
	if (Over) return false;
	AccrueMonth();
	++Month;
	if (Month % 12 == 0) SettleYear();
	ActionPoints = ActionPointsPerMonth;
	Fund += FlatCount * 20 + Income;
	for (Resident& R : Residents)
	{
		R.Sympathy -= R.Grumpy ? 0.8 : 0.2;
		if (!Done[static_cast<int>(Project::Lift)] && R.Entrance == 2 && R.Floor > 2)
			R.Sympathy -= R.Type == ResidentType::Senior ? 1.0 : 0.5;
		const bool Wet = SeasonOf(Month) == Season::Autumn || SeasonOf(Month) == Season::Winter;
		if (!Done[static_cast<int>(Project::Roof)] && R.Floor == Floors) R.Sympathy -= Wet ? 1.2 : 0.4;
		if (!Done[static_cast<int>(Project::Door)] && R.Floor == 1) R.Sympathy -= 0.3;
	}
	if (Roll() < 0.6) ApplyEvent(static_cast<HouseEvent>(RollInt(8)));
	if (Roll() < 0.5)
	{
		static const std::vector<HouseEvent> BySeason[4] = {
			{HouseEvent::FrozenPavement, HouseEvent::Christmas, HouseEvent::ColdFlats},
			{HouseEvent::CleanupDay, HouseEvent::Flowers},
			{HouseEvent::Barbecue, HouseEvent::Heatwave},
			{HouseEvent::RoofLeak, HouseEvent::Preserves},
		};
		std::vector<HouseEvent> Pool = BySeason[static_cast<int>(SeasonOf(Month))];
		// Vianoce len v decembri
		if (Month % 12 != 11)
			Pool.erase(std::remove(Pool.begin(), Pool.end(), HouseEvent::Christmas), Pool.end());
		ApplyEvent(Pool[RollInt(static_cast<int>(Pool.size()))]);
	}
	if (Roll() < 0.15) Turnover(RollInt(FlatCount));
	LifeTick();
	NeighbourTick();
	for (Resident& R : Residents) R.Sympathy = Clamp100(R.Sympathy);
	if (Month % 6 != 0 && !Retry) return false;
	RunMeeting();
	return true;
}

Meeting Game::RunMeeting()
{
	Meeting M;
	M.Needed = static_cast<int>(std::ceil(FlatCount * (Retry ? 0.3 : 0.5)));
	std::vector<int> Present;
	for (int I = 0; I < FlatCount; ++I)
	{
		const Resident& R = Residents[I];
		const double Chance = std::clamp(
			R.Sympathy / 100 * 0.8 + PosterBonus / 100.0 + (R.LikesCake ? CakeBonus / 100.0 : 0.0),
			0.02, 0.95);
		if (Roll() < Chance) Present.push_back(I);
	}
	M.Present = static_cast<int>(Present.size());
	PosterBonus = 0;
	CakeBonus = 0;

	if (M.Present < M.Needed)
	{
		if (Retry)
		{
			Over = true;
			M.Outcome = MeetingOutcome::Collapsed;
		}
		else
		{
			Retry = true;
			for (Resident& R : Residents) R.Sympathy = Clamp100(R.Sympathy - 4);
			M.Outcome = MeetingOutcome::NoQuorum;
		}
		LastMeeting = M;
		return M;
	}
	Retry = false;

	for (Project Which : Agenda)
	{
		const ProjectInfo& P = Info(Which);
		if (Fund < P.Cost)
		{
			M.Votes.push_back({Which, VoteOutcome::NoMoney, 0});
			continue;
		}
		const bool Loggia = Which == Project::Loggia;
		int Voters = 0;
		int Yes = 0;
		for (int I : Present)
		{
			const Resident& R = Residents[I];
			if (Loggia && R.Entrance != LoggiaEntrance) continue;
			++Voters;
			if (Roll() < std::clamp(R.Sympathy / 100 + (Loggia ? 0.1 : 0.15) + Interest(R, Which), 0.0, 1.0)) ++Yes;
		}
		if (Yes * 2 <= Voters)
		{
			M.Votes.push_back({Which, VoteOutcome::Rejected, Yes});
			continue;
		}
		Fund -= P.Cost;
		Done[static_cast<int>(Which)] = true;
		Income += P.Income;
		for (Resident& R : Residents)
			if (!Loggia || R.Entrance == LoggiaEntrance)
				R.Sympathy += P.Sympathy + std::max(0.0, Interest(R, Which)) * 20;

		if (Which == Project::Insulation)
		{
			std::array<int, FacadeCount> Order{0, 1, 2, 3, 4, 5};
			for (int I = FacadeCount - 1; I > 0; --I) std::swap(Order[I], Order[RollInt(I + 1)]);
			for (int I = 0; I < FacadeOptions; ++I) M.Options[I] = Order[I];
			for (int I : Present)
			{
				const auto Found = std::find(M.Options.begin(), M.Options.end(), Residents[I].FavouriteFacade);
				const int Choice = Found != M.Options.end()
					? static_cast<int>(Found - M.Options.begin()) : RollInt(FacadeOptions);
				++M.Tally[Choice];
			}
			const auto Best = std::max_element(M.Tally.begin(), M.Tally.end());
			M.Winner = M.Options[Best - M.Tally.begin()];
			M.FacadeVoted = true;
			Facade = M.Winner;
		}
		M.Votes.push_back({Which, VoteOutcome::Approved, Yes});
	}
	Agenda.clear();
	for (Resident& R : Residents) R.Sympathy = Clamp100(R.Sympathy);
	if (AverageSympathy() < 25)
	{
		Over = true;
		M.Outcome = MeetingOutcome::Recalled;
	}
	LastMeeting = M;
	return M;
}
}
