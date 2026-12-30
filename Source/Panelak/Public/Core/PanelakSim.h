// Pravidla hry prenesene z reference/manazer-panelaku.html.
// Cisty C++ bez Unrealu a bez textov: hra hlasi udalosti, texty doplni UI.
#pragma once

#include <array>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

namespace panelak
{
constexpr int Entrances = 4;
constexpr int Floors = 7;
constexpr int FlatsPerFloor = 2;
constexpr int FlatCount = Entrances * Floors * FlatsPerFloor;
constexpr int FacadeCount = 16;
constexpr int FacadeMonths = 3;      // ako dlho trva sutaz o fasadu
constexpr int FacadeTalksPerMonth = 20;
constexpr int ProjectCount = 7;
constexpr int MaxAgenda = 3;        // spolu za projekty, pravidla, najomnikov aj zelania susedov
constexpr int ActionPointsPerMonth = 3;
constexpr double SecondsPerMonth = 18.0;
constexpr int FirstNameCount = 18;
constexpr int LastNameCount = 14;
constexpr int MaxPersons = 6;
// ilustracne sadzby v eurach na osobomesiac
constexpr int WaterRate = 14;
constexpr int WasteRate = 6;

// riadenie domu
constexpr int GoalCount = 1;         // jediny povinny projekt je zateplenie; k vyhre este treba splatit uver
constexpr int DeviceCount = 5;
constexpr int StaffCount = 2;
constexpr int DefaultFee = 20;  // mesacny prispevok bytu do fondu
constexpr int MinFee = 10;
constexpr int MaxFee = 50;
constexpr int LoanStep = 5000;
constexpr int MaxLoan = 40000;     // na prvom leveli; s kazdym dalsim o 10 000 viac
constexpr int LevelCount = 10;
constexpr int LevelMonths = 36;    // kolko ma spravca na schvalenie dalsej stavby
constexpr int StaffMonths = 12;    // zmluva s firmou je na rok
constexpr int StaffOffers = 3;
constexpr int StaffTrust = 50;     // od tejto priemernej spokojnosti smie firmu vybrat spravca sam
constexpr int GoalMonth = 48;   // schodza v januari 2031: dovtedy musi byt schvalene zateplenie
constexpr int ContractCount = 3;
constexpr int MoneyCount = 14;
constexpr int FloodFundCost = 800;
constexpr int FloodDeductible = 100;
constexpr int FloodCourtCost = 1500;
constexpr int FloodPatience = 3;  // mesiacov, potom ide poskodeny na sud

// uplatky z fondu a schodza o odvolani
constexpr int BribeCost = 300;
constexpr int BribeMonths = 6;       // tak dlho sa to moze prevalit a tak dlho druhy raz neberie
constexpr double BribeRisk = 0.06;   // za mesiac a obalku
constexpr int CampCount = 4;         // seniori, rodiny, mladi, frflosi
constexpr int DefenceSize = 4;       // kolko cinov smie spravca pripomenut
constexpr int TopicCount = 5;

// poziadavky obyvatelov
constexpr int RequestKindCount = 10;
constexpr int MaxOpenRequests = 10;
constexpr int RequestPatience = 12;  // mesiacov, potom to obyvatel vzda

enum class ResidentType { Senior, Family, Young };
enum class Project { Lift, Door, Roof, Solar, Loggia, Insulation, MarsAntenna };
enum class HouseEvent
{
	// kedykolvek
	LiftBroken, DogComplaint, GreenGrant, Cake, Parking, Bench, Baby, Disco,
	// podla rocneho obdobia
	FrozenPavement, Christmas, ColdFlats,  // zima
	CleanupDay, Flowers,                   // jar
	Barbecue, Heatwave,                    // leto
	RoofLeak, Preserves                    // jesen
};
enum class Season { Winter, Spring, Summer, Autumn };
enum class Device { Lift, Door, Roof, Pipes, Heating };
enum class Staff { Handyman, Cleaner };
// na co obyvatel prave mysli; UI z toho spravi bublinu
enum class Thought { Content, LiftBroken, Leak, NoHeat, Pipes, Noise, Dirty, FeeTooHigh, Angry, Friends, Advert, Ufo, Smell, Photos, DoorBroken };

enum class VoteOutcome { Approved, Rejected, NoMoney, Countered };  // Countered: presiel protinavrh
// absurdne poziadavky; slovenske nazvy su v docs/MECHANIKY.md
enum class RequestKind
{
	HeatedBench, LiftKaraoke, LawnGoat, RoofBeach, TrashSlide,
	PigeonRadar, BeerPipe, ManagerStatue, SlipperPatrol, TelenovelaDish
};
enum class RequestState { Waiting, Collected, OnAgenda };

struct Request
{
	int Id = 0;
	int Flat = 0;
	RequestKind Kind = RequestKind::HeatedBench;
	RequestState State = RequestState::Waiting;
	int Created = 0;  // mesiac podania
};
struct RequestVote { RequestKind Kind; int Flat; VoteOutcome Outcome; int Yes = 0; };

struct DeviceState
{
	double Condition = 100;
	bool Broken = false;
	int Entrance = 2;  // vytah a dvere: v ktorom vchode sa to pokazilo
};
enum class Contract { Insurance, Banner, CellarBand };
// co visi na bocnej stene, ked je Contract::Banner aktivny
enum class Advert { Sausages, Car, Milk, ChocolateBar, Underwear, PawnShop, Clowns, Party,
	Condoms, VelvetSalon, SprayCrew, Hunters, GrannyUnion };
constexpr int AdvertCount = 13;
constexpr int AdvertBanMonths = 12;  // ked schodza reklamu zvesi, tak dlho nesmie visiet ziadna
// kto byva v suterene; nastahovanie schvaluje schodza
enum class Tenant { Nobody, Aliens, Restaurant, PhotoClub, Shelter };
constexpr int TenantCount = 5;
// za co sa da lobovat: 0-5 projekty, potom nocny klud, reklama a styria najomnici
constexpr int LobbyRules = 6;
constexpr int LobbyWall = 7;
constexpr int LobbyTenant = 7;       // + cislo najomnika (1..4)
constexpr int LobbyDemand = 12;      // podmienka svedka obalky
constexpr int LobbyMars = 13;        // antena na Mars (6. miesto uz drzi nocny klud)
constexpr int LobbyCancel = 14;      // zrusit schvaleny nezmysel; prehovara sa len obchadzkou
constexpr int LobbyLevel = 15;       // stavba aktualneho levelu
constexpr int LobbyFee = 16;         // vyssi prispevok, plati len pre prave navrhnutu sumu
constexpr int LobbyCount = 17;
constexpr int FeeTalksPerMonth = 10;
constexpr int CancelTalksPerMonth = 20;
// tema lobovania pre projekt
constexpr int LobbyOf(Project Which) { return Which == Project::MarsAntenna ? LobbyMars : static_cast<int>(Which); }
// co mimozemstania spravia, ked priletia; antena na Mars navstevy len zcastuje, ziadne eura
enum class AlienVisit { FixedDevices, TookLitter, CheeredGrump, KidsRide, CropCircle, LoudParty };
constexpr int AlienVisitCount = 6;
// preco sused lobovanie odmietol; ked dovod pominie, da sa k teme vratit
enum class Reason { Noise, Broken, Dirty, Unhappy, Principle };
constexpr int ReasonCount = 5;
// ako sa ku susedovi, ktory je proti, vratit; zalezi na jeho spokojnosti
enum class Approach { Apologise, Help, Ask };
constexpr int RumourMonths = 2;  // dokedy treba prijat podmienku svedka obalky
constexpr int DemandMaxCost = 1800;
// uctovna kniha: na co peniaze prisli a odisli
enum class Money
{
	Fees, ProjectIncome, Rent, Gifts,
	Wages, Interest, Insurance, Repairs, Projects, Requests, Care, Damage,
	LoanIn, LoanOut
};
using Ledger = std::array<int, MoneyCount>;
// vytopeny sused: horny byt vytopil dolny
// sutaz o fasadu po schvaleni zateplenia
// protinavrh: niekto chce namiesto projektu uplny nezmysel (solary nie, atomovu elektraren ano)
struct CounterIdea { bool Active = false; Project Against = Project::Solar; int Leader = 0; };
// schvaleny nezmysel skodi domu, kym ho susedia na dalsej schodzi nezrusia
struct FollyState { bool Active = false; Project Instead = Project::Solar; int Since = 0; int Talks = 0; };
struct FollyInfo { int Monthly; double Mood; };
// cenova ponuka firmy; Quality 0 = lacna, 1 = poctiva, 2 = spickova
struct StaffOffer { int Price = 0; int Quality = 1; int Firm = 0; };
struct StaffDeal { int Price = 0; int Quality = 1; int Firm = 0; int Until = 0; };  // Until 0 = bez konca
struct LevelInfo { int Cost; int Flats; int Monthly; double Sympathy; };
struct FacadeContest { bool Active = false; int Since = 0; int Talks = 0; };
struct Flood { bool Active = false; int Upper = 0; int Lower = 0; int Since = 0; bool Insured = false; };
enum class FloodFix { CulpritPays, FundPays, InsurancePays };

// co chce tabor na schodzi o odvolani pocut
enum class Topic { Comfort, Money, Peace, Joy, Care };
// co vsetko mohol spravca pre dom urobit; prvych sest je v poradi Project
enum class Deed
{
	Lift, Door, Roof, Solar, Loggia, Insulation,
	Facade, Repairs, Staff, Verified, Insurance, Banner, LowFee,
	Rules, Mediated, Coffee, Requests, Visits, Flood, Bribes,
	ForKids  // vyhovorka: da sa pouzit, len ked sa prevalila obalka pre rodinu s detmi
};
constexpr int DeedCount = 21;
struct Recall
{
	bool Active = false;
	int Bribed = 0;   // koho sa prevalila obalka
	int Snitch = 0;   // kto to vyniesol
	std::array<Topic, CampCount> Wants{};
};
struct RecallResult
{
	std::array<int, CampCount> Keep{}, Against{};
	bool Survived = true;
};

struct Finances { int Fees = 0; int ProjectIncome = 0; int Wages = 0; int Interest = 0; };

struct ProjectInfo { int Cost; int Sympathy; int Monthly; };  // Monthly: uspora alebo vynos +, naklady -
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
	int FacadeChoice = 0;        // za co by hlasoval teraz
	bool FacadeKnown = false;    // spravca uz vie, za co hlasuje
	int LastFacadeTalk = -1;
	bool Visited = false;
	bool Complained = false;
	std::vector<int> Friends;
	int LastVisitMonth = -1;
	int LastBribe = -1;
	int Convinced = 0;           // bit pre kazdu temu lobovania, za ktoru bude hlasovat
	int LastLobby = -1;
	int Objection = -1;          // tema, ktoru odmietol
	Reason Why = Reason::Principle;

