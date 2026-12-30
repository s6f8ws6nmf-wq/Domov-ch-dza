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
		{3500, 5, -60},   // vytah: servis a svetielka
		{2500, 3, 0},     // dvere
		{18000, 6, 120},  // strecha: menej zatekania
		{12000, 0, 350},  // solar
		{6000, 2, 80},    // balkony: menej unika teplo
		{45000, 8, 400},  // zateplenie: bez uveru sa stihne tazko
		{9000, 1, 0},     // antena na Mars: castejsie navstevy mimozemstanov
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
	for (int I = 0; I < StaffCount; ++I) OfferSalt[I] = Residents[I].LastName * 31 + Residents[I + 5].FirstName * 7 + I * 13;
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
	R.FacadeChoice = R.FavouriteFacade;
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
	case Project::MarsAntenna:
		return Who.Type == ResidentType::Young ? 0.25 : Senior ? -0.15 : 0.0;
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
	Count(Deed::Visits);
	R.LastVisitMonth = Month;
	R.Sympathy = Clamp100(R.Sympathy + (R.Visited ? 3 : R.Grumpy ? 4 : 9));
	R.Visited = true;
	R.FacadeKnown = true;
	Gossip.Known = Gossip.Active;  // pri kave sa vsetko prezradi
	for (Request& Q : Requests)
		if (Q.Flat == Flat && Q.State == RequestState::Waiting) Q.State = RequestState::Collected;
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
	Count(Deed::Mediated);
	Resident& P = Residents[Partner];
	R.Tension = Clamp100(R.Tension - 30);
	P.Tension = Clamp100(P.Tension - 30);
	R.Sympathy = Clamp100(R.Sympathy + 4);
	P.Sympathy = Clamp100(P.Sympathy + 4);
	return ActionResult::Ok;
}

ActionResult Game::Bribe(int Flat)
{
	if (Over) return ActionResult::GameOver;
	if (Trial.Active) return ActionResult::NothingToDo;
	if (!IsFlat(Flat)) return ActionResult::NoFlatSelected;
	if (Gossip.Known && Gossip.Witness == Flat) return ActionResult::NothingToDo;  // peniaze nechce, ma podmienku
	Resident& R = Residents[Flat];
	if (R.LastBribe >= 0 && Month - R.LastBribe < BribeMonths) return ActionResult::AlreadyBribed;
	if (Fund < BribeCost) return ActionResult::NoMoney;
	Book(Money::Care, -BribeCost);
	R.LastBribe = Month;
	R.Sympathy = Clamp100(R.Sympathy + 25);
	Count(Deed::Bribes);
	AllyTalk(Flat);
	return ActionResult::Ok;
}

void Game::AllyTalk(int Flat)
{
	std::vector<int> Topics;
	for (Project P : Agenda) Topics.push_back(LobbyOf(P));
	if (RulesProposed) Topics.push_back(LobbyRules);
	if (WallProposed || Petition) Topics.push_back(LobbyWall);
	if (TenantProposed != Tenant::Nobody) Topics.push_back(LobbyTenant + static_cast<int>(TenantProposed));
	if (Gossip.Agreed) Topics.push_back(LobbyDemand);
	if (Folly.Active) Topics.push_back(LobbyCancel);
	if (LevelProposed) Topics.push_back(LobbyLevel);
	if (FeeProposed) Topics.push_back(LobbyFee);
	const Resident& Me = Residents[Flat];
	int Gained = 0;
	for (int I : Neighbours(Flat))
	{
		Resident& R = Residents[I];
		if (IsAlly(R)) continue;
		for (int T : Topics)
			if (!(R.Convinced >> T & 1) && Roll() < LobbyChance(I) * 0.5) { R.Convinced |= 1 << T; ++Gained; }
		// v sutazi presadzuje navrh, na ktorom sa so spravcom dohodol
		if (Contest.Active && Me.LastFacadeTalk >= Contest.Since && R.FacadeChoice != Me.FacadeChoice
			&& Roll() < FacadeChance(I, Me.FacadeChoice) * 0.5) { R.FacadeChoice = Me.FacadeChoice; ++Gained; }
	}
	if (Gained) Notes.push_back({NoteKind::AllyTalked, Flat, Gained});
}

double Game::BribeChance() const
{
	int Fresh = 0;
	for (const Resident& R : Residents)
		if (R.LastBribe >= 0 && Month - R.LastBribe <= BribeMonths && R.LastBribe >= LastTrial) ++Fresh;
	return std::min(0.9, Fresh * BribeRisk);
}

void Game::EndGossip()
{
	Gossip = {};
	for (Resident& R : Residents) R.Convinced &= ~(1 << LobbyDemand);
}

ActionResult Game::AcceptDemand()
{
	if (Over) return ActionResult::GameOver;
	if (!Gossip.Active || !Gossip.Known) return ActionResult::NothingToDo;
	if (Gossip.Agreed) return ActionResult::AlreadyDone;
	const RequestKind Kind = Gossip.Demand;
	const std::vector<int> Items = Board();
	if (BoardFull() && std::find(Items.begin(), Items.end(), BoardRequest + static_cast<int>(Kind)) == Items.end()) return ActionResult::AgendaFull;
	Gossip.Agreed = true;
	Requests.erase(std::remove_if(Requests.begin(), Requests.end(), [Kind](const Request& Q) { return Q.Kind == Kind; }), Requests.end());
	if (static_cast<int>(Requests.size()) >= MaxOpenRequests)
	{
		const auto Free = std::find_if(Requests.begin(), Requests.end(), [](const Request& Q) { return Q.State != RequestState::OnAgenda; });
		Requests.erase(Free == Requests.end() ? Requests.begin() : Free);
	}
	Requests.push_back({NextRequestId++, Gossip.Witness, Kind, RequestState::OnAgenda, Month});
	Residents[Gossip.Witness].Convinced |= 1 << LobbyDemand;
	return ActionResult::Ok;
}

double Game::RequestVoteChance(int Flat, RequestKind Kind) const
{
	return VoteChance(Residents[Flat], BoardRequest + static_cast<int>(Kind));
}

std::vector<int> Game::Board() const
{
	std::vector<int> Items;
	for (Project P : Agenda) Items.push_back(static_cast<int>(P));
	if (RulesProposed) Items.push_back(BoardRules);
	if (WallProposed) Items.push_back(BoardWall);
	if (TenantProposed != Tenant::Nobody) Items.push_back(BoardTenant + static_cast<int>(TenantProposed));
	for (const Request& Q : Requests)
		if (Q.State == RequestState::OnAgenda) Items.push_back(BoardRequest + static_cast<int>(Q.Kind));
	for (int I = 0; I < StaffCount; ++I)
		if (StaffVote[I]) Items.push_back(BoardStaff + I);
	if (LevelProposed) Items.push_back(BoardLevel);
	if (FeeProposed) Items.push_back(BoardFee);
	return Items;
}

double Game::BoardWish(const Resident& Who, int Item) const
{
	if (Item == BoardFee)
	{
		// platit viac nechce nikto, najmenej seniori a frflosi
		static const double Wishes[CampCount] = {-0.3, -0.2, -0.15, -0.4};
		return Wishes[CampOf(Who)] - (FeeProposed ? FeeProposed - Fee - 5 : 0) * 0.012;
	}
	if (Item == BoardLevel)
	{
		// seniori, rodiny, mladi, frflosi
		static const double Wishes[LevelCount + 1][CampCount] = {
			{}, {}, {-0.1, 0.1, 0.05, -0.2}, {-0.1, 0.05, 0.05, -0.2}, {0.1, 0.1, 0.1, -0.1}, {-0.15, 0.2, 0.25, -0.25},
			{0.2, 0.1, 0.15, -0.1}, {0.1, 0.2, 0.05, -0.2}, {-0.2, 0.05, 0.3, -0.25}, {-0.1, 0.1, 0.25, -0.2}, {-0.1, 0.05, 0.3, 0.1}};
		return Wishes[Level][CampOf(Who)];
	}
	if (Item >= BoardStaff) return 0.05;  // poriadok v dome chce skoro kazdy
	if (Item >= BoardRequest) return RequestInterest(Who, static_cast<RequestKind>(Item - BoardRequest));
	if (Item > BoardTenant)
	{
		// seniori, rodiny, mladi, frflosi
		static const double Wishes[TenantCount][CampCount] = {
			{}, {-0.15, 0.0, 0.25, -0.2}, {-0.1, 0.0, 0.15, -0.15}, {0.0, 0.05, 0.1, -0.3}, {0.15, 0.05, 0.1, -0.4}};
		const int T = Item - BoardTenant;
		return Wishes[T][CampOf(Who)] + (static_cast<Tenant>(T) == Tenant::Restaurant && Who.Floor <= 2 ? -0.25 : 0.0);
	}
	// ticho chcu seniori a rodiny, mladi nie
	if (Item == BoardRules) return Who.Type == ResidentType::Senior ? 0.3 : Who.Type == ResidentType::Family ? 0.15 : -0.45;
	if (Item == BoardWall) return Who.Grumpy ? -0.25 : Who.Type == ResidentType::Senior ? -0.1 : Who.Type == ResidentType::Young ? 0.1 : 0.0;
	const Project P = static_cast<Project>(Item);
	return Interest(Who, P);
}

double Game::BoardMood(const Resident& Who) const
{
	double Sum = 0;
	for (int Item : Board()) Sum += BoardWish(Who, Item);
	return IsAlly(Who) ? std::max(0.0, Sum) : std::clamp(Sum, -0.6, 0.6);
}

double Game::VoteChance(const Resident& Who, int Item) const
{
	int Topic = -1;
	if (Item < ProjectCount) Topic = LobbyOf(static_cast<Project>(Item));
	else if (Item == BoardLevel) Topic = LobbyLevel;
	else if (Item == BoardFee) Topic = LobbyFee;
	else if (Item == BoardRules) Topic = LobbyRules;
	else if (Item == BoardWall) Topic = LobbyWall;
	else if (Item < BoardRequest) Topic = LobbyTenant + Item - BoardTenant;
	else if (Gossip.Agreed && BoardRequest + static_cast<int>(Gossip.Demand) == Item) Topic = LobbyDemand;
	if (Topic >= 0 ? Backs(Who, Topic) : IsAlly(Who)) return 1.0;
	const double Wish = BoardWish(Who, Item);
	const std::vector<int> Items = Board();
	const bool Hanging = std::find(Items.begin(), Items.end(), Item) != Items.end();
	// oblubeny bod na tabuli potiahne aj ostatne, neoblubeny im skodi
	const double Beside = std::clamp((BoardMood(Who) - (Hanging ? Wish : 0.0)) * 0.5, -0.25, 0.25);
	const bool Easy = Item >= BoardRequest || Item < ProjectCount;
	const double Chance = std::clamp(Who.Sympathy / 100 + (Easy ? 0.15 : 0.1) + Wish + Beside, 0.0, 1.0);
	return Counter.Active && Item == static_cast<int>(Counter.Against) ? Chance * (1 - CounterChance(Who)) : Chance;
}

