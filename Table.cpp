#include "Table.h"
#include "Rules.h"
#include "Payout.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <random>
#include <sstream>
#include <string>

namespace {

// Formats a decimal dollar amount (e.g., 25.0 or 12.5) as "$25.00" or "$12.50".
std::string formatMoney(double dollars) {
    std::ostringstream oss;
    if (dollars < 0.0) {
        oss << '-';
        dollars = -dollars;
    }
    oss << '$' << std::fixed << std::setprecision(2) << dollars;
    return oss.str();
}

long long dollarsToCents(double dollars) {
    return std::llround(dollars * 100.0);
}

void deleteSideBets(Seat& seat) {
    for (SideBet* sb : seat.getSideBets()) {
        delete sb;
    }
}

} // namespace

Table::Table() : shoe(Rules::NUM_DECKS, std::random_device{}()) {
    for (int i = 1; i <= 6; ++i) {
        seats.push_back(Seat(i));
    }
}

Table::~Table() {
    for (Seat& seat : seats) {
        deleteSideBets(seat);
    }
}

void Table::runGame() {
    initializeGame();

    while (!players.empty()) {
        if (shoe.needsReshuffle()) {
            ui.displayMessage("Reshuffling the shoe...");
            shoe.shuffle();
        }

        assignSeats();
        takeBets();
        dealInitialCards();
        settleSideBets();
        handleInsurance();

        if (!dealer.hasBlackjack()) {
            playSeats();
            playDealer();
        }

        settleMainBets();

        // Free this round's side bets and reset table state for the next round
        dealer.clearHand();
        for (Seat& seat : seats) {
            deleteSideBets(seat);
            seat.clearSeat();
        }
        for (Player& player : players) {
            player.clearSeats();
        }

        removeBrokePlayers();

        if (!players.empty() && !ui.promptForYesNo("Play another round?")) {
            break;
        }
    }

    ui.displayMessage("Thanks for playing!");
}

void Table::initializeGame() {
    int numPlayers = ui.promptForInt("How many players?", 1, 6);
    for (int i = 1; i <= numPlayers; ++i) {
        players.push_back(Player(ui.promptForString("Enter name for Player " + std::to_string(i) + ":")));
    }
    ui.displayBankrolls(players);
}

void Table::assignSeats() {
    int occupiedCount = 0;

    for (size_t pIdx = 0; pIdx < players.size(); ++pIdx) {
        Player& player = players[pIdx];
        int maxOccupied = 6 - static_cast<int>(players.size() - pIdx - 1);
        bool picking = true;

        while (occupiedCount < maxOccupied && picking) {
            int seatNum = ui.promptForInt(player.getName() + ", choose an open seat", 1, 6);
            if (seats[seatNum - 1].isOccupied()) {
                ui.displayMessage("Seat " + std::to_string(seatNum) + " is already taken. Try again.");
                continue;
            }

            seats[seatNum - 1].assignPlayer(&player);
            player.addSeat(seatNum);
            ++occupiedCount;

            int nextSeatCount = static_cast<int>(player.getSeats().size()) + 1;
            bool canAffordMore = player.getBankroll()->canAfford(
                static_cast<int>(dollarsToCents(Rules::MIN_BET) * nextSeatCount)
            );
            picking = (occupiedCount < maxOccupied && canAffordMore) &&
                      ui.promptForYesNo(player.getName() + ", would you like another seat?");
        }
    }
}

void Table::takeBets() {
    const double minDollars = Rules::MIN_BET;
    const int minBetCents = static_cast<int>(dollarsToCents(Rules::MIN_BET));
    const int maxBetCents = static_cast<int>(dollarsToCents(Rules::MAX_BET));

    for (size_t i = 0; i < seats.size(); ++i) {
        Seat& seat = seats[i];
        if (!seat.isOccupied()) {
            continue;
        }

        Player* p = seat.getPlayer();
        Bankroll* br = p->getBankroll();

        // Reserve MIN_BET for any remaining seats owned by this same player
        int remainingSeats = 0;
        for (size_t j = i + 1; j < seats.size(); ++j) {
            if (seats[j].isOccupied() && seats[j].getPlayer() == p) {
                ++remainingSeats;
            }
        }
        long long reserved = static_cast<long long>(remainingSeats) * minBetCents;

        double maxMainDollars = std::min(static_cast<long long>(maxBetCents),
                                         br->getBalanceCents() - reserved) / 100.0;
        long long mainBet = dollarsToCents(ui.promptForDouble(
            p->getName() + " (Seat " + std::to_string(i + 1) + ") enter main bet (" +
            formatMoney(minDollars) + " - " + formatMoney(maxMainDollars) + "):",
            minDollars,
            maxMainDollars
        ));
        br->deduct(static_cast<int>(mainBet));
        seat.addHand(Hand(mainBet));

        double maxSideDollars = std::min(static_cast<long long>(maxBetCents),
                                         br->getBalanceCents() - reserved) / 100.0;
        if (maxSideDollars >= minDollars &&
            ui.promptForYesNo(p->getName() + ", place a Perfect Pairs side bet?")) {
            long long wager = dollarsToCents(ui.promptForDouble(
                "Enter Perfect Pairs wager (" +
                formatMoney(minDollars) + " - " + formatMoney(maxSideDollars) + "):",
                minDollars,
                maxSideDollars
            ));
            SideBet* sb = new PerfectPairs(minBetCents, maxBetCents);
            sb->placeBet(static_cast<int>(wager));
            br->deduct(static_cast<int>(wager));
            seat.addSideBet(sb);
        }

        maxSideDollars = std::min(static_cast<long long>(maxBetCents),
                                  br->getBalanceCents() - reserved) / 100.0;
        if (maxSideDollars >= minDollars &&
            ui.promptForYesNo(p->getName() + ", place a 21+3 side bet?")) {
            long long wager = dollarsToCents(ui.promptForDouble(
                "Enter 21+3 wager (" +
                formatMoney(minDollars) + " - " + formatMoney(maxSideDollars) + "):",
                minDollars,
                maxSideDollars
            ));
            SideBet* sb = new TwentyOnePlusThree(minBetCents, maxBetCents);
            sb->placeBet(static_cast<int>(wager));
            br->deduct(static_cast<int>(wager));
            seat.addSideBet(sb);
        }
    }
}