	// osoby v byte: skutocnost hrac nevidi, kym byt nepreveri
	int Persons = 1;
	int Reported = 1;
	bool Honest = true;
	bool Suspected = false;
	int RealPersonMonths = 0;      // za bezny rok
	int ReportedPersonMonths = 0;  // za bezny rok
};

enum class NoteKind
{
	Event, Sold, NoiseComplaint, Friendship,
	PersonsReported,  // A = byt, B = novy nahlaseny pocet
	Suspicion,        // A = byt, kde pocet osob zrejme nesedi
	Settlement,       // vysledok v LastSettlement
	Breakdown,        // A = zariadenie, B = vchod (vytah a dvere), inak -1
	Repaired,         // A = zariadenie, opravil udrzbar
	StaffLeft,        // A = personal, nebolo na vyplatu
	Award,            // A = 0 cisty dom, 1 dobry dom
	GoalWon,
	GoalMissed,
	NewRequest,       // A = byt, B = druh poziadavky
	RequestExpired,   // A = byt, B = druh poziadavky
	Flooded,          // A = vinnik (hore), B = vytopeny (dole)
	FloodCourt,       // A = vinnik, B = vytopeny; dom zaplatil sud
	FacadeChosen,     // A = vitazna fasada
	BribeFound,       // A = podplateny, B = kto to vyniesol; zacala sa schodza o odvolani
	AdComplaint,      // A = byt, B = Advert
	AdPetition,       // A = kto ju spisal, B = Advert; o zveseni rozhodne schodza
	PhotosHung,       // fotoklub prelepil bocnu stenu
	AlienRepair,      // A = zariadenie
	RumourStarted,    // v dome sa sepka o obalke
	AllyTalked,       // A = spojenec, B = kolko hlasov ziskal u susedov
	AlienLanded,      // A = AlienVisit, B = byt, ktoreho sa to tyka, alebo -1
	CounterHung,      // A = kto ho vyvesil, B = Project, proti ktoremu je
	FollyStays,       // A = Project, B = hlasy za zrusenie
	FollyGone,        // A = Project, B = hlasy za zrusenie
	StaffEnding,      // A = Staff, B = kolko mesiacov zostava
	StaffEnded,       // A = Staff, zmluva sa skoncila
	LevelDone         // A = splneny level
};