double Game::BoardSupport(int Item) const
{
	double Sum = 0;
	int Voters = 0;
	for (const Resident& R : Residents)
	{
		++Voters;
		Sum += VoteChance(R, Item);
	}
	return Voters ? Sum / Voters : 0.0;
}

double Game::CounterChance(const Resident& Who) const
{
	if (!Counter.Active || Backs(Who, LobbyOf(Counter.Against))) return 0.0;
	if (&Who == &Residents[Counter.Leader]) return 1.0;
	const double Taste = Who.Grumpy ? 0.12 : Who.Type == ResidentType::Young ? 0.08 : 0.0;
	return std::clamp(0.72 - Who.Sympathy / 100 * 0.6 + Taste, 0.0, 0.7);
}

double Game::CounterSupport() const
{
	double Sum = 0;
	for (const Resident& R : Residents) Sum += CounterChance(R);
	return Sum / FlatCount;
}

void Game::HangCounter()
{
	if (Counter.Active || Folly.Active || Agenda.empty()) return;
	const Project Against = Agenda[RollInt(static_cast<int>(Agenda.size()))];
	// vyvesi ho ten, kto je s domom najmenej spokojny a projekt nechce
	int Leader = -1;
	for (int I = 0; I < FlatCount; ++I)
	{
		const Resident& R = Residents[I];
		if (Backs(R, LobbyOf(Against))) continue;
		if (Leader < 0 || R.Sympathy + Interest(R, Against) * 60 < Residents[Leader].Sympathy + Interest(Residents[Leader], Against) * 60) Leader = I;
	}
	if (Leader < 0) return;
	Counter = {true, Against, Leader};
	Notes.push_back({NoteKind::CounterHung, Leader, static_cast<int>(Against)});
}

ActionResult Game::TalkDown(int Flat)
{
	if (Over) return ActionResult::GameOver;
	if (!Counter.Active || Counter.Leader != Flat) return ActionResult::NothingToDo;
	Resident& R = Residents[Flat];
	if (R.LastLobby == Month) return ActionResult::AlreadyDone;
	if (ActionPoints < 1) return ActionResult::NoActionPoints;
	--ActionPoints;
	R.LastLobby = Month;
	if (Roll() >= LobbyChance(Flat))
	{
		R.Sympathy = Clamp100(R.Sympathy - 2);
		return ActionResult::Refused;
	}
	Counter.Active = false;
	return ActionResult::Ok;
}

FollyInfo Game::FollyEffect(Project Instead)
{
	switch (Instead)
	{
	case Project::Lift: return {-200, -3.0};        // katapult na balkony
	case Project::Roof: return {-350, -2.5};        // bazen so zralokmi
	case Project::Solar: return {300, -4.0};        // atomova elektraren: prud je, ale svieti cely dom
	case Project::Loggia: return {-250, -3.0};      // levy v loggiach
	case Project::Insulation: return {-150, -2.5};  // dom v alobale
	case Project::MarsAntenna: return {-300, -3.0}; // delo na Mars
	default: return {0, 0.0};
	}
}

double Game::CancelChance(int Flat) const
{
	if (!IsFlat(Flat)) return 0.0;
	return Backs(Residents[Flat], LobbyCancel) ? 1.0 : std::min(0.95, LobbyChance(Flat) + 0.15);
}

ActionResult Game::AdviseCancel(int Flat)
{
	if (Over) return ActionResult::GameOver;
	if (!IsFlat(Flat)) return ActionResult::NoFlatSelected;
	Resident& R = Residents[Flat];
	if (!Folly.Active) return ActionResult::NothingToDo;
	if (Backs(R, LobbyCancel) || R.LastLobby == Month) return ActionResult::AlreadyDone;
	if (Folly.Talks < 1) return ActionResult::NoTalks;
	--Folly.Talks;
	R.LastLobby = Month;
	if (Roll() >= CancelChance(Flat)) return ActionResult::Refused;
	R.Convinced |= 1 << LobbyCancel;
	return ActionResult::Ok;
}

int Game::CancelVotes() const
{
	int Count = 0;
	for (const Resident& R : Residents) Count += Backs(R, LobbyCancel) ? 1 : 0;
	return Count;
}

// mimoriadna schodza mesiac po schvaleni, potom kazdy mesiac, kym sa nezmysel nezrusi
void Game::VoteFolly()
{
	int Yes = 0;
	// koho spravca nepresvedcil, toho casom presvedci sam nezmysel
	const double Annoyed = std::min(0.6, 0.08 * (Month - Folly.Since));
	for (const Resident& R : Residents)
		if (Backs(R, LobbyCancel) || Roll() < Annoyed) ++Yes;
	const int Which = static_cast<int>(Folly.Instead);
	if (Yes * 2 <= FlatCount)
	{
		Folly.Talks = CancelTalksPerMonth;
		Notes.push_back({NoteKind::FollyStays, Which, Yes});
		return;
	}
	Folly.Active = false;
	for (Resident& R : Residents)
	{
		R.Convinced &= ~(1 << LobbyCancel);
		R.Sympathy = Clamp100(R.Sympathy + 5);
	}
	Notes.push_back({NoteKind::FollyGone, Which, Yes});
}

std::array<int, 2> Game::BoardReaction(int Item) const
{
	std::array<int, 2> Count{};
	for (const Resident& R : Residents)
	{
		const double Wish = BoardWish(R, Item);
		if (Wish > 0.04) ++Count[0];
		if (Wish < -0.04) ++Count[1];
	}
	return Count;
}

double Game::RequestSupport(RequestKind Kind) const
{
	double Sum = 0;
	for (int I = 0; I < FlatCount; ++I) Sum += RequestVoteChance(I, Kind);
	return Sum / FlatCount;
}

void Game::BribeTick()
{
	if (Gossip.Active)
	{
		if (Gossip.Agreed || Month - Gossip.Since < RumourMonths) return;
		const Rumour Old = Gossip;
		StartRecall(Old.Bribed);
		Trial.Snitch = Old.Witness;
		Notes.back().B = Old.Witness;
		return;
	}
	const double Chance = BribeChance();
	if (Trial.Active || Chance <= 0 || Roll() >= Chance) return;
	std::vector<int> Suspects;
	for (int I = 0; I < FlatCount; ++I)
		if (Residents[I].LastBribe >= 0 && Month - Residents[I].LastBribe <= BribeMonths && Residents[I].LastBribe >= LastTrial) Suspects.push_back(I);
	const int Who = Suspects[RollInt(static_cast<int>(Suspects.size()))];
	// kto sam zobral obalku, ten nesepka
	std::vector<int> Near;
	for (int N : Neighbours(Who))
		if (std::find(Suspects.begin(), Suspects.end(), N) == Suspects.end()) Near.push_back(N);
	std::vector<RequestKind> Wishes;
	const int Witness = Near.empty() ? -1 : Near[RollInt(static_cast<int>(Near.size()))];
	for (int K = 0; Witness >= 0 && K < RequestKindCount; ++K)
	{
		const RequestKind Kind = static_cast<RequestKind>(K);
		if (!Built[K] && RequestCost(Kind) <= DemandMaxCost && RequestInterest(Residents[Witness], Kind) >= 0) Wishes.push_back(Kind);
	}
	if (Wishes.empty()) return StartRecall(Who);
	Gossip = {true, false, Witness, Who, Month, Wishes[RollInt(static_cast<int>(Wishes.size()))], false};
	Notes.push_back({NoteKind::RumourStarted, -1, -1});
}

int Game::CampOf(const Resident& Who) { return Who.Grumpy ? 3 : static_cast<int>(Who.Type); }

Topic Game::TopicOf(Deed Which)
{
	switch (Which)
	{
	case Deed::Lift: case Deed::Door: case Deed::Roof: case Deed::Repairs: case Deed::Staff: return Topic::Comfort;
	case Deed::Rules: case Deed::Mediated: return Topic::Peace;
	case Deed::Loggia: case Deed::Facade: case Deed::Coffee: case Deed::Requests: return Topic::Joy;
	case Deed::Visits: case Deed::Flood: return Topic::Care;
	default: return Topic::Money;
	}
}

int Game::Achieved(Deed Which) const
{
	const int I = static_cast<int>(Which);
	if (Which <= Deed::Insulation) return Done[I] ? 1 : 0;
	switch (Which)
	{
	case Deed::Facade: return Facade >= 0 ? 1 : 0;
	case Deed::Staff: return static_cast<int>(std::count(Hired.begin(), Hired.end(), true));
	case Deed::Insurance: return Contracts[static_cast<int>(Contract::Insurance)] ? 1 : 0;
	case Deed::Banner: return Contracts[static_cast<int>(Contract::Banner)] ? 1 : 0;
	case Deed::LowFee: return Fee < DefaultFee ? 1 : 0;
	case Deed::Rules: return Rules ? 1 : 0;
	case Deed::ForKids: return Trial.Active && Residents[Trial.Bribed].Type == ResidentType::Family ? 1 : 0;
	case Deed::Requests: return static_cast<int>(std::count(Built.begin(), Built.end(), true));
	default: return Deeds[I];
	}
}

void Game::StartRecall(int BribedFlat)
{
	if (Over || Trial.Active || !IsFlat(BribedFlat)) return;
	Trial.Active = true;
	EndGossip();
	Trial.Bribed = BribedFlat;
	const std::vector<int> Near = Neighbours(BribedFlat);
	Trial.Snitch = Near[RollInt(static_cast<int>(Near.size()))];
	// tabory chcu len to, na co spravca vie odpovedat, aby sa schodza vzdy dala vyhrat
	std::vector<Topic> Pool;
	for (int T = 0; T < TopicCount; ++T)
		for (int D = 0; D < DeedCount; ++D)
			if (static_cast<Deed>(D) != Deed::Bribes && static_cast<Deed>(D) != Deed::ForKids && Achieved(static_cast<Deed>(D)) > 0 && TopicOf(static_cast<Deed>(D)) == static_cast<Topic>(T))
			{
				Pool.push_back(static_cast<Topic>(T));
				break;
			}
	if (Pool.empty())
		for (int T = 0; T < TopicCount; ++T) Pool.push_back(static_cast<Topic>(T));
	for (int I = static_cast<int>(Pool.size()) - 1; I > 0; --I) std::swap(Pool[I], Pool[RollInt(I + 1)]);
	for (int I = 0; I < CampCount; ++I) Trial.Wants[I] = Pool[I % Pool.size()];
	Notes.push_back({NoteKind::BribeFound, BribedFlat, Trial.Snitch});
}