void Table::dealInitialCards() {
    for (int pass = 0; pass < 2; ++pass) {
        for (Seat& seat : seats) {
            if (seat.isOccupied()) {
                seat.getHand(0).addCard(shoe.dealCard());
            }
        }
        dealer.addCard(shoe.dealCard());
    }

    ui.displayTable(*this);
    ui.displayDealer(dealer, true);
}

void Table::settleSideBets() {
    Card upcard = dealer.getUpcard();

    for (Seat& seat : seats) {
        if (!seat.isOccupied()) {
            continue;
        }
        std::vector<Card> cards = seat.getHand(0).getCards();
        if (cards.size() < 2) {
            continue;
        }

        Player* p = seat.getPlayer();
        for (SideBet* sb : seat.getSideBets()) {
            int payout = sb->calculatePayout(cards[0], cards[1], upcard);
            if (payout > 0) {
                p->getBankroll()->add(payout);
                ui.displayMessage(p->getName() + " won " + formatMoney(payout / 100.0) + " on " + sb->getName() + "!");
            } else {
                ui.displayMessage(p->getName() + " lost their " + sb->getName() + " side bet.");
            }
        }
    }
}

void Table::handleInsurance() {
    int upcardVal = dealer.getUpcard().getValue();

    if (upcardVal == 11) {
        for (Seat& seat : seats) {
            if (!seat.isOccupied() || !Rules::isLegalInsurance(seat.getHand(0))) {
                continue;
            }

            Player* p = seat.getPlayer();
            Bankroll* br = p->getBankroll();
            long long halfBet = seat.getHand(0).getBet() / 2;
            double maxInsDollars = std::min(halfBet, static_cast<long long>(br->getBalanceCents())) / 100.0;

            if (maxInsDollars >= 0.01 &&
                ui.promptForYesNo(p->getName() + ", buy insurance (up to " + formatMoney(maxInsDollars) + ")?")) {
                long long insBet = dollarsToCents(ui.promptForDouble(
                    p->getName() + ", enter insurance amount (" +
                    formatMoney(0.01) + " - " + formatMoney(maxInsDollars) + "):",
                    0.01,
                    maxInsDollars
                ));
                br->deduct(static_cast<int>(insBet));
                seat.setInsuranceBet(static_cast<int>(insBet));
            }
        }
    }

    if (upcardVal == 11 || upcardVal == 10) {
        if (dealer.hasBlackjack()) {
            ui.displayMessage("Dealer has Blackjack!");
            ui.displayDealer(dealer, false);

            for (Seat& seat : seats) {
                if (seat.isOccupied() && seat.getInsuranceBet() > 0) {
                    int pay = Payout::calculateInsurancePayout(seat.getInsuranceBet());
                    seat.getPlayer()->getBankroll()->add(pay);
                    ui.displayMessage(seat.getPlayer()->getName() + " won " + formatMoney(pay / 100.0) + " on insurance!");
                }
            }
        } else {
            ui.displayMessage("Dealer does not have Blackjack.");
            for (const Seat& seat : seats) {
                if (seat.isOccupied() && seat.getInsuranceBet() > 0) {
                    ui.displayMessage(seat.getPlayer()->getName() + " lost " +
                                      formatMoney(seat.getInsuranceBet() / 100.0) + " on insurance.");
                }
            }
        }
    }
}