// rocne vyuctovanie tepla, vody a odpadu
struct Settlement
{
	int Year = 0;
	double Cost = 0;  // co dom naozaj spotreboval
	int RealPersonMonths = 0;
	int ReportedPersonMonths = 0;
	int WrongFlats = 0;
	int Overcharged = 0;  // byty, ktore doplacaju za inych viac ako 20 EUR
	double MaxOvercharge = 0;
	std::array<double, FlatCount> Difference{};  // zaplatil minus mal zaplatit
};
struct Note
{
	NoteKind Kind;
	int A = -1;  // byt, pri Event cislo HouseEvent
	int B = -1;  // druhy byt
};

enum class ActionResult
{
	Ok, GameOver, NoActionPoints, NoMoney, NoFlatSelected, NoDispute, AlreadyBribed, AlreadyDone, NoMismatch, NothingToDo, LoanLimit, Refused, NoTalks, Banned, NotApproved, Occupied, NeedVisit, NotYet, Softened, AgendaFull, NeedVote
};

enum class MeetingOutcome { Held, NoQuorum, Collapsed, Recalled };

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
	std::vector<RequestVote> Requests;
	bool RulesVoted = false;     // hlasovalo sa o nocnom klude
	bool RulesPassed = false;
	int RulesYes = 0;
	bool WallVoted = false;      // smie na stene vobec visiet reklama
	bool WallPassed = false;
	int WallYes = 0;
	Tenant TenantVoted = Tenant::Nobody;
	bool TenantPassed = false;
	int TenantYes = 0;
	bool AdvertVoted = false;    // hlasovalo sa o peticii proti reklame
	bool AdvertRemoved = false;
	int AdvertYes = 0;           // za zvesenie
	Advert AdvertWhich = Advert::Sausages;
	std::array<int, StaffCount> StaffChosen{{-1, -1}};  // ktora ponuka vyhrala, -1 = nehlasovalo sa
	std::array<int, StaffCount> StaffYes{};
	bool LevelVoted = false;
	VoteOutcome LevelOutcome = VoteOutcome::Rejected;
	int LevelYes = 0;
	int LevelWhich = 0;
	int FeeVoted = 0;            // navrhnuta suma, 0 = nehlasovalo sa
	bool FeePassed = false;
	int FeeYes = 0;
	bool FacadeContest = false;  // schvalene zateplenie otvorilo sutaz o fasadu
};