ActionResult Game::Defend(const std::vector<Deed>& Chosen)
{
	if (Over) return ActionResult::GameOver;
	if (!Trial.Active || static_cast<int>(Chosen.size()) > DefenceSize) return ActionResult::NothingToDo;
	std::array<bool, TopicCount> Said{};
	bool Kids = false;     // detom sa neda povedat nie: dojme seniorov aj rodiny
	bool Boasted = false;  // chvalit sa uplatkami nie je obhajoba
	for (std::size_t I = 0; I < Chosen.size(); ++I)
	{
		if (Achieved(Chosen[I]) < 1 || std::count(Chosen.begin(), Chosen.end(), Chosen[I]) > 1) return ActionResult::NothingToDo;
		if (Chosen[I] == Deed::Bribes) Boasted = true;
		else if (Chosen[I] == Deed::ForKids) Kids = true;
		else Said[static_cast<int>(TopicOf(Chosen[I]))] = true;
	}
	LastRecall = {};
	int Against = 0;
	for (Resident& R : Residents)
	{
		const int Camp = CampOf(R);
		// koho obhajoba presvedcila, ten je za; ostatni sa rozhodnu podla nalady
		const bool Keep = IsAlly(R) || Said[static_cast<int>(Trial.Wants[Camp])] || (Kids && Camp <= 1)
			|| R.Sympathy + Roll() * 30 - (Boasted ? 35 : 15) >= 70;
		if (Keep) ++LastRecall.Keep[Camp];
		else { ++LastRecall.Against[Camp]; ++Against; }
		R.Sympathy = Clamp100(R.Sympathy + (Keep ? 3 : -4));
	}
	LastRecall.Survived = Against * 2 <= FlatCount;
	Trial = {};
	LastTrial = Month;
	// co sa uz raz prebralo, druhy raz nikoho nezaujima
	for (Resident& R : Residents) R.LastBribe = -1;
	if (!LastRecall.Survived) Over = true;
	return ActionResult::Ok;
}

ActionResult Game::ProposeRules()
{
	if (Over) return ActionResult::GameOver;
	if (Rules) return ActionResult::AlreadyDone;
	if (!RulesProposed && BoardFull()) return ActionResult::AgendaFull;
	RulesProposed = !RulesProposed;
	return ActionResult::Ok;
}

ActionResult Game::Coffee()
{
	if (Over) return ActionResult::GameOver;
	if (CakeBonus > 0) return ActionResult::AlreadyDone;
	if (Fund < 150) return ActionResult::NoMoney;
	Book(Money::Care, -150);
	CakeBonus = 20;
	Count(Deed::Coffee);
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
	R.Convinced = 0;  // kontrola urazi vzdy a sluby prestanu platit
	if (R.Reported == R.Persons && R.ReportedPersonMonths == R.RealPersonMonths)
	{
		R.Sympathy = Clamp100(R.Sympathy - 3);
		return ActionResult::NoMismatch;
	}
	Count(Deed::Verified);
	R.Reported = R.Persons;
	R.ReportedPersonMonths = R.RealPersonMonths;
	R.Sympathy = Clamp100(R.Sympathy - 6);
	return ActionResult::Ok;
}

int Game::RepairCost(Device Which)
{
	static const int Costs[DeviceCount] = {800, 300, 1500, 900, 700};
	return Costs[static_cast<int>(Which)];
}

int Game::Wage(Staff Which) { return Which == Staff::Handyman ? 600 : 400; }

// o kolko klesne nalada, ked sa to pokazi; oprava ju vrati
static const double BreakHit[DeviceCount] = {6, 4, 6, 4, 4};

void Game::Restore(Device Which, double Amount)
{
	DeviceState& D = Devices[static_cast<int>(Which)];
	D.Condition = Clamp100(D.Condition + Amount);
	if (!D.Broken) return;
	D.Broken = false;
	// kto poruchou trpel, tomu sa ulavi
	for (Resident& R : Residents)
		if (Affects(Which, R)) R.Sympathy = Clamp100(R.Sympathy + BreakHit[static_cast<int>(Which)]);
}

void Game::Break(Device Which)
{
	DeviceState& D = Devices[static_cast<int>(Which)];
	if (D.Broken) return;
	D.Broken = true;
	const bool Local = Which == Device::Lift || Which == Device::Door;
	if (Local) D.Entrance = RollInt(Entrances);
	for (Resident& R : Residents)
		if (Affects(Which, R)) R.Sympathy = Clamp100(R.Sympathy - BreakHit[static_cast<int>(Which)]);
	Notes.push_back({NoteKind::Breakdown, static_cast<int>(Which), Local ? D.Entrance : -1});
}

bool Game::Affects(Device Which, const Resident& Who) const
{
	switch (Which)
	{
	case Device::Lift: return Who.Entrance == Devices[0].Entrance && Who.Floor > 2;
	case Device::Door: return Who.Entrance == Devices[1].Entrance;
	case Device::Roof: return Who.Floor >= Floors - 1;
	default: return true;
	}
}

int Game::AffectedCount(Device Which) const
{
	return static_cast<int>(std::count_if(Residents.begin(), Residents.end(), [&](const Resident& R) { return Affects(Which, R); }));
}

double Game::BreakChance(Device Which) const
{
	static const double Base[DeviceCount] = {0.08, 0.22, 0.02, 0.04, 0.04};
	const int I = static_cast<int>(Which);
	if (Devices[I].Broken) return 0.0;
	double Chance = Base[I] + std::max(0.0, 60 - Devices[I].Condition) / 200;
	if (I <= static_cast<int>(Device::Roof) && Done[I]) Chance *= 0.2;  // nove zariadenie sa kazi malokedy
	if (Hired[static_cast<int>(Staff::Handyman)]) Chance /= 2 + Deals[static_cast<int>(Staff::Handyman)].Quality;
	return std::min(0.9, Chance * AgeFactor());
}

double Game::CleanMood() const { return (Cleanliness - 50) / 40; }

double Game::AttendChance(int Flat) const
{
	const Resident& R = Residents[Flat];
	if (IsAlly(R)) return 0.95;
	const bool Stuck = DeviceBroken(Device::Lift) && Affects(Device::Lift, R);  // po schodoch sa mu nechce
	// na schodzu pride radsej ten, koho sa program tyka, ci uz ho tesi alebo hneva
	return std::clamp(R.Sympathy / 100 * 0.8 + std::min(0.12, std::abs(BoardMood(R)) * 0.25) + PosterBonus / 100.0 + (R.LikesCake ? CakeBonus / 100.0 : 0.0) - (Stuck ? 0.35 : 0.0), 0.02, 0.95);
}

ActionResult Game::Repair(Device Which)
{
	if (Over) return ActionResult::GameOver;
	const DeviceState& D = Devices[static_cast<int>(Which)];
	if (!D.Broken && D.Condition >= 90) return ActionResult::NothingToDo;
	if (ActionPoints < 1) return ActionResult::NoActionPoints;
	if (Fund < RepairPrice(Which)) return ActionResult::NoMoney;
	--ActionPoints;
	Book(Money::Repairs, -RepairPrice(Which));
	Restore(Which, 45);
	Count(Deed::Repairs);
	return ActionResult::Ok;
}

std::array<StaffOffer, StaffOffers> Game::OffersFor(Staff Which) const
{
	static const double Rates[StaffOffers] = {0.75, 1.0, 1.35};
	std::array<StaffOffer, StaffOffers> Out;
	const int Salt = OfferSalt[static_cast<int>(Which)];
	for (int I = 0; I < StaffOffers; ++I)
	{
		// stary dom je viac roboty, preto si firmy pytaju viac
		const double Price = Wage(Which) * Rates[I] * (0.92 + (Salt * (I + 3) + I * 5) % 17 / 100.0) * (1 + std::max(0.0, Wear - 20) / 200);
		Out[I] = {static_cast<int>(std::lround(Price / 10)) * 10, I, (Salt + I * 2) % 4};
	}
	return Out;
}

bool Game::CanTender(Staff Which, int Ahead) const
{
	const int I = static_cast<int>(Which);
	return !Hired[I] || (Deals[I].Until > 0 && Deals[I].Until - Month <= Ahead);
}

void Game::StartDeal(Staff Which, int Offer)
{
	const int I = static_cast<int>(Which);
	const StaffOffer Pick = OffersFor(Which)[Offer];
	const int From = Hired[I] ? std::max(Month, Deals[I].Until) : Month;
	Deals[I] = {Pick.Price, Pick.Quality, Pick.Firm, From + StaffMonths};
	Hired[I] = true;
	StaffVote[I] = false;
	OfferSalt[I] = (OfferSalt[I] * 31 + 17 + Month) % 9973;
}

// firmu si spravca vybera sam, len kym mu dom veri; inak o nej rozhodne schodza
ActionResult Game::SignStaff(Staff Which, int Offer)
{
	if (Over) return ActionResult::GameOver;
	if (Offer < 0 || Offer >= StaffOffers) return ActionResult::NothingToDo;
	if (!CanTender(Which, 2)) return ActionResult::NotYet;
	if (AverageSympathy() < StaffTrust) return ActionResult::NeedVote;
	if (Fund < OffersFor(Which)[Offer].Price) return ActionResult::NoMoney;
	StartDeal(Which, Offer);
	return ActionResult::Ok;
}

ActionResult Game::ToggleStaffVote(Staff Which)
{
	if (Over) return ActionResult::GameOver;
	bool& On = StaffVote[static_cast<int>(Which)];
	if (!On && !CanTender(Which, 6)) return ActionResult::NotYet;
	if (!On && BoardFull()) return ActionResult::AgendaFull;
	On = !On;
	return ActionResult::Ok;
}

ActionResult Game::DismissStaff(Staff Which)
{
	if (Over) return ActionResult::GameOver;
	const int I = static_cast<int>(Which);
	if (!Hired[I]) return ActionResult::NothingToDo;
	const int Fine = StaffCost(Which) * 2;
	if (Fund < Fine) return ActionResult::NoMoney;
	Book(Money::Wages, -Fine);
	Hired[I] = false;
	return ActionResult::Ok;
}

