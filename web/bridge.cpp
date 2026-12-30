// Most medzi pravidlami hry (C++) a strankou v prehliadaci.
#include "Core/PanelakSim.h"

#include <algorithm>
#include <emscripten.h>
#include <memory>
#include <string>

using namespace panelak;

static std::unique_ptr<Game> G;
static std::string Out;

static std::string N(double V) { return std::to_string(static_cast<long long>(V + (V < 0 ? -0.5 : 0.5))); }
static const char* B(bool V) { return V ? "true" : "false"; }

template <class T, class F>
static std::string List(const T& Items, F Each)
{
	std::string S = "[";
	for (const auto& I : Items)
	{
		if (S.size() > 1) S += ",";
		S += Each(I);
	}
	return S + "]";
}

extern "C"
{
EMSCRIPTEN_KEEPALIVE void pn_new(unsigned Seed) { G = std::make_unique<Game>(Seed); }

EMSCRIPTEN_KEEPALIVE const char* pn_save() { Out = G->Save(); return Out.c_str(); }
EMSCRIPTEN_KEEPALIVE int pn_load(const char* Text) { return G->Load(Text) ? 1 : 0; }

EMSCRIPTEN_KEEPALIVE int pn_act(int What, int Arg)
{
	ActionResult R = ActionResult::Ok;
	switch (What)
	{
	case 0: R = G->Visit(Arg); break;
	case 1: R = G->Poster(); break;
	case 2: R = G->Mediate(Arg); break;
	case 3: R = G->Bribe(Arg); break;
	case 4: R = G->ProposeRules(); break;
	case 5: R = G->Coffee(); break;
	case 6: R = G->Verify(Arg); break;
	case 7: R = G->Repair(static_cast<Device>(Arg)); break;
	case 8: R = G->DismissStaff(static_cast<Staff>(Arg)); break;
	case 9: R = G->SetFee(Arg); break;
	case 10: R = G->TakeLoan(); break;
	case 11: R = G->RepayLoan(); break;
	case 12: R = G->CollectRequests(); break;
	case 13:
	{
		const auto Before = G->Board();
		G->ToggleRequest(Arg);
		if (Before == G->Board() && G->BoardFull()) R = ActionResult::AgendaFull;
		break;
	}
	case 17: R = G->AdviseFacade(Arg / 20, Arg % 20); break;
	case 19: R = G->Lobby(Arg / 20, Arg % 20); break;
	case 20: R = G->ProposeWall(); break;
	case 21: R = G->ProposeTenant(static_cast<Tenant>(Arg)); break;
	case 22: R = G->EvictTenant(); break;
	case 23: R = G->RemovePhotos(); break;
	case 24: R = G->Reconsider(Arg); break;
	case 25: R = G->AcceptDemand(); break;
	case 26: R = G->TalkDown(Arg); break;
	case 27: R = G->AdviseCancel(Arg); break;
	case 28: R = G->SignStaff(static_cast<Staff>(Arg / StaffOffers), Arg % StaffOffers); break;
	case 29: R = G->ToggleStaffVote(static_cast<Staff>(Arg)); break;
	case 30: R = G->ToggleLevel(); break;
	case 31: R = G->Overhaul(); break;
	case 32: R = G->ProposeFee(Arg); break;
	case 33: R = G->AdviseFee(Arg); break;
	case 18: R = G->SetAdvert(static_cast<Advert>(Arg)); break;
	case 15: R = G->SetContract(static_cast<Contract>(Arg), !G->Contracts[Arg]); break;
	case 16: R = G->ResolveFlood(static_cast<FloodFix>(Arg)); break;
	case 14:
	{
		const auto Before = G->Agenda.size();
		if (!G->ToggleAgenda(static_cast<Project>(Arg % 10), Arg / 10) && G->Agenda.size() == Before) R = ActionResult::AgendaFull;
		break;
	}
	}
	return static_cast<int>(R);
}

// obhajoba na schodzi o odvolani; Mask ma bit pre kazdy vybrany cin
EMSCRIPTEN_KEEPALIVE const char* pn_defend(int Mask)
{
	std::vector<Deed> Chosen;
	for (int I = 0; I < DeedCount; ++I)
		if (Mask >> I & 1) Chosen.push_back(static_cast<Deed>(I));
	if (G->Defend(Chosen) != ActionResult::Ok) return "null";
	const RecallResult& R = G->LastRecall;
	auto Ints = [](const std::array<int, CampCount>& A) { return List(A, [](int V) { return N(V); }); };
	Out = "{\"ok\":" + std::string(B(R.Survived)) + ",\"keep\":" + Ints(R.Keep) + ",\"against\":" + Ints(R.Against) + "}";
	return Out.c_str();
}

EMSCRIPTEN_KEEPALIVE int pn_chance(int Flat, int Which)
{
	return static_cast<int>(G->FacadeChance(Flat, Which) * 100 + 0.5);
}

EMSCRIPTEN_KEEPALIVE int pn_month() { return G->AdvanceMonth() ? 1 : 0; }

EMSCRIPTEN_KEEPALIVE const char* pn_state()
{
	const Game& g = *G;
	std::string S = "{\"month\":" + N(g.Month) + ",\"ap\":" + N(g.ActionPoints) + ",\"fund\":" + N(g.Fund)
		+ ",\"income\":" + N(g.ProjectsNet()) + ",\"poster\":" + N(g.PosterBonus) + ",\"cake\":" + N(g.CakeBonus)
		+ ",\"facade\":" + N(g.Facade) + ",\"rules\":" + B(g.Rules) + ",\"quiet\":" + B(g.RulesProposed) + ",\"retry\":" + B(g.Retry)
		+ ",\"over\":" + B(g.Over) + ",\"fee\":" + N(g.Fee) + ",\"loan\":" + N(g.Loan)
		+ ",\"clean\":" + N(g.Cleanliness) + ",\"rating\":" + N(g.Rating()) + ",\"avg\":" + N(g.AverageSympathy())
		+ ",\"loggia\":" + N(g.LoggiaEntrance)
		+ ",\"fin\":[" + N(g.LastFinances.Fees) + "," + N(g.LastFinances.ProjectIncome) + ","
		+ N(g.LastFinances.Wages) + "," + N(g.LastFinances.Interest) + "]";
	auto Book = [](const Ledger& L) { return List(L, [](int V) { return N(V); }); };
	S += ",\"deadline\":" + N(g.Deadline) + ",\"won\":" + B(g.Won) + ",\"net\":" + N(g.MonthlyNet())
		+ ",\"contracts\":" + List(g.Contracts, [](bool D) { return std::string(B(D)); })
		+ ",\"now\":" + Book(g.ThisMonth) + ",\"hist\":" + List(g.History, Book)
		+ ",\"flood\":" + (g.Leak.Active ? "{\"up\":" + N(g.Leak.Upper) + ",\"down\":" + N(g.Leak.Lower)
			+ ",\"left\":" + N(FloodPatience - (g.Month - g.Leak.Since)) + ",\"insured\":" + B(g.Leak.Insured) + "}" : std::string("null"));
	S += ",\"contest\":" + (g.Contest.Active ? "{\"left\":" + N(FacadeMonths - (g.Month - g.Contest.Since))
		+ ",\"talks\":" + N(g.Contest.Talks) + "}" : std::string("null"));
	S += ",\"tally\":" + List(g.FacadeTally, [](int V) { return N(V); });
	S += ",\"rumour\":" + (g.Gossip.Active ? "{\"who\":" + N(g.Gossip.Known ? g.Gossip.Witness : -1) + ",\"bribed\":" + N(g.Gossip.Known ? g.Gossip.Bribed : -1)
		+ ",\"left\":" + N(g.Gossip.Since + RumourMonths - g.Month) + ",\"demand\":" + (g.Gossip.Known ? N(static_cast<int>(g.Gossip.Demand)) : N(-1)) + ",\"agreed\":" + B(g.Gossip.Agreed)
		+ ",\"support\":" + N(g.RequestSupport(g.Gossip.Demand) * 100) + "}" : std::string("null"));
	S += ",\"trial\":" + (g.Trial.Active ? "{\"bribed\":" + N(g.Trial.Bribed) + ",\"snitch\":" + N(g.Trial.Snitch)
		+ ",\"wants\":" + List(g.Trial.Wants, [](Topic T) { return N(static_cast<int>(T)); }) + "}" : std::string("null"));
	S += ",\"ad\":" + N(g.Contracts[static_cast<int>(Contract::Banner)] ? static_cast<int>(g.Wall) : -1);
	S += ",\"petition\":" + std::string(B(g.Petition)) + ",\"ban\":" + N(std::max(0, g.WallBan - g.Month))
		+ ",\"wall\":" + B(g.WallAllowed) + ",\"wallProposed\":" + B(g.WallProposed) + ",\"photos\":" + B(g.PhotosUp)
		+ ",\"tenant\":" + N(static_cast<int>(g.Basement)) + ",\"tenantProposed\":" + N(static_cast<int>(g.TenantProposed));
	S += ",\"risk\":" + N(g.BribeChance() * 100) + ",\"deeds\":[";
	for (int I = 0; I < DeedCount; ++I) S += (I ? "," : "") + N(g.Achieved(static_cast<Deed>(I)));
	S += "]";
	std::string Votes;
	S += ",\"ufo\":" + N(g.AlienVisitChance() * 100);
	// tabula: kod bodu, kolko bytov tesi, kolko hneva, kolko by bolo za
	auto Item = [&g](int Code) { const auto Mood = g.BoardReaction(Code);
		return "\"" + N(Code) + "\":[" + N(Mood[0]) + "," + N(Mood[1]) + "," + N(g.BoardSupport(Code) * 100) + "]"; };
	S += ",\"board\":" + List(g.Board(), [](int V) { return N(V); }) + ",\"items\":{" + Item(Game::BoardRules) + "," + Item(Game::BoardWall);
	for (int I = 0; I < ProjectCount; ++I) S += "," + Item(I);
	for (int I = 1; I < TenantCount; ++I) S += "," + Item(Game::BoardTenant + I);
	for (int I = 0; I < RequestKindCount; ++I) S += "," + Item(Game::BoardRequest + I);
	for (int I = 0; I < StaffCount; ++I) S += "," + Item(Game::BoardStaff + I);
	S += "," + Item(Game::BoardLevel) + "," + Item(Game::BoardFee) + "}";
	S += ",\"ask\":" + N(g.FeeProposed) + ",\"askTalks\":" + N(g.FeeTalks) + ",\"askYes\":" + N(g.FeeProposed ? g.FeeVotes() : 0);
	const LevelInfo Next = Game::LevelData(g.Level);
	S += ",\"level\":" + N(g.Level) + ",\"levelBuilt\":" + B(g.LevelBuilt) + ",\"next\":{\"cost\":" + N(Next.Cost) + ",\"sum\":" + N(Next.Flats * g.Fee + Next.Monthly) + "}"
		+ ",\"wear\":" + N(g.Wear) + ",\"age\":" + N(g.AgeFactor() * 100) + ",\"overhaul\":" + N(g.OverhaulCost()) + ",\"limit\":" + N(g.LoanLimit()) + ",\"levels\":" + N(g.LevelsNet())
		+ ",\"trust\":" + B(g.AverageSympathy() >= StaffTrust) + ",\"repair\":[";
	for (int I = 0; I < DeviceCount; ++I) S += (I ? "," : "") + N(g.RepairPrice(static_cast<Device>(I)));
	S += "],\"deals\":[";
	for (int I = 0; I < StaffCount; ++I)
		S += std::string(I ? "," : "") + "[" + N(g.StaffCost(static_cast<Staff>(I))) + "," + N(g.Deals[I].Quality) + "," + N(g.Deals[I].Firm) + "," + N(std::max(0, g.Deals[I].Until - g.Month)) + "]";
	S += "],\"offers\":[";
	for (int I = 0; I < StaffCount; ++I)
		S += (I ? "," : "") + List(g.OffersFor(static_cast<Staff>(I)), [](const StaffOffer& O) { return "[" + N(O.Price) + "," + N(O.Quality) + "," + N(O.Firm) + "]"; });
	S += "]";
	S += ",\"counter\":" + (g.Counter.Active && std::find(g.Agenda.begin(), g.Agenda.end(), g.Counter.Against) != g.Agenda.end() ? "{\"p\":" + N(static_cast<int>(g.Counter.Against)) + ",\"who\":" + N(g.Counter.Leader)
		+ ",\"support\":" + N(g.CounterSupport() * 100) + "}" : std::string("null"));
	S += ",\"folly\":" + (g.Folly.Active ? "{\"p\":" + N(static_cast<int>(g.Folly.Instead)) + ",\"talks\":" + N(g.Folly.Talks) + ",\"yes\":" + N(g.CancelVotes())
		+ ",\"sum\":" + N(Game::FollyEffect(g.Folly.Instead).Monthly) + ",\"mood\":" + N(-Game::FollyEffect(g.Folly.Instead).Mood * 10) + "}" : std::string("null"));
	S += ",\"amount\":[";
	for (int I = 0; I < ProjectCount; ++I) S += (I ? "," : "") + N(g.ProjectAmount(static_cast<Project>(I)));
	S += "]";
	for (int I = 0; I < ProjectCount; ++I) Votes += (I ? "," : "") + N(g.Support(static_cast<Project>(I)) * 100);
	S += ",\"support\":[" + Votes + "]";
	S += ",\"done\":" + List(g.Done, [](bool D) { return std::string(B(D)); });
	S += ",\"built\":" + List(g.Built, [](bool D) { return std::string(B(D)); });
	S += ",\"hired\":" + List(g.Hired, [](bool D) { return std::string(B(D)); });
	S += ",\"agenda\":" + List(g.Agenda, [](Project P) { return N(static_cast<int>(P)); });
	S += ",\"devices\":" + List(g.Devices, [&g](const DeviceState& D) {
		const Device Which = static_cast<Device>(&D - g.Devices.data());
		return "[" + N(D.Condition) + "," + B(D.Broken) + "," + N(g.AffectedCount(Which)) + "," + N(D.Entrance) + "," + N(g.BreakChance(Which) * 100) + "]"; });
	S += ",\"cleanMood\":" + N(g.CleanMood() * 10);
	S += ",\"requests\":" + List(g.Requests, [](const Request& Q) {
		return "{\"id\":" + N(Q.Id) + ",\"flat\":" + N(Q.Flat) + ",\"kind\":" + N(static_cast<int>(Q.Kind))
			+ ",\"state\":" + N(static_cast<int>(Q.State)) + ",\"created\":" + N(Q.Created) + "}"; });
	std::string Flats = "[";
	for (int I = 0; I < FlatCount; ++I)
	{
		const Resident& R = g.Residents[I];
		if (I) Flats += ",";
		Flats += "{\"obj\":" + N(g.ObjectionOf(I)) + ",\"why\":" + N(static_cast<int>(R.Why)) + ",\"hold\":" + B(R.Why != Reason::Principle && g.ReasonHolds(I, R.Why))
			+ ",\"hurt\":" + N(g.BrokenFor(R)) + ",\"come\":" + N(g.AttendChance(I) * 100) + ",\"e\":" + N(R.Entrance) + ",\"f\":" + N(R.Floor) + ",\"k\":" + N(R.Flat)
			+ ",\"type\":" + N(static_cast<int>(R.Type)) + ",\"first\":" + N(R.FirstName) + ",\"last\":" + N(R.LastName)
			+ ",\"female\":" + B(R.Female) + ",\"sym\":" + N(R.Sympathy) + ",\"tension\":" + N(R.Tension)
			+ ",\"grumpy\":" + B(R.Grumpy) + ",\"cake\":" + B(R.LikesCake) + ",\"choice\":" + N(R.FacadeKnown ? R.FacadeChoice : -1)
			+ ",\"mood\":" + N(g.BoardMood(R) * 100) + ",\"talked\":" + B(R.LastFacadeTalk == g.Month)
			+ ",\"conv\":" + N(g.IsAlly(R) ? (1 << LobbyCount) - 1 : R.Convinced) + ",\"ally\":" + N(g.IsAlly(R) ? R.LastBribe + BribeMonths - g.Month + 1 : 0)
			+ ",\"way\":" + N(static_cast<int>(g.ApproachTo(I))) + ",\"back\":" + N(g.ReconsiderChance(I) * 100) + ",\"tried\":" + B(R.LastLobby == g.Month) + ",\"lobby\":" + N(R.LastVisitMonth != g.Month ? 0 : R.LastLobby == g.Month ? 2 : 1)
			+ ",\"chance\":" + N(g.LobbyChance(I) * 100) + ",\"feeCh\":" + N(g.FeeChance(I) * 100)
			+ ",\"bribed\":" + B(R.LastBribe >= 0 && g.Month - R.LastBribe < BribeMonths)
			+ ",\"visited\":" + B(R.Visited) + ",\"reported\":" + N(R.Reported) + ",\"suspected\":" + B(R.Suspected)
			+ ",\"thought\":" + N(static_cast<int>(g.ThoughtOf(I)))
			+ ",\"friends\":" + List(R.Friends, [](int F) { return N(F); }) + "}";
	}
	Out = S + ",\"flats\":" + Flats + "]}";
	return Out.c_str();
}

EMSCRIPTEN_KEEPALIVE const char* pn_notes()
{
	Out = List(G->Notes, [](const Note& X) {
		return "[" + N(static_cast<int>(X.Kind)) + "," + N(X.A) + "," + N(X.B) + "]"; });
	G->Notes.clear();
	return Out.c_str();
}

EMSCRIPTEN_KEEPALIVE const char* pn_meeting()
{
	const Meeting& M = G->LastMeeting;
	Out = "{\"outcome\":" + N(static_cast<int>(M.Outcome)) + ",\"present\":" + N(M.Present)
		+ ",\"needed\":" + N(M.Needed) + ",\"facade\":" + B(M.FacadeContest)
		+ ",\"ad\":" + (M.AdvertVoted ? "[" + std::string(B(M.AdvertRemoved)) + "," + N(M.AdvertYes) + "," + N(static_cast<int>(M.AdvertWhich)) + "]" : std::string("null"))
		+ ",\"wall\":" + (M.WallVoted ? "[" + std::string(B(M.WallPassed)) + "," + N(M.WallYes) + "]" : std::string("null"))
		+ ",\"tenant\":" + (M.TenantVoted != Tenant::Nobody ? "[" + N(static_cast<int>(M.TenantVoted)) + "," + B(M.TenantPassed) + "," + N(M.TenantYes) + "]" : std::string("null"))
		+ ",\"rules\":" + (M.RulesVoted ? "[" + std::string(B(M.RulesPassed)) + "," + N(M.RulesYes) + "]" : std::string("null"))
		+ ",\"staff\":[" + N(M.StaffChosen[0]) + "," + N(M.StaffYes[0]) + "," + N(M.StaffChosen[1]) + "," + N(M.StaffYes[1]) + "]"
		+ ",\"fee\":" + (M.FeeVoted ? "[" + N(M.FeeVoted) + "," + B(M.FeePassed) + "," + N(M.FeeYes) + "]" : std::string("null"))
		+ ",\"level\":" + (M.LevelVoted ? "[" + N(static_cast<int>(M.LevelOutcome)) + "," + N(M.LevelYes) + "," + N(M.LevelWhich) + "]" : std::string("null"))
		+ ",\"votes\":" + List(M.Votes, [](const Vote& V) {
			return "[" + N(static_cast<int>(V.Which)) + "," + N(static_cast<int>(V.Outcome)) + "," + N(V.Yes) + "]"; })
		+ ",\"requests\":" + List(M.Requests, [](const RequestVote& V) {
			return "[" + N(static_cast<int>(V.Kind)) + "," + N(static_cast<int>(V.Outcome)) + "," + N(V.Yes) + "]"; })
		+ "}";
	return Out.c_str();
}

EMSCRIPTEN_KEEPALIVE const char* pn_settlement()
{
	const Settlement& S = G->LastSettlement;
	Out = "{\"year\":" + N(S.Year) + ",\"cost\":" + N(S.Cost) + ",\"real\":" + N(S.RealPersonMonths)
		+ ",\"reported\":" + N(S.ReportedPersonMonths) + ",\"wrong\":" + N(S.WrongFlats)
		+ ",\"over\":" + N(S.Overcharged) + ",\"max\":" + N(S.MaxOvercharge) + "}";
	return Out.c_str();
}
}