// klebeta: niekto tusi obalku; ked ju spravca nevyriesi, pride schodza o odvolani
struct Rumour
{
	bool Active = false;
	bool Known = false;  // spravca sa pri navsteve dozvedel, kto to siri
	int Witness = 0;
	int Bribed = 0;
	int Since = 0;
	RequestKind Demand = RequestKind::HeatedBench;  // za mlcanie chce toto
	bool Agreed = false;  // sluben, rozhodne najblizsia schodza
};

class Game
{
public:
	explicit Game(std::uint32_t Seed);

	// ulozi hru ako kratky text; nahodu pri tom preseje, preto nie je const
	std::string Save();
	// nacita text zo Save(); pri poskodenom texte vrati false a hru nezmeni
	bool Load(const std::string& Text);

	// akcie hraca; Flat je index bytu alebo -1
	ActionResult Visit(int Flat);
	ActionResult Poster();
	ActionResult Mediate(int Flat);
	ActionResult Bribe(int Flat);
	double BribeChance() const;           // ze sa to tento mesiac prevali
	void StartRecall(int BribedFlat);
	ActionResult AcceptDemand();          // slubit svedkovi, co chce; ide to na najblizsiu schodzu
	double RequestSupport(RequestKind Kind) const;
	static int CampOf(const Resident& Who);
	static Topic TopicOf(Deed Which);
	int Achieved(Deed Which) const;       // kolkokrat to spravca urobil, 0 = nikdy
	// obhajoba: najviac DefenceSize roznych skutocnych cinov
	ActionResult Defend(const std::vector<Deed>& Chosen);
	ActionResult ProposeRules();          // nocny klud na program schodze alebo z neho
	ActionResult Coffee();
	// preveri pocet osob v byte; NoMismatch = sedelo to a sused sa urazil
	ActionResult Verify(int Flat);
	ActionResult Repair(Device Which);
	std::array<StaffOffer, StaffOffers> OffersFor(Staff Which) const;
	bool CanTender(Staff Which, int Ahead) const;             // bez zmluvy alebo tesne pred jej koncom
	ActionResult SignStaff(Staff Which, int Offer);
	ActionResult ToggleStaffVote(Staff Which);
	ActionResult DismissStaff(Staff Which);                   // vypoved stoji dve mesacne platby
	static LevelInfo LevelData(int Which);
	bool LevelReady() const;                                  // stavba tohto levelu stoji
	ActionResult ToggleLevel();
	int LoanLimit() const { return MaxLoan + (Level - 1) * 10000; }
	int LevelsNet() const;
	double AgeFactor() const;                                 // stary dom sa kazi castejsie
	int RepairPrice(Device Which) const;
	int OverhaulCost() const;
	ActionResult Overhaul();
	ActionResult SetFee(int Euros);      // znizit moze spravca hned, zvysenie musi schvalit schodza
	ActionResult ProposeFee(int Euros);  // da zvysenie na tabulu, rovnaka suma ho zlozi
	ActionResult AdviseFee(int Flat);    // obchadzka: presvedcit byt o navrhnutej sume
	double FeeChance(int Flat) const;
	int FeeVotes() const;                // kolko bytov uz slubilo hlas
	ActionResult TakeLoan();
	ActionResult RepayLoan();
	ActionResult SetContract(Contract Which, bool Active);
	ActionResult ResolveFlood(FloodFix How);
	void StartFlood(int UpperFlat);