void Game::StaffTick()
{
	for (int I = 0; I < StaffCount; ++I)
	{
		if (!Hired[I] || Deals[I].Until == 0) continue;
		const int Left = Deals[I].Until - Month;
		if (Left <= 0)
		{
			Hired[I] = false;
			Notes.push_back({NoteKind::StaffEnded, I, -1});
		}
		else if (Left <= 2) Notes.push_back({NoteKind::StaffEnding, I, Left});
	}
}

LevelInfo Game::LevelData(int Which)
{
	static const LevelInfo Data[LevelCount + 1] = {
		{0, 0, 0, 0}, {0, 0, 0, 0},
		{45000, 16, 0, -4},      // nadstavba
		{60000, 28, 0, -5},      // druhy blok
		{50000, 0, 500, 5},      // lanovka
		{70000, 0, 900, 6},      // akvapark na streche
		{75000, 0, 900, 4},      // metro v pivnici
		{85000, 0, 1100, 5},     // hrad
		{100000, 0, 1500, 0},    // kozmodrom
		{110000, 0, 900, 4},     // dom na nohach
		{130000, 0, 0, 20}};     // let na Mars
	return Data[std::clamp(Which, 0, LevelCount)];
}

bool Game::LevelReady() const { return Level == 1 ? ProjectsDone() == GoalCount && !Contest.Active : LevelBuilt; }

ActionResult Game::ToggleLevel()
{
	if (Over) return ActionResult::GameOver;
	if (Level < 2 || LevelBuilt) return ActionResult::NothingToDo;
	if (!LevelProposed && BoardFull()) return ActionResult::AgendaFull;
	LevelProposed = !LevelProposed;
	return ActionResult::Ok;
}

int Game::LevelsNet() const
{
	int Net = 0;
	for (int I = 2; I < Level + (LevelBuilt ? 1 : 0); ++I) Net += LevelData(I).Flats * Fee + LevelData(I).Monthly;
	return Net;
}

void Game::FinishLevel()
{
	if (Level == LevelCount)
	{
		Won = true;
		Notes.push_back({NoteKind::GoalWon, -1, -1});
		return;
	}
	Notes.push_back({NoteKind::LevelDone, Level, -1});
	++Level;
	LevelBuilt = false;
	LevelProposed = false;
	Deadline = (Month + LevelMonths + 5) / 6 * 6;
	for (Resident& R : Residents) R.Convinced &= ~(1 << LobbyLevel);
}

double Game::AgeFactor() const { return 1 + std::max(0.0, Wear - 20) / 50; }

int Game::RepairPrice(Device Which) const
{
	return static_cast<int>(std::lround(RepairCost(Which) * (1 + std::max(0.0, Wear - 20) / 100) / 10)) * 10;
}

int Game::OverhaulCost() const { return 5000 + (Level - 1) * 1500; }

ActionResult Game::Overhaul()
{
	if (Over) return ActionResult::GameOver;
	if (Wear < 30) return ActionResult::NothingToDo;
	if (ActionPoints < 1) return ActionResult::NoActionPoints;
	if (Fund < OverhaulCost()) return ActionResult::NoMoney;
	--ActionPoints;
	Book(Money::Repairs, -OverhaulCost());
	Wear = std::max(10.0, Wear - 30);
	for (DeviceState& D : Devices)
		if (!D.Broken) D.Condition = std::max(D.Condition, 80.0);
	Count(Deed::Repairs);
	return ActionResult::Ok;
}

ActionResult Game::SetFee(int Euros)
{
	if (Over) return ActionResult::GameOver;
	if (Euros > Fee) return ActionResult::NeedVote;
	Fee = std::clamp(Euros, MinFee, MaxFee);
	return ActionResult::Ok;
}

ActionResult Game::ProposeFee(int Euros)
{
	if (Over) return ActionResult::GameOver;
	if (Euros <= Fee || Euros > MaxFee) return ActionResult::NothingToDo;
	if (!FeeProposed && BoardFull()) return ActionResult::AgendaFull;
	const int Next = Euros == FeeProposed ? 0 : Euros;
	// kto suhlasil s mensou sumou, o vyssej chce pocut znova
	if (Next == 0 || Next > FeeProposed)
		for (Resident& R : Residents) R.Convinced &= ~(1 << LobbyFee);
	FeeProposed = Next;
	return ActionResult::Ok;
}

double Game::FeeChance(int Flat) const
{
	if (!IsFlat(Flat)) return 0.0;
	if (Backs(Residents[Flat], LobbyFee)) return 1.0;
	const int Rise = FeeProposed ? FeeProposed - Fee : 5;
	return std::clamp(LobbyChance(Flat) - 0.1 - (Rise - 5) * 0.015, 0.05, 0.95);
}

ActionResult Game::AdviseFee(int Flat)
{
	if (Over) return ActionResult::GameOver;
	if (!IsFlat(Flat)) return ActionResult::NoFlatSelected;
	if (!FeeProposed) return ActionResult::NothingToDo;
	Resident& R = Residents[Flat];
	if (Backs(R, LobbyFee) || R.LastLobby == Month) return ActionResult::AlreadyDone;
	if (FeeTalks < 1) return ActionResult::NoTalks;
	--FeeTalks;
	R.LastLobby = Month;
	if (Roll() >= FeeChance(Flat))
	{
		R.Sympathy = Clamp100(R.Sympathy - 2);
		return ActionResult::Refused;
	}
	R.Convinced |= 1 << LobbyFee;
	return ActionResult::Ok;
}

int Game::FeeVotes() const
{
	return static_cast<int>(std::count_if(Residents.begin(), Residents.end(), [this](const Resident& R) { return Backs(R, LobbyFee); }));
}

ActionResult Game::TakeLoan()
{
	if (Over) return ActionResult::GameOver;
	if (Loan + LoanStep > LoanLimit()) return ActionResult::LoanLimit;
	Loan += LoanStep;
	Book(Money::LoanIn, LoanStep);
	return ActionResult::Ok;
}

ActionResult Game::RepayLoan()
{
	if (Over) return ActionResult::GameOver;
	const int Amount = std::min(Loan, LoanStep);
	if (Amount == 0) return ActionResult::NothingToDo;
	if (Fund < Amount) return ActionResult::NoMoney;
	Loan -= Amount;
	Book(Money::LoanOut, -Amount);
	return ActionResult::Ok;
}

void Game::Book(Money What, int Amount)
{
	Fund += Amount;
	ThisMonth[static_cast<int>(What)] += Amount;
}

int Game::AdvertIncome(Advert Which)
{
	static const int Amounts[AdvertCount] = {250, 320, 180, 220, 500, 420, 300, 700, 600, 900, 380, 450, 350};
	return Amounts[static_cast<int>(Which)];
}

double Game::AdvertMood(Advert Which, int Camp)
{
	// seniori, rodiny, mladi, frflosi
	static const double Mood[AdvertCount][CampCount] = {
		{-0.2, -0.2, -0.2, -0.3},
		{-0.4, -0.3, -0.1, -0.5},
		{0.0, -0.1, -0.4, -0.2},
		{-0.1, -0.6, 0.0, -0.3},
		{-1.2, -0.7, 0.2, -0.6},
		{-0.5, -0.6, -0.4, -0.6},
		{-0.3, -1.0, 0.2, -0.8},
		{-1.0, -0.8, -0.9, -1.6},
		{-1.3, -0.5, 0.4, -0.8},
		{-1.8, -1.6, 0.3, -1.4},
		{-0.9, -0.3, 0.4, -0.9},
		{-0.1, -0.8, -0.8, 0.2},
		{0.4, -0.4, -0.3, -1.0},
	};
	return Mood[static_cast<int>(Which)][Camp];
}

double Game::LobbyChance(int Flat) const
{
	if (!IsFlat(Flat)) return 0.0;
	const Resident& R = Residents[Flat];
	return std::clamp(0.3 + R.Sympathy / 100 * 0.7 - (R.Grumpy ? 0.15 : 0.0), 0.05, 0.95);
}

ActionResult Game::Lobby(int Flat, int Topic)
{
	if (Over) return ActionResult::GameOver;
	if (!IsFlat(Flat)) return ActionResult::NoFlatSelected;
	if (Topic < 0 || Topic >= LobbyCount || Topic == LobbyCancel || Topic == static_cast<int>(Project::Door)) return ActionResult::NothingToDo;
	if (Topic == LobbyDemand && !Gossip.Agreed) return ActionResult::NothingToDo;
	if ((Topic == LobbyFee || Topic == LobbyLevel) && !TopicOpen(Topic)) return ActionResult::NothingToDo;
	Resident& R = Residents[Flat];
	if (R.LastVisitMonth != Month) return ActionResult::NeedVisit;
	if (R.LastLobby == Month || Backs(R, Topic)) return ActionResult::AlreadyDone;
	const double Chance = Topic == LobbyFee ? FeeChance(Flat) : LobbyChance(Flat);
	R.LastLobby = Month;
	if (Roll() >= Chance)
	{
		Object(Flat, Topic);
		R.Sympathy = Clamp100(R.Sympathy - 2);
		return ActionResult::Refused;
	}
	R.Convinced |= 1 << Topic;
	// kamaratom to povie pri kave
	for (int F : R.Friends) Residents[F].Convinced |= 1 << Topic;
	return ActionResult::Ok;
}

bool Game::TopicOpen(int Topic) const
{
	if (Topic < 0 || Topic >= LobbyCount) return false;
	if (Topic == LobbyMars) return !Done[static_cast<int>(Project::MarsAntenna)];
	if (Topic < LobbyRules) return IsOffered(static_cast<Project>(Topic)) && !Done[Topic];
	if (Topic == LobbyRules) return !Rules;
	if (Topic == LobbyWall) return Month >= WallBan;
	if (Topic == LobbyDemand) return Gossip.Agreed;
	if (Topic == LobbyLevel) return Level > 1 && !LevelBuilt;
	if (Topic == LobbyFee) return FeeProposed > 0;
	if (Topic == LobbyCancel) return Folly.Active;
	return static_cast<int>(Basement) != Topic - LobbyTenant;
}

int Game::ObjectionOf(int Flat) const
{
	const Resident& R = Residents[Flat];
	return TopicOpen(R.Objection) && !Backs(R, R.Objection) ? R.Objection : -1;
}

int Game::BrokenFor(const Resident& Who) const
{
	const Season Now = SeasonOf(Month);
	int Bits = 0;
	for (int I = 0; I < DeviceCount; ++I)
	{
		if (static_cast<Device>(I) == Device::Heating && Now != Season::Winter && Now != Season::Autumn) continue;
		if (Devices[I].Broken && Affects(static_cast<Device>(I), Who)) Bits |= 1 << I;
	}
	return Bits;
}