void Table::playSeats() {
    for (Seat& seat : seats) {
        if (!seat.isOccupied()) {
            continue;
        }

        Player* p = seat.getPlayer();
        Bankroll* br = p->getBankroll();

        for (int h = 0; h < seat.getNumHands(); ++h) {
            while (!seat.getHand(h).isFinished()) {
                Hand& hand = seat.getHand(h);

                if (hand.isBlackjack() || hand.getTotal() == 21) {
                    hand.setFinished(true);
                    break;
                }

                ui.displayHand(hand, p->getName());
                ui.displayDealer(dealer, true);

                bool canDouble = Rules::isLegalDouble(hand) && br->canAfford(hand.getBet());
                bool canSplit  = Rules::isLegalSplit(hand, seat.getNumHands()) && br->canAfford(hand.getBet());
                int move = ui.promptForMove(p->getName() + ", choose your move:", canDouble, canSplit);

                if (move == 1) { // Hit
                    hand.addCard(shoe.dealCard());
                    if (hand.isBust()) {
                        ui.displayHand(hand, p->getName());
                        ui.displayMessage(p->getName() + " busts!");
                        hand.setFinished(true);
                    } else if (hand.getTotal() == 21) {
                        hand.setFinished(true);
                    }
                } else if (move == 2) { // Stand
                    hand.setFinished(true);
                } else if (move == 3 && canDouble) { // Double Down
                    br->deduct(hand.getBet());
                    hand.doubleBet();
                    hand.setDoubled(true);
                    hand.addCard(shoe.dealCard());
                    ui.displayHand(hand, p->getName());
                    if (hand.isBust()) {
                        ui.displayMessage(p->getName() + " busts!");
                    }
                    hand.setFinished(true);
                } else if (move == 4 && canSplit) { // Split
                    std::vector<Card> splitCards = hand.getCards();
                    bool splittingAces = (splitCards.size() == 2 &&
                                          splitCards[0].getValue() == 11 &&
                                          splitCards[1].getValue() == 11);

                    br->deduct(hand.getBet());
                    seat.splitHand(h);
                    int newHandIdx = seat.getNumHands() - 1;
                    seat.getHand(h).addCard(shoe.dealCard());
                    seat.getHand(newHandIdx).addCard(shoe.dealCard());

                    if (splittingAces) {
                        // Split Aces receive one card each and cannot be hit, doubled, or re-split
                        seat.getHand(h).setFinished(true);
                        seat.getHand(newHandIdx).setFinished(true);
                        ui.displayMessage(p->getName() + " split Aces: each hand receives one card and stands.");
                        ui.displayHand(seat.getHand(h), p->getName());
                        ui.displayHand(seat.getHand(newHandIdx), p->getName());
                    }
                }
            }
        }
    }
}

void Table::playDealer() {
    bool anyLiveHand = false;
    for (Seat& seat : seats) {
        if (!seat.isOccupied()) {
            continue;
        }
        for (int h = 0; h < seat.getNumHands(); ++h) {
            if (!seat.getHand(h).isBust()) {
                anyLiveHand = true;
                break;
            }
        }
        if (anyLiveHand) {
            break;
        }
    }

    ui.displayMessage("Dealer's turn:");
    ui.displayDealer(dealer, false);

    if (!anyLiveHand) {
        ui.displayMessage("All player hands busted. Dealer does not need to draw.");
        return;
    }

    while (dealer.shouldHit()) {
        dealer.addCard(shoe.dealCard());
        ui.displayDealer(dealer, false);
    }
}

void Table::settleMainBets() {
    Hand dealerHand = dealer.getHand();

    for (Seat& seat : seats) {
        if (!seat.isOccupied()) {
            continue;
        }

        Player* p = seat.getPlayer();
        Bankroll* br = p->getBankroll();

        for (int h = 0; h < seat.getNumHands(); ++h) {
            Hand& hand = seat.getHand(h);
            Payout::Result res = Payout::determineResult(hand, dealerHand);
            int winnings = Payout::calculateWinnings(res, hand.getBet());

            if (winnings > 0) {
                br->add(winnings);
            }

            if (res == Payout::BLACKJACK) {
                ui.displayMessage(p->getName() + " got BLACKJACK! Won " + formatMoney(winnings / 100.0));
            } else if (res == Payout::WIN) {
                ui.displayMessage(p->getName() + " WON " + formatMoney(winnings / 100.0));
            } else if (res == Payout::PUSH) {
                ui.displayMessage(p->getName() + " PUSHED (bet returned).");
            } else {
                ui.displayMessage(p->getName() + " LOST.");
            }
        }
    }

    ui.displayBankrolls(players);
}

void Table::removeBrokePlayers() {
    int minBetCents = static_cast<int>(dollarsToCents(Rules::MIN_BET));
    for (auto it = players.begin(); it != players.end(); ) {
        if (!it->getBankroll()->canAfford(minBetCents)) {
            ui.displayMessage(it->getName() + " is out of funds and leaves the table.");
            it = players.erase(it);
        } else {
            ++it;
        }
    }
}