	// zisti, co byt chce, a skusi ho presvedcit; Refused = ostal pri svojom
	ActionResult AdviseFacade(int Flat, int Which);
	double FacadeChance(int Flat, int Which) const;
	std::array<int, FacadeCount> CountFacadeVotes() const;
	void FinishFacadeContest();

	// lobovanie je sucast navstevy: jedna tema na jednu navstevu
	ActionResult Lobby(int Flat, int Topic);
	double LobbyChance(int Flat) const;
	// navrat k odmietnutej teme, raz za mesiac: nespokojnemu sa treba ospravedlnit, vlaznemu pomoct,
	// spokojneho staci poprosit; ci suhlasi, zavisi od spokojnosti
	ActionResult Reconsider(int Flat);
	Approach ApproachTo(int Flat) const;
	void AllyTalk(int Flat);  // spojenec prehovara susedov za to, co je na programe
	double ReconsiderChance(int Flat) const;
	// kto vzal obalku, 6 mesiacov podporuje spravcu vo vsetkom a prehovara susedov okolo seba
	bool IsAlly(const Resident& Who) const { return Who.LastBribe >= 0 && Month - Who.LastBribe <= BribeMonths; }
	bool Backs(const Resident& Who, int Topic) const { return IsAlly(Who) || (Who.Convinced >> Topic & 1); }
	bool TopicOpen(int Topic) const;
	int ObjectionOf(int Flat) const;       // -1 = ziadna vyhrada
	bool ReasonHolds(int Flat, Reason Why) const;
	int BrokenFor(const Resident& Who) const;  // bit pre kazde pokazene zariadenie, ktore ho trapi
	ActionResult ProposeWall();
	ActionResult ProposeTenant(Tenant Which);
	ActionResult EvictTenant();
	ActionResult RemovePhotos();
	static int TenantIncome(Tenant Which);
	int StaffCost(Staff Which) const;  // mzda aj s priplatkom za upratovanie pri utulku

