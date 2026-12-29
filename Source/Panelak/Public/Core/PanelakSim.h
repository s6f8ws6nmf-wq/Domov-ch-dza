// Pravidla hry prenesene z reference/manazer-panelaku.html.
// Cisty C++ bez Unrealu a bez textov: hra hlasi udalosti, texty doplni UI.
#pragma once

#include <array>
#include <cstdint>
#include <random>
#include <vector>

namespace panelak
{
constexpr int Entrances = 4;
constexpr int Floors = 7;
constexpr int FlatsPerFloor = 2;
constexpr int FlatCount = Entrances * Floors * FlatsPerFloor;
constexpr int FacadeCount = 6;
constexpr int FacadeOptions = 3;
constexpr int ProjectCount = 6;
constexpr int MaxAgenda = 3;
constexpr int ActionPointsPerMonth = 3;
constexpr double SecondsPerMonth = 18.0;
constexpr int FirstNameCount = 18;
constexpr int LastNameCount = 14;

enum class ResidentType { Senior, Family, Young };
enum class Project { Lift, Door, Roof, Solar, Loggia, Insulation };
enum class HouseEvent { LiftBroken, DogComplaint, GreenGrant, Cake, Parking, Bench, Baby, Disco };

struct ProjectInfo { int Cost; int Sympathy; int Income; };
const ProjectInfo& Info(Project Which);

struct Resident
{
	int Entrance = 0;   // 0..3 = vchod A..D
	int Floor = 1;      // 1..7
	int Flat = 0;       // 0..1
	ResidentType Type = ResidentType::Senior;
	int FirstName = 0;  // index do zoznamu mien; zenske mena su parne
	int LastName = 0;   // index priezviska; tvar podla pohlavia doplni UI
	bool Female = true;
	double Sympathy = 50;
	double Tension = 0;
	bool Grumpy = false;
	bool LikesCake = false;
	int FavouriteFacade = 0;
	bool Visited = false;
	bool Complained = false;
	std::vector<int> Friends;
	int LastVisitMonth = -1;
	bool Helped = false;
};

enum class NoteKind { Event, Sold, NoiseComplaint, Friendship };
struct Note
{
	NoteKind Kind;
	int A = -1;  // byt, pri Event cislo HouseEvent
	int B = -1;  // druhy byt
};

enum class ActionResult
{
	Ok, GameOver, NoActionPoints, NoMoney, NoFlatSelected, NoDispute, NotSenior, AlreadyDone
};

enum class MeetingOutcome { Held, NoQuorum, Collapsed, Recalled };
enum class VoteOutcome { Approved, Rejected, NoMoney };

struct Vote
{
	Project Which;
	VoteOutcome Outcome;
	int Yes = 0;
};

struct Meeting
{
	MeetingOutcome Outcome = MeetingOutcome::Held;
	int Present = 0;
	int Needed = 0;
	std::vector<Vote> Votes;
	bool FacadeVoted = false;
	std::array<int, FacadeOptions> Options{};
	std::array<int, FacadeOptions> Tally{};
	int Winner = -1;  // index fasady 0..5
};

class Game
{
public:
	explicit Game(std::uint32_t Seed);

	// akcie hraca; Flat je index bytu alebo -1
	ActionResult Visit(int Flat);
	ActionResult Poster();
	ActionResult Mediate(int Flat);
	ActionResult HelpSenior(int Flat);
	ActionResult HouseRules();
	ActionResult Coffee();
	// prida alebo odoberie bod programu; vrati true, ak je po volani v programe
	bool ToggleAgenda(Project Which, int SelectedEntrance);

	// posunie cas o mesiac; vrati true, ak bola schodza (vysledok v LastMeeting)
	bool AdvanceMonth();
	Meeting RunMeeting();
	void ApplyEvent(HouseEvent Which);
	void NeighbourTick();
	void Turnover(int Flat);

	std::vector<int> Neighbours(int Flat) const;
	double AverageSympathy() const;
	// ako velmi obyvatel o projekt stoji: kladne = pomaha mu, zaporne = len ho plati
	static double Interest(const Resident& Who, Project Which);
	static int FlatIndex(int Entrance, int Floor, int Flat);

	std::vector<Resident> Residents;
	std::vector<Note> Notes;  // nove spravy; UI ich po precitani vymaze
	std::vector<Project> Agenda;
	std::array<bool, ProjectCount> Done{};
	Meeting LastMeeting;
	int Month = 0;  // 0 = januar 2027
	int ActionPoints = ActionPointsPerMonth;
	int Fund = 9000;
	int Income = 0;
	int PosterBonus = 0;
	int CakeBonus = 0;
	int Facade = -1;  // -1 = povodna
	int LoggiaEntrance = 0;
	bool Rules = false;
	bool Retry = false;
	bool Over = false;

private:
	std::mt19937 Engine;

	double Roll();             // <0, 1)
	int RollInt(int Count);    // 0..Count-1
	Resident NewResident(int Entrance, int Floor, int Flat);
	bool IsFlat(int Flat) const;
	int RandomOfType(ResidentType Type);
};
}