bool Game::ReasonHolds(int Flat, Reason Why) const
{
	const Resident& R = Residents[Flat];
	switch (Why)
	{
	case Reason::Noise: return R.Tension >= 25;
	case Reason::Broken: return BrokenFor(R) != 0;
	case Reason::Dirty: return Cleanliness < 40;
	case Reason::Unhappy: return R.Sympathy < 50;
	default: return true;
	}
}

void Game::Object(int Flat, int Topic)
{
	Residents[Flat].Objection = Topic;
	for (int I = 0; I < ReasonCount; ++I)
		if (ReasonHolds(Flat, static_cast<Reason>(I))) { Residents[Flat].Why = static_cast<Reason>(I); return; }
}

Approach Game::ApproachTo(int Flat) const
{
	const double Mood = Residents[Flat].Sympathy;
	return Mood < 40 ? Approach::Apologise : Mood < 70 ? Approach::Help : Approach::Ask;
}

double Game::ReconsiderChance(int Flat) const
{
	const Resident& R = Residents[Flat];
	if (ApproachTo(Flat) == Approach::Apologise) return 0.0;  // najprv nech sa prestane hnevat
	return std::min(0.95, LobbyChance(Flat) + (ReasonHolds(Flat, R.Why) ? 0.0 : 0.3));
}

ActionResult Game::Reconsider(int Flat)
{
	if (Over) return ActionResult::GameOver;
	if (!IsFlat(Flat)) return ActionResult::NoFlatSelected;
	const int Topic = ObjectionOf(Flat);
	if (Topic < 0) return ActionResult::NothingToDo;
	Resident& R = Residents[Flat];
	// hluk, poruchu a spinu treba najprv naozaj vyriesit
	if (R.Why < Reason::Unhappy && ReasonHolds(Flat, R.Why)) return ActionResult::NotYet;
	if (R.LastLobby == Month) return ActionResult::AlreadyDone;
	if (ActionPoints < 1) return ActionResult::NoActionPoints;
	const Approach How = ApproachTo(Flat);
	const double Chance = ReconsiderChance(Flat);
	--ActionPoints;
	R.LastLobby = Month;
	if (How == Approach::Apologise) R.Sympathy = Clamp100(R.Sympathy + 8);
	if (How == Approach::Help) R.Sympathy = Clamp100(R.Sympathy + 6);
	if (Roll() >= Chance)
	{
		if (How != Approach::Ask) return ActionResult::Softened;
		R.Sympathy = Clamp100(R.Sympathy - 2);
		return ActionResult::Refused;
	}
	R.Convinced |= 1 << Topic;
	for (int F : R.Friends) Residents[F].Convinced |= 1 << Topic;
	R.Objection = -1;
	R.Sympathy = Clamp100(R.Sympathy + 3);
	return ActionResult::Ok;
}

ActionResult Game::ProposeWall()
{
	if (Over) return ActionResult::GameOver;
	if (Month < WallBan) return ActionResult::Banned;
	if (WallAllowed) return ActionResult::AlreadyDone;
	if (!WallProposed && BoardFull()) return ActionResult::AgendaFull;
	WallProposed = !WallProposed;
	return ActionResult::Ok;
}

ActionResult Game::ProposeTenant(Tenant Which)
{
	if (Over) return ActionResult::GameOver;
	if (Which == Tenant::Nobody || Which == Basement) return ActionResult::NothingToDo;
	if (TenantProposed == Tenant::Nobody && BoardFull()) return ActionResult::AgendaFull;
	TenantProposed = TenantProposed == Which ? Tenant::Nobody : Which;
	return ActionResult::Ok;
}

ActionResult Game::EvictTenant()
{
	if (Over) return ActionResult::GameOver;
	if (Basement == Tenant::Nobody) return ActionResult::NothingToDo;
	if (Basement == Tenant::Shelter)
		for (Resident& R : Residents) R.Sympathy = Clamp100(R.Sympathy - (R.Grumpy ? 0 : 6));
	Basement = Tenant::Nobody;
	return ActionResult::Ok;
}

ActionResult Game::RemovePhotos()
{
	if (Over) return ActionResult::GameOver;
	if (!PhotosUp) return ActionResult::NothingToDo;
	if (ActionPoints < 1) return ActionResult::NoActionPoints;
	--ActionPoints;
	PhotosUp = false;
	return ActionResult::Ok;
}

int Game::TenantIncome(Tenant Which)
{
	static const int Amounts[TenantCount] = {0, 300, 1000, 400, 0};
	return Amounts[static_cast<int>(Which)];
}

int Game::StaffCost(Staff Which) const
{
	return Deals[static_cast<int>(Which)].Price + (Which == Staff::Cleaner && Basement == Tenant::Shelter ? 250 : 0);
}

double Game::AlienVisitChance() const
{
	return (Done[static_cast<int>(Project::MarsAntenna)] ? 0.5 : 0.04) + (Basement == Tenant::Aliens ? 0.25 : 0.0);
}

void Game::AlienVisitTick()
{
	if (Roll() >= AlienVisitChance()) return;
	const AlienVisit What = static_cast<AlienVisit>(RollInt(AlienVisitCount));
	int Who = -1;
	auto Cheer = [this](ResidentType Type, double By) {
		for (Resident& R : Residents)
			if (R.Type == Type) R.Sympathy = Clamp100(R.Sympathy + By);
	};
	switch (What)
	{
	case AlienVisit::FixedDevices:
		for (int I = 0; I < DeviceCount; ++I)
			if (Devices[I].Broken) Restore(static_cast<Device>(I), 60);
		for (DeviceState& D : Devices) D.Condition = Clamp100(D.Condition + 10);
		break;
	case AlienVisit::TookLitter: Cleanliness = Clamp100(Cleanliness + 40); break;
	case AlienVisit::CheeredGrump:  // unesu najnespokojnejsieho a vratia ho vysmiateho
		Who = 0;
		for (int I = 1; I < FlatCount; ++I)
			if (Residents[I].Sympathy < Residents[Who].Sympathy) Who = I;
		Residents[Who].Sympathy = 90;
		Residents[Who].Grumpy = false;
		break;
	case AlienVisit::KidsRide: Cheer(ResidentType::Family, 6); break;
	case AlienVisit::CropCircle: for (Resident& R : Residents) R.Sympathy = Clamp100(R.Sympathy + 2); break;
	case AlienVisit::LoudParty: Cheer(ResidentType::Young, 5); Cheer(ResidentType::Senior, -4); break;
	}
	Notes.push_back({NoteKind::AlienLanded, static_cast<int>(What), Who});
}

void Game::TenantTick()
{
	if (Basement == Tenant::Aliens)
	{
		// opravia jednu poruchu mesacne zadarmo a zvysok doladia
		for (int I = 0; I < DeviceCount; ++I)
			if (Devices[I].Broken)
			{
				Restore(static_cast<Device>(I), 45);
				Notes.push_back({NoteKind::AlienRepair, I, -1});
				break;
			}
		for (DeviceState& D : Devices) D.Condition = Clamp100(D.Condition + 2);
	}
	if (Basement == Tenant::Shelter) Cleanliness = Clamp100(Cleanliness - 6);
	if (Basement == Tenant::PhotoClub && !PhotosUp && Roll() < 0.35)
	{
		PhotosUp = true;
		Notes.push_back({NoteKind::PhotosHung, -1, -1});
	}
}

ActionResult Game::SetAdvert(Advert Which)
{
	if (Over) return ActionResult::GameOver;
	if (Month < WallBan) return ActionResult::Banned;
	if (!WallAllowed) return ActionResult::NotApproved;
	Petition = false;  // peticia plati len proti tomu, co prave visi
	bool& Hanging = Contracts[static_cast<int>(Contract::Banner)];
	Hanging = !(Hanging && Wall == Which);
	Wall = Which;
	return ActionResult::Ok;
}

int Game::ContractAmount(Contract Which) const
{
	if (Which == Contract::Banner) return PhotosUp ? 0 : AdvertIncome(Wall);
	return Which == Contract::Insurance ? -120 : 180;
}

ActionResult Game::SetContract(Contract Which, bool Active)
{
	if (Over) return ActionResult::GameOver;
	bool& Current = Contracts[static_cast<int>(Which)];
	if (Current == Active) return ActionResult::NothingToDo;
	if (Which == Contract::CellarBand && Active && Basement != Tenant::Nobody) return ActionResult::Occupied;
	Current = Active;
	return ActionResult::Ok;
}

int Game::ProjectsNet() const
{
	int Net = 0;
	for (int I = 0; I < ProjectCount; ++I)
		if (Done[I]) Net += ProjectAmount(static_cast<Project>(I));
	if (Folly.Active) Net += FollyEffect(Folly.Instead).Monthly;
	return Net + LevelsNet();
}

int Game::MonthlyNet() const
{
	int Net = FlatCount * Fee + ProjectsNet() - Loan / 100;
	for (int I = 0; I < StaffCount; ++I)
		if (Hired[I]) Net -= StaffCost(static_cast<Staff>(I));
	for (int I = 0; I < ContractCount; ++I)
		if (Contracts[I]) Net += ContractAmount(static_cast<Contract>(I));
	return Net + TenantIncome(Basement);
}

int Game::ProjectsDone() const
{
	int Count = 0;
	for (int I = 0; I < ProjectCount; ++I)
		if (Done[I] && IsGoal(static_cast<Project>(I))) ++Count;
	return Count;
}

double Game::Support(Project Which) const { return BoardSupport(static_cast<int>(Which)); }

void Game::StartFlood(int UpperFlat)
{
	if (Leak.Active || !IsFlat(UpperFlat) || Residents[UpperFlat].Floor < 2) return;
	const Resident& Up = Residents[UpperFlat];
	Leak = {true, UpperFlat, FlatIndex(Up.Entrance, Up.Floor - 1, Up.Flat), Month,
		Contracts[static_cast<int>(Contract::Insurance)]};
	Resident& Down = Residents[Leak.Lower];
	Down.Sympathy = Clamp100(Down.Sympathy - 12);
	Down.Tension = Clamp100(Down.Tension + 40);
	Notes.push_back({NoteKind::Flooded, Leak.Upper, Leak.Lower});
}