	// prenajme stenu; ta ista reklama druhykrat = zvesit
	ActionResult SetAdvert(Advert Which);
	static int AdvertIncome(Advert Which);
	static double AdvertMood(Advert Which, int Camp);  // zmena spokojnosti tabora za mesiac
	int ContractAmount(Contract Which) const;  // mesacne; zaporne = plati dom
	static int ProjectAmount(Project Which) { return Info(Which).Monthly; }  // co hotovy projekt mesacne usetri alebo stoji
	int ProjectsNet() const;
	// ---- tabula pred domom: vsetko, o com bude hlasovat najblizsia schodza ----
	// kod bodu: 0..6 projekt, dalej nocny klud, reklama, najomnik (+1..4) a zelanie suseda (+druh)
	static constexpr int BoardRules = 10, BoardWall = 11, BoardTenant = 20, BoardRequest = 30, BoardStaff = 40, BoardLevel = 50, BoardFee = 60;
	std::vector<int> Board() const;
	bool BoardFull() const { return static_cast<int>(Board().size()) >= MaxAgenda; }
	double BoardWish(const Resident& Who, int Item) const;   // ako velmi bod chce (+) alebo nechce (-)
	double BoardMood(const Resident& Who) const;             // co s nim robi cela tabula
	double VoteChance(const Resident& Who, int Item) const;  // na hlas vplyva aj to, co visi vedla
	double BoardSupport(int Item) const;
	std::array<int, 2> BoardReaction(int Item) const;        // kolko bytov bod tesi a kolko hneva
	double CounterChance(const Resident& Who) const;         // sanca, ze bude hlasovat za protinavrh
	double CounterSupport() const;
	void HangCounter();
	ActionResult TalkDown(int Flat);                         // prehovorit autora, nech ho zvesi
	static FollyInfo FollyEffect(Project Instead);
	double CancelChance(int Flat) const;
	ActionResult AdviseCancel(int Flat);
	int CancelVotes() const;                                 // isti hlasujuci za zrusenie
	void VoteFolly();
	double AlienVisitChance() const;            // mesacna sanca, ze priletia
	int MonthlyNet() const;                     // pravidelne prijmy minus vydavky
	int ProjectsDone() const;
	double Support(Project Which) const;        // odhad podielu hlasov za, 0..1

	// vyzdvihne schranku: vsetky podane poziadavky (1 akcny bod)
	ActionResult CollectRequests();
	// prida alebo odoberie vyzbieranu poziadavku z programu
	bool ToggleRequest(int Id);
	void AddRequest(int Flat, RequestKind Kind);
	static int RequestCost(RequestKind Kind);
	static double RequestInterest(const Resident& Who, RequestKind Kind);

	int Rating() const;  // 0..999
	Thought ThoughtOf(int Flat) const;
	static int RepairCost(Device Which);
	bool Affects(Device Which, const Resident& Who) const;  // koho porucha trapi
	int AffectedCount(Device Which) const;
	double BreakChance(Device Which) const;  // sanca na poruchu za mesiac
	double CleanMood() const;                // o kolko za mesiac zmeni naladu cistota domu
	double AttendChance(int Flat) const;     // ci pride na schodzu
	static bool IsOffered(Project Which) { return Which != Project::Door; }
	static bool IsGoal(Project Which) { return Which == Project::Insulation; }
	static int Wage(Staff Which);
	// prida alebo odoberie bod programu; vrati true, ak je po volani v programe
	bool ToggleAgenda(Project Which, int SelectedEntrance);

	// posunie cas o mesiac; vrati true, ak bola schodza (vysledok v LastMeeting)
	bool AdvanceMonth();
	Meeting RunMeeting();
	void ApplyEvent(HouseEvent Which);
	void NeighbourTick();
	void Turnover(int Flat);
	void ChangePersons(int Flat, int Delta);
	void AccrueMonth();   // pripocita prave uplynuly mesiac
	void SettleYear();

