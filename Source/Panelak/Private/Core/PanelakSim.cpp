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
	if (ActionPoints < 1) return ActionResult::NoActionPoints;
	--ActionPoints;
	Resident& R = Residents[Flat];
	R.Sympathy = Clamp100(R.Sympathy + (R.Visited ? 3 : R.Grumpy ? 4 : 9));
	R.Visited = true;
	return ActionResult::Ok;
}

ActionResult Game::Poster()
{
	if (Over) return ActionResult::GameOver;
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
		if (Residents[I].Type != R.Type && (Partner < 0 || Residents[I].Tension > Residents[Partner].Tension))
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
	if (Fund < 300) return ActionResult::NoMoney;
	Fund -= 300;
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
	if (Fund < 150) return ActionResult::NoMoney;
	Fund -= 150;
	CakeBonus = 20;
	for (Resident& R : Residents) R.Sympathy = Clamp100(R.Sympathy + 2);
	return ActionResult::Ok;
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
	}
}

void Game::NeighbourTick()
{
	for (int I = 0; I < FlatCount; ++I)
	{
		Resident& R = Residents[I];
		R.Tension = std::max(0.0, R.Tension - 3);
		int Add = 0;
		int Who = -1;
		for (int J : Neighbours(I))
		{
			const ResidentType Theirs = Residents[J].Type;
			int Noise = 0;
			if (R.Type == ResidentType::Senior && Theirs == ResidentType::Young) Noise = Rules ? 2 : 8;
			if (R.Type == ResidentType::Senior && Theirs == ResidentType::Family) Noise = 4;
			if (R.Type == ResidentType::Family && Theirs == ResidentType::Young) Noise = Rules ? 1 : 5;
			if (Noise > 0)
			{
				Add += Noise;
				if (Who < 0) Who = J;
			}
		}
		if (Add > 0)
		{
			R.Tension = Clamp100(R.Tension + Add);
			R.Sympathy = Clamp100(R.Sympathy - Add / 5.0);
			if (R.Tension >= 40 && !R.Complained)
			{
				R.Complained = true;
				Notes.push_back({NoteKind::NoiseComplaint, I, Who});
			}
		}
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
	for (Resident& R : Residents)
		R.Friends.erase(std::remove(R.Friends.begin(), R.Friends.end(), Flat), R.Friends.end());
	Notes.push_back({NoteKind::Sold, Flat, -1});
}

bool Game::AdvanceMonth()
{
	if (Over) return false;
	++Month;
	ActionPoints = ActionPointsPerMonth;
	Fund += FlatCount * 20 + Income;
	for (Resident& R : Residents) R.Sympathy -= R.Grumpy ? 1.2 : 0.3;
	if (Roll() < 0.6) ApplyEvent(static_cast<HouseEvent>(RollInt(8)));
	if (Roll() < 0.15) Turnover(RollInt(FlatCount));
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
			if (Roll() < std::clamp(R.Sympathy / 100 + (Loggia ? 0.1 : 0.15), 0.0, 1.0)) ++Yes;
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
			if (!Loggia || R.Entrance == LoggiaEntrance) R.Sympathy += P.Sympathy;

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