ActionResult Game::ResolveFlood(FloodFix How)
{
	if (Over) return ActionResult::GameOver;
	if (!Leak.Active) return ActionResult::NothingToDo;
	Resident& Up = Residents[Leak.Upper];
	Resident& Down = Residents[Leak.Lower];
	if (How == FloodFix::CulpritPays)
	{
		// zadarmo, ale treba ho presvedcit a nikdy vam to nezabudne
		if (ActionPoints < 1) return ActionResult::NoActionPoints;
		--ActionPoints;
		Up.Sympathy = Clamp100(Up.Sympathy - 12);
		Up.Tension = Clamp100(Up.Tension + 15);
	}
	else
	{
		const bool Insurance = How == FloodFix::InsurancePays;
		if (Insurance && !Leak.Insured) return ActionResult::NothingToDo;
		const int Cost = Insurance ? FloodDeductible : FloodFundCost;
		if (Fund < Cost) return ActionResult::NoMoney;
		Book(Money::Damage, -Cost);
		Up.Sympathy = Clamp100(Up.Sympathy + 3);
	}
	Down.Sympathy = Clamp100(Down.Sympathy + 14);
	Down.Tension = Clamp100(Down.Tension - 35);
	Leak.Active = false;
	Count(Deed::Flood);
	return ActionResult::Ok;
}

double Game::FacadeChance(int Flat, int Which) const
{
	if (!IsFlat(Flat)) return 0.0;
	const Resident& R = Residents[Flat];
	if (R.FacadeChoice == Which || IsAlly(R)) return 1.0;
	// spokojny sused na spravcu da; vlastneho sna sa vzdava tazsie
	double Chance = 0.1 + R.Sympathy / 100 * 0.8;
	if (R.Grumpy) Chance -= 0.15;
	if (R.FacadeChoice == R.FavouriteFacade) Chance -= 0.1;
	for (int F : R.Friends)
		if (Residents[F].FacadeChoice == Which) { Chance += 0.1; break; }
	return std::clamp(Chance, 0.05, 0.95);
}

ActionResult Game::AdviseFacade(int Flat, int Which)
{
	if (Over) return ActionResult::GameOver;
	if (!Contest.Active || Which < 0 || Which >= FacadeCount) return ActionResult::NothingToDo;
	if (!IsFlat(Flat)) return ActionResult::NoFlatSelected;
	Resident& R = Residents[Flat];
	if (R.LastFacadeTalk == Month) return ActionResult::AlreadyDone;
	if (Contest.Talks < 1) return ActionResult::NoTalks;
	--Contest.Talks;
	const double Chance = FacadeChance(Flat, Which);
	R.LastFacadeTalk = Month;
	R.FacadeKnown = true;
	if (Roll() >= Chance)
	{
		R.Sympathy = Clamp100(R.Sympathy - 1);
		return ActionResult::Refused;
	}
	R.FacadeChoice = Which;
	return ActionResult::Ok;
}

std::array<int, FacadeCount> Game::CountFacadeVotes() const
{
	std::array<int, FacadeCount> Votes{};
	for (const Resident& R : Residents) ++Votes[R.FacadeChoice];
	return Votes;
}

void Game::FinishFacadeContest()
{
	// hlasuju pisomne vsetky byty, pri rovnosti rozhodne zreb
	FacadeTally = CountFacadeVotes();
	const int Best = *std::max_element(FacadeTally.begin(), FacadeTally.end());
	std::vector<int> Leaders;
	for (int I = 0; I < FacadeCount; ++I)
		if (FacadeTally[I] == Best) Leaders.push_back(I);
	Facade = Leaders[RollInt(static_cast<int>(Leaders.size()))];
	for (Resident& R : Residents) R.Sympathy = Clamp100(R.Sympathy + (R.FacadeChoice == Facade ? 5 : -2));
	Contest = {};
	Notes.push_back({NoteKind::FacadeChosen, Facade, -1});
}

void Game::FloodTick()
{
	if (Leak.Active)
	{
		Resident& Down = Residents[Leak.Lower];
		Down.Sympathy = Clamp100(Down.Sympathy - 5);
		if (Month - Leak.Since < FloodPatience) return;
		Book(Money::Damage, -std::min(Fund, FloodCourtCost));
		Notes.push_back({NoteKind::FloodCourt, Leak.Upper, Leak.Lower});
		Leak.Active = false;
		return;
	}
	const DeviceState& Pipes = Devices[static_cast<int>(Device::Pipes)];
	const double Chance = 0.05 + (Pipes.Condition < 50 ? 0.05 : 0.0) + (Pipes.Broken ? 0.1 : 0.0);
	if (Roll() < Chance) StartFlood(FlatIndex(RollInt(Entrances), 2 + RollInt(Floors - 1), RollInt(FlatsPerFloor)));
}

int Game::Rating() const
{
	double Condition = 0;
	int Broken = 0;
	for (const DeviceState& D : Devices)
	{
		Condition += D.Condition;
		if (D.Broken) ++Broken;
	}
	const double Value = AverageSympathy() * 6 + Condition / DeviceCount * 2 + Cleanliness * 2
		- Broken * 50 - Loan / 200.0;
	return static_cast<int>(std::clamp(Value, 0.0, 999.0));
}

Thought Game::ThoughtOf(int Flat) const
{
	if (!IsFlat(Flat)) return Thought::Content;
	const Resident& R = Residents[Flat];
	const Season Now = SeasonOf(Month);
	if (DeviceBroken(Device::Heating) && (Now == Season::Winter || Now == Season::Autumn)) return Thought::NoHeat;
	if (DeviceBroken(Device::Lift) && Affects(Device::Lift, R)) return Thought::LiftBroken;
	if (DeviceBroken(Device::Roof) && Affects(Device::Roof, R)) return Thought::Leak;
	if (DeviceBroken(Device::Door) && Affects(Device::Door, R)) return Thought::DoorBroken;
	if (DeviceBroken(Device::Pipes)) return Thought::Pipes;
	if (R.Tension >= 40) return Thought::Noise;
	if (Cleanliness < 30) return Thought::Dirty;
	if (Contracts[static_cast<int>(Contract::Banner)] && R.Sympathy < 60 && AdvertMood(Wall, CampOf(R)) <= -0.6) return Thought::Advert;
	if (Basement == Tenant::Restaurant && R.Floor <= 2) return Thought::Smell;
	if (Basement == Tenant::Aliens && R.Floor >= 6) return Thought::Ufo;
	if (Fee >= 35) return Thought::FeeTooHigh;
	if (R.Sympathy < 35) return Thought::Angry;
	if (Basement == Tenant::PhotoClub && Flat % 5 == Month % 5) return Thought::Photos;
	if (!R.Friends.empty()) return Thought::Friends;
	return Thought::Content;
}

// udrzbar opravi vsetko este v ten isty mesiac, material za polovicu a bez akcii spravcu
void Game::HandymanTick()
{
	if (!Hired[static_cast<int>(Staff::Handyman)]) return;
	for (int I = 0; I < DeviceCount; ++I)
	{
		const Device Which = static_cast<Device>(I);
		if (!Devices[I].Broken || Fund < RepairPrice(Which) / 2) continue;
		if (Deals[static_cast<int>(Staff::Handyman)].Quality == 0 && Roll() < 0.4) continue;  // lacna firma obcas nepride
		Book(Money::Repairs, -RepairPrice(Which) / 2);
		Restore(Which, 35);
		Notes.push_back({NoteKind::Repaired, I, -1});
	}
}

void Game::HouseTick()
{
	const bool Handyman = Hired[static_cast<int>(Staff::Handyman)];
	for (int I = 0; I < DeviceCount; ++I)
	{
		DeviceState& D = Devices[I];
		// po velkej oprave sa zariadenie opotrebuva pomalsie
		const bool Renewed = I <= static_cast<int>(Device::Roof) && Done[I];
		D.Condition = Clamp100(D.Condition - (1 + Roll() * 3) * (Renewed ? 0.3 : 1.0) + (Handyman ? 4 : 0));
		if (Roll() < BreakChance(static_cast<Device>(I))) Break(static_cast<Device>(I));
	}
	HandymanTick();
	// cez rozbite dvere sa nosi blato aj cudzi ludia
	Cleanliness = Clamp100(Cleanliness - 10 - (DeviceBroken(Device::Door) ? 8 : 0) + (Hired[static_cast<int>(Staff::Cleaner)] ? 22 + 8 * Deals[static_cast<int>(Staff::Cleaner)].Quality : 0));
	Wear = Clamp100(Wear + 0.4 + 0.04 * (Level - 1));
}

int Game::RequestCost(RequestKind Kind)
{
	static const int Costs[RequestKindCount] = {900, 1200, 500, 3500, 4000, 1800, 6000, 2500, 300, 700};
	return Costs[static_cast<int>(Kind)];
}

double Game::RequestInterest(const Resident& Who, RequestKind Kind)
{
	const bool Senior = Who.Type == ResidentType::Senior;
	const bool Family = Who.Type == ResidentType::Family;
	const bool Young = Who.Type == ResidentType::Young;
	switch (Kind)
	{
	case RequestKind::HeatedBench: return Senior ? 0.3 : 0.0;
	case RequestKind::LiftKaraoke: return Young ? 0.35 : Senior ? -0.25 : 0.0;
	case RequestKind::LawnGoat: return Family ? 0.25 : Senior ? 0.1 : -0.05;
	case RequestKind::RoofBeach: return Young ? 0.3 : Senior ? -0.2 : 0.05;
	case RequestKind::TrashSlide: return Family ? 0.3 : Senior ? -0.2 : 0.1;
	case RequestKind::PigeonRadar: return Senior ? 0.25 : 0.0;
	case RequestKind::BeerPipe: return Young ? 0.3 : Family ? -0.15 : 0.0;
	case RequestKind::ManagerStatue: return Senior ? 0.05 : 0.0;
	case RequestKind::SlipperPatrol: return Senior ? 0.3 : Young ? -0.3 : 0.0;
	case RequestKind::TelenovelaDish: return Senior ? 0.35 : 0.0;
	}
	return 0.0;
}

void Game::ApplyRequestEffect(RequestKind Kind)
{
	// splnene zelania maju svoje nasledky
	switch (Kind)
	{
	case RequestKind::LawnGoat:
		Cleanliness = Clamp100(Cleanliness - 15);
		break;
	case RequestKind::RoofBeach:
	{
		DeviceState& Roof = Devices[static_cast<int>(Device::Roof)];
		Roof.Condition = Clamp100(Roof.Condition - 20);
		break;
	}
	case RequestKind::LiftKaraoke:
		for (Resident& R : Residents)
			if (R.Type == ResidentType::Senior) R.Tension = Clamp100(R.Tension + 15);
		break;
	case RequestKind::SlipperPatrol:
		for (Resident& R : Residents) R.Tension = std::max(0.0, R.Tension - 15);
		break;
	default:
		break;
	}
}