	static Season SeasonOf(int MonthIndex);
	static int HeatRate(int MonthIndex);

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
	Settlement LastSettlement;
	double YearCost = 0;
	std::array<DeviceState, DeviceCount> Devices{{{55}, {60}, {60}, {70}, {70}}};
	std::array<bool, StaffCount> Hired{};
	Finances LastFinances;
	std::vector<Request> Requests;
	int NextRequestId = 1;
	std::array<bool, RequestKindCount> Built{};  // splnene poziadavky
	double Cleanliness = 60;
	int Fee = DefaultFee;
	int Loan = 0;
	bool Won = false;
	int Deadline = GoalMonth;
	int Level = 1;               // 1 = zateplenie, dalej coraz vacsie nezmysly
	bool LevelBuilt = false;
	int FeeProposed = 0;  // navrhnuty prispevok, 0 = ziadny navrh
	int FeeTalks = FeeTalksPerMonth;
	bool LevelProposed = false;
	double Wear = 20;            // opotrebovanie domu 0-100
	std::array<StaffDeal, StaffCount> Deals{{{600, 1, 1, 0}, {400, 1, 1, 0}}};
	std::array<int, StaffCount> OfferSalt{};
	std::array<bool, StaffCount> StaffVote{};
	std::array<bool, ContractCount> Contracts{};
	Advert Wall = Advert::Sausages;
	bool Petition = false;       // susedia chcu na schodzi hlasovat o zveseni
	bool WallAllowed = false;    // dom suhlasil s reklamou, vyber je na spravcovi
	bool WallProposed = false;
	int WallBan = 0;             // do ktoreho mesiaca nesmie visiet nic
	bool PhotosUp = false;       // stenu prekryli fotky a reklama nevynasa
	Tenant Basement = Tenant::Nobody;
	Tenant TenantProposed = Tenant::Nobody;
	Flood Leak;
	Ledger ThisMonth{};
	std::vector<Ledger> History;  // poslednych najviac 12 mesiacov, najnovsi posledny
	int Month = 0;  // 0 = januar 2027
	int ActionPoints = ActionPointsPerMonth;
	int Fund = 9000;
	int PosterBonus = 0;
	int CakeBonus = 0;
	int Facade = -1;  // -1 = povodna
	FacadeContest Contest;
	CounterIdea Counter;
	FollyState Folly;
	std::array<int, FacadeCount> FacadeTally{};  // vysledok poslednej sutaze
	Recall Trial;
	RecallResult LastRecall;
	int LastTrial = -1;
	Rumour Gossip;
	std::array<int, DeedCount> Deeds{};  // pocitadla cinov, ktore nevidno zo stavu domu
	int LoggiaEntrance = 0;  // uz sa nepouziva (za balkony hlasuje cely dom), ostava kvoli starym ulozeniam
	bool Rules = false;
	bool RulesProposed = false;
	bool Retry = false;
	bool Over = false;

private:
	std::mt19937 Engine;

	template <class Archive> void Serialize(Archive& Ar);
	double Roll();             // <0, 1)
	int RollInt(int Count);    // 0..Count-1
	Resident NewResident(int Entrance, int Floor, int Flat);
	bool IsFlat(int Flat) const;
	int RandomOfType(ResidentType Type);
	void LifeTick();
	void HouseTick();
	void HandymanTick();
	void StartDeal(Staff Which, int Offer);
	void StaffTick();
	void FinishLevel();
	void Object(int Flat, int Topic);
	void FloodTick();
	void BribeTick();
	void EndGossip();
	void BreakPromise();
	double RequestVoteChance(int Flat, RequestKind Kind) const;
	void TenantTick();
	void AlienVisitTick();
	bool Agrees(const Resident& Who, int Topic, double Chance) { return Backs(Who, Topic) || Roll() < Chance; }
	void Count(Deed What) { ++Deeds[static_cast<int>(What)]; }
	void Book(Money What, int Amount);
	void RequestTick();
	void ApplyRequestEffect(RequestKind Kind);
	void VoteRequests(Meeting& M, const std::vector<int>& Present);
	void Restore(Device Which, double Amount);
	void Break(Device Which);
	bool DeviceBroken(Device Which) const { return Devices[static_cast<int>(Which)].Broken; }
};
}
