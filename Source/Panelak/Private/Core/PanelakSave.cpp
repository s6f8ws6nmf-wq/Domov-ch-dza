#include "Core/PanelakSim.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <locale>
#include <sstream>

namespace panelak
{
namespace
{
constexpr int SaveVersion = 11;  // zvysit pri kazdej zmene poradia alebo obsahu poli
constexpr int Big = 1000000000;

struct Writer
{
	std::ostringstream Out;
	bool Ok = true;
	int Version = SaveVersion;
	Writer()
	{
		Out.imbue(std::locale::classic());
		Out.precision(std::numeric_limits<double>::max_digits10);
	}
	void Int(int& V, int, int) { Out << V << ' '; }
	void Real(double& V, double, double) { Out << V << ' '; }
};

struct Reader
{
	std::istringstream In;
	bool Ok = true;
	int Version = 0;
	explicit Reader(const std::string& Text) : In(Text) { In.imbue(std::locale::classic()); }
	void Int(int& V, int Min, int Max)
	{
		int Value = 0;
		if (Ok && (In >> Value) && Value >= Min && Value <= Max) V = Value;
		else Ok = false;
	}
	void Real(double& V, double Min, double Max)
	{
		double Value = 0;
		if (Ok && (In >> Value) && std::isfinite(Value) && Value >= Min && Value <= Max) V = Value;
		else Ok = false;
	}
};

template <class Archive> void Flag(Archive& Ar, bool& V)
{
	int Value = V ? 1 : 0;
	Ar.Int(Value, 0, 1);
	V = Value != 0;
}

template <class Archive, class E> void Enum(Archive& Ar, E& V, int Count)
{
	int Value = static_cast<int>(V);
	Ar.Int(Value, 0, Count - 1);
	V = static_cast<E>(Value);
}

template <class Archive, class T, class F> void List(Archive& Ar, std::vector<T>& Items, int MaxCount, F Each)
{
	int Count = static_cast<int>(Items.size());
	Ar.Int(Count, 0, MaxCount);
	if (!Ar.Ok) return;
	Items.resize(static_cast<std::size_t>(Count));
	for (T& Item : Items) Each(Item);
}
}

template <class Archive> void Game::Serialize(Archive& Ar)
{
	for (int I = 0; I < FlatCount; ++I)
	{
		// poloha bytu vyplyva z poradia, neuklada sa
		Resident& R = Residents[static_cast<std::size_t>(I)];
		Enum(Ar, R.Type, 3);
		Ar.Int(R.FirstName, 0, FirstNameCount - 1);
		Ar.Int(R.LastName, 0, LastNameCount - 1);
		R.Female = R.FirstName % 2 == 0;
		Ar.Real(R.Sympathy, 0, 100);
		Ar.Real(R.Tension, 0, 1000);
		Flag(Ar, R.Grumpy);
		Flag(Ar, R.LikesCake);
		Ar.Int(R.FavouriteFacade, 0, FacadeCount - 1);
		Flag(Ar, R.Visited);
		Flag(Ar, R.Complained);
		List(Ar, R.Friends, FlatCount, [&Ar](int& F) { Ar.Int(F, 0, FlatCount - 1); });
		Ar.Int(R.LastVisitMonth, -1, Big);
		if (Ar.Version < 4) { bool Handrail = false; Flag(Ar, Handrail); }
		else Ar.Int(R.LastBribe, -1, Big);
		Ar.Int(R.Persons, 1, MaxPersons);
		Ar.Int(R.Reported, 1, MaxPersons);
		Flag(Ar, R.Honest);
		Flag(Ar, R.Suspected);
		Ar.Int(R.RealPersonMonths, 0, Big);
		Ar.Int(R.ReportedPersonMonths, 0, Big);
	}
	List(Ar, Agenda, MaxAgenda, [&Ar](Project& P) { Enum(Ar, P, ProjectCount); });
	for (int I = 0; I < (Ar.Version < 8 ? 6 : ProjectCount); ++I) Flag(Ar, Done[I]);  // antena pribudla vo verzii 8
	for (bool& D : Built) Flag(Ar, D);
	for (bool& D : Hired) Flag(Ar, D);
	for (DeviceState& D : Devices)
	{
		Ar.Real(D.Condition, 0, 100);
		Flag(Ar, D.Broken);
	}
	List(Ar, Requests, MaxOpenRequests, [&Ar](Request& Q)
	{
		Ar.Int(Q.Id, 1, Big);
		Ar.Int(Q.Flat, 0, FlatCount - 1);
		Enum(Ar, Q.Kind, RequestKindCount);
		Enum(Ar, Q.State, 3);
		Ar.Int(Q.Created, 0, Big);
	});
	Ar.Int(NextRequestId, 1, Big);
	Ar.Int(LastFinances.Fees, 0, Big);
	Ar.Int(LastFinances.ProjectIncome, -Big, Big);
	Ar.Int(LastFinances.Wages, 0, Big);
	Ar.Int(LastFinances.Interest, 0, Big);
	Ar.Real(YearCost, 0, Big);
	Ar.Real(Cleanliness, 0, 100);
	Ar.Int(Fee, MinFee, MaxFee);
	Ar.Int(Loan, 0, Big);
	Ar.Int(Month, 0, Big);
	Ar.Int(ActionPoints, 0, ActionPointsPerMonth);
	Ar.Int(Fund, 0, Big);
	if (Ar.Version < 8) { int Income = 0; Ar.Int(Income, 0, Big); }  // odteraz sa pocita z hotovych projektov
	Ar.Int(PosterBonus, 0, 30);
	Ar.Int(CakeBonus, 0, 100);
	Ar.Int(Facade, -1, FacadeCount - 1);
	Ar.Int(LoggiaEntrance, 0, Entrances - 1);
	Flag(Ar, Rules);
	Flag(Ar, Retry);
	Flag(Ar, Over);
	Flag(Ar, Won);
	if (Ar.Version < 2)
	{
		// hra spred zmeny ciela: novy ciel, ale s rozumnym casom na splnenie
		Won = false;
		Deadline = std::max(GoalMonth, (Month / 6 + 4) * 6);
	}
	else
	{
		Ar.Int(Deadline, 1, Big);
		for (bool& D : Contracts) Flag(Ar, D);
		Flag(Ar, Leak.Active);
		Ar.Int(Leak.Upper, 0, FlatCount - 1);
		Ar.Int(Leak.Lower, 0, FlatCount - 1);
		Ar.Int(Leak.Since, 0, Big);
		Flag(Ar, Leak.Insured);
		for (int& V : ThisMonth) Ar.Int(V, -Big, Big);
		List(Ar, History, 12, [&Ar](Ledger& L) { for (int& V : L) Ar.Int(V, -Big, Big); });
	}
	for (Resident& R : Residents)
	{
		if (Ar.Version < 3)
		{
			// starsia hra sutaz o fasadu nepoznala
			R.FacadeChoice = R.FavouriteFacade;
			R.FacadeKnown = R.Visited;
			continue;
		}
		Ar.Int(R.FacadeChoice, 0, FacadeCount - 1);
		Flag(Ar, R.FacadeKnown);
		Ar.Int(R.LastFacadeTalk, -1, Big);
	}
	if (Ar.Version < 4)
		// starsia hra ciny nepocitala, navstevy sa daju zistit
		for (const Resident& R : Residents) Deeds[static_cast<int>(Deed::Visits)] += R.Visited ? 1 : 0;
	if (Ar.Version < 3) { WallAllowed = Contracts[static_cast<int>(Contract::Banner)]; return; }
	Flag(Ar, Contest.Active);
	Ar.Int(Contest.Since, 0, Big);
	Ar.Int(Contest.Talks, 0, FacadeTalksPerMonth);
	for (int I = 0; I < (Ar.Version < 9 ? 6 : FacadeCount); ++I) Ar.Int(FacadeTally[I], 0, FlatCount);
	if (Ar.Version < 9 && Facade < 0 && !Contest.Active)
		// pribudli nove navrhy fasad: kym sa o nich nehlasuje, susedia si vyberu znova
		for (int I = 0; I < FlatCount; ++I)
		{
			Resident& R = Residents[I];
			R.FavouriteFacade = R.FacadeChoice = (R.FavouriteFacade + I * 5) % FacadeCount;
			R.FacadeKnown = false;
		}
	if (Ar.Version < 4) { WallAllowed = Contracts[static_cast<int>(Contract::Banner)]; return; }
	Flag(Ar, Trial.Active);
	Ar.Int(Trial.Bribed, 0, FlatCount - 1);
	Ar.Int(Trial.Snitch, 0, FlatCount - 1);
	for (Topic& T : Trial.Wants) Enum(Ar, T, TopicCount);
	Ar.Int(LastTrial, -1, Big);
	for (int I = 0; I < (Ar.Version < 6 ? 20 : DeedCount); ++I) Ar.Int(Deeds[I], 0, Big);
	if (Ar.Version < 5) { WallAllowed = Contracts[static_cast<int>(Contract::Banner)]; return; }  // predtym viseli len parky
	Enum(Ar, Wall, AdvertCount);
	Flag(Ar, RulesProposed);
	Flag(Ar, Petition);
	if (Ar.Version < 6)
	{
		// predtym sa zakazovali jednotlive reklamy a dom o stene nehlasoval
		for (int I = 0; I < AdvertCount; ++I)
		{
			int Until = 0;
			Ar.Int(Until, 0, Big);
			WallBan = std::max(WallBan, Until);
		}
		WallAllowed = Contracts[static_cast<int>(Contract::Banner)];
		if (WallAllowed) WallBan = 0;
		return;
	}
	Flag(Ar, WallAllowed);
	Flag(Ar, WallProposed);
	Ar.Int(WallBan, 0, Big);
	Flag(Ar, PhotosUp);
	Enum(Ar, Basement, TenantCount);
	Enum(Ar, TenantProposed, TenantCount);
	for (Resident& R : Residents)
	{
		Ar.Int(R.Convinced, 0, (1 << LobbyCount) - 1);
		Ar.Int(R.LastLobby, -1, Big);
	}
	if (Ar.Version < 7) return;  // predtym sa vytah kazil len vo vchode C
	for (DeviceState& D : Devices) Ar.Int(D.Entrance, 0, Entrances - 1);
	for (Resident& R : Residents)
	{
		Ar.Int(R.Objection, -1, LobbyCount - 1);
		Enum(Ar, R.Why, ReasonCount);
	}
	Flag(Ar, Gossip.Active);
	Flag(Ar, Gossip.Known);
	Ar.Int(Gossip.Witness, 0, FlatCount - 1);
	Ar.Int(Gossip.Bribed, 0, FlatCount - 1);
	Ar.Int(Gossip.Since, 0, Big);
	Enum(Ar, Gossip.Demand, RequestKindCount);
	Flag(Ar, Gossip.Agreed);
	if (Ar.Version < 9) return;
	Flag(Ar, Counter.Active);
	Enum(Ar, Counter.Against, ProjectCount);
	Ar.Int(Counter.Leader, 0, FlatCount - 1);
	Flag(Ar, Folly.Active);
	Enum(Ar, Folly.Instead, ProjectCount);
	Ar.Int(Folly.Since, 0, Big);
	Ar.Int(Folly.Talks, 0, CancelTalksPerMonth);
	if (Ar.Version < 10)
	{
		// kto uz vyhral, pokracuje nadstavbou; zamestnanci dostanu zmluvu na rok
		if (Won)
		{
			Won = false;
			Level = 2;
			Deadline = (Month + LevelMonths + 5) / 6 * 6;
		}
		for (int I = 0; I < StaffCount; ++I)
			if (Hired[I]) Deals[I].Until = Month + StaffMonths;
		return;
	}
	Ar.Int(Level, 1, LevelCount);
	Flag(Ar, LevelBuilt);
	Flag(Ar, LevelProposed);
	Ar.Real(Wear, 0, 100);
	for (int I = 0; I < StaffCount; ++I)
	{
		StaffDeal& D = Deals[I];
		Ar.Int(D.Price, 0, Big);
		Ar.Int(D.Quality, 0, StaffOffers - 1);
		Ar.Int(D.Firm, 0, 3);
		Ar.Int(D.Until, 0, Big);
		Ar.Int(OfferSalt[I], 0, Big);
		Flag(Ar, StaffVote[I]);
	}
	if (Ar.Version < 11) return;  // predtym spravca zvysoval prispevok sam
	Ar.Int(FeeProposed, 0, MaxFee);
	Ar.Int(FeeTalks, 0, FeeTalksPerMonth);
}

std::string Game::Save()
{
	// cely stav generatora je dlhy a kazdy prekladac ho zapisuje inak, staci nove semienko
	int Seed = static_cast<int>(Engine() % static_cast<unsigned>(Big));
	Engine.seed(static_cast<std::uint32_t>(Seed));
	Writer Ar;
	Ar.Out << "PANELAK " << SaveVersion << ' ' << Seed << ' ';
	Serialize(Ar);
	Ar.Out << "KONIEC";
	return Ar.Out.str();
}

bool Game::Load(const std::string& Text)
{
	Reader Ar(Text);
	std::string Word;
	if (!(Ar.In >> Word) || Word != "PANELAK") return false;
	int Seed = 0;
	Ar.Int(Ar.Version, 1, SaveVersion);
	Ar.Int(Seed, 0, Big);
	if (!Ar.Ok) return false;
	Game Loaded(static_cast<std::uint32_t>(Seed));
	Loaded.Engine.seed(static_cast<std::uint32_t>(Seed));
	Loaded.Serialize(Ar);
	if (!Ar.Ok || !(Ar.In >> Word) || Word != "KONIEC") return false;
	// dvere sa uz na schodzi neschvaluju
	Loaded.Agenda.erase(std::remove(Loaded.Agenda.begin(), Loaded.Agenda.end(), Project::Door), Loaded.Agenda.end());
	*this = Loaded;
	return true;
}
}