void Game::AddRequest(int Flat, RequestKind Kind)
{
	if (!IsFlat(Flat) || static_cast<int>(Requests.size()) >= MaxOpenRequests) return;
	for (const Request& Q : Requests)
		if (Q.Kind == Kind) return;  // o tom uz niekto ziadal
	Requests.push_back({NextRequestId++, Flat, Kind, RequestState::Waiting, Month});
	Notes.push_back({NoteKind::NewRequest, Flat, static_cast<int>(Kind)});
}

ActionResult Game::CollectRequests()
{
	if (Over) return ActionResult::GameOver;
	const bool Any = std::any_of(Requests.begin(), Requests.end(),
		[](const Request& Q) { return Q.State == RequestState::Waiting; });
	if (!Any) return ActionResult::NothingToDo;
	if (ActionPoints < 1) return ActionResult::NoActionPoints;
	--ActionPoints;
	for (Request& Q : Requests)
		if (Q.State == RequestState::Waiting) Q.State = RequestState::Collected;
	return ActionResult::Ok;
}

bool Game::ToggleRequest(int Id)
{
	for (Request& Q : Requests)
	{
		if (Q.Id != Id) continue;
		if (Gossip.Agreed && Q.Kind == Gossip.Demand) return true;  // slub sa neda stiahnut
		if (Q.State == RequestState::OnAgenda)
		{
			Q.State = RequestState::Collected;
			return false;
		}
		if (Q.State != RequestState::Collected || BoardFull()) return false;
		Q.State = RequestState::OnAgenda;
		return true;
	}
	return false;
}

void Game::RequestTick()
{
	// vybavuju sa len poziadavky, na ktore sa este caka
	for (auto It = Requests.begin(); It != Requests.end();)
	{
		if (Month - It->Created < RequestPatience || (Gossip.Agreed && It->Kind == Gossip.Demand))
		{
			++It;
			continue;
		}
		Residents[It->Flat].Sympathy = Clamp100(Residents[It->Flat].Sympathy - 6);
		Notes.push_back({NoteKind::RequestExpired, It->Flat, static_cast<int>(It->Kind)});
		It = Requests.erase(It);
	}
	if (Roll() < 0.7)
	{
		const int Flat = RollInt(FlatCount);
		// kazdy ziada najma to, co sa ho tyka
		for (int Try = 0; Try < 4; ++Try)
		{
			const RequestKind Kind = static_cast<RequestKind>(RollInt(RequestKindCount));
			if (RequestInterest(Residents[Flat], Kind) < 0) continue;
			AddRequest(Flat, Kind);
			break;
		}
	}
}

// slub sa nepodarilo splnit: svedok to vynesie este tento mesiac
void Game::BreakPromise()
{
	Gossip.Agreed = false;
	Gossip.Since = std::max(0, Month - RumourMonths);
}

void Game::VoteRequests(Meeting& M, const std::vector<int>& Present)
{
	for (auto It = Requests.begin(); It != Requests.end();)
	{
		if (It->State != RequestState::OnAgenda)
		{
			++It;
			continue;
		}
		const RequestKind Kind = It->Kind;
		const int Flat = It->Flat;
		const bool Promised = Gossip.Agreed && Gossip.Demand == Kind;
		if (Fund < RequestCost(Kind))
		{
			// ostava v zapisniku na dalsiu schodzu
			if (Promised) BreakPromise();
			M.Requests.push_back({Kind, Flat, VoteOutcome::NoMoney, 0});
			It->State = RequestState::Collected;
			++It;
			continue;
		}
		int Yes = 0;
		for (int I : Present)
			if (Roll() < RequestVoteChance(I, Kind))
				++Yes;
		const bool Pass = Yes * 2 > static_cast<int>(Present.size());
		if (Pass)
		{
			Book(Money::Requests, -RequestCost(Kind));
			ApplyRequestEffect(Kind);
			Built[static_cast<int>(Kind)] = true;
			for (Resident& R : Residents)
				R.Sympathy = Clamp100(R.Sympathy + std::max(0.0, RequestInterest(R, Kind)) * 10);
		}
		Residents[Flat].Sympathy = Clamp100(Residents[Flat].Sympathy + (Pass ? 8 : -5));
		if (Promised && Pass) EndGossip();
		else if (Promised) BreakPromise();
		M.Requests.push_back({Kind, Flat, Pass ? VoteOutcome::Approved : VoteOutcome::Rejected, Yes});
		It = Requests.erase(It);
	}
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
	if (!IsOffered(Which) || Done[static_cast<int>(Which)] || BoardFull()) return false;
	if (Folly.Active && Folly.Instead == Which) return false;  // najprv treba zrusit, co je na jeho mieste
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
	if (Which == HouseEvent::LiftBroken)
	{
		if (!Hired[static_cast<int>(Staff::Handyman)] || Roll() < 1.0 / 3) Break(Device::Lift);
		return;
	}
	const bool RoofDone = Done[static_cast<int>(Project::Roof)];
	const bool Insulated = Done[static_cast<int>(Project::Insulation)];
	if ((Which == HouseEvent::RoofLeak && RoofDone) || (Which == HouseEvent::ColdFlats && Insulated)) return;
	Notes.push_back({NoteKind::Event, static_cast<int>(Which), -1});
	switch (Which)
	{
	case HouseEvent::LiftBroken:
		break;
	case HouseEvent::DogComplaint:
		Residents[RollInt(FlatCount)].Sympathy -= 5;
		break;
	case HouseEvent::GreenGrant:
		Book(Money::Gifts, 500);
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
		if (Which == HouseEvent::CleanupDay) Cleanliness = Clamp100(Cleanliness + 25);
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
	if (Counter.Active && Counter.Leader == Flat) Counter.Active = false;  // odstahoval sa aj s napadom
	const Resident Old = Residents[Flat];
	Residents[Flat] = NewResident(Old.Entrance, Old.Floor, Old.Flat);
	Residents[Flat].RealPersonMonths = Old.RealPersonMonths;
	Residents[Flat].ReportedPersonMonths = Old.ReportedPersonMonths;
	for (Resident& R : Residents)
		R.Friends.erase(std::remove(R.Friends.begin(), R.Friends.end(), Flat), R.Friends.end());
	if (Leak.Active && (Leak.Upper == Flat || Leak.Lower == Flat)) Leak.Active = false;
	if (Gossip.Active && (Gossip.Witness == Flat || Gossip.Bribed == Flat)) EndGossip();
	Requests.erase(std::remove_if(Requests.begin(), Requests.end(),
		[Flat](const Request& Q) { return Q.Flat == Flat; }), Requests.end());
	Notes.push_back({NoteKind::Sold, Flat, -1});
}

bool Game::AdvanceMonth()
{
	if (Over || Trial.Active) return false;  // najprv sa musi rozhodnut o odvolani
	AccrueMonth();
	++Month;
	if (Month % 12 == 0) SettleYear();
	ActionPoints = ActionPointsPerMonth;
	LastFinances = {FlatCount * Fee, ProjectsNet(), 0, 0};
	History.push_back(ThisMonth);
	if (History.size() > 12) History.erase(History.begin());
	ThisMonth = {};
	Book(Money::Fees, LastFinances.Fees);
	Book(Money::ProjectIncome, LastFinances.ProjectIncome);
	for (int I = 0; I < ContractCount; ++I)
	{
		const int Amount = ContractAmount(static_cast<Contract>(I));
		if (!Contracts[I]) continue;
		if (Fund + Amount < 0) Contracts[I] = false;  // na poistku uz nie je
		else Book(Amount < 0 ? Money::Insurance : Money::Rent, Amount);
	}
	if (TenantIncome(Basement) > 0) Book(Money::Rent, TenantIncome(Basement));
	for (int I = 0; I < StaffCount; ++I)
	{
		if (!Hired[I]) continue;
		const int Pay = StaffCost(static_cast<Staff>(I));
		if (Fund < Pay)
		{
			Hired[I] = false;
			Notes.push_back({NoteKind::StaffLeft, I, -1});
			continue;
		}
		Book(Money::Wages, -Pay);
		LastFinances.Wages += Pay;
	}
	StaffTick();
	LastFinances.Interest = Loan / 100;
	if (Fund >= LastFinances.Interest) Book(Money::Interest, -LastFinances.Interest);
	else Loan += LastFinances.Interest;
	HouseTick();
	const Season Now = SeasonOf(Month);
	const bool Wet = Now == Season::Autumn || Now == Season::Winter;
	for (Resident& R : Residents)
	{
		R.Sympathy -= R.Grumpy ? 0.8 : 0.2;
		if (Folly.Active) R.Sympathy += FollyEffect(Folly.Instead).Mood;
		R.Sympathy += BoardMood(R) * 2.5;  // o com sa ma hlasovat, o tom sa cely mesiac rozprava na chodbe
		R.Sympathy += CleanMood() - (Fee - DefaultFee) * 0.06;
		if (PhotosUp) R.Sympathy += 0.8;
		else if (Contracts[static_cast<int>(Contract::Banner)] && !Backs(R, LobbyWall)) R.Sympathy += AdvertMood(Wall, CampOf(R));
		switch (Basement)
		{
		case Tenant::Aliens: R.Sympathy -= R.Floor >= 6 ? 0.8 : 0.2; break;       // ufo svieti do okien
		case Tenant::Restaurant: R.Sympathy -= R.Floor <= 2 ? 1.2 : 0.0; break;   // von z kuchyne
		case Tenant::PhotoClub: R.Sympathy -= 0.3; break;                         // blesky na kazdom kroku
		case Tenant::Shelter: R.Sympathy += R.Grumpy ? -0.6 : 0.3; break;
		default: break;
		}
		if (Contracts[static_cast<int>(Contract::CellarBand)] && R.Floor <= 2) R.Tension = Clamp100(R.Tension + 5);
		if (DeviceBroken(Device::Lift) && Affects(Device::Lift, R)) R.Sympathy -= R.Type == ResidentType::Senior ? 5.0 : 3.0;
		if (DeviceBroken(Device::Door) && Affects(Device::Door, R)) R.Sympathy -= 2.5;
		if (DeviceBroken(Device::Roof) && Affects(Device::Roof, R)) R.Sympathy -= Wet ? 4.0 : 1.5;
		if (DeviceBroken(Device::Pipes)) R.Sympathy -= 2.0;
		if (DeviceBroken(Device::Heating) && Wet) R.Sympathy -= 3.0;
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
	HandymanTick();
	LifeTick();
	RequestTick();
	FloodTick();
	NeighbourTick();
	TenantTick();
	AlienVisitTick();
	if (Contracts[static_cast<int>(Contract::Banner)] && !Petition && !PhotosUp)
	{
		double Mood = 0;
		int Leader = 0;
		for (int I = 0; I < FlatCount; ++I)
		{
			const double Mine = Backs(Residents[I], LobbyWall) ? 0.0 : AdvertMood(Wall, CampOf(Residents[I]));
			Mood += Mine / FlatCount;
			if (Mine < AdvertMood(Wall, CampOf(Residents[Leader]))) Leader = I;
		}
		if (Roll() < std::clamp(-Mood * 0.4, 0.03, 0.6))
		{
			Petition = true;
			Object(Leader, LobbyWall);
			Notes.push_back({NoteKind::AdPetition, Leader, static_cast<int>(Wall)});
		}
	}
	if (Contracts[static_cast<int>(Contract::Banner)] && !PhotosUp && Roll() < 0.2)
	{
		// obcas niekomu z podrazdeneho tabora pretecie trpezlivost
		std::vector<int> Upset;
		for (int I = 0; I < FlatCount; ++I)
			if (!Backs(Residents[I], LobbyWall) && AdvertMood(Wall, CampOf(Residents[I])) <= -0.2) Upset.push_back(I);
		if (!Upset.empty())
		{
			const int Who = Upset[RollInt(static_cast<int>(Upset.size()))];
			Residents[Who].Sympathy -= 5;
			Object(Who, LobbyWall);
			Notes.push_back({NoteKind::AdComplaint, Who, static_cast<int>(Wall)});
		}
	}
	for (Resident& R : Residents) R.Sympathy = Clamp100(R.Sympathy);
	FeeTalks = FeeTalksPerMonth;
	const bool Meet = Month % 6 == 0 || Retry;
	if (Contest.Active)
	{
		Contest.Talks = FacadeTalksPerMonth;
		if (Month - Contest.Since >= FacadeMonths) FinishFacadeContest();
	}
	for (int I = 0; I < FlatCount; ++I)
		if (IsAlly(Residents[I])) AllyTalk(I);
	if (Folly.Active) VoteFolly();
	if (!Agenda.empty() && !Counter.Active && !Folly.Active && Roll() < (Meet ? 0.25 : 0.4)) HangCounter();  // obcas ho niekto vytiahne az na schodzi
	if (Meet) RunMeeting();
	if (Month % 12 == 0)
	{
		if (Cleanliness >= 75) { Book(Money::Gifts, 500); Notes.push_back({NoteKind::Award, 0, -1}); }
		if (Rating() >= 700) { Book(Money::Gifts, 1000); Notes.push_back({NoteKind::Award, 1, -1}); }
	}
	if (!Over && !Won && LevelReady() && Loan == 0) FinishLevel();  // s dlhom sa dalej ist neda
	if (!Over && !Won && Month >= Deadline && !(Level == 1 ? ProjectsDone() == GoalCount : LevelBuilt))
	{
		Over = true;  // body schodze nie su splnene, spravcu odvolaju
		Notes.push_back({NoteKind::GoalMissed, -1, -1});
	}
	if (!Over) BribeTick();
	return Meet;
}

Meeting Game::RunMeeting()
{
	Meeting M;
	M.Needed = static_cast<int>(std::ceil(FlatCount * (Retry ? 0.3 : 0.5)));
	std::vector<int> Present;
	for (int I = 0; I < FlatCount; ++I)
	{
		if (Roll() < AttendChance(I)) Present.push_back(I);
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
	// sance platia pre cely program, tak ako visel na tabuli
	auto Chances = [this](int Item) {
		std::vector<double> Out;
		for (const Resident& R : Residents) Out.push_back(VoteChance(R, Item));
		return Out;
	};

	for (Project Which : Agenda)
	{
		const ProjectInfo& P = Info(Which);
		if (Fund < P.Cost)
		{
			M.Votes.push_back({Which, VoteOutcome::NoMoney, 0});
			continue;
		}
		const std::vector<double> Chance = Chances(static_cast<int>(Which));
		int Voters = 0;
		int Yes = 0;
		int ForCounter = 0;
		const bool Contested = Counter.Active && Counter.Against == Which;
		for (int I : Present)
		{
			const Resident& R = Residents[I];
			++Voters;
			const double Dice = Roll();
			if (Dice < Chance[I]) ++Yes;
			else if (Contested && Dice >= 1 - CounterChance(R)) ++ForCounter;
		}
		if (Contested && ForCounter > Yes && !Folly.Active)
		{
			// nezmysel ma viac hlasov nez projekt
			Folly = {true, Which, Month, CancelTalksPerMonth};
			for (int I = 0; I < FlatCount; ++I)
			{
				Resident& R = Residents[I];
				R.Convinced &= ~(1 << LobbyCancel);
				if (Roll() < 0.35 && I != Counter.Leader) R.Convinced |= 1 << LobbyCancel;  // rozumni su proti hned
			}
			M.Votes.push_back({Which, VoteOutcome::Countered, ForCounter});
			continue;
		}
		if (Yes * 2 <= Voters)
		{
			M.Votes.push_back({Which, VoteOutcome::Rejected, Yes});
			continue;
		}
		Book(Money::Projects, -P.Cost);
		Done[static_cast<int>(Which)] = true;
		if (Which == Project::Lift) Restore(Device::Lift, 100);
		if (Which == Project::Roof) Restore(Device::Roof, 100);
		for (Resident& R : Residents)
			R.Sympathy += P.Sympathy + std::max(0.0, Interest(R, Which)) * 20;

		if (Which == Project::Insulation)
		{
			M.FacadeContest = true;
			Contest = {true, Month, FacadeTalksPerMonth};
		}
		M.Votes.push_back({Which, VoteOutcome::Approved, Yes});
	}
	if (RulesProposed)
	{
		const std::vector<double> Chance = Chances(BoardRules);
		M.RulesVoted = true;
		for (int I : Present)
			if (Roll() < Chance[I]) ++M.RulesYes;
		M.RulesPassed = M.RulesYes * 2 > M.Present;
		if (M.RulesPassed)
		{
			Rules = true;
			for (Resident& R : Residents) R.Sympathy += R.Type == ResidentType::Young ? -2 : 1;
		}
		RulesProposed = false;
	}
	if (Petition && Contracts[static_cast<int>(Contract::Banner)])
	{
		// spokojny sused spravcovi odpusti aj trenky na stene
		M.AdvertVoted = true;
		M.AdvertWhich = Wall;
		for (int I : Present)
			// koho spravca presvedcil o reklame, ten jej zvesenie nepodpori
			if (!Backs(Residents[I], LobbyWall) && Roll() < std::clamp(0.45 - AdvertMood(Wall, CampOf(Residents[I])) * 0.5 - (Residents[I].Sympathy - 50) / 100, 0.0, 1.0)) ++M.AdvertYes;
		M.AdvertRemoved = M.AdvertYes * 2 > M.Present;
		if (M.AdvertRemoved)
		{
			Contracts[static_cast<int>(Contract::Banner)] = false;
			WallAllowed = false;
			WallBan = Month + AdvertBanMonths;
			for (Resident& R : Residents) R.Convinced &= ~(1 << LobbyWall);
		}
	}
	Petition = false;
	if (WallProposed)
	{
		M.WallVoted = true;
		const std::vector<double> Chance = Chances(BoardWall);
		for (int I : Present)
			if (Roll() < Chance[I]) ++M.WallYes;
		M.WallPassed = M.WallYes * 2 > M.Present;
		if (M.WallPassed) WallAllowed = true;
		WallProposed = false;
	}
	if (TenantProposed != Tenant::Nobody)
	{
		M.TenantVoted = TenantProposed;
		const std::vector<double> Chance = Chances(BoardTenant + static_cast<int>(TenantProposed));
		for (int I : Present)
			if (Roll() < Chance[I]) ++M.TenantYes;
		M.TenantPassed = M.TenantYes * 2 > M.Present;
		if (M.TenantPassed)
		{
			Basement = TenantProposed;
			Contracts[static_cast<int>(Contract::CellarBand)] = false;  // skusobna musi prec
			if (Basement == Tenant::Shelter)
				for (Resident& R : Residents) R.Sympathy += R.Grumpy ? -3 : 5;
		}
		TenantProposed = Tenant::Nobody;
	}
	for (int I = 0; I < StaffCount; ++I)
	{
		if (!StaffVote[I]) continue;
		// kazdy vybera podla seba: frflosi a seniori hladia na cenu, ostatni na kvalitu
		std::array<int, StaffOffers> Hands{};
		for (int P : Present)
		{
			const Resident& R = Residents[P];
			const double Thrift = R.Grumpy ? 0.65 : R.Type == ResidentType::Senior ? 0.5 : 0.25;
			const double Dice = Roll();
			++Hands[Dice < Thrift ? 0 : Dice < Thrift + (1 - Thrift) * 0.6 ? 1 : 2];
		}
		const int Best = static_cast<int>(std::max_element(Hands.begin(), Hands.end()) - Hands.begin());
		M.StaffChosen[I] = Best;
		M.StaffYes[I] = Hands[Best];
		StartDeal(static_cast<Staff>(I), Best);
	}
	if (LevelProposed)
	{
		const LevelInfo L = LevelData(Level);
		const std::vector<double> Chance = Chances(BoardLevel);
		M.LevelVoted = true;
		M.LevelWhich = Level;
		if (Fund < L.Cost) M.LevelOutcome = VoteOutcome::NoMoney;
		else
		{
			for (int I : Present)
				if (Roll() < Chance[I]) ++M.LevelYes;
			if (M.LevelYes * 2 > M.Present)
			{
				M.LevelOutcome = VoteOutcome::Approved;
				LevelBuilt = true;
				Book(Money::Projects, -L.Cost);
				for (Resident& R : Residents) R.Sympathy += L.Sympathy;
			}
		}
		LevelProposed = false;
	}
	if (FeeProposed)
	{
		const std::vector<double> Chance = Chances(BoardFee);
		M.FeeVoted = FeeProposed;
		for (int I : Present)
			if (Roll() < Chance[I]) ++M.FeeYes;
		M.FeePassed = M.FeeYes * 2 > M.Present;
		if (M.FeePassed)
		{
			// koho nikto nepresvedcil, toho vyssi ucet nahneva
			for (Resident& R : Residents)
				if (!Backs(R, LobbyFee)) R.Sympathy -= (FeeProposed - Fee) * 0.4;
			Fee = FeeProposed;
		}
		FeeProposed = 0;
		for (Resident& R : Residents) R.Convinced &= ~(1 << LobbyFee);
	}
	VoteRequests(M, Present);
	Agenda.clear();
	Counter.Active = false;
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
